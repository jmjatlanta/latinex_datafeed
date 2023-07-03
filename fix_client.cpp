#include "fix_client.h"
#include "fix_session_client.h"
#include "latinex_config.h"
#include <fix8/sessionwrapper.hpp>
#include "db/db_connection.h"
#include "db/order.h"
#include "db/order_history.h"
#include "db/order_status.h"
#include "db/portfolio_entry.h"

FixClient::FixClient(const std::string& xml_filename, const std::string& dld_name)
        : FIX8::ReliableClientSession<FixSessionClient>( FIX8::TEX::ctx(), xml_filename, dld_name),
        logger(latinex::Logger::getInstance())
{
    start(false, 0, 0);
    message_thread = std::thread(&FixClient::run, this);
}

FixClient::~FixClient()
{
    shutting_down = true;
    message_thread.join();
}

void FixClient::run()
{
    if (session_ptr() != nullptr)
    {
        FixSessionClient* client = static_cast<FixSessionClient*>(session_ptr());
        client->set_parent(this);
    }
    else
    {
        throw std::invalid_argument("Session pointer is null");
    }
    while (!shutting_down)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    // we are shutting down. Important:
    // do not explicitly call stop() with reliable sessions before checking if it is already shut down
    if (!session_ptr()->is_shutdown())
    {
        FIX8::TEX::Logout msg;
        try
        {
            if (send(&msg))
                std::this_thread::sleep_for(std::chrono::seconds(2));
            if (!session_ptr()->is_shutdown())
                session_ptr()->stop();
        } catch (...) {
            // TODO: Log this unknown error
        }
    } 
}

bool FixClient::send(FIX8::Message* msg)
{
    FixSessionClient* session = static_cast<FixSessionClient*>(session_ptr());
    if (session != nullptr)
        return session->send(msg, false);
    else
        logger->error("FixClient", "send: session is null");
    return false;
}

void FixClient::add_order_listener(uint64_t orderId, OrderListener* listener)
{
    auto& list = order_listeners[orderId];
    list.insert(listener);
}

void FixClient::remove_order_listener(uint64_t orderId, OrderListener* listener)
{
    auto& list = order_listeners[orderId];
    list.erase(listener);
}

void FixClient::add_account_listener(uint64_t accountId, AccountListener* listener)
{
    auto& list = account_listeners[accountId];
    list.insert(listener);
}

void FixClient::remove_account_listener(uint64_t accountId, AccountListener* listener)
{
    auto& list = account_listeners[accountId];
    list.erase(listener);
}

/****
 * We received an execution report from the server. We should do the right thing.
 * NOTE: This comes from the router. We should streamline this somewhere else.
 * @param msg the execution report
 */
void FixClient::handle_execution_report(const FIX8::TEX::ExecutionReport* msg)
{
    // the book is adjusted by the ITCH feed. Here, we should be concerned with our
    // clients and our database
    uint64_t orderId = 0;
    // required fields
    FIX8::TEX::OrderID orderID; // exchange assigned
    msg->get(orderID);
    FIX8::TEX::ExecID execID;
    msg->get(execID);
    FIX8::TEX::ExecType execType;
    msg->get(execType);
    /****
     * Valid order statuses: 
     * 0=new, 1=partially filled, 2=filled, 3=done for day, 4=cancelled
     * 5=(deprecated), 6=pending cancel, 7=stopped, 8=rejected, 9=suspended
     * A=pending new, B=calculated, C=Expired, D=Accepted for bidding, E=pending replace
    */
    FIX8::TEX::OrdStatus ordStatus; 
    msg->get(ordStatus);
    FIX8::TEX::Side side;
    msg->get(side);
    FIX8::TEX::LeavesQty leavesQty;
    msg->get(leavesQty);
    FIX8::TEX::CumQty cumQty;
    msg->get(cumQty);
    FIX8::TEX::AvgPx avgPx;
    if (msg->has<FIX8::TEX::AvgPx>())
        msg->get(avgPx);

    // not required
    FIX8::TEX::SecondaryOrderID secondaryOrderID; // the order id assigned by us
    if (msg->get(secondaryOrderID))
    {
        // this should match the primary key in our database
        std::shared_ptr<DbConnection> conn = DbConnection::GetDbConnection();
        std::string orderIdString = secondaryOrderID.get();
        orderId = strtoull(orderIdString.c_str(), nullptr, 10);
        std::shared_ptr<Order> dbOrd = Order::select_one(orderId, conn);
        if (dbOrd != nullptr)
        {
            bool isLong = side.get() == '1'; // 1 is BUY, 2 is SELL
            uint64_t sharesFilledBeforeTx = dbOrd->get_quantity() - dbOrd->get_remaining_qty(); 
            Balance balance_delta_before_order = to_balance(to_long_double(dbOrd->get_average_price()) * sharesFilledBeforeTx);
            if (!isLong)
                balance_delta_before_order *= -1;
            logger->debug("FixClient", "handle_execution_report: Order " + std::to_string(dbOrd->get_id())
                    + " Side: " + (isLong ? "Long" : "Short")
                    + " Shares filled: " + std::to_string(sharesFilledBeforeTx)
                    + " Balance delta before order: " + std::to_string( from_balance(balance_delta_before_order)));
            double qty_left_after_tx = (double)leavesQty.get();
            int64_t qty_delta = dbOrd->get_remaining_qty() - qty_left_after_tx; // quantity change between db and this tx
            Balance new_balance_delta = to_balance(cumQty.get() * avgPx.get()); // change in account balance since order inception
            if (isLong)
                new_balance_delta *= -1; // longs reduce balances
            else
                qty_delta *= -1; // shorts reduce quantities
            Balance balance_delta = balance_delta_before_order + new_balance_delta; 
            logger->debug("FixClient", "handle_execution_report: Order " + std::to_string(dbOrd->get_id())
                    + " qty_delta: " + std::to_string(qty_delta)
                    + " Balance delta after this execution report: " + std::to_string( from_balance(balance_delta)));
            dbOrd->set_remaining_qty((uint64_t)qty_left_after_tx);
            logger->debug("FixClient", 
                    "Setting remaining quantity to " + std::to_string(qty_left_after_tx)
                    + " for order " + std::to_string(orderId));
            char newStatus = ordStatus.get();
            std::shared_ptr<Order_status> dbOrdStatus = Order_status::select_one(
                    std::string("WHERE fix_id = '").append(1, newStatus) + "'", conn);
            if (dbOrdStatus != nullptr)
            {
                uint64_t newStatus = dbOrdStatus->get_id();
                // see if we need to change the staus
                if (dbOrd->get_order_status_id() != newStatus)
                {
                    dbOrd->set_order_status_id(newStatus);
                    // update order history
                    Order_history ordHistory;
                    ordHistory.set_order_id(dbOrd->get_id());
                    ordHistory.set_date(Order_history::epoch_to_string(time(nullptr)));
                    ordHistory.set_order_status_id(newStatus);
                    logger->debug("FixClient", "Adding record to order_history for order " + std::to_string(dbOrd->get_id()));
                    try {
                        ordHistory.save(conn);
                    } catch (sql::SQLException sqe) {
                        logger->error("FixClient", "handle_execution_report: unable to save order history. Error code: "
                                + std::to_string(sqe.getErrorCode()) + " and SQL State: " + sqe.getSQLStateCStr());
                    }
                }
            }
            else
            {
                logger->error("FixClient", std::string("Unable to find order_status where fix_id = ").append(1,newStatus));
            }
            try {
                dbOrd->save(conn);
            } catch (sql::SQLException sqe) {
                logger->error("FixClient", "handle_execution_report: unable to save order. Error code: "
                        + std::to_string(sqe.getErrorCode()) + " and SQL State: " + sqe.getSQLStateCStr());
            }
            auto listeners = order_listeners[dbOrd->get_id()];
            for(auto* l : listeners)
                l->onOrderUpdate(dbOrd);
            update_account(dbOrd, conn, qty_delta, balance_delta);
        }
        else
        {
            logger->error("FixClient", "handle_execution_report: order not found in database: " 
                    + std::to_string(orderId));
        }
    }
    else
        logger->error("FixClient", "handle_execution_report: report arrived without secondary order id");
    FIX8::TEX::ClOrdID clOrdID; // the order id assigned by the client
    if (msg->get(clOrdID))
    {
    }
    logger->debug("FixClient", "Received execution report for id " + std::to_string(orderId));
}

void FixClient::update_account(std::shared_ptr<Order> dbOrd, std::shared_ptr<DbConnection> conn, 
        int64_t qty_delta, int64_t balance_delta)
{
    std::shared_ptr<Account> acct = Account::select_one(dbOrd->get_account_id(), conn);
    if (acct == nullptr)
    {
        logger->error("FixClient", "Unable to find account id " + std::to_string(dbOrd->get_account_id())
                + " for order " + std::to_string(dbOrd->get_id()));
    }   
    else
    {
        logger->debug("FixClient", "update_account: account id: " + std::to_string(acct->get_id())
                + " Adjusting balances by " + std::to_string(balance_delta));
        acct->set_balance( acct->get_balance() + balance_delta);
        acct->set_available_balance( acct->get_available_balance() + balance_delta);
        // attempt to get the stock. If not found, add it.
        std::shared_ptr<Portfolio_entry> pe = Portfolio_entry::select_one(std::string("WHERE valor_id = ")
                + std::to_string(dbOrd->get_valor_id()) + " AND account_id = " 
                + std::to_string(dbOrd->get_account_id()), conn);
        if (pe == nullptr)
        {
            pe = std::make_shared<Portfolio_entry>();
            pe->set_account_id(acct->get_id());
            pe->set_valor_id(dbOrd->get_valor_id());
        }   
        pe->set_net_price( pe->get_net_price() + balance_delta);
        pe->set_total_price( pe->get_total_price() + balance_delta);
        pe->set_quantity( pe->get_quantity() + qty_delta);
        try
        {
            pe->save(conn);
            acct->save(conn);
        } catch (sql::SQLException sqe)
        {
            logger->error("FixClient", "SQL Exception with error code " + std::to_string(sqe.getErrorCode())
                    + " and SQL State: " + sqe.getSQLStateCStr());
        }
        auto list = account_listeners[acct->get_id()];
        for(auto* l : list)
            l->onAccountUpdate(acct);
    }
}

void FixClient::update_account(uint64_t accountId)
{
    auto list = account_listeners[accountId];
    std::shared_ptr<DbConnection> conn = DbConnection::GetDbConnection();
    std::shared_ptr<Account> acct = Account::select_one(accountId, conn);
    for(auto* l : list)
        l->onAccountUpdate(acct);
}
