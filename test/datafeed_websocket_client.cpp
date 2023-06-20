#include "datafeed_websocket_client.h"

#include <websocketpp/config/asio_no_tls_client.hpp>
#include <websocketpp/client.hpp>
#include <iostream>
#include <stdexcept>

using websocketpp::lib::bind;
using websocketpp::lib::placeholders::_1;
using websocketpp::lib::placeholders::_2;

uint32_t DatafeedWebsocketClient::counter = 0;

DatafeedWebsocketClient::DatafeedWebsocketClient(const std::string &url)
        : logger(latinex::Logger::getInstance())
{
    this->connection_number = ++counter;
    c.set_access_channels(websocketpp::log::alevel::none);
    c.clear_access_channels(websocketpp::log::alevel::frame_payload);
    c.init_asio();
    c.set_message_handler(bind(&DatafeedWebsocketClient::on_message, this, &c, ::_1, ::_2));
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
    if (ec)
        logger->error("DatafeedWebsocketClient", std::string("EC thrown in dtor: ") + ec.message());
    if (run_thread.joinable())
        run_thread.join();
}

void DatafeedWebsocketClient::send(const std::string &in)
{
    c.send(conn,  in, websocketpp::frame::opcode::binary);
}

std::string DatafeedWebsocketClient::removeFirstByte(const std::string& in)
{
    return &in.c_str()[1];
}

void DatafeedWebsocketClient::on_message(client *c, websocketpp::connection_hdl hdl, message_ptr msg)
{
    logger->debug("DatafeedWebsocketClient", "on_message called on connection " + std::to_string(connection_number) 
            + " with message type " + std::to_string((int)msg->get_payload()[0]));
    const std::string& data = msg->get_payload();
    if (listener != nullptr)
    {
        switch(data.data()[0])
        {
            case MessageType::STOCK_LIST:
            {
                latinex::datafeed::StockListResponse resp;
                resp.ParseFromString( removeFirstByte(data) );
                listener->onStockListResponse(resp);
                break;
            }
            case MessageType::LIST:
            {
                latinex::datafeed::ListResponse resp;
                resp.ParseFromString( removeFirstByte(data) );
                listener->onListResponse(resp);
                break;
            }
        }
    }
}
