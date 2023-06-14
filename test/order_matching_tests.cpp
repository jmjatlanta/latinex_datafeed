#include <gtest/gtest.h>
#include "../latinex_exchange/src/exchange_server.h"
#include "../server.h"
#include "../build/order.pb.h"
#include "../message_type.h"
#include "datafeed_websocket_client.h"
#include <chrono>
#include <thread>
#include <iostream>

TEST(OrderMatchingTests, newOrderSingle)
{
    ExchangeServer exchServer("../test/myfix_server.xml");

    datafeed_server datafeedServer("../test/myfix_client.xml");
    
    std::thread my_thread(&datafeed_server::run, &datafeedServer);

    std::this_thread::sleep_for(std::chrono::seconds(1));

    latinex::datafeed::Order ord;
    ord.set_account_id(1);
    ord.set_cl_ord_id(std::to_string(1));
    ord.set_lmt_price(1000000);
    ord.set_stp_price(900000);
    ord.set_quantity(100);
    ord.set_symbol("ASSA");
    ord.set_type(latinex::datafeed::OrderType::ORDER_TYPE_LMT);
    ord.set_side(latinex::datafeed::OrderSide::ORDER_SIDE_BUY);

    {
        DatafeedWebsocketClient client("ws://127.0.0.1:8000");

        std::this_thread::sleep_for(std::chrono::seconds(1));

        client.send(DatafeedWebsocketClient::serialize(ord, MessageType::INDIVIDUAL_ORDER));

        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    std::cout << "websocket client successfully shut down" << std::endl;
    datafeedServer.shutdown();

    my_thread.join();
}