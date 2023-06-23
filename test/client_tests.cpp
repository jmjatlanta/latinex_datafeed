#include <gtest/gtest.h>
#include "../server.h"
#include "../src/exchange_server.h"
#include "../build/login.pb.h"
#include "../build/stock.pb.h"
#include "../build/lists.pb.h"
#include "../datafeed_websocket_client.h"

class MyDatafeedListener : public DatafeedWebsocketListener
{
    public:
    MyDatafeedListener() {}

    void onStockListResponse(const latinex::datafeed::StockListResponse& resp) override
    {
        latestStockListResponse = resp;
        numCalls++;
    }

    void onListResponse(const latinex::datafeed::ListResponse& resp) override
    {
        latestListResponse = resp;
        numCalls++;
    }

    void onRegisterResponse(const latinex::datafeed::RegisterResponse& resp) override {}

    uint32_t numCalls = 0;
    latinex::datafeed::StockListResponse latestStockListResponse;
    latinex::datafeed::ListResponse latestListResponse;
};

TEST(ClientTests, ListRequestTests)
{
    // the exchange server
    std::shared_ptr<ExchangeServer> exchServer = std::make_shared<ExchangeServer>("../test/myfix_server.xml");
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_TRUE(exchServer->is_listening());

    // the middleware
    std::shared_ptr<datafeed_server> datafeedServer;
    std::shared_ptr<std::thread> my_thread = nullptr;
    
    datafeedServer = std::make_shared<datafeed_server>("../test/myfix_client.xml");
    my_thread = std::make_shared<std::thread>(&datafeed_server::run, datafeedServer.get());
    std::this_thread::sleep_for(std::chrono::seconds(1));
    ASSERT_TRUE(datafeedServer->is_connected());
    if (!datafeedServer->is_listening())
    {
        std::cout << "datafeedServer is not listening" << std::endl;
        datafeedServer = nullptr;
        std::this_thread::sleep_for(std::chrono::seconds(1));
        exchServer = nullptr;
        std::this_thread::sleep_for(std::chrono::seconds(1));
        FAIL();
    }

    // the client
    std::shared_ptr<DatafeedWebsocketClient> client1;
    try {
        client1 = std::make_shared<DatafeedWebsocketClient>("ws://127.0.0.1:8000");
    } catch(std::exception e) {
        std::cerr << "Exception thrown creating client1: " << e.what() << std::endl;
        FAIL();
    }
    std::this_thread::sleep_for(std::chrono::seconds(1));

    MyDatafeedListener listener;
    client1->addDatafeedWebsocketListener(&listener);
    latinex::datafeed::LoginRequest loginRequest;
    loginRequest.set_username("jmjatlanta@yahoo.com");
    loginRequest.set_password("hsd18655");
    client1->send(DatafeedWebsocketClient::serialize(loginRequest, MessageType::LOGIN));
    std::this_thread::sleep_for(std::chrono::seconds(1));

    // EMISORES
    latinex::datafeed::ListRequest req;
    req.set_id(1);
    req.set_type(latinex::datafeed::ListType::LIST_TYPE_EMISORES);
    client1->send(DatafeedWebsocketClient::serialize(req, MessageType::LIST));
    std::this_thread::sleep_for(std::chrono::seconds(1));
    EXPECT_EQ(listener.numCalls, 1);
    EXPECT_EQ(listener.latestListResponse.entries().size(), 255);

    client1 = nullptr;
    
    std::this_thread::sleep_for(std::chrono::seconds(1));
    datafeedServer = nullptr;
    std::this_thread::sleep_for(std::chrono::seconds(1));
    if (my_thread != nullptr)
        my_thread->join();
    std::this_thread::sleep_for(std::chrono::seconds(1));
    exchServer = nullptr;
}

TEST(ClientTests, StockListTests)
{
    // the exchange server
    std::shared_ptr<ExchangeServer> exchServer = std::make_shared<ExchangeServer>("../test/myfix_server.xml");
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_TRUE(exchServer->is_listening());

    // the middleware
    std::shared_ptr<datafeed_server> datafeedServer;
    std::shared_ptr<std::thread> my_thread = nullptr;
    
    datafeedServer = std::make_shared<datafeed_server>("../test/myfix_client.xml");
    my_thread = std::make_shared<std::thread>(&datafeed_server::run, datafeedServer.get());
    std::this_thread::sleep_for(std::chrono::seconds(1));
    ASSERT_TRUE(datafeedServer->is_connected());
    if (!datafeedServer->is_listening())
    {
        std::cout << "datafeedServer is not listening" << std::endl;
        datafeedServer = nullptr;
        std::this_thread::sleep_for(std::chrono::seconds(1));
        exchServer = nullptr;
        std::this_thread::sleep_for(std::chrono::seconds(1));
        FAIL();
    }

    // the client
    std::shared_ptr<DatafeedWebsocketClient> client1;
    try {
        client1 = std::make_shared<DatafeedWebsocketClient>("ws://127.0.0.1:8000");
    } catch(std::exception e) {
        std::cerr << "Exception thrown creating client1: " << e.what() << std::endl;
        FAIL();
    }
    std::this_thread::sleep_for(std::chrono::seconds(1));

    MyDatafeedListener listener;
    client1->addDatafeedWebsocketListener(&listener);
    latinex::datafeed::LoginRequest loginRequest;
    loginRequest.set_username("jmjatlanta@yahoo.com");
    loginRequest.set_password("hsd18655");
    client1->send(DatafeedWebsocketClient::serialize(loginRequest, MessageType::LOGIN));
    std::this_thread::sleep_for(std::chrono::seconds(1));

    // get a company's emissions
    latinex::datafeed::StockListRequest slReq;
    slReq.set_id(2);
    slReq.set_symbol("CANAL BANK, S.A.");

    client1->send(DatafeedWebsocketClient::serialize(slReq, MessageType::STOCK_LIST));
    std::this_thread::sleep_for(std::chrono::seconds(1));

    EXPECT_EQ(listener.numCalls, 1);
    EXPECT_EQ(listener.latestStockListResponse.responses().size(), 2);

    slReq.set_id(3);
    slReq.clear_symbol();
    slReq.set_industry("Bancos");

    client1->send(DatafeedWebsocketClient::serialize(slReq, MessageType::STOCK_LIST));
    std::this_thread::sleep_for(std::chrono::seconds(1));

    EXPECT_EQ(listener.numCalls, 2);
    EXPECT_EQ(listener.latestStockListResponse.responses().size(), 223);

    client1 = nullptr;
    
    std::this_thread::sleep_for(std::chrono::seconds(1));
    datafeedServer = nullptr;
    std::this_thread::sleep_for(std::chrono::seconds(1));
    if (my_thread != nullptr)
        my_thread->join();
    std::this_thread::sleep_for(std::chrono::seconds(1));
    exchServer = nullptr;
}

TEST(ClientTests, DISABLED_ConnectDisconnectMiddle)
{
    // For this test, the exchange server should already be running
    // the exchange server
    //std::shared_ptr<ExchangeServer> exchServer = std::make_shared<ExchangeServer>("../test/myfix_server.xml");
    //std::this_thread::sleep_for(std::chrono::milliseconds(500));

    // the middleware
    std::shared_ptr<datafeed_server> datafeedServer;
    std::shared_ptr<std::thread> my_thread = nullptr;
    
    datafeedServer = std::make_shared<datafeed_server>("../test/myfix_client.xml");
    my_thread = std::make_shared<std::thread>(&datafeed_server::run, datafeedServer.get());
    std::this_thread::sleep_for(std::chrono::seconds(1));
    ASSERT_TRUE(datafeedServer->is_connected());

    if (!datafeedServer->is_listening())
    {
        std::cout << "datafeedServer is not listening" << std::endl;
        datafeedServer = nullptr;
        my_thread->join();
        std::this_thread::sleep_for(std::chrono::seconds(1));
        FAIL();
    }

    // the client
    std::shared_ptr<DatafeedWebsocketClient> client1;
    try {
        client1 = std::make_shared<DatafeedWebsocketClient>("ws://127.0.0.1:8000");
    } catch(std::exception e) {
        std::cerr << "Exception thrown creating client1: " << e.what() << std::endl;
        FAIL();
    }
    std::this_thread::sleep_for(std::chrono::seconds(1));
    
    latinex::datafeed::LoginRequest loginRequest;
    loginRequest.set_username("jmjatlanta@yahoo.com");
    loginRequest.set_password("hsd18655");
    client1->send(DatafeedWebsocketClient::serialize(loginRequest, MessageType::LOGIN));
    std::this_thread::sleep_for(std::chrono::seconds(1));
    
    // all should be cleaned up
    client1 = nullptr;
    std::this_thread::sleep_for(std::chrono::seconds(1));
    datafeedServer = nullptr;
    my_thread->join();
    std::this_thread::sleep_for(std::chrono::seconds(1));
}
