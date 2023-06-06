#pragma once

#include <websocketpp/config/asio_no_tls.hpp>
#include <websocketpp/server.hpp>

#include <functional>
#include <mutex>
#include <atomic>
#include <memory>
#include <map>

typedef websocketpp::server<websocketpp::config::asio> server;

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

    /***
     * The client setnt us something
     * @param s the server
     * @param msg the message coming from the client
     */
    void on_message(server* s, server::message_ptr msg);

    websocketpp::connection_hdl get_hdl() const { return m_hdl; }
    std::string get_status() { return m_status; }

    private:
    websocketpp::connection_hdl m_hdl;
    std::string m_status;
    std::string m_error_reason;
    bool logged_in = false;
    uint64_t user_id = 0;

    private:
    void onLoginRequest(server* s, server::message_ptr msg);
    void onListRequest(server* s, server::message_ptr msg);
    void onOrderRequest(server* s, server::message_ptr msg);
    void onSubscriptionRequest(server* s, server::message_ptr msg);
};

