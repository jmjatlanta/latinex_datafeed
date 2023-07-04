#include "client_connection.h"
#include "db/inversionista.h"
#include "db/inversionista_identidad.h"
#include "db/inversionista_watchlist.h"
#include "db/valor.h"
#include "db/emisor.h"
#include "db/bar.h"
#include "db/account.h"
#include "db/portfolio_entry.h"
#include "db/order.h"
#include "db/order_history.h"
#include "db/order_status.h"
#include "db/representante.h"
#include "login.pb.h"
#include "lists.pb.h"
#include "subscription.pb.h"
#include "stock.pb.h"
#include "account.pb.h"
#include "order.pb.h"
#include "message_type.h"
#include "logger.h"
#include "rapidjson/document.h"

template<typename E>
constexpr typename std::underlying_type<E>::type to_underlying(E e) noexcept {
    return static_cast<typename std::underlying_type<E>::type>(e);
}

std::string clazz = "client_connection";

std::string removeFirstByte(const std::string& in)
{
    return &in.c_str()[1];
}

template<typename T>
T convertMessage(server::message_ptr msg)
{
    T newMsg;
    newMsg.ParseFromString( removeFirstByte(msg->get_payload()));
    return newMsg;
}

client_connection::~client_connection()
{
    // unsubscribe from everything
    for(auto& ticker : tickerSubscriptions)
    {
        auto& book = datafeedServer->get_book(ticker);
        book.remove_tick_listener(this);
    }
}

/***
 * The client setnt us something
 * @param s the server
 * @param msg the message coming from the client
 */
void client_connection::on_message(server* s, server::message_ptr msg) 
{
    // determine the message type
    std::string payload = msg->get_payload();
    switch(payload[0])
    {
        case MessageType::LOGIN:
            onLoginRequest(s, msg);
            break;
        case MessageType::LIST:
            onListRequest(s, msg);
            break;
        case MessageType::ORDER:
            onActiveOrdersRequest(s, msg);
            break;
        case MessageType::SUBSCRIPTION:
            onSubscriptionRequest(s, msg);
            break;
        case MessageType::STOCK:
            onStockRequest(s, msg);
            break;
        case MessageType::ACCOUNT:
            onAccountRequest(s, msg);
            break;
        case MessageType::INDIVIDUAL_ORDER:
            onOrderRequest(s, msg);
            break;
        case MessageType::STOCK_LIST:
            onStockListRequest(s, msg);
            break;
        case MessageType::LIST_ADD:
            onListAddRequest(s, msg);
            break;
        case MessageType::LIST_REMOVE:
            onListRemoveRequest(s, msg);
            break;
        case MessageType::REGISTER:
            onRegisterRequest(s, msg);
            break;
        case MessageType::SINGLE_ACCOUNT_UPDATE:
            onAdminAccountUpdate(s, msg);
            break;
    }
}

template<typename MSG>
std::string serialize(const MSG& in, MessageType type)
{
    std::string to_be_sent;
    in.SerializeToString(&to_be_sent);
    std::vector<char> vec(to_be_sent.begin(), to_be_sent.end());
    uint8_t t = to_underlying(type);
    vec.insert(vec.begin(), t);
    return std::string(vec.begin(), vec.end());
}

void client_connection::onLoginRequest(server* s, server::message_ptr msg) 
{
    if (logged_in)
    {
        logger->error("client_connection", "onLoginRequest: already logged in as user " 
                + std::to_string(user_id));
        return kick();
    }
    // parse the request (remove first byte)
    latinex::datafeed::LoginRequest login_msg 
            = convertMessage<latinex::datafeed::LoginRequest>(msg);
    // check the database
    std::shared_ptr<DbConnection> conn = DbConnection::GetDbConnection();
    try {
        std::string where = "WHERE username = '" + login_msg.username() 
                + "' and password = '" + login_msg.password() + "'";
        std::vector<std::shared_ptr<Inversionista_identidad>> identidades 
                = Inversionista_identidad::select_multiple(where, conn);
        latinex::datafeed::LoginResponse loginResponse;
        if (identidades.size() == 1)
        {
            logged_in = true;
            auto rec = identidades[0];
            user_id = rec->get_id();
            loginResponse.set_response("success");
        }
        else
        {
            // perhaps it is an administrative login
            where = "WHERE nombre = '" + login_msg.username()
                    + "' AND contrasena = '" + login_msg.password() + "'";
            std::shared_ptr<Representante> rep = Representante::select_one(where, conn);
            if (rep != nullptr)
            {
                logged_in = true;
                is_admin = true;
                user_id = rep->get_id();
                loginResponse.set_response("success");
            }
            else
            {
                logger->debug("client_connection", "Invalid username/password with username " 
                        + login_msg.username());
                loginResponse.set_response("Invalid Username/Password");
            }
        }
        s->send(get_hdl(), serialize(loginResponse, MessageType::LOGIN), msg->get_opcode());
    } catch (const sql::SQLException& sqe) {
        logger->error("client_connection", "onLoginRequest: SQL Exception. Error code: "
                + std::to_string(sqe.getErrorCode()));
    }
    return;
}

void client_connection::onListRequest(server* s, server::message_ptr msg)
{
    if (!logged_in)
    {
        logger->debug(clazz, "onListRequest: not logged in");
        return kick();
    }
    // get the appropriate list (Portfolio or Watchlist)
    latinex::datafeed::ListRequest list_req
            = convertMessage<latinex::datafeed::ListRequest>(msg);
    int32_t list_type = 0;
    latinex::datafeed::ListResponse resp;
    resp.set_id(list_req.id());
    resp.set_type(list_req.type());
    std::shared_ptr<DbConnection> conn = DbConnection::GetDbConnection();
    try
    {
        if (list_req.type() == latinex::datafeed::ListType::LIST_TYPE_WATCH)
        {
            // get database records
            std::string where = "WHERE inversionista_id = " + std::to_string(user_id); 
            std::vector<std::shared_ptr<Inversionista_watchlist> > list_items 
                    = Inversionista_watchlist::select_multiple(where, conn);
            for(auto rec : list_items)
            {
                // get the stock
                std::shared_ptr<Valor> val = Valor::select_one(rec->get_valor_id(), conn);
                auto new_entry = resp.add_entries();
                new_entry->mutable_key()->assign(val->get_ticker());
                new_entry->set_value(rec->get_id());
                new_entry->set_extra_key(val->get_id());
            }
        }
        if (list_req.type() == latinex::datafeed::ListType::LIST_TYPE_PORTFOLIO)
        {
            // TODO: Get portfolio
            std::string where = "WHERE account_id in (select id from account where inversionista_id = " 
                    + std::to_string(user_id) + ")";
            std::vector<std::shared_ptr<Portfolio_entry> > portfolio_entries 
                    = Portfolio_entry::select_multiple(where, conn);
            for(auto pe : portfolio_entries)
            {
                // get the stock
                std::shared_ptr<Valor> val = Valor::select_one(pe->get_valor_id(), conn);
                auto new_entry = resp.add_entries();
                new_entry->mutable_key()->assign(val->get_ticker());
                new_entry->set_value(pe->get_id());
            }
        }
        if (list_req.type() == latinex::datafeed::ListType::LIST_TYPE_EMISORES)
        {
            std::string where = "WHERE 1=1 ORDER BY nombre";
            std::vector<std::shared_ptr<Emisor> > emisores = Emisor::select_multiple(where, conn);
            for(auto e : emisores)
            {
                auto new_entry = resp.add_entries();
                new_entry->mutable_key()->assign(e->get_nombre());
                new_entry->set_value(e->get_id());
            }
        }
        if (list_req.type() == latinex::datafeed::ListType::LIST_TYPE_INDUSTRIES)
        {
            std::string sql = "SELECT DISTINCT sector FROM emisor";
            std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
            std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
            while(rs->next()) {
                auto new_entry = resp.add_entries();
                new_entry->mutable_key()->assign( rs->getString("sector"));
            }
        }
        if (list_req.type() == latinex::datafeed::ListType::LIST_TYPE_STOCK_TYPES)
        {
            // TODO: get all investment types
            std::string sql = "SELECT DISTINCT tipo FROM valor";
            std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
            std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
            while(rs->next()) {
                auto new_entry = resp.add_entries();
                new_entry->mutable_key()->assign( rs->getString("tipo"));
            }
        }
        s->send(get_hdl(), serialize(resp, MessageType::LIST), msg->get_opcode());
    } catch (const sql::SQLException& sqe) {
        logger->error("client_connection", "onListRequest: SQLException. Error code " 
                + std::to_string(sqe.getErrorCode()));
    }
}

std::string status_id_to_string(uint64_t in, std::shared_ptr<DbConnection> conn)
{
    std::shared_ptr<Order_status> status = Order_status::select_one(in, conn);
    if (status != nullptr)
        return status->get_description();
    return "";
}

void client_connection::onActiveOrdersRequest(server* s, server::message_ptr msg)
{
    if (!logged_in)
    {
        logger->debug(clazz, "onOrderRequest: Not logged in");
        return kick();
    }
    latinex::datafeed::ActiveOrdersRequest req
            = convertMessage<latinex::datafeed::ActiveOrdersRequest>(msg);
    latinex::datafeed::ActiveOrdersResponse resp;
    resp.set_id(req.id());
    std::shared_ptr<DbConnection> conn = DbConnection::GetDbConnection();
    try
    {
    std::string where = "WHERE account_id = " + std::to_string(req.account_id())
            + " AND order_status_id in (1, 2, 7, 11, 14, 15)";
    std::vector< std::shared_ptr< Order > > dbOrders = Order::select_multiple(
            where, conn);
    for( auto dbOrd : dbOrders )
    {
        auto valor = Valor::select_one(dbOrd->get_valor_id(), conn);
        if (valor != nullptr)
        {
            auto o = resp.add_orders();
            o->set_id(dbOrd->get_id());
            o->set_cl_ord_id(dbOrd->get_cl_ord_id());
            o->set_symbol(valor->get_ticker());
            std::string dbType = dbOrd->get_type();
            if (dbType == "MKT")
                o->set_type(latinex::datafeed::OrderType::ORDER_TYPE_MKT);
            if (dbType == "LMT")
                o->set_type(latinex::datafeed::OrderType::ORDER_TYPE_LMT);
            if (dbType == "STP")
                o->set_type(latinex::datafeed::OrderType::ORDER_TYPE_STP);
            if (dbType == "STP_LMT")
                o->set_type(latinex::datafeed::OrderType::ORDER_TYPE_STP_LMT);
            std::string dbTIF = dbOrd->get_tif();
            if (dbTIF == "DAY")
                o->set_tif(latinex::datafeed::TIF::TIF_DAY);
            if (dbTIF == "GTC")
                o->set_tif(latinex::datafeed::TIF::TIF_GTC);
            if (dbTIF == "FOK")
                o->set_tif(latinex::datafeed::TIF::TIF_FOK);
            o->set_quantity(dbOrd->get_quantity());
            o->set_remaining_qty(dbOrd->get_remaining_qty());
            o->set_lmt_price(dbOrd->get_limit_price());
            o->set_stp_price(dbOrd->get_stop_price());
            o->set_status(status_id_to_string(dbOrd->get_order_status_id(), conn));
            o->set_side( dbOrd->get_side() == "BUY" 
                    ? latinex::datafeed::OrderSide::ORDER_SIDE_BUY
                    : latinex::datafeed::OrderSide::ORDER_SIDE_SELL);
        }
    }
    s->send(get_hdl(), serialize(resp, MessageType::ORDER), msg->get_opcode());
    } catch(const sql::SQLException& sqe) {
        logger->error("client_connection", "onActiveOrderList: SQLException with error code"
                + std::to_string(sqe.getErrorCode()));
    }
}

void client_connection::sendLastTick(const LatinexBook& book, server* s)
{
    // see if we can get it from the book
    std::pair<Quantity,Price> lastPrice = book.get_last_tick();
    // we have to get the ticker id
    try
    {
        std::shared_ptr<DbConnection> conn = DbConnection::GetDbConnection();
        std::string where = "WHERE ticker = '" + book.get_symbol() + "'";
        std::shared_ptr<Valor> stock = Valor::select_one(where, conn);
        if (stock == nullptr) 
        {
            logger->error("client_connection", "sendLastTick: Unable to find Valor record for book " + book.get_symbol());
            return;
        }
        if (lastPrice.second == 0)
        {
            // try via bar table
            where = "WHERE valor_id = " + std::to_string(stock->get_id()) + " ORDER BY start DESC LIMIT 1";
            std::shared_ptr<Bar> bar = Bar::select_one(where, conn);
            if (bar != nullptr) 
                lastPrice = std::make_pair<Quantity,Price>(0,to_price(bar->get_close()));
            else
                logger->error("client_connection", "Unable to find last bar for book " + book.get_symbol());
        }
        if (lastPrice.second != 0)
        {
            latinex::datafeed::Tick tick;
            tick.set_id(stock->get_id());
            tick.set_symbol(book.get_symbol());
            tick.set_quantity(lastPrice.first);
            tick.set_price(lastPrice.second);
            s->send(get_hdl(), serialize(tick, MessageType::TICK), websocketpp::frame::opcode::BINARY);
        }
        else
        {
            logger->error("client_connection", "Unable to find last tick for " + book.get_symbol());
        }
    } catch (const sql::SQLException& sqe) {
        logger->error("client_connection", "SQL Exception in sendLastTick: " 
                + std::to_string(sqe.getErrorCode())
                + " Message: " + sqe.what());
    }
}

/***
 * The websocket client is requesting a subscription to data
 * @param s the server
 * @param msg the request
 */
void client_connection::onSubscriptionRequest(server* s, server::message_ptr msg)
{
    if (!logged_in)
    {
        logger->debug(clazz, "onSubscriptionRequest: Not logged in");
        return kick();
    }
    latinex::datafeed::SubscriptionRequest sub_req
            = convertMessage<latinex::datafeed::SubscriptionRequest>(msg);
    // subscribe to the right stuff
    latinex::datafeed::SubscriptionType type = sub_req.type();
    switch (type)
    {
        case latinex::datafeed::SubscriptionType::SUBSCRIPTION_TYPE_TICK:
        {
            // dont add if we already have it
            if (tickerSubscriptions.find(sub_req.symbol()) != tickerSubscriptions.end())
                return;
            // get the right book
            std::string symbol = sub_req.symbol();
            LatinexBook& book = datafeedServer->get_book(symbol);
            if (sub_req.action() == latinex::datafeed::SubscriptionAction::SUBSCRIPTION_ACTION_SUBSCRIBE) 
            {
                book.add_tick_listener(this);
                tickerSubscriptions.insert(symbol);
            }
            if (sub_req.action() == latinex::datafeed::SubscriptionAction::SUBSCRIPTION_ACTION_UNSUBSCRIBE)
            {
                book.remove_tick_listener(this);
                tickerSubscriptions.erase(symbol);
            }
            latinex::datafeed::SubscriptionResponse sub_resp;
            sub_resp.set_id(sub_req.id());
            sub_resp.set_type(sub_req.type());
            sub_resp.set_result(true);
            sendLastTick(book, s);
            s->send(get_hdl(), serialize(sub_resp, MessageType::SUBSCRIPTION), msg->get_opcode());
            break;
        }
        case latinex::datafeed::SubscriptionType::SUBSCRIPTION_TYPE_BAR:
        {
            // get the right book
            std::string symbol = sub_req.symbol();
            LatinexBook& book = datafeedServer->get_book(symbol);
            // send all the past bars
            std::shared_ptr<DbConnection> conn = DbConnection::GetDbConnection();
            try {
                std::shared_ptr<Valor> valor = Valor::select_one("WHERE ticker = '" + symbol + "'", conn);
                if (valor != nullptr) 
                {
                    std::vector<std::shared_ptr<Bar> > bars = Bar::select_multiple("WHERE valor_id = " 
                            + std::to_string(valor->get_id())
                            + " ORDER BY start DESC LIMIT 100", conn);
                    double open = 0.0;
                    double high = 0.0;
                    double low = 0.0;
                    double close = 0.0;
                    for(auto itr = bars.rbegin(); itr != bars.rend(); itr++)
                    {
                        auto bar = (*itr);
                        close = bar->get_close() != 0 ? bar->get_close() : close;
                        open = bar->get_open() != 0 ? bar->get_open() : close;
                        high = bar->get_high() != 0 ? bar->get_high() : close;
                        low = bar->get_low() != 0 ? bar->get_low() : close;
                        latinex::datafeed::Bar b;
                        b.set_id(sub_req.id());
                        b.set_symbol(valor->get_ticker());
                        b.set_start_date(bar->get_start().substr(0,10));
                        b.set_open(std::round(open * 100));
                        b.set_high(std::round(high * 100));
                        b.set_low(std::round(low * 100));
                        b.set_close(std::round(close * 100));
                        b.set_volume(bar->get_volume());
                        s->send(get_hdl(), serialize(b, MessageType::BAR), msg->get_opcode());
                    }
                }
                latinex::datafeed::SubscriptionResponse sub_resp;
                sub_resp.set_id(sub_req.id());
                sub_resp.set_type(sub_req.type());
                sub_resp.set_key(symbol);
                sub_resp.set_result(true);
                s->send(get_hdl(), serialize(sub_resp, MessageType::SUBSCRIPTION), msg->get_opcode());
            } catch (const sql::SQLException& sqe) {
                logger->error("client_connection", "onSubscriptionRequest: SQL Exception. Error code: "
                        + std::to_string(sqe.getErrorCode()));
            }
            break;
        }
        case latinex::datafeed::SubscriptionType::SUBSCRIPTION_TYPE_ORDER:
        {
            uint64_t orderId = sub_req.order_id();
            if (sub_req.action() == latinex::datafeed::SubscriptionAction::SUBSCRIPTION_ACTION_SUBSCRIBE)
            {
                if (orderSubscriptions.find(orderId) == orderSubscriptions.end())
                {
                    datafeedServer->subscribe_to_order_updates(this, orderId);
                    orderSubscriptions.insert(orderId);
                }
            }
            else
            {
                if (orderSubscriptions.find(orderId) != orderSubscriptions.end())
                {
                    datafeedServer->unsubscribe_from_order_updates(this, orderId);
                    orderSubscriptions.erase(orderId);
                }
            }
            break;
        }
        case latinex::datafeed::SubscriptionType::SUBSCRIPTION_TYPE_ACCOUNT:
        {
            uint64_t accountId = sub_req.account_id();
            if (sub_req.action() == latinex::datafeed::SubscriptionAction::SUBSCRIPTION_ACTION_SUBSCRIBE)
            {
                if (accountSubscriptions.find(accountId) == accountSubscriptions.end())
                {
                    datafeedServer->subscribe_to_account_updates(this, accountId);
                    accountSubscriptions.insert(accountId);
                }
            }
            else 
            {
                if (accountSubscriptions.find(accountId) != accountSubscriptions.end())
                {
                    datafeedServer->unsubscribe_from_account_updates(this, accountId);
                    accountSubscriptions.erase(accountId);
                }
            }
            datafeedServer->subscribe_to_account_updates(this, accountId);
            break;
        }
        case latinex::datafeed::SubscriptionType::SUBSCRIPTION_TYPE_BBO:
        case latinex::datafeed::SubscriptionType::SUBSCRIPTION_TYPE_LEVEL2:
            break;
    }
}

uint64_t client_connection::get_ticker_id(const std::string& ticker)
{
    auto pos = ticker_id_cache.find(ticker);
    if (pos == ticker_id_cache.end()) {
        std::shared_ptr<DbConnection> conn = DbConnection::GetDbConnection();
        std::string where = "WHERE ticker = '" + ticker + "'";
        std::shared_ptr<Valor> stock = Valor::select_one(where, conn);
        if (stock != nullptr)
        {
            ticker_id_cache.try_emplace(ticker, stock->get_id());
            return stock->get_id();
        }
    }
    else
        return (*pos).second;
    return 0;
}

/****
 * TickListener<Price> implementation
 * a book has notified us of a tick. Send it to the client
 */
void client_connection::on_tick(const std::string& ticker, Quantity qty, Price price)
{
    if (!logged_in)
    {
        logger->debug(clazz, "Attempted to send tick but not logged in");
        return;
    }
    latinex::datafeed::Tick tick;
    tick.set_id(get_ticker_id(ticker));
    tick.set_symbol(ticker);
    tick.set_price(price);
    tick.set_quantity(qty);
    logger->debug("client_connection", "on_tick called for ticker " + ticker + " at price " + std::to_string(price));
    srv->send(get_hdl(), serialize(tick, MessageType::TICK), websocketpp::frame::opcode::binary);
}

/***
 * Given a company id, fill in a Company object
 * @param companyId the primary key to the Emisor table
 * @param conn the database connection
 * @param out where to put the results
 * @returns true if the company was found
 */
bool build_company(uint64_t companyId, std::shared_ptr<DbConnection> conn, latinex::datafeed::Company* out)
{
    std::shared_ptr<Emisor> emisor = Emisor::select_one(companyId, conn);
    if (emisor != nullptr) {
        out->set_symbol(emisor->get_simbolo());
        out->set_name(emisor->get_nombre());
        out->set_desc(emisor->get_desc());
        return true;
    }
    return false;
}

void client_connection::onStockRequest(server* s, server::message_ptr msg)
{
    if (!logged_in)
    {
        logger->debug(clazz, "onStockRequest: Not logged in");
        return kick();
    }
    latinex::datafeed::StockRequest req
            = convertMessage<latinex::datafeed::StockRequest>(msg);
    std::string ticker = req.ticker();
    std::shared_ptr<DbConnection> conn = DbConnection::GetDbConnection();
    try {
        std::string where = "WHERE ticker = '" + ticker + "'"; 
        std::vector<std::shared_ptr<Valor> > stocks = Valor::select_multiple(where, conn);
        latinex::datafeed::StockResponse resp;
        resp.set_id(req.id());
        if (stocks.size() > 0) {
            auto valor = stocks[0];
            resp.set_type(valor->get_tipo());
            resp.set_expiry(valor->get_vencimiento());
            resp.set_lastopen(valor->get_precio());
            resp.set_lastclose(valor->get_precio());
            resp.set_ticker(valor->get_ticker());
            std::shared_ptr<Emisor> emisor = Emisor::select_one(valor->get_emisor_id(), conn);
            if (emisor != nullptr) {
                latinex::datafeed::Company* co = resp.mutable_company();
                if (!build_company(valor->get_emisor_id(), conn, co))
                    resp.clear_company();
            }
        }
        srv->send(get_hdl(), serialize(resp, MessageType::STOCK), websocketpp::frame::opcode::binary);
    } catch(const sql::SQLException& sqe) {
        logger->error("client_connection", "onStockRequest: SQL Exception: " + std::to_string(sqe.getErrorCode()));
    }
}

std::string convert_order_type( latinex::datafeed::OrderType orderType)
{
    switch(orderType)
    {
        case latinex::datafeed::OrderType::ORDER_TYPE_MKT:
            return "MKT";
        case latinex::datafeed::OrderType::ORDER_TYPE_LMT:
            return "LMT";
        case latinex::datafeed::OrderType::ORDER_TYPE_STP:
            return "STP";
        case latinex::datafeed::OrderType::ORDER_TYPE_STP_LMT:
            return "STP_LMT";
        default:
            return "UNSPECIFIED";
    }
}

std::string convert_tif( latinex::datafeed::TIF tif)
{
    switch(tif)
    {
        case latinex::datafeed::TIF::TIF_GTC:
            return "GTC";
        case latinex::datafeed::TIF::TIF_DAY:
            return "DAY";
        case latinex::datafeed::TIF::TIF_FOK:
            return "FOK";
        default:
            return "UNSPECIFIED";
    }
}

uint64_t ticker_to_id(const std::string& ticker, std::shared_ptr<DbConnection> conn)
{
    std::shared_ptr<Valor> valor = Valor::select_one(std::string("WHERE ticker = '") + ticker + "'", conn);
    if (valor == nullptr)
        return 0;
    return valor->get_id();
}

std::string convert_side(latinex::datafeed::OrderSide in)
{
    if (in == latinex::datafeed::OrderSide::ORDER_SIDE_BUY)
        return "BUY";
    if (in == latinex::datafeed::OrderSide::ORDER_SIDE_SELL)
        return "SELL";
    return "UNSPECIFIED";
}

/***
 * Requesting that a new order be placed
 * @param s the server
 * @param msg the order information
 */
void client_connection::onOrderRequest(server* s, server::message_ptr msg)
{
    if (!logged_in)
    {
        logger->debug(clazz, "onOrderRequest: Not logged in");
        return kick();
    }
    latinex::datafeed::Order req
            = convertMessage<latinex::datafeed::Order>(msg);
    // save to db
    std::shared_ptr<DbConnection> conn = DbConnection::GetDbConnection();
    Order ord;
    ord.set_cl_ord_id(req.cl_ord_id());
    ord.set_quantity(req.quantity());
    ord.set_remaining_qty(req.quantity());
    ord.set_type( convert_order_type(req.type()));
    ord.set_tif( convert_tif(req.tif()));
    if (req.type() == latinex::datafeed::OrderType::ORDER_TYPE_LMT 
            || req.type() == latinex::datafeed::OrderType::ORDER_TYPE_STP_LMT)
        ord.set_limit_price( req.lmt_price());
    else
        ord.set_limit_price(0);
    if (req.type() == latinex::datafeed::OrderType::ORDER_TYPE_STP
            || req.type() == latinex::datafeed::OrderType::ORDER_TYPE_STP_LMT)
        ord.set_stop_price( req.stp_price() );
    else
        ord.set_stop_price( 0 );
    ord.set_valor_id( ticker_to_id(req.symbol(), conn));
    ord.set_account_id( req.account_id() );
    ord.set_order_status_id(11); // pending new
    ord.set_side( convert_side( req.side() ));
    try {
        ord.save(conn);
    } catch (const sql::SQLException& sqe) {
        logger->error(clazz, "onOrderRequest Order save failed with error code " + std::to_string(sqe.getErrorCode())
                + " and SQL State: " + sqe.getSQLStateCStr()
                + " ClOrdId: " + ord.get_cl_ord_id()
                + " quantity: " + std::to_string(ord.get_quantity())
                + " type: " + ord.get_type()
                + " tif: " + ord.get_tif()
                + " lmt: " + std::to_string(ord.get_limit_price())
                + " stp: " + std::to_string(ord.get_stop_price())
                + " side: " + ord.get_side());
    }
    // save order history
    if (ord.get_id() > 0)
    {
        Order_history ordHist;
        ordHist.set_order_id(ord.get_id());
        ordHist.set_order_status_id(11); // pending new
        ordHist.set_date(Order_history::epoch_to_string(time(nullptr)));
        try {
            ordHist.save(conn);
        } catch (const sql::SQLException& sqe) {
            logger->error(clazz, "onOrderRequest order_history failed with error code " + std::to_string(sqe.getErrorCode())
                    + " and SQL State: " + sqe.getSQLStateCStr());
        }
    }
    // transmit to risk module
    datafeedServer->notify_risk_module_of_new_order(ord.get_id());
    // set new data in protobuf order
    req.set_id(ord.get_id());
    req.set_status("submitted");
    // transmit protobuf order back to client
    s->send(get_hdl(), serialize(req, MessageType::INDIVIDUAL_ORDER), websocketpp::frame::opcode::binary);
}

latinex::datafeed::Account build_account(std::shared_ptr<Account> dbAcct, std::shared_ptr<DbConnection> conn,
        latinex::datafeed::Account& out)
{
    out.set_id(dbAcct->get_id());
    out.set_desc(dbAcct->get_desc());
    out.set_balance(dbAcct->get_balance());
    out.set_available_balance(dbAcct->get_available_balance());
    // add portfolio entries
    std::string where = "WHERE account_id = " + std::to_string(dbAcct->get_id());
    std::vector<std::shared_ptr<Portfolio_entry> > dbEntries = Portfolio_entry::select_multiple(where, conn);
    for(auto pe : dbEntries)
    {
        auto valor = Valor::select_one(pe->get_valor_id(), conn);
        latinex::datafeed::PortfolioEntry e;
        e.set_id(pe->get_id());
        auto ptr = out.add_entries();
        ptr->set_id(pe->get_id());
        ptr->set_quantity(pe->get_quantity());
        ptr->set_symbol(valor->get_ticker());
    }
    return out;
}

void client_connection::onAccountRequest(server* s, server::message_ptr msg)
{
    if (!logged_in)
    {
        logger->debug(clazz, "onAccountRequest: Not logged in");
        return kick();
    }
    latinex::datafeed::AccountRequest req
            = convertMessage<latinex::datafeed::AccountRequest>(msg);
    // gather the account info
    std::shared_ptr<DbConnection> conn = DbConnection::GetDbConnection();
    try {
        std::string where = "WHERE inversionista_id = " + std::to_string(user_id) ; 
        std::vector<std::shared_ptr<Account> > dbAccts = Account::select_multiple(where, conn);
        latinex::datafeed::AccountResponse resp;
        resp.set_id(req.id());
        for(auto dbAcct : dbAccts)
        {
            // add account to response
            auto protoAccount = resp.add_accounts();
            build_account(dbAcct, conn, *protoAccount);
        }
        srv->send(get_hdl(), serialize(resp, MessageType::ACCOUNT), websocketpp::frame::opcode::binary);
    } catch (sql::SQLException& sqe) {
        logger->error("client_connection", "onAccountRequest: SQL Exception: "
                + std::to_string(sqe.getErrorCode()));
    }
}

std::string to_status_string(uint64_t record_id, std::shared_ptr<DbConnection> conn)
{
    std::shared_ptr<Order_status> s = Order_status::select_one(record_id, conn);
    if (s != nullptr)
        return s->get_description();
    return "UNSPECIFIED";
}

std::string to_symbol(uint64_t record_id, std::shared_ptr<DbConnection> conn)
{
    std::shared_ptr<Valor> v = Valor::select_one(record_id, conn);
    if (v != nullptr)
        return v->get_ticker();
    return "";
}

latinex::datafeed::TIF get_tif(const std::string& in)
{
    if (in == "GTC")
        return latinex::datafeed::TIF::TIF_GTC;
    if (in == "DAY")
        return latinex::datafeed::TIF::TIF_DAY;
    if (in == "FOK")
        return latinex::datafeed::TIF::TIF_FOK;
    return latinex::datafeed::TIF::TIF_UNSPECIFIED;
}

latinex::datafeed::OrderType get_order_type(const std::string& in)
{
    if (in == "LMT")
        return latinex::datafeed::OrderType::ORDER_TYPE_LMT;
    if (in == "MKT")
        return latinex::datafeed::OrderType::ORDER_TYPE_MKT;
    if (in == "STP")
        return latinex::datafeed::OrderType::ORDER_TYPE_STP;
    if (in == "STP_LMT")
        return latinex::datafeed::OrderType::ORDER_TYPE_STP_LMT;
    return latinex::datafeed::OrderType::ORDER_TYPE_UNSPECIFIED;
}
/***
 * we should notify the remote Websocket client of an update to an order
 * @param order the order
 */
void client_connection::onOrderUpdate(std::shared_ptr<Order> dbOrder)
{
    if (!logged_in)
    {
        logger->debug(clazz, "onOrderUpdate: not logged in");
        return kick();
    }
    latinex::datafeed::Order protoOrder;
    protoOrder.set_account_id(dbOrder->get_account_id());
    protoOrder.set_cl_ord_id(dbOrder->get_cl_ord_id());
    protoOrder.set_id(dbOrder->get_id());
    protoOrder.set_lmt_price(dbOrder->get_limit_price());
    protoOrder.set_quantity(dbOrder->get_quantity());
    protoOrder.set_remaining_qty(dbOrder->get_remaining_qty());
    protoOrder.set_side( dbOrder->get_side() == "BUY" ? latinex::datafeed::OrderSide::ORDER_SIDE_BUY : latinex::datafeed::OrderSide::ORDER_SIDE_SELL);
    std::shared_ptr<DbConnection> conn = DbConnection::GetDbConnection();
    std::shared_ptr<Valor> valor;
    try {
        valor = Valor::select_one(dbOrder->get_valor_id(), conn);
        protoOrder.set_status( to_status_string(dbOrder->get_order_status_id(), conn) );
        protoOrder.set_stp_price(dbOrder->get_stop_price());
        if (valor != nullptr)
            protoOrder.set_symbol(valor->get_ticker());
        protoOrder.set_tif( get_tif(dbOrder->get_tif()) );
        protoOrder.set_type( get_order_type(dbOrder->get_type()));
        srv->send(get_hdl(), serialize(protoOrder, MessageType::INDIVIDUAL_ORDER), websocketpp::frame::opcode::BINARY);
    } catch (const sql::SQLException& sqe) {
        logger->error("client_connection", "onOrderUpdate: SQL Exception: " 
                + std::to_string(sqe.getErrorCode()));
    }
    int32_t qty = dbOrder->get_quantity() - dbOrder->get_remaining_qty();
    if (qty != dbOrder->get_quantity() && valor != nullptr)
    {
        // a tick has happened
        latinex::datafeed::Tick t;
        t.set_symbol(valor->get_ticker());
        t.set_quantity(qty);
        srv->send(get_hdl(), serialize(t, MessageType::TICK), websocketpp::frame::opcode::binary);
    }
}

void client_connection::onAccountUpdate(std::shared_ptr<Account> dbAccount)
{
    if (!logged_in)
    {
        logger->debug(clazz, "onAccountUpdate: not logged in");
        return;
    }
    std::shared_ptr<DbConnection> conn = DbConnection::GetDbConnection();
    try {
        latinex::datafeed::Account protoAccount;
        build_account(dbAccount, conn, protoAccount);
        srv->send(get_hdl(), serialize(protoAccount, MessageType::SINGLE_ACCOUNT_UPDATE), websocketpp::frame::opcode::BINARY);
    } catch (const sql::SQLException& sqe) {
        logger->error("client_connection", "onAccountUpdate: SQL Exception: "
                + std::to_string(sqe.getErrorCode()));
    }
}

/***
 * requestor is looking for a list of stocks, based on some criteria
 * @param srv the server
 * @param msg the message byte0 is type, after that the protobuf message
 */
void client_connection::onStockListRequest(server* srv, server::message_ptr msg)
{
    if (!logged_in)
    {
        logger->debug(clazz, "onStockListRequest: not logged in");
        return kick();
    }
    latinex::datafeed::StockListRequest req
            = convertMessage<latinex::datafeed::StockListRequest>(msg);
    // get search criteria
    std::string ind = req.industry();
    std::string symbol = req.symbol();
    std::string type = req.type();
    std::string where = "WHERE ";
    std::shared_ptr<DbConnection> conn = DbConnection::GetDbConnection();
    try {
        std::vector<std::shared_ptr<Emisor> > companies;
        // filter by company/industry
        if (!ind.empty())
            where += "sector = '" + ind + "' ";
        if (!symbol.empty())
        {
            if (where.size() > 6)
                where += "AND ";
            where += "nombre = '" + symbol + "'";
        }
        // if we have a where clause, get a list of companies;
        if (where.size() > 6)
            companies = Emisor::select_multiple(where, conn);
        // do we need to filter by type?
        where = "WHERE 1=1 ";
        if (!type.empty())
            where += " AND tipo = '" + type + "' ";
        if (companies.size() > 0)
        {
            if (where.size() > 6)
                where += "AND ";
            where += "emisor_id in (";
            bool firstCompany = true;
            for(auto c : companies)
            {
                if (!firstCompany)
                    where += ", ";
                where += std::to_string(c->get_id());
                firstCompany = false;
            }
            where += ")";
        }
        std::vector<std::shared_ptr< Valor > > stocks = Valor::select_multiple(where, conn);
        latinex::datafeed::StockListResponse resp;
        resp.set_id(req.id());
        for ( auto s : stocks)
        {
            auto* stockResponse = resp.add_responses();
            stockResponse->set_id(s->get_id());
            stockResponse->set_ticker(s->get_ticker());
            stockResponse->set_type(s->get_tipo());
            stockResponse->set_expiry(s->get_vencimiento());
            // get company
            auto co = stockResponse->mutable_company();
            if (!build_company(s->get_emisor_id(), conn, co))
                stockResponse->clear_company();
            // TODO: Get last open/close
        }
        srv->send(get_hdl(), serialize(resp, MessageType::STOCK_LIST), 
                websocketpp::frame::opcode::BINARY);
    } catch (const sql::SQLException& sqe) {
        logger->error("client_connection", "onStockListRequest: SQL Error: "
                + std::to_string(sqe.getErrorCode()));
    }
}

void client_connection::onListAddRequest(server* srv, server::message_ptr msg)
{
    if (!logged_in)
    {
        logger->debug("client_connection", "onListAddRequest: not logged in");
        return kick();
    }
    latinex::datafeed::ListAddRequest req
        = convertMessage<latinex::datafeed::ListAddRequest>(msg);
    latinex::datafeed::ListAddResponse resp;
    resp.set_id(req.id());
    resp.mutable_entry()->set_key(req.entry().key());
    resp.mutable_entry()->set_value(req.entry().value());
    resp.mutable_entry()->set_extra_key(req.entry().extra_key());
    if(req.type() == latinex::datafeed::ListType::LIST_TYPE_WATCH)
    {
        // we are attempting to add to a watchlist
        Inversionista_watchlist dbWatch;
        dbWatch.set_inversionista_id(user_id);
        dbWatch.set_valor_id(req.entry().extra_key());
        std::shared_ptr<DbConnection> conn = DbConnection::GetDbConnection();
        try {
            dbWatch.save(conn);
        } catch (const sql::SQLException& sqe) {
            logger->error("client_connection", "onListAddRequest SQL Exception: "
                    + std::to_string(sqe.getErrorCode()));
            resp.set_result_code(sqe.getErrorCode());
            resp.set_result_message("Database Exception");
            srv->send(get_hdl(), serialize(resp, MessageType::LIST_ADD),
                    websocketpp::frame::opcode::BINARY);
            return;
        }
        resp.mutable_entry()->set_value(dbWatch.get_id()); // set inversionista_watchlist_id
        resp.set_result_code(0);
        resp.set_result_message("success");
        srv->send(get_hdl(), serialize(resp, MessageType::LIST_ADD),
                websocketpp::frame::opcode::BINARY);
        return;
    }
    resp.set_result_code(1);
    resp.set_result_message("Invalid List Type");
    srv->send(get_hdl(), serialize(resp, MessageType::LIST_ADD),
            websocketpp::frame::opcode::BINARY);
}

void client_connection::onListRemoveRequest(server* srv, server::message_ptr msg)
{
    if (!logged_in)
    {
        logger->debug("client_connection", "onListRemoveRequest: not logged in");
        return kick();
    }
    latinex::datafeed::ListRemoveRequest req
        = convertMessage<latinex::datafeed::ListRemoveRequest>(msg);
    latinex::datafeed::ListRemoveResponse resp;
    resp.set_id(req.id());
    resp.mutable_entry()->set_key(req.entry().key());
    resp.mutable_entry()->set_value(req.entry().value());
    resp.mutable_entry()->set_extra_key(req.entry().extra_key());
    if(req.type() == latinex::datafeed::ListType::LIST_TYPE_WATCH)
    {
        // we are attempting to add to a watchlist
        std::shared_ptr<DbConnection> conn = DbConnection::GetDbConnection();
        try {
            std::shared_ptr<Inversionista_watchlist> dbWatch 
                    = Inversionista_watchlist::select_one(req.entry().value(), conn);
            if (dbWatch != nullptr)
                dbWatch->remove(conn);
            else {
                logger->debug("client_connection", "onListRemoveRequest: Unable to remove"
                        " inversionista_watchlist record id " 
                        + std::to_string(req.entry().value()));
                resp.set_result_code(2);
                resp.set_result_message("Record Not Deleted");
                srv->send(get_hdl(), serialize(resp, MessageType::LIST_REMOVE),
                        websocketpp::frame::opcode::BINARY);
                return;
            }
        } catch (const sql::SQLException& sqe) {
            logger->error("client_connection", "onListRemoveRequest SQL Exception: "
                    + std::to_string(sqe.getErrorCode()));
            resp.set_result_code(sqe.getErrorCode());
            resp.set_result_message("Database Exception");
            srv->send(get_hdl(), serialize(resp, MessageType::LIST_REMOVE),
                    websocketpp::frame::opcode::BINARY);
            return;
        }
        resp.set_result_code(0);
        resp.set_result_message("success");
        srv->send(get_hdl(), serialize(resp, MessageType::LIST_REMOVE),
                websocketpp::frame::opcode::BINARY);
        return;
    }
    resp.set_result_code(1);
    resp.set_result_message("Invalid List Type");
    srv->send(get_hdl(), serialize(resp, MessageType::LIST_REMOVE),
            websocketpp::frame::opcode::BINARY);
}

void client_connection::kick() 
{
    // TODO: kick the connection
}

void client_connection::onAdminAccountUpdate(server* srv, server::message_ptr msg)
{
    if (!is_admin)
    {
        logger->debug(clazz, "onAdminAccountUpdate: Not admin!");
        return kick();
    }
    latinex::datafeed::AccountRequest req = convertMessage<latinex::datafeed::AccountRequest>(msg);
    datafeedServer->onAccountUpdate(req.id());
}

void client_connection::onRegisterRequest(server* srv, server::message_ptr msg)
{
    // should not be logged in
    if (logged_in)
    {
        logger->debug(clazz, "onRegisterRequest: already logged in!");
        return kick();
    }
    latinex::datafeed::RegisterRequest req = convertMessage<latinex::datafeed::RegisterRequest>(msg);
    latinex::datafeed::RegisterResponse resp;
    resp.set_id(req.id());
    // should not already be registered with email address
    std::shared_ptr<DbConnection> conn = DbConnection::GetDbConnection();
    try {
        std::string where = "WHERE `username` = '" + req.username() + "'";
        std::shared_ptr<Inversionista_identidad> test = Inversionista_identidad::select_one(where, conn);
        if (test != nullptr)
        {
            resp.set_response_code(1);
            resp.set_response_message("email_address_exists");
            srv->send(get_hdl(), serialize(resp, MessageType::REGISTER), websocketpp::frame::opcode::BINARY);
            return;
        }
        // add the necessary db records
        rapidjson::Document doc;
        doc.Parse(req.json().c_str());
        if (doc.HasParseError() 
                || !doc.HasMember("cedula")
                || !doc.HasMember("first_name")
                || !doc.HasMember("last_name")) 
        {
            resp.set_response_code(2);
            resp.set_response_message("invalid_json");
            srv->send(get_hdl(), serialize(resp, MessageType::REGISTER), websocketpp::frame::opcode::BINARY);
            return;
        }
        std::string cedula = doc["cedula"].GetString();
        std::string nombre = doc["first_name"].GetString();
        if (!nombre.empty())
            nombre.append(" ");
        nombre.append(doc["last_name"].GetString());
        Inversionista inversionista;
        inversionista.set_cedula(cedula);
        inversionista.set_inversionista_status_id(1);
        inversionista.set_miembro_id(1);
        inversionista.set_nombre(nombre);
        inversionista.set_representante_id(1);
        inversionista.save(conn);
        if (inversionista.get_id() == 0)
        {
            resp.set_response_code(3);
            resp.set_response_message("error_saving_investor");
            srv->send(get_hdl(), serialize(resp, MessageType::REGISTER), websocketpp::frame::opcode::BINARY);
            return;
        }
        Inversionista_identidad id;
        id.set_inversionista_id(inversionista.get_id());
        id.set_username(req.username());
        id.set_password(req.password());
        id.save(conn);
        if (id.get_id() == 0)
        {
            resp.set_response_code(4);
            resp.set_response_message("error_saving_investor_identity");
            srv->send(get_hdl(), serialize(resp, MessageType::REGISTER), websocketpp::frame::opcode::BINARY);
            return;
        }
        resp.set_response_code(0);
        resp.set_response_message("success");
        srv->send(get_hdl(), serialize(resp, MessageType::REGISTER), websocketpp::frame::opcode::BINARY);
    } catch (const sql::SQLException sqe) {
        resp.set_response_code(sqe.getErrorCode());
        resp.set_response_message("database_error");
        srv->send(get_hdl(), serialize(resp, MessageType::REGISTER), websocketpp::frame::opcode::BINARY);
    }
    return;
}