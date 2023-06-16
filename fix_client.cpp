#include "fix_client.h"
#include "fix_session_client.h"
#include "latinex_config.h"
#include <fix8/sessionwrapper.hpp>
#include "db/db_connection.h"
#include "db/order.h"
#include "db/order_history.h"
#include "db/order_status.h"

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
    /*
    FIX8::TEX::Instrument instrument;
    msg->get(instrument);
    */
    FIX8::TEX::Side side;
    msg->get(side);
    FIX8::TEX::LeavesQty leavesQty;
    msg->get(leavesQty);
    FIX8::TEX::CumQty cumQty;
    msg->get(cumQty);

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
            /*
            double fp = (double)leavesQty.get();
            dbOrd->set_remaining_qty((uint64_t)fp);
            logger->debug("FixClient", "Setting remaining quantity to " + std::to_string(fp)
                    + " for order " + std::to_string(orderId));
            */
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
                    ordHistory.save(conn);
                }
            }
            else
            {
                logger->error("FixClient", std::string("Unable to find order_status where fix_id = ").append(1,newStatus));
            }
            dbOrd->save(conn);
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
