#include <gtest/gtest.h>
#include "../latinex_exchange/src/exchange_server.h"
#include "../server.h"
#include "../build/order.pb.h"
#include "../build/login.pb.h"
#include "../message_type.h"
#include "../datafeed_websocket_client.h"
#include <chrono>
#include <thread>
#include <iostream>

TEST(OrderMatchingTests, newOrderSingle)
{
    ExchangeServer exchServer("../test/myfix_server.xml");

    datafeed_server datafeedServer("../test/myfix_client.xml");
    std::thread my_thread(&datafeed_server::run, &datafeedServer);

    std::this_thread::sleep_for(std::chrono::seconds(1));

    latinex::datafeed::LoginRequest loginRequest;
    loginRequest.set_username("jmjatlanta@yahoo.com");
    loginRequest.set_password("hsd18655");
    latinex::datafeed::Order ord;
    ord.set_account_id(1);
    ord.set_cl_ord_id(std::to_string(1));
    ord.set_lmt_price(to_price(2.55));
    ord.set_stp_price(to_price(0.9));
    ord.set_quantity(100);
    ord.set_symbol("CANAL");
    ord.set_tif(latinex::datafeed::TIF::TIF_DAY);
    ord.set_type(latinex::datafeed::OrderType::ORDER_TYPE_LMT);
    ord.set_side(latinex::datafeed::OrderSide::ORDER_SIDE_BUY);

    std::shared_ptr<DatafeedWebsocketClient> client1 = std::make_shared<DatafeedWebsocketClient>("ws://127.0.0.1:8000");
    std::shared_ptr<DatafeedWebsocketClient> client2 = std::make_shared<DatafeedWebsocketClient>("ws://127.0.0.1:8000");
    
    // client 1 logs in
    std::this_thread::sleep_for(std::chrono::seconds(1));
    client1->send(DatafeedWebsocketClient::serialize(loginRequest, MessageType::LOGIN));
    
    // client 2 logs in
    loginRequest.set_username("dpjatlanta@yahoo.com");
    client2->send(DatafeedWebsocketClient::serialize(loginRequest, MessageType::LOGIN));
    std::this_thread::sleep_for(std::chrono::seconds(1));

    // client 1 sends an order
    client1->send(DatafeedWebsocketClient::serialize(ord, MessageType::INDIVIDUAL_ORDER));
    std::this_thread::sleep_for(std::chrono::seconds(1));

    // datafeed book should have 1 entry
    // bid 100 CANAL at 2.55
    LatinexBook& assaBook = datafeedServer.get_book("CANAL");
    EXPECT_EQ(assaBook.get_best_bid_price(), to_price(2.55));
    EXPECT_EQ(assaBook.get_best_bid_size(), 100);

    // client 2 sends an order that should cross
    ord.set_cl_ord_id(std::to_string(2));
    ord.set_side(latinex::datafeed::OrderSide::ORDER_SIDE_SELL);
    ord.set_quantity(50);
    ord.set_account_id(2);
    client2->send(DatafeedWebsocketClient::serialize(ord, MessageType::INDIVIDUAL_ORDER));
    std::this_thread::sleep_for(std::chrono::seconds(1));

    // the bar database should reflect the tick

    // shut down
    client1 = nullptr;
    client2 = nullptr;

    std::cout << "websocket client successfully shut down" << std::endl;
    datafeedServer.shutdown();

    my_thread.join();
}