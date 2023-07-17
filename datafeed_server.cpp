/****
 * A server that handles data coming in (via ZMQ/ITCH) from the exchange,
 * and websocket clients that subscribe to the data
 */
#include "datafeed_server.h"
#include "local_book.h"
#include "itch.h"
#include "client_connection.h"
#include "exchange_client.h" // FIX exchange client
#include "itch_order.h"
#include "db/db_connection.h"
#include "db/bar.h"
#include "db/order.h"
#include "db/valor.h"
#include "date_util.h"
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
DatafeedServer::DatafeedServer(const std::string &client_xml_file) 
        : SoupItchFeedClient("127.0.0.1:12001"), 
        logger(latinex::Logger::getInstance())
{
    fix_client = std::make_shared<FixClient>(client_xml_file, "DLD1");
    m_endpoint.set_reuse_addr(true); // we should not have to do this, but we can't seem to shut things down correctly
    m_endpoint.set_error_channels(websocketpp::log::elevel::all);
    m_endpoint.set_access_channels(websocketpp::log::alevel::none);
    m_endpoint.init_asio();
    m_endpoint.set_open_handler(bind(&DatafeedServer::on_open, this, ::_1));
    m_endpoint.set_close_handler(bind(&DatafeedServer::on_close, this, ::_1));
    m_endpoint.set_message_handler(bind(&DatafeedServer::on_message, this, ::_1, ::_2));
}

DatafeedServer::~DatafeedServer()
{
    shutdown();
    fix_client = nullptr;
}

void DatafeedServer::on_open(websocketpp::connection_hdl hdl)
{
    std::scoped_lock lock(connections_mutex);
    auto pr = m_connections.try_emplace(hdl, hdl, &m_endpoint, this);
    if (pr.second == true)
        (*pr.first).second.on_open(&m_endpoint, hdl);
}

void DatafeedServer::on_close(websocketpp::connection_hdl hdl)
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
void DatafeedServer::on_tick(const std::string& ticker, Quantity qty, Price price)
{
    bar_updates.push( BarUpdate(ticker, qty, price) );
}

std::vector<std::shared_ptr<Bar> > get_today_bars(uint64_t valorId, std::shared_ptr<DbConnection> conn)
{
    std::string todayMidnight = time_to_iso_string(get_today_midnight());
    std::string where = "WHERE valor_id = " + std::to_string(valorId)
            + " AND start >= '" + todayMidnight + "'";
    return Bar::select_multiple(where, conn);
}

void DatafeedServer::save_bars()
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
                auto bars = get_today_bars(valor->get_id(), conn);
                long double d = to_long_double(rec.price);
                if (bars.size() == 0)
                {
                    // create a new bar for today
                    Bar todayBar;
                    todayBar.set_valor_id(valor->get_id());
                    todayBar.set_bar_length_id(7); // day bar
                    todayBar.set_start(time_to_iso_string(get_today_midnight()));
                    todayBar.set_open(d);
                    todayBar.set_high(d);
                    todayBar.set_low(d);
                    todayBar.set_close(d);
                    todayBar.set_volume(rec.qty);
                    todayBar.save(conn);
                }
                else
                {
                    // update prices on each bar
                    for(auto bar : bars)
                    {
                        bar->set_volume(bar->get_volume() + rec.qty);
                        if (bar->get_high() < d)
                            bar->set_high(d);
                        if (bar->get_low() > d)
                            bar->set_low(d);
                        bar->set_close(d);
                        bar->save(conn);
                    }
                }
            }
        } catch (const sql::SQLException& sqe) {
            logger->error("DatafeedServer", "save_bars: SQLException trying to save bar: " 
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
void DatafeedServer::on_message(websocketpp::connection_hdl hdl, server::message_ptr msg)
{
    // forward the message to the appropriate client_connection
    std::scoped_lock lock(connections_mutex);
    (*m_connections.find(hdl)).second.on_message(&m_endpoint, msg);
}

/******
 * virtual methods from SoupItchFeedClient
 */

bool DatafeedServer::onSystemEvent(const itch::system_event &in) { return true; }
bool DatafeedServer::onStockDirectory(const itch::stock_directory &in) { return true; }
bool DatafeedServer::onStockTradingAction(const itch::stock_trading_action &in) { return true; }
bool DatafeedServer::onRegShoRestriction(const itch::reg_sho_restriction &in) { return true; }
bool DatafeedServer::onMarketParticipantPosition(const itch::market_participant_position &in) { return true; }
bool DatafeedServer::onMwcpDeclineLevel(const itch::mwcp_decline_level &in) { return true; }
bool DatafeedServer::onMwcpStatus(const itch::mwcp_status &in) { return true; }
bool DatafeedServer::onIpoQuotingPeriodUpdate(const itch::ipo_quoting_period_update &in) { return true; }
bool DatafeedServer::onLuldAuctionCollar(const itch::luld_auction_collar &in) { return true; }
bool DatafeedServer::onOperationalHalt(const itch::operational_halt &in) { return true; }
bool DatafeedServer::onAddOrder(const itch::add_order &in)
{
    orders.try_emplace(in.get_int(itch::add_order::ORDER_REFERENCE_NUMBER), in,
                       get_book(in.get_string(itch::add_order::STOCK)));
    return true;
}
bool DatafeedServer::onAddOrderWithMpid(const itch::add_order_with_mpid &in)
{
    orders.try_emplace(in.get_int(itch::add_order_with_mpid::ORDER_REFERENCE_NUMBER), in,
                       get_book(in.get_string(itch::add_order_with_mpid::STOCK)));
    return true;
}

/***
 * Itch is informing us that an order has been executed
 * @param in the order details
 */
bool DatafeedServer::onOrderExecuted(const itch::order_executed &in)
{
    uint64_t orderId = in.get_int(itch::order_executed::ORDER_REFERENCE_NUMBER);
    logger->debug("DatafeedServer", "onOrderExecuted received for order " + std::to_string(orderId));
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
        logger->error("DatafeedServer", "onOrderExecuted: Order not found. ID: " + std::to_string(orderId));
    }
    return true;
}
bool DatafeedServer::onOrderExecutedWithPrice(const itch::order_executed_with_price &in)
{
    uint64_t orderId = in.get_int(itch::order_executed_with_price::ORDER_REFERENCE_NUMBER);
    logger->debug("DatafeedServer", "onOrderExecutedWithPrice received for order " + std::to_string(orderId));
    try
    {
        auto &order = get_order(orderId);
        order.onOrderExecutedWithPrice(in);
        Quantity qty = in.get_int(itch::order_executed_with_price::EXECUTED_SHARES);
        Price price = from_itch_price(in.get_int(itch::order_executed_with_price::EXECUTION_PRICE));
        auto& book = order.get_book();
        book.onTick(qty, price);
        if (!order.has_remaining())
            remove_order(order);
    } catch (const std::invalid_argument& ie) {
        logger->error("DatafeedServer", "onOrderExecutedWithPrice: Order not found. ID: " + std::to_string(orderId));
    }
    return true;
}
bool DatafeedServer::onOrderCancel(const itch::order_cancel &in)
{
    auto &order = get_order(in.get_int(itch::order_cancel::ORDER_REFERENCE_NUMBER));
    order.onOrderCancel(in);
    if (!order.has_remaining())
        remove_order(order);
    return true;
}
bool DatafeedServer::onOrderDelete(const itch::order_delete &in)
{
    auto &order = get_order(in.get_int(itch::order_delete::ORDER_REFERENCE_NUMBER));
    order.onOrderDelete(in);
    remove_order(order);
    return true;
}
bool DatafeedServer::onOrderReplace(const itch::order_replace &in)
{
    auto &order = get_order(in.get_int(itch::order_replace::ORIGINAL_ORDER_REFERENCE_NUMBER));
    order.onOrderReplace(in); // this will zero out what is in the book
    orders.try_emplace(in.get_int(itch::order_replace::NEW_ORDER_REFERENCE_NUMBER), in, order,
                       order.get_book());
    remove_order(order);
    return true;
}
bool DatafeedServer::onTrade(const itch::trade &in)
{
    // notify book of trade
    std::string ticker = in.get_string(itch::trade::STOCK);
    auto qty = in.get_int(itch::trade::SHARES);
    auto price = from_itch_price(in.get_int(itch::trade::PRICE));
    auto& book = get_book(ticker);
    logger->debug("DatafeedServer", "onTrade called for ticker " + ticker);
    book.onTick(qty, price);
    // do we remove bids and asks depending on buy sell indicator? No. This trade did not affect the book
    return true;
}
bool DatafeedServer::onCrossTrade(const itch::cross_trade &in) 
{ 
    logger->debug("DatafeedServer", "onCrossTrade called ");
    return true; 
}
bool DatafeedServer::onBrokenTrade(const itch::broken_trade &in)
{
    // important for statistics, but not for building book
    return true;
}
bool DatafeedServer::onNoii(const itch::noii &in) { return true; }
bool DatafeedServer::onRpii(const itch::rpii &in) { return true; }
bool DatafeedServer::onDirectListingWithCapitalRaisePriceDiscovery(
    const itch::direct_listing_with_capital_raise_price_discovery &in) { return true; }

void DatafeedServer::run()
{
    runStatus = run_status::RUNNING;
    bar_save_thread = std::thread(&DatafeedServer::save_bars, this);
    try {
        m_endpoint.listen(8100);
        listening = true;
        m_endpoint.start_accept();
        m_endpoint.run();
    } catch (std::exception e) {
        logger->error("DatafeedServer", std::string("Error listening on port: ") + e.what());
        if (m_endpoint.is_listening())
            m_endpoint.stop_listening();
        runStatus = run_status::STOPPED;
        return;
    }
    if (m_endpoint.is_listening())
        m_endpoint.stop_listening();
    runStatus = run_status::STOPPED;
    logger->debug("DatafeedServer", "run thread successfully shut down");
}

void DatafeedServer::shutdown()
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
                logger->error("DatafeedServer", "close of client connection failed with error message " + ec.message());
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
        logger->error("DatafeedServer", std::string("shutdown: ") + se.what());
    }
}

LatinexBook &DatafeedServer::get_book(const std::string &symbol)
{
    auto itr = order_books.find(symbol);
    if (itr == order_books.end()) {
        itr = order_books.emplace(symbol, symbol).first;
        (*itr).second.add_tick_listener(this);
    }
    return (*itr).second;
}

ItchOrder &DatafeedServer::get_order(uint64_t ref)
{
    auto itr = orders.find(ref);
    if (itr == orders.end())
        throw std::invalid_argument(std::string("Order ") + std::to_string(ref) + " not found!");
    return (*itr).second;
}

void DatafeedServer::remove_order(const ItchOrder &in)
{
    orders.erase(in.get_order_reference_number());
}

void DatafeedServer::notify_risk_module_of_new_order(uint64_t order_db_key)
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

void DatafeedServer::send_order(uint64_t db_key)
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

void DatafeedServer::subscribe_to_order_updates(OrderListener* client, uint64_t orderId)
{
    fix_client->add_order_listener(orderId, client);
}

void DatafeedServer::unsubscribe_from_order_updates(OrderListener* client, uint64_t orderId)
{
    fix_client->remove_order_listener(orderId, client);
}

void DatafeedServer::subscribe_to_account_updates(AccountListener* client, uint64_t accountId)
{
    fix_client->add_account_listener(accountId, client);
}

void DatafeedServer::unsubscribe_from_account_updates(AccountListener* client, uint64_t accountId)
{
    fix_client->remove_account_listener(accountId, client);
}

void DatafeedServer::onAccountUpdate(uint64_t accountId)
{
    // notify any connected clients of the account change
    fix_client->update_account(accountId);
}