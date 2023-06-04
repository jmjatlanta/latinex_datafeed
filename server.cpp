/****
 * A server that handles data coming in (via ZMQ/ITCH) from the exchange,
 * and websocket clients that subscribe to the data
 */

#include "local_book.h"
#include "itch.h"
#include "zmq_itch_feed_client.h"

#include <websocketpp/config/asio_no_tls.hpp>
#include <websocketpp/server.hpp>

#include <functional>
#include <mutex>
#include <atomic>
#include <memory>
#include <map>

typedef websocketpp::server<websocketpp::config::asio> server;

using websocketpp::lib::placeholders::_1;
using websocketpp::lib::placeholders::_2;
using websocketpp::lib::bind;

/***
 * provide metadata and functionality around a connection handle
 */
class client_connection {
    public:

    client_connection(websocketpp::connection_hdl hdl) :
            m_hdl(hdl), m_status("Connecting") {}

    void on_open(server* s, websocketpp::connection_hdl hdl) {
        m_status = "Open";
    }

    void on_fail(server* s, websocketpp::connection_hdl hdl) {
        m_status = "Failed";
        server::connection_ptr con = s->get_con_from_hdl(hdl);
        m_error_reason = con->get_ec().message();
    }

    void on_close(server* s, websocketpp::connection_hdl hdl) {
        m_status = "Closed";
        server::connection_ptr con = s->get_con_from_hdl(hdl);
        std::stringstream ss;
        auto cc = con->get_remote_close_code();
        ss << "close code: " << cc << " ("
            << websocketpp::close::status::get_string(cc)
            << "), close reason: " << con->get_remote_close_reason();
        m_error_reason = ss.str();
    }

    void on_message(server* s, server::message_ptr msg) {
        // handle incoming message
    }

    websocketpp::connection_hdl get_hdl() const { return m_hdl; }
    std::string get_status() { return m_status; }

    private:
    websocketpp::connection_hdl m_hdl;
    std::string m_status;
    std::string m_error_reason;
};

typedef LocalBook<uint32_t, uint32_t> LatinexBook;
/***
 * A class that can keep up with orders coming in from ITCH
 */
class ItchOrder
{
    public:
    ItchOrder(const itch::add_order& in, LatinexBook& bk) : book(bk)
    {
        stock = in.get_string(itch::add_order::STOCK);
        is_buy_ = in.get_string(itch::add_order::BUY_SELL_INDICATOR) == "B";
        shares = in.get_int(itch::add_order::SHARES);
        price = in.get_int(itch::add_order::PRICE);
        order_reference_number = in.get_int(itch::add_order::ORDER_REFERENCE_NUMBER);
        if (is_buy_)
            book.add_bid(price, shares);
        else
            book.add_ask(price, shares);
        remaining_shares = shares;
    }
    ItchOrder(const itch::add_order_with_mpid& in, LatinexBook& bk) : book(bk)
    {
        stock = in.get_string(itch::add_order_with_mpid::STOCK);
        is_buy_ = in.get_string(itch::add_order_with_mpid::BUY_SELL_INDICATOR) == "B";
        shares = in.get_int(itch::add_order_with_mpid::SHARES);
        price = in.get_int(itch::add_order_with_mpid::PRICE);
        order_reference_number = in.get_int(itch::add_order_with_mpid::ORDER_REFERENCE_NUMBER);
        if (is_buy_)
            book.add_bid(price, shares);
        else
            book.add_ask(price, shares);
        remaining_shares = shares;
    }
    ItchOrder(const itch::order_replace& in, const ItchOrder& old, LatinexBook& bk) : book(bk)
    {
        stock = old.get_stock();
        is_buy_ = old.is_buy();
        shares = in.get_int(itch::order_replace::SHARES);
        price = in.get_int(itch::order_replace::PRICE);
        order_reference_number = in.get_int(itch::order_replace::NEW_ORDER_REFERENCE_NUMBER);
        remaining_shares = shares;
    }
    void onOrderExecuted(const itch::order_executed& in)
    {
        uint32_t executed_shares = in.get_int(itch::order_executed::EXECUTED_SHARES);
        if (remaining_shares >= executed_shares)
        {
            if (is_buy_)
                book.remove_bid(price, executed_shares);
            else
                book.remove_ask(price, executed_shares);
            remaining_shares -= executed_shares;
        }
    }
    void onOrderExecutedWithPrice(const itch::order_executed_with_price& in)
    {
        uint32_t executed_shares = in.get_int(itch::order_executed_with_price::EXECUTED_SHARES);
        if (remaining_shares >= executed_shares)
        {
            if (is_buy_)
                book.remove_bid(price, executed_shares);
            else
                book.remove_ask(price, executed_shares);
            remaining_shares -= executed_shares;
        }
    }
    void onOrderCancel(const itch::order_cancel& in) 
    {
        uint32_t cancelled_shares = in.get_int(itch::order_cancel::CANCELLED_SHARES);
        if (cancelled_shares > remaining_shares) // sanity check
            cancelled_shares = remaining_shares;
        if (is_buy_)
            book.remove_bid(price, cancelled_shares);
        else
            book.remove_ask(price, cancelled_shares);
        remaining_shares -= cancelled_shares;
    }
    void onOrderDelete(const itch::order_delete& in) 
    {
        if (is_buy_)
            book.remove_bid(price, remaining_shares);
        else
            book.remove_ask(price, remaining_shares);
        remaining_shares = 0;
    }
    void onOrderReplace(const itch::order_replace& in)
    {
        // remove remaining shares from book
        if (is_buy_)
            book.remove_bid(price, remaining_shares);
        else
            book.remove_ask(price, remaining_shares);
        remaining_shares = 0;
    }

    std::string get_stock() const { return stock; }
    bool is_buy() const { return is_buy_; }
    uint32_t get_shares() const { return shares; }
    uint32_t get_price() const { return price; }
    uint64_t get_order_reference_number() const { return order_reference_number; }
    bool has_remaining() const { return remaining_shares > 0; }
    LatinexBook& get_book() const { return book; }

    private:
    std::string stock = "";
    bool is_buy_ = false;
    uint32_t shares = 0;
    uint32_t price = 0;
    uint64_t order_reference_number = 0;
    uint32_t remaining_shares = 0;
    LatinexBook& book;
};

/***
 * Allow for websocket front ends and ZMQ/ITCH back-end feed
 */
class datafeed_server : public ZmqItchFeedClient  {
    public:
    datafeed_server() : ZmqItchFeedClient("tcp://127.0.0.1:12001") {
        m_endpoint.set_error_channels(websocketpp::log::elevel::all);
        m_endpoint.set_access_channels(websocketpp::log::alevel::all);
        m_endpoint.init_asio();
        m_endpoint.set_open_handler(bind(&datafeed_server::on_open, this, ::_1));
        m_endpoint.set_close_handler(bind(&datafeed_server::on_close, this, ::_1));
        m_endpoint.set_message_handler(bind(&datafeed_server::on_message, this, ::_1, ::_2));
    }

    ~datafeed_server() {
        for(auto& c : m_connections) {
            if (c.second.get_status() != "Open")
                continue;
            websocketpp::lib::error_code ec;
            m_endpoint.close(c.second.get_hdl(), websocketpp::close::status::going_away, "", ec);
            if (ec) {
                // handle error
            }
        }
    }

    void on_open(websocketpp::connection_hdl hdl) {
        std::scoped_lock lock(connections_mutex);
        m_connections.emplace(hdl, hdl);
    }
    
    void on_close(websocketpp::connection_hdl hdl) {
        std::scoped_lock lock(connections_mutex);
        m_connections.erase(hdl);
    }

    void on_message(websocketpp::connection_hdl hdl, server::message_ptr msg) {
        std::scoped_lock lock(connections_mutex);
        (*m_connections.find(hdl)).second.on_message(&m_endpoint, msg);
    }

    /******
     * virtual methods from ZmqItchFeedClient
     */

    virtual bool onSystemEvent(const itch::system_event& in) { return true; }
    virtual bool onStockDirectory(const itch::stock_directory& in) { return true; }
    virtual bool onStockTradingAction(const itch::stock_trading_action& in) { return true; }
    virtual bool onRegShoRestriction(const itch::reg_sho_restriction& in) { return true; }
    virtual bool onMarketParticipantPosition(const itch::market_participant_position& in) { return true; }
    virtual bool onMwcpDeclineLevel(const itch::mwcp_decline_level& in) { return true; }
    virtual bool onMwcpStatus(const itch::mwcp_status& in) { return true; }
    virtual bool onIpoQuotingPeriodUpdate(const itch::ipo_quoting_period_update& in) { return true; }
    virtual bool onLuldAuctionCollar(const itch::luld_auction_collar& in) { return true; }
    virtual bool onOperationalHalt(const itch::operational_halt& in) { return true; }
    virtual bool onAddOrder( const itch::add_order& in) 
    { 
        orders.try_emplace( in.get_int(itch::add_order::ORDER_REFERENCE_NUMBER), in, 
                get_book(in.get_string(itch::add_order::STOCK)));
        return true; 
    }
    virtual bool onAddOrderWithMpid(const itch::add_order_with_mpid& in)
    { 
        orders.try_emplace( in.get_int(itch::add_order_with_mpid::ORDER_REFERENCE_NUMBER), in,
                get_book(in.get_string(itch::add_order_with_mpid::STOCK)) );
        return true; 
    }
    virtual bool onOrderExecuted(const itch::order_executed& in) 
    { 
        auto& order = get_order( in.get_int(itch::order_executed::ORDER_REFERENCE_NUMBER) );
        order.onOrderExecuted(in);
        if (!order.has_remaining())
            remove_order(order);
        return true; 
    }
    virtual bool onOrderExecutedWithPrice(const itch::order_executed_with_price& in)
    { 
        auto& order = get_order( in.get_int(itch::order_executed_with_price::ORDER_REFERENCE_NUMBER) );
        order.onOrderExecutedWithPrice(in);
        if (!order.has_remaining())
            remove_order(order);
        return true; 
    }
    virtual bool onOrderCancel(const itch::order_cancel& in) 
    { 
        auto& order = get_order( in.get_int(itch::order_cancel::ORDER_REFERENCE_NUMBER) );
        order.onOrderCancel(in);
        if (!order.has_remaining())
            remove_order(order);
        return true; 
    }
    virtual bool onOrderDelete(const itch::order_delete& in)
    { 
        auto& order = get_order( in.get_int(itch::order_delete::ORDER_REFERENCE_NUMBER) );
        order.onOrderDelete(in);
        remove_order(order);
        return true; 
    }
    virtual bool onOrderReplace(const itch::order_replace& in)
    { 
        auto& order = get_order( in.get_int(itch::order_replace::ORIGINAL_ORDER_REFERENCE_NUMBER) );
        order.onOrderReplace(in); // this will zero out what is in the book
        orders.try_emplace( in.get_int(itch::order_replace::NEW_ORDER_REFERENCE_NUMBER), in, order,
                order.get_book() );
        remove_order(order);
        return true; 
    }
    virtual bool onTrade(const itch::trade& in) 
    { 
        // can be ignored for book building, but used if you want to keep statistics (i.e. volume)
        return true; 
    }
    virtual bool onCrossTrade(const itch::cross_trade& in) { return true; }
    virtual bool onBrokenTrade(const itch::broken_trade& in) 
    { 
        // important for statistics, but not for building book
        return true; 
    }
    virtual bool onNoii(const itch::noii& in) { return true; }
    virtual bool onRpii( const itch::rpii& in) { return true; }
    virtual bool onDirectListingWithCapitalRaisePriceDiscovery(
            const itch::direct_listing_with_capital_raise_price_discovery& in) { return true; }

    void run() {
        m_endpoint.listen(8000);
        m_endpoint.start_accept();
        m_endpoint.run();
    }

    LatinexBook& get_book(const std::string& symbol)
    {
        return  order_books[symbol];
    }

    ItchOrder& get_order(uint64_t ref)
    {
        auto itr = orders.find(ref);
        if (itr == orders.end())
            throw std::invalid_argument(std::string("Order ") + std::to_string(ref) + " not found!");
        return (*itr).second;
    }
    
    void remove_order(const ItchOrder& in)
    {
        orders.erase(in.get_order_reference_number());
    }

    private:
    typedef std::map<websocketpp::connection_hdl, client_connection, 
            std::owner_less<websocketpp::connection_hdl> > con_list;
    server m_endpoint;
    con_list m_connections;
    std::mutex connections_mutex;
    // a collection of order books keyed by symbol
    std::map<std::string, LatinexBook> order_books;
    // a collection of orders keyed by order reference number
    std::map<uint64_t, ItchOrder> orders;
};

int main() {
    datafeed_server s;
    s.run();
    return 0;
}
