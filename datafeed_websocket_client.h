#pragma once

#include "message_type.h"
#include "build/stock.pb.h"
#include "build/lists.pb.h"
#include "build/login.pb.h"
#include "logger.h"
#include <websocketpp/config/asio_no_tls_client.hpp>
#include <websocketpp/client.hpp>
#include <string>
#include <vector>

typedef websocketpp::client<websocketpp::config::asio_client> client;
typedef websocketpp::config::asio_client::message_type::ptr message_ptr;

class DatafeedWebsocketListener
{
    public:
    virtual void onStockListResponse(const latinex::datafeed::StockListResponse& resp) = 0;
    virtual void onListResponse(const latinex::datafeed::ListResponse& resp) = 0;
    virtual void onRegisterResponse(const latinex::datafeed::RegisterResponse& resp) = 0;
    virtual void onLoginResponse(const latinex::datafeed::LoginResponse& resp) = 0;
};

/****
 * A simple websocket client
 * Designed to test Embark functionality
 */

class DatafeedWebsocketClient
{
    public:
    DatafeedWebsocketClient(const std::string& url);
    ~DatafeedWebsocketClient();
    bool isConnected();
    bool send(const std::string& in);

    template <typename MSG>
    static std::string serialize(const MSG &in, uint8_t type)
    {
        std::string to_be_sent;
        in.SerializeToString(&to_be_sent);
        std::vector<char> vec(to_be_sent.begin(), to_be_sent.end());
        vec.insert(vec.begin(), type);
        return std::string(vec.begin(), vec.end());
    }

    void addDatafeedWebsocketListener(DatafeedWebsocketListener* listener) { this->listener = listener; }

    private:
    void on_message(client *c, websocketpp::connection_hdl hdl, message_ptr msg);
    std::string removeFirstByte(const std::string& in);

    private:
    client c;
    client::connection_ptr conn;
    std::thread run_thread;
    uint32_t connection_number = 0;
    static uint32_t counter;
    latinex::Logger* logger;
    DatafeedWebsocketListener* listener = nullptr;
    enum class ConnectionStatus {
        UNKNOWN,
        STARTING,
        STARTED,
        LOGGED_IN,
    };
    ConnectionStatus status = ConnectionStatus::UNKNOWN;
};
