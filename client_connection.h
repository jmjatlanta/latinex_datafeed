#pragma once

#include "datafeed_server.h"
#include "db/order.h"
#include "order_listener.h"
#include "account_listener.h"
#include <websocketpp/config/asio_no_tls.hpp>
#include <websocketpp/server.hpp>

#include <functional>
#include <mutex>
#include <atomic>
#include <memory>
#include <map>
#include <unordered_set>

typedef websocketpp::server<websocketpp::config::asio> server;

/***
 * provide metadata and functionality around a Websocket connection handle
 */
class client_connection 
        : public TickListener<Quantity,Price>, 
        public OrderListener,
        public AccountListener
{

    public:

    client_connection(websocketpp::connection_hdl hdl, server* srv, DatafeedServer* datafeedServer) :
            m_hdl(hdl), m_status("Connecting"), srv(srv), datafeedServer(datafeedServer), 
            logger(latinex::Logger::getInstance()) {}

    virtual ~client_connection();

    void on_open(server* s, websocketpp::connection_hdl hdl) {
        m_status = "Open";
        logger->debug("client_connection", "on_open called");
    }

    void on_fail(server* s, websocketpp::connection_hdl hdl) {
        m_status = "Failed";
        server::connection_ptr con = s->get_con_from_hdl(hdl);
        m_error_reason = con->get_ec().message();
        logger->debug("client_connection", "on_fail called");
    }

    void on_close(server* s, websocketpp::connection_hdl hdl) {
        server::connection_ptr con = s->get_con_from_hdl(hdl);
        std::stringstream ss;
        auto cc = con->get_remote_close_code();
        ss << "close code: " << cc << " ("
            << websocketpp::close::status::get_string(cc)
            << "), close reason: " << con->get_remote_close_reason();
        m_error_reason = ss.str();
        m_status = "Closed";
        logger->debug("client_connection", "on_close: success");
    }

    /***
     * The client sent us something
     * @param s the server
     * @param msg the message coming from the client
     */
    void on_message(server* s, server::message_ptr msg);

    websocketpp::connection_hdl get_hdl() const { return m_hdl; }
    std::string get_status() { return m_status; }

    /***
     * Implementation of the TickListener<uint32_t> interface
     */
    virtual void on_tick(const std::string& ticker, Quantity qty, Price price) override;

    /***
     * Implementation of the OrderListener interface
     */

    virtual void onOrderUpdate(std::shared_ptr<Order> ord) override;

    /***
     * Implementation of the AccountListener interface
     */
    virtual void onAccountUpdate(std::shared_ptr<Account> dbAcct) override;

    private:
    websocketpp::connection_hdl m_hdl;
    std::string m_status;
    std::string m_error_reason;
    bool logged_in = false;
    bool is_admin = false;
    uint64_t user_id = 0;
    DatafeedServer* datafeedServer = nullptr;
    server* srv;
    latinex::Logger* logger = nullptr;
    std::map<std::string, uint64_t> ticker_id_cache;
    std::unordered_set<std::string> tickerSubscriptions;
    std::unordered_set<uint64_t> accountSubscriptions;
    std::unordered_set<uint64_t> orderSubscriptions;

    private:
    void onLoginRequest(server* s, server::message_ptr msg);
    void onListRequest(server* s, server::message_ptr msg);
    void onActiveOrdersRequest(server* s, server::message_ptr msg);
    void onOrderRequest(server* s, server::message_ptr msg);
    void onSubscriptionRequest(server* s, server::message_ptr msg);
    void onStockRequest(server* s, server::message_ptr msg);
    void onAccountRequest(server* s, server::message_ptr msg);
    void onStockListRequest(server* s, server::message_ptr msg);
    void onListAddRequest(server* s, server::message_ptr msg);
    void onListRemoveRequest(server* s, server::message_ptr msg);
    void onRegisterRequest(server* s, server::message_ptr msg);
    void onAdminAccountUpdate(server* s, server::message_ptr msg);
    void kick(); // close the connection
    /****
     * Send the last tick
     * @param ticker
     */
    void sendLastTick(const LatinexBook& book, server* s);
    /***
     * Get the id of a valor (stock)
     * @param ticker the ticker
     * @return the primary key of the valor table
     */
    uint64_t get_ticker_id(const std::string& ticker);
};

