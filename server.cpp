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
class connection_metadata {
    public:

    connection_metadata(websocketpp::connection_hdl hdl) :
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

class datafeed_server {
    public:
    datafeed_server() {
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

    void run() {
        m_endpoint.listen(8000);
        m_endpoint.start_accept();
        m_endpoint.run();
    }

    private:
    typedef std::map<websocketpp::connection_hdl, connection_metadata, 
            std::owner_less<websocketpp::connection_hdl> > con_list;
    server m_endpoint;
    con_list m_connections;
    std::mutex connections_mutex;
    std::atomic<uint32_t> m_next_id = 1;
};

int main() {
    datafeed_server s;
    s.run();
    return 0;
}
