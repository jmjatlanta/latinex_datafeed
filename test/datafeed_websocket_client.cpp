#include "datafeed_websocket_client.h"

#include <websocketpp/config/asio_no_tls_client.hpp>
#include <websocketpp/client.hpp>
#include <iostream>
#include <stdexcept>

using websocketpp::lib::bind;
using websocketpp::lib::placeholders::_1;
using websocketpp::lib::placeholders::_2;

void on_message(client *c, websocketpp::connection_hdl hdl, message_ptr msg)
{
    std::cout << "on_message called with hdl " << hdl.lock().get() << std::endl;
}

DatafeedWebsocketClient::DatafeedWebsocketClient(const std::string &url)
{
    c.set_access_channels(websocketpp::log::alevel::all);
    c.clear_access_channels(websocketpp::log::alevel::frame_payload);
    c.init_asio();
    c.set_message_handler(bind(&on_message, &c, ::_1, ::_2));
    websocketpp::lib::error_code ec;
    conn = c.get_connection(url, ec);
    if (ec) {
        throw std::invalid_argument(ec.message());
    }
    c.connect(conn);
    run_thread = std::thread(&client::run, &c);
}

DatafeedWebsocketClient::~DatafeedWebsocketClient() {
    websocketpp::lib::error_code ec;
    c.close(conn, websocketpp::close::status::going_away, "", ec);
    run_thread.join();
}

void DatafeedWebsocketClient::send(const std::string &in)
{
    c.send(conn,  in, websocketpp::frame::opcode::binary);
}