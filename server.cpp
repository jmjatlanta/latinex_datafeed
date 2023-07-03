/****
 * A server that handles data coming in (via ZMQ/ITCH) from the exchange,
 * and websocket clients that subscribe to the data
 */

#include "local_book.h"
#include "itch.h"
#include "zmq_itch_feed_client.h"
#include "client_connection.h"
#include "exchange_client.h" // FIX exchange client
#include "itch_order.h"
#include "db/db_connection.h"
#include "db/bar.h"
#include "db/order.h"
#include "db/valor.h"
#include <websocketpp/config/asio_no_tls.hpp>
#include <websocketpp/server.hpp>

#include <functional>
#include <mutex>
#include <atomic>
#include <memory>
#include <map>
#include <exception>
#include <ctime>
#include <queue>

typedef websocketpp::server<websocketpp::config::asio> server;

using websocketpp::lib::bind;
using websocketpp::lib::placeholders::_1;
using websocketpp::lib::placeholders::_2;

/***
 * Allow for websocket front ends and ZMQ/ITCH back-end feed
 */
datafeed_server::datafeed_server(const std::string &client_xml_file) 
        : ZmqItchFeedClient("tcp://127.0.0.1:12001"), 
        logger(latinex::Logger::getInstance())
{
    fix_client = std::make_shared<FixClient>(client_xml_file, "DLD1");
    m_endpoint.set_reuse_addr(true); // we should not have to do this, but we can't seem to shut things down correctly
    m_endpoint.set_error_channels(websocketpp::log::elevel::all);
    m_endpoint.set_access_channels(websocketpp::log::alevel::none);
    m_endpoint.init_asio();
    m_endpoint.set_open_handler(bind(&datafeed_server::on_open, this, ::_1));
    m_endpoint.set_close_handler(bind(&datafeed_server::on_close, this, ::_1));
    m_endpoint.set_message_handler(bind(&datafeed_server::on_message, this, ::_1, ::_2));
}

datafeed_server::~datafeed_server()
{
    shutdown();
    fix_client = nullptr;
}

void datafeed_server::on_open(websocketpp::connection_hdl hdl)
{
    std::scoped_lock lock(connections_mutex);
    auto pr = m_connections.try_emplace(hdl, hdl, &m_endpoint, this);
    if (pr.second == true)
        (*pr.first).second.on_open(&m_endpoint, hdl);
}

void datafeed_server::on_close(websocketpp::connection_hdl hdl)
{
    std::scoped_lock lock(connections_mutex);
    (*m_connections.find(hdl)).second.on_close(&m_endpoint, hdl);
    m_connections.erase(hdl);
}

/**
 * @brief An order book has reported a tick
 * 
 * @param ticker the ticker
 * @param qty  how much
 * @param price  the price
 */
void datafeed_server::on_tick(const std::string& ticker, Quantity qty, Price price)
{
    bar_updates.push( BarUpdate(ticker, qty, price) );
}

void datafeed_server::save_bars()
{
    while (runStatus == run_status::RUNNING)
    {
        BarUpdate rec = bar_updates.pop();
        if (rec.ticker.empty() && rec.price == 0 && rec.qty == 0)
            continue;
        // individual connections have already been alerted to the tick
        // look up the bar
        // TODO: This should be in some kind of single threaded service
        // to avoid duplicate records and records stepping on each other
        std::shared_ptr<DbConnection> conn = DbConnection::GetDbConnection();
        try
        {
            std::string where = "WHERE ticker = '" + rec.ticker + "'";
            std::shared_ptr<Valor> valor = Valor::select_one(where, conn);
            if (valor != nullptr)
            {
                time_t now = ::time(nullptr);
                tm *time_struct = ::gmtime(&now);
                time_struct->tm_sec = 0;
                time_struct->tm_min = 0;
                time_struct->tm_hour = 0;
                time_t midnight = mktime(time_struct);
                where = "WHERE start = '" + DbTable::epoch_to_string(midnight)
                        + "' AND valor_id = " + std::to_string(valor->get_id())
                        + " AND bar_length_id = 7"; // 1 Day
                std::shared_ptr<Bar> bar = Bar::select_one(where, conn);
                long double d = to_long_double(rec.price);
                if (bar == nullptr)
                {
                    bar = std::make_shared<Bar>();
                    bar->set_valor_id( valor->get_id() );
                    bar->set_bar_length_id(7);
                    bar->set_start(DbTable::epoch_to_string(midnight));
                }
                bar->set_volume(bar->get_volume() + rec.qty);
                if (bar->get_open() == 0)
                    bar->set_open(d);
                if (bar->get_high() < d)
                    bar->set_high(d);
                if (bar->get_low() == 0 || bar->get_low() > d)
                    bar->set_low(d);
                bar->set_close(d);
                bar->save(conn);
            }
        } catch (const sql::SQLException& sqe) {
            logger->error("datafeed_server", "onTick: SQLException trying to save bar: " 
                    + std::to_string(sqe.getErrorCode())
                    + ": " + sqe.what() );
        }
    }
}

/****
 * A connection handle sent a message
 * @param hdl the origin
 * @msg the message
 */
void datafeed_server::on_message(websocketpp::connection_hdl hdl, server::message_ptr msg)
{
    // forward the message to the appropriate client_connection
    std::scoped_lock lock(connections_mutex);
    (*m_connections.find(hdl)).second.on_message(&m_endpoint, msg);
}

/******
 * virtual methods from ZmqItchFeedClient
 */

bool datafeed_server::onSystemEvent(const itch::system_event &in) { return true; }
bool datafeed_server::onStockDirectory(const itch::stock_directory &in) { return true; }
bool datafeed_server::onStockTradingAction(const itch::stock_trading_action &in) { return true; }
bool datafeed_server::onRegShoRestriction(const itch::reg_sho_restriction &in) { return true; }
bool datafeed_server::onMarketParticipantPosition(const itch::market_participant_position &in) { return true; }
bool datafeed_server::onMwcpDeclineLevel(const itch::mwcp_decline_level &in) { return true; }
bool datafeed_server::onMwcpStatus(const itch::mwcp_status &in) { return true; }
bool datafeed_server::onIpoQuotingPeriodUpdate(const itch::ipo_quoting_period_update &in) { return true; }
bool datafeed_server::onLuldAuctionCollar(const itch::luld_auction_collar &in) { return true; }
bool datafeed_server::onOperationalHalt(const itch::operational_halt &in) { return true; }
bool datafeed_server::onAddOrder(const itch::add_order &in)
{
    orders.try_emplace(in.get_int(itch::add_order::ORDER_REFERENCE_NUMBER), in,
                       get_book(in.get_string(itch::add_order::STOCK)));
    return true;
}
bool datafeed_server::onAddOrderWithMpid(const itch::add_order_with_mpid &in)
{
    orders.try_emplace(in.get_int(itch::add_order_with_mpid::ORDER_REFERENCE_NUMBER), in,
                       get_book(in.get_string(itch::add_order_with_mpid::STOCK)));
    return true;
}

/***
 * Itch is informing us that an order has been executed
 * @param in the order details
 */
bool datafeed_server::onOrderExecuted(const itch::order_executed &in)
{
    uint64_t orderId = in.get_int(itch::order_executed::ORDER_REFERENCE_NUMBER);
    logger->debug("datafeed_server", "onOrderExecuted received for order " + std::to_string(orderId));
    try {
        auto &order = get_order(orderId);
        auto& book = order.get_book();
        order.onOrderExecuted(in);
        Quantity qty = in.get_int(itch::order_executed::EXECUTED_SHARES);
        Price price = order.get_price();
        book.onTick(qty, price);
        if (!order.has_remaining())
            remove_order(order);
    } catch (const std::invalid_argument& ie) {
        logger->error("datafeed_server", "onOrderExecuted: Order not found. ID: " + std::to_string(orderId));
    }
    return true;
}
bool datafeed_server::onOrderExecutedWithPrice(const itch::order_executed_with_price &in)
{
    uint64_t orderId = in.get_int(itch::order_executed_with_price::ORDER_REFERENCE_NUMBER);
    logger->debug("datafeed_server", "onOrderExecutedWithPrice received for order " + std::to_string(orderId));
    try
    {
        auto &order = get_order(orderId);
        order.onOrderExecutedWithPrice(in);
        Quantity qty = in.get_int(itch::order_executed_with_price::EXECUTED_SHARES);
        Price price = in.get_int(itch::order_executed_with_price::EXECUTION_PRICE);
        auto& book = order.get_book();
        book.onTick(qty, price);
        if (!order.has_remaining())
            remove_order(order);
    } catch (const std::invalid_argument& ie) {
        logger->error("datafeed_server", "onOrderExecutedWithPrice: Order not found. ID: " + std::to_string(orderId));
    }
    return true;
}
bool datafeed_server::onOrderCancel(const itch::order_cancel &in)
{
    auto &order = get_order(in.get_int(itch::order_cancel::ORDER_REFERENCE_NUMBER));
    order.onOrderCancel(in);
    if (!order.has_remaining())
        remove_order(order);
    return true;
}
bool datafeed_server::onOrderDelete(const itch::order_delete &in)
{
    auto &order = get_order(in.get_int(itch::order_delete::ORDER_REFERENCE_NUMBER));
    order.onOrderDelete(in);
    remove_order(order);
    return true;
}
bool datafeed_server::onOrderReplace(const itch::order_replace &in)
{
    auto &order = get_order(in.get_int(itch::order_replace::ORIGINAL_ORDER_REFERENCE_NUMBER));
    order.onOrderReplace(in); // this will zero out what is in the book
    orders.try_emplace(in.get_int(itch::order_replace::NEW_ORDER_REFERENCE_NUMBER), in, order,
                       order.get_book());
    remove_order(order);
    return true;
}
bool datafeed_server::onTrade(const itch::trade &in)
{
    // notify book of trade
    std::string ticker = in.get_string(itch::trade::STOCK);
    auto qty = in.get_int(itch::trade::SHARES);
    auto price = in.get_int(itch::trade::PRICE);
    auto& book = get_book(ticker);
    logger->debug("datafeed_server", "onTrade called for ticker " + ticker);
    book.onTick(qty, price);
    // do we remove bids and asks depending on buy sell indicator? No. This trade did not affect the book
    return true;
}
bool datafeed_server::onCrossTrade(const itch::cross_trade &in) 
{ 
    logger->debug("datafeed_server", "onCrossTrade called ");
    return true; 
}
bool datafeed_server::onBrokenTrade(const itch::broken_trade &in)
{
    // important for statistics, but not for building book
    return true;
}
bool datafeed_server::onNoii(const itch::noii &in) { return true; }
bool datafeed_server::onRpii(const itch::rpii &in) { return true; }
bool datafeed_server::onDirectListingWithCapitalRaisePriceDiscovery(
    const itch::direct_listing_with_capital_raise_price_discovery &in) { return true; }

void datafeed_server::run()
{
    runStatus = run_status::RUNNING;
    bar_save_thread = std::thread(&datafeed_server::save_bars, this);
    try {
        m_endpoint.listen(8100);
        listening = true;
        m_endpoint.start_accept();
        m_endpoint.run();
    } catch (std::exception e) {
        logger->error("datafeed_server", std::string("Error listening on port: ") + e.what());
        if (m_endpoint.is_listening())
            m_endpoint.stop_listening();
        runStatus = run_status::STOPPED;
        return;
    }
    if (m_endpoint.is_listening())
        m_endpoint.stop_listening();
    runStatus = run_status::STOPPED;
}

void datafeed_server::shutdown()
{
    try
    {
        if (runStatus == run_status::RUNNING)
            m_endpoint.stop_listening();
        std::scoped_lock lock(connections_mutex);
        for (auto &c : m_connections)
        {
            if (c.second.get_status() != "Open")
                continue;
            websocketpp::lib::error_code ec;
            m_endpoint.close(c.second.get_hdl(), websocketpp::close::status::going_away, "", ec);
            if (ec)
            {
                logger->error("datafeed_server", "close of client connection failed with error message " + ec.message());
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        m_connections.clear();
        while (runStatus == run_status::RUNNING)
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        // stop bar saving
        // trigger the shutdown
        bar_updates.push(BarUpdate("",0,0));
        if (bar_save_thread.joinable())
            bar_save_thread.join();
    } catch (const std::system_error& se) {
        logger->error("datafeed_server", std::string("shutdown: ") + se.what());
    }
}

LatinexBook &datafeed_server::get_book(const std::string &symbol)
{
    auto itr = order_books.find(symbol);
    if (itr == order_books.end()) {
        itr = order_books.emplace(symbol, symbol).first;
        (*itr).second.add_tick_listener(this);
    }
    return (*itr).second;
}

ItchOrder &datafeed_server::get_order(uint64_t ref)
{
    auto itr = orders.find(ref);
    if (itr == orders.end())
        throw std::invalid_argument(std::string("Order ") + std::to_string(ref) + " not found!");
    return (*itr).second;
}

void datafeed_server::remove_order(const ItchOrder &in)
{
    orders.erase(in.get_order_reference_number());
}

void datafeed_server::notify_risk_module_of_new_order(uint64_t order_db_key)
{
    // TODO: Notify risk module of new order
    riskModule.new_order(order_db_key);
}

FIX8::TEX::OrdType get_fix_order_type(const std::string &in)
{
    if (in == "LMT")
        return FIX8::TEX::OrdType_LIMIT;
    if (in == "MKT")
        return FIX8::TEX::OrdType_MARKET;
    if (in == "STP")
        return FIX8::TEX::OrdType_STOP;
    if (in == "STP_LMT")
        return FIX8::TEX::OrdType_STOP_LIMIT;
    return FIX8::TEX::OrdType_LIMIT;
}

FIX8::TEX::Side get_fix_side(const std::string &in)
{
    if (in == "BUY")
        return FIX8::TEX::Side_BUY;
    return FIX8::TEX::Side_SELL;
}

FIX8::TEX::TimeInForce get_fix_tif(const std::string &in)
{
    if (in == "FOK")
        return FIX8::TEX::TimeInForce_FILL_OR_KILL;
    if (in == "DAY")
        return FIX8::TEX::TimeInForce_DAY;
    if (in == "GTC")
        return FIX8::TEX::TimeInForce_GOOD_TILL_CANCEL;
    return FIX8::TEX::TimeInForce_GOOD_TILL_CANCEL;
}

void datafeed_server::send_order(uint64_t db_key)
{
    // gather db info
    std::shared_ptr<DbConnection> conn = DbConnection::GetDbConnection();
    std::shared_ptr<Order> order = Order::select_one(db_key, conn);
    if (order == nullptr)
        return;
    std::shared_ptr<Valor> valor = Valor::select_one(order->get_valor_id(), conn);
    if (valor == nullptr)
        return;
    // build fix object
    FIX8::TEX::NewOrderSingle msg;
    msg << new FIX8::TEX::TransactTime
        << new FIX8::TEX::OrderQty(order->get_quantity())
        << new FIX8::TEX::ClOrdID(std::to_string(db_key)) // our database key
        << new FIX8::TEX::SecondaryClOrdID(order->get_cl_ord_id()) // the client's assigned ID for this order
        << new FIX8::TEX::Symbol(valor->get_ticker())
        << new FIX8::TEX::HandlInst(FIX8::TEX::HandlInst_AUTOMATED_EXECUTION_ORDER_PRIVATE_NO_BROKER_INTERVENTION);
    if (order->get_type() == "LMT" || order->get_type() == "STP_LMT")
    {
        msg << new FIX8::TEX::Price(to_long_double(order->get_limit_price()));
    }
    msg << new FIX8::TEX::OrdType(get_fix_order_type(order->get_type()))
        << new FIX8::TEX::Side(get_fix_side(order->get_side()))
        << new FIX8::TEX::TimeInForce(get_fix_tif(order->get_tif()));
    // send fix object
    fix_client->send(&msg);
}

void datafeed_server::subscribe_to_order_updates(OrderListener* client, uint64_t orderId)
{
    fix_client->add_order_listener(orderId, client);
}

void datafeed_server::unsubscribe_from_order_updates(OrderListener* client, uint64_t orderId)
{
    fix_client->remove_order_listener(orderId, client);
}

void datafeed_server::subscribe_to_account_updates(AccountListener* client, uint64_t accountId)
{
    fix_client->add_account_listener(accountId, client);
}

void datafeed_server::unsubscribe_from_account_updates(AccountListener* client, uint64_t accountId)
{
    fix_client->remove_account_listener(accountId, client);
}

void datafeed_server::onAccountUpdate(uint64_t accountId)
{
    // notify any connected clients of the account change
    fix_client->update_account(accountId);
}