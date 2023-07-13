#pragma once

#include "soup_itch_feed_client.h"
#include "local_book.h"
#include "latinex_config.h"
#include "fix_client.h"
#include "risk_module.h"
#include "logger.h"
#include "ts_queue.h"
#include <websocketpp/config/asio_no_tls.hpp>
#include <websocketpp/server.hpp>

typedef websocketpp::server<websocketpp::config::asio> server;

class ItchOrder;
class client_connection;

typedef LocalBook<Price, Quantity> LatinexBook;

class BarUpdate
{
    public:
    BarUpdate(const std::string& ticker, Quantity qty, Price price) : ticker(ticker), price(price), qty(qty) {}
    std::string ticker;
    Price price;
    Quantity qty;
};

/***
 * Allow for websocket front ends and ZMQ/ITCH back-end feed
 */
class datafeed_server : public SoupItchFeedClient, TickListener<Quantity,Price> {

    public:
    datafeed_server(const std::string& client_xml_file);

    ~datafeed_server();

    bool is_listening() { return listening; }

    void on_open(websocketpp::connection_hdl hdl);
    
    void on_close(websocketpp::connection_hdl hdl);

    virtual void on_tick(const std::string& ticker, Quantity qty, Price price) override;
    /****
     * A connection handle sent a message
     * @param hdl the origin
     * @msg the message
     */
    void on_message(websocketpp::connection_hdl hdl, server::message_ptr msg);

    /******
     * virtual methods from SoupItchFeedClient
     */

    virtual bool onSystemEvent(const itch::system_event& in) override;
    virtual bool onStockDirectory(const itch::stock_directory& in) override;
    virtual bool onStockTradingAction(const itch::stock_trading_action& in) override;
    virtual bool onRegShoRestriction(const itch::reg_sho_restriction& in) override;
    virtual bool onMarketParticipantPosition(const itch::market_participant_position& in) override;
    virtual bool onMwcpDeclineLevel(const itch::mwcp_decline_level& in) override;
    virtual bool onMwcpStatus(const itch::mwcp_status& in) override;
    virtual bool onIpoQuotingPeriodUpdate(const itch::ipo_quoting_period_update& in) override;
    virtual bool onLuldAuctionCollar(const itch::luld_auction_collar& in) override;
    virtual bool onOperationalHalt(const itch::operational_halt& in) override;
    virtual bool onAddOrder( const itch::add_order& in) override; 
    virtual bool onAddOrderWithMpid(const itch::add_order_with_mpid& in) override;

    /***
     * Itch is informing us that an order has been executed
     * @param in the order details
     */
    virtual bool onOrderExecuted(const itch::order_executed& in) override; 
    virtual bool onOrderExecutedWithPrice(const itch::order_executed_with_price& in) override;
    virtual bool onOrderCancel(const itch::order_cancel& in) override;
    virtual bool onOrderDelete(const itch::order_delete& in) override;
    virtual bool onOrderReplace(const itch::order_replace& in) override;
    virtual bool onTrade(const itch::trade& in) override;
    virtual bool onCrossTrade(const itch::cross_trade& in) override;
    virtual bool onBrokenTrade(const itch::broken_trade& in) override;
    virtual bool onNoii(const itch::noii& in) override;
    virtual bool onRpii( const itch::rpii& in) override;
    virtual bool onDirectListingWithCapitalRaisePriceDiscovery(
            const itch::direct_listing_with_capital_raise_price_discovery& in) override;

    void run();

    void shutdown();

    LatinexBook& get_book(const std::string& symbol);

    ItchOrder& get_order(uint64_t ref);
    
    void remove_order(const ItchOrder& in);

    /***
     * When a new order comes in, it must be approved
     * This could be automatic, or could be a manual process
     * @param order_db_id the primary key of the record in the order table
     */
    void notify_risk_module_of_new_order(uint64_t order_db_id);

    /***
     * Send an order to the exchange
     * @param order_db_id the primary key to the record in the order table
     */
    void send_order(uint64_t order_db_id);
    /***
     * websocket client wants to receive updates (FIX) on a particular order
     * @param client the client
     * @param order_id the order table's primary key
     */
    void subscribe_to_order_updates(OrderListener* client, uint64_t order_id);
    void unsubscribe_from_order_updates(OrderListener* client, uint64_t order_id);
    void subscribe_to_account_updates(AccountListener* client, uint64_t account_id);
    void unsubscribe_from_account_updates(AccountListener* client, uint64_t account_id);
    /***
     * admin client notifying us of an account update
     */
    void onAccountUpdate(uint64_t account_id);

    private:
    void save_bars();

    typedef std::map<websocketpp::connection_hdl, client_connection, 
            std::owner_less<websocketpp::connection_hdl> > con_list;
    server m_endpoint;
    con_list m_connections;
    std::mutex connections_mutex;
    // a collection of order books keyed by symbol
    std::map<std::string, LatinexBook> order_books;
    // a collection of orders keyed by order reference number
    std::map<uint64_t, ItchOrder> orders;
    std::shared_ptr<FixClient> fix_client;
    std::atomic<bool> listening = false;
    RiskModule riskModule{this};
    latinex::Logger* logger = nullptr;
    enum class run_status {
        UNKNOWN,
        RUNNING,
        STOPPED,
    };
    run_status runStatus = run_status::UNKNOWN;
    TSQueue<BarUpdate> bar_updates;
    std::thread bar_save_thread;
};