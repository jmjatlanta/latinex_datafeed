#include <gtest/gtest.h>
#include "datafeed_server.h"
#include "date_util.h"
#include "exchange_server.h"
#include "../build/login.pb.h"
#include "../build/stock.pb.h"
#include "../build/lists.pb.h"
#include "../datafeed_websocket_client.h"
#include "../db/account.h"
#include "../db/bar.h"
#include "../db/inversionista.h"
#include "../db/inversionista_identidad.h"
#include "../db/order_history.h"
#include "../db/order.h"
#include "../db/portfolio_entry.h"
#include "../db/valor.h"
#include "../build/order.pb.h"
#include <filesystem>

/***
 * Create 2 valid users in database, remove on exit
 */
class TestUserCreator
{
    public:
    TestUserCreator()
    {
        conn = DbConnection::GetDbConnection();
        delete_records();
        // create accounts
        inv1.set_nombre("UnitTest Test");
        inv1.set_miembro_id(1);
        inv1.set_representante_id(1);
        inv1.set_inversionista_status_id(4); // open and funded
        inv1.save(conn);
        inv2.set_nombre("UnitTest2 Test2");
        inv2.set_miembro_id(1);
        inv2.set_representante_id(1);
        inv2.set_inversionista_status_id(4); // open and funded
        inv2.save(conn);
        ii1.set_inversionista_id(inv1.get_id());
        ii1.set_username("UnitTest");
        ii1.set_password("Testasdf1234");
        ii1.save(conn);
        ii2.set_inversionista_id(inv2.get_id());
        ii2.set_username("UnitTest2");
        ii2.set_password("Testasdf1234");
        ii2.save(conn);
        acct1.set_desc("Cuenta Primeria");
        acct1.set_balance(to_balance(100000.0));
        acct1.set_available_balance(to_balance(100000.0));
        acct1.set_inversionista_id(inv1.get_id());
        acct1.save(conn);
        acct2.set_desc("Cuenta Primeria");
        acct2.set_balance(to_balance(100000.0));
        acct2.set_available_balance(to_balance(100000.0));
        acct2.set_inversionista_id(inv2.get_id());
        acct2.save(conn);
    }
    ~TestUserCreator()
    {
        delete_records();
    }
    void delete_records()
    {
        try
        {
            // remove any orders that UnitTest accounts created
            // portfolio_entry
            std::string sql = "DELETE FROM portfolio_entry where account_id in (" 
                    "SELECT id FROM account WHERE inversionista_id in ("
                    "SELECT id FROM inversionista WHERE nombre LIKE 'UnitTest%'))";
            std::shared_ptr<sql::Statement> stmt(conn->createStatement());
            stmt->executeUpdate(sql);
            // order_history
            sql = "DELETE FROM order_history WHERE order_id in ("
                    "SELECT order_id from `order` where account_id in ("
                    "SELECT id FROM account WHERE inversionista_id in ("
                    "SELECT id FROM inversionista WHERE nombre LIKE 'UnitTest%')))";
            stmt = std::shared_ptr<sql::Statement>(conn->createStatement());
            stmt->executeUpdate(sql);
            // order
            sql = "DELETE FROM `order` WHERE account_id in (" 
                    "SELECT id FROM account WHERE inversionista_id in ("
                    "SELECT id FROM inversionista WHERE nombre LIKE 'UnitTest%'))";
            stmt = std::shared_ptr<sql::Statement>(conn->createStatement());
            stmt->executeUpdate(sql);
            // now remove the accounts themselves
            sql = "DELETE FROM account WHERE inversionista_id in ( SELECT id from inversionista where nombre LIKE 'UnitTest%' )";
            stmt = std::shared_ptr<sql::Statement>(conn->createStatement());
            stmt->executeUpdate(sql);
            sql = "DELETE FROM inversionista_identidad WHERE inversionista_id IN ( SELECT id FROM inversionista WHERE nombre LIKE 'UnitTest%')";
            stmt = std::shared_ptr<sql::Statement>(conn->createStatement());
            stmt->executeUpdate(sql);
            sql = "DELETE FROM inversionista WHERE nombre LIKE 'UnitTest%'";
            stmt = std::shared_ptr<sql::Statement>(conn->createStatement());
            stmt->executeUpdate(sql);
        } 
        catch (const sql::SQLException& sqe)
        {
            std::cout << "TestUserCreator::delete_records: SQL Exception. Code: " << sqe.getErrorCode() << ": " << sqe.what() << "\n";
        }
    }
    public:
    std::shared_ptr<DbConnection> conn = nullptr;
    Inversionista inv1;
    Inversionista inv2;
    Inversionista_identidad ii1;
    Inversionista_identidad ii2;
    Account acct1;
    Account acct2;

};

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
    void onLoginResponse(const latinex::datafeed::LoginResponse& resp) override {}

    uint32_t numCalls = 0;
    latinex::datafeed::StockListResponse latestStockListResponse;
    latinex::datafeed::ListResponse latestListResponse;
};

TEST(ClientTests, ListRequestTests)
{
    // set up the database
    TestUserCreator testUsers;
    // the exchange server
    std::shared_ptr<ExchangeServer> exchServer = std::make_shared<ExchangeServer>("../test/myfix_server.xml");
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_TRUE(exchServer->is_listening());

    // the middleware
    std::shared_ptr<DatafeedServer> datafeedServer;
    std::shared_ptr<std::thread> my_thread = nullptr;
    
    datafeedServer = std::make_shared<DatafeedServer>("../test/myfix_client.xml");
    my_thread = std::make_shared<std::thread>(&DatafeedServer::run, datafeedServer.get());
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
        client1 = std::make_shared<DatafeedWebsocketClient>("ws://127.0.0.1:8100");
    } catch(std::exception e) {
        std::cerr << "Exception thrown creating client1: " << e.what() << std::endl;
        FAIL();
    }
    std::this_thread::sleep_for(std::chrono::seconds(1));

    MyDatafeedListener listener;
    client1->addDatafeedWebsocketListener(&listener);
    latinex::datafeed::LoginRequest loginRequest;
    loginRequest.set_username(testUsers.ii1.get_username());
    loginRequest.set_password(testUsers.ii1.get_password());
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
    // set up database
    TestUserCreator testUsers;
    // the exchange server
    std::shared_ptr<ExchangeServer> exchServer = std::make_shared<ExchangeServer>("../test/myfix_server.xml");
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_TRUE(exchServer->is_listening());

    // the middleware
    std::shared_ptr<DatafeedServer> datafeedServer;
    std::shared_ptr<std::thread> my_thread = nullptr;
    
    datafeedServer = std::make_shared<DatafeedServer>("../test/myfix_client.xml");
    my_thread = std::make_shared<std::thread>(&DatafeedServer::run, datafeedServer.get());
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
        client1 = std::make_shared<DatafeedWebsocketClient>("ws://127.0.0.1:8100");
    } catch(std::exception e) {
        std::cerr << "Exception thrown creating client1: " << e.what() << std::endl;
        FAIL();
    }
    std::this_thread::sleep_for(std::chrono::seconds(1));

    MyDatafeedListener listener;
    client1->addDatafeedWebsocketListener(&listener);
    latinex::datafeed::LoginRequest loginRequest;
    loginRequest.set_username(testUsers.ii1.get_username());
    loginRequest.set_password(testUsers.ii1.get_password());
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
    std::shared_ptr<DatafeedServer> datafeedServer;
    std::shared_ptr<std::thread> my_thread = nullptr;
    
    datafeedServer = std::make_shared<DatafeedServer>("../test/myfix_client.xml");
    my_thread = std::make_shared<std::thread>(&DatafeedServer::run, datafeedServer.get());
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
        client1 = std::make_shared<DatafeedWebsocketClient>("ws://127.0.0.1:8100");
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

bool is_today(const std::string& in)
{
    std::string today = time_to_iso_string(get_today_midnight());
    return today == in;
}

TEST(ClientTests, PlaceOrder)
{
    // clean up the FIX data
    std::filesystem::remove_all("run");
    TestUserCreator testUsers;
    std::string where = "WHERE ticker = 'CANAL'";
    std::shared_ptr<Valor> valor = Valor::select_one(where, testUsers.conn);
    ASSERT_TRUE(valor != nullptr);

    // remove the day's bar
    std::string todayMidnight = time_to_iso_string(get_today_midnight());
    where = std::string("WHERE bar_length_id = 7")
            + " AND valor_id = " + std::to_string(valor->get_id()) 
            + " AND `start` >= '" + todayMidnight 
            + "'";
    std::shared_ptr<Bar> bar = Bar::select_one(where, testUsers.conn);
    if (bar != nullptr && is_today(bar->get_start()))
        bar->remove(testUsers.conn);

    // the exchange server
    std::shared_ptr<ExchangeServer> exchServer = std::make_shared<ExchangeServer>("../test/myfix_server.xml");
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_TRUE(exchServer->is_listening());
    // the middleware
    std::shared_ptr<DatafeedServer> datafeedServer;
    std::shared_ptr<std::thread> my_thread = nullptr;
    datafeedServer = std::make_shared<DatafeedServer>("../test/myfix_client.xml");
    my_thread = std::make_shared<std::thread>(&DatafeedServer::run, datafeedServer.get());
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
    // the client 1
    std::shared_ptr<DatafeedWebsocketClient> client1;
    try {
        client1 = std::make_shared<DatafeedWebsocketClient>("ws://127.0.0.1:8100");
    } catch(std::exception e) {
        std::cerr << "Exception thrown creating client1: " << e.what() << std::endl;
        FAIL();
    }
    // the client 2
    std::shared_ptr<DatafeedWebsocketClient> client2;
    try {
        client2 = std::make_shared<DatafeedWebsocketClient>("ws://127.0.0.1:8100");
    } catch(std::exception e) {
        std::cerr << "Exception thrown creating client1: " << e.what() << std::endl;
        FAIL();
    }
    std::this_thread::sleep_for(std::chrono::seconds(1));

    try 
    {
        // log in
        latinex::datafeed::LoginRequest loginRequest;
        loginRequest.set_username(testUsers.ii1.get_username());
        loginRequest.set_password(testUsers.ii1.get_password());
        client1->send(DatafeedWebsocketClient::serialize(loginRequest, MessageType::LOGIN));
        loginRequest.set_username(testUsers.ii2.get_username());
        loginRequest.set_password(testUsers.ii2.get_password());
        client2->send(DatafeedWebsocketClient::serialize(loginRequest, MessageType::LOGIN));
        std::this_thread::sleep_for(std::chrono::milliseconds(500));

        // place an order
        latinex::datafeed::Order order;
        order.set_account_id(testUsers.acct1.get_id());
        order.set_cl_ord_id("100");
        order.set_exchange_id(1);
        order.set_lmt_price(to_price(10.0));
        order.set_quantity(100);
        order.set_symbol("CANAL");
        order.set_type(latinex::datafeed::OrderType::ORDER_TYPE_LMT);
        order.set_side(latinex::datafeed::OrderSide::ORDER_SIDE_BUY);
        order.set_tif(latinex::datafeed::TIF_DAY);
        client1->send(client1->serialize(order, MessageType::INDIVIDUAL_ORDER));
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        // place an opposing order that will fill the first one
        order.set_account_id(testUsers.acct2.get_id());
        order.set_cl_ord_id("102");
        order.set_exchange_id(1);
        order.set_lmt_price(to_price(10.0));
        order.set_quantity(100);
        order.set_symbol("CANAL");
        order.set_type(latinex::datafeed::OrderType::ORDER_TYPE_LMT);
        order.set_side(latinex::datafeed::OrderSide::ORDER_SIDE_SELL);
        order.set_tif(latinex::datafeed::TIF_DAY);
        client2->send(client2->serialize(order, MessageType::INDIVIDUAL_ORDER));
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        // make sure the account balance reflects the change
        // client 1 should have $1000 less, and client2 should have $1000 more
        std::shared_ptr<Account> tmp = Account::select_one(testUsers.acct1.get_id(), testUsers.conn);
        EXPECT_EQ(tmp->get_balance(), to_balance(100000 - 1000));
        tmp = Account::select_one(testUsers.acct2.get_id(), testUsers.conn);
        EXPECT_EQ(tmp->get_balance(), to_balance(100000 + 1000));
        // make sure the accounts have the right amount of stocks
        std::string where = "WHERE account_id in (" + std::to_string(testUsers.acct1.get_id()) 
                + ", " + std::to_string(testUsers.acct2.get_id()) + ")";
        std::vector<std::shared_ptr<Portfolio_entry> >p1 = Portfolio_entry::select_multiple(where, testUsers.conn);
        EXPECT_EQ(p1.size(), 2);
        if (p1.size() > 0) 
            EXPECT_EQ((int64_t)p1[0]->get_quantity(), 100);
        if (p1.size() > 1)
            EXPECT_EQ((int64_t)p1[1]->get_quantity(), -100);

    } catch (const sql::SQLException& sqe) {
        std::cerr << "SQL Exception: " << sqe.what() << std::endl;
        FAIL();
    }
    client1 = nullptr;
    client2 = nullptr;
    std::this_thread::sleep_for(std::chrono::seconds(1));
    datafeedServer = nullptr;
    std::this_thread::sleep_for(std::chrono::seconds(1));
    if (my_thread != nullptr)
        my_thread->join();
    std::this_thread::sleep_for(std::chrono::seconds(1));
    exchServer = nullptr;
}

TEST(ClientTests, newOrderSingle)
{
    // clean up the FIX data
    std::filesystem::remove_all("run");
    TestUserCreator testUsers;
    // get the stock we'll be working with
    std::string where = "WHERE ticker = 'CANAL'";
    std::shared_ptr<Valor> valor = Valor::select_one(where, testUsers.conn);
    ASSERT_TRUE(valor != nullptr);

    std::string todayMidnight = time_to_iso_string(get_today_midnight());
    // remove the day's bar
    where = std::string("WHERE bar_length_id = 7")
            + " AND valor_id = " + std::to_string(valor->get_id()) 
            + " AND `start` >= '" + todayMidnight 
            + "'";
    std::shared_ptr<Bar> bar = Bar::select_one(where, testUsers.conn);
    if (bar != nullptr && is_today(bar->get_start()))
        bar->remove(testUsers.conn);

    ExchangeServer exchServer("../test/myfix_server.xml");

    DatafeedServer datafeedServer("../test/myfix_client.xml");
    std::thread my_thread(&DatafeedServer::run, &datafeedServer);

    std::this_thread::sleep_for(std::chrono::seconds(1));

    latinex::datafeed::LoginRequest loginRequest;
    loginRequest.set_username(testUsers.ii1.get_username());
    loginRequest.set_password(testUsers.ii2.get_password());
    latinex::datafeed::Order ord;
    ord.set_account_id(testUsers.acct1.get_id());
    ord.set_cl_ord_id(std::to_string(1));
    ord.set_lmt_price(to_price(2.55));
    ord.set_stp_price(to_price(0.9));
    ord.set_quantity(100);
    ord.set_symbol("CANAL");
    ord.set_tif(latinex::datafeed::TIF::TIF_DAY);
    ord.set_type(latinex::datafeed::OrderType::ORDER_TYPE_LMT);
    ord.set_side(latinex::datafeed::OrderSide::ORDER_SIDE_BUY);

    std::shared_ptr<DatafeedWebsocketClient> client1 = std::make_shared<DatafeedWebsocketClient>("ws://127.0.0.1:8100");
    std::shared_ptr<DatafeedWebsocketClient> client2 = std::make_shared<DatafeedWebsocketClient>("ws://127.0.0.1:8100");
    
    // client 1 logs in
    std::this_thread::sleep_for(std::chrono::seconds(1));
    client1->send(DatafeedWebsocketClient::serialize(loginRequest, MessageType::LOGIN));
    
    // client 2 logs in
    loginRequest.set_username(testUsers.ii2.get_username());
    loginRequest.set_password(testUsers.ii2.get_password());
    client2->send(DatafeedWebsocketClient::serialize(loginRequest, MessageType::LOGIN));
    std::this_thread::sleep_for(std::chrono::seconds(1));

    // client 1 sends an order
    client1->send(DatafeedWebsocketClient::serialize(ord, MessageType::INDIVIDUAL_ORDER));
    std::this_thread::sleep_for(std::chrono::seconds(1));

    // datafeed book should have 1 entry
    // bid 100 CANAL at 2.55
    LatinexBook& canalBook = datafeedServer.get_book("CANAL");
    EXPECT_EQ(canalBook.get_best_bid_price(), to_price(2.55));
    EXPECT_EQ(canalBook.get_best_bid_size(), 100);

    // client 2 sends an order that should cross
    ord.set_account_id(testUsers.acct2.get_id());
    ord.set_cl_ord_id(std::to_string(2));
    ord.set_side(latinex::datafeed::OrderSide::ORDER_SIDE_SELL);
    ord.set_quantity(50);
    client2->send(DatafeedWebsocketClient::serialize(ord, MessageType::INDIVIDUAL_ORDER));
    std::this_thread::sleep_for(std::chrono::seconds(1));

    // now get the latest bar
    where = "WHERE bar_length_id = 7 AND valor_id = " + std::to_string(valor->get_id()) + " ORDER BY `start` DESC LIMIT 1";
    bar = Bar::select_one(where, testUsers.conn);
    ASSERT_TRUE(bar != nullptr);
    // the bar should have the right date
    ASSERT_EQ(bar->get_start(), time_to_iso_string(get_today_midnight()));
    ASSERT_EQ(bar->get_open(), 2.55);
    ASSERT_EQ(bar->get_high(), 2.55);
    ASSERT_EQ(bar->get_low(), 2.55);
    ASSERT_EQ(bar->get_close(), 2.55);
    ASSERT_EQ(bar->get_volume(), 100);

    // shut down
    client1 = nullptr;
    client2 = nullptr;

    std::cout << "websocket client successfully shut down" << std::endl;
    datafeedServer.shutdown();

    my_thread.join();
}