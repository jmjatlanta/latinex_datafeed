#include "client_connection.h"
#include "db/inversionista_identidad.h"
#include "proto/login.pb.h"
#include "message_type.h"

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
            onOrderRequest(s, msg);
            break;
        case MessageType::SUBSCRIPTION:
            onSubscriptionRequest(s, msg);
            break;
    }
}

std::string removeFirstByte(const std::string& in)
{
    return &in.c_str()[1];
}

void client_connection::onLoginRequest(server* s, server::message_ptr msg) 
{
    // parse the request (remove first byte)
    latinex::datafeed::LoginRequest login_msg;
    login_msg.ParseFromString(removeFirstByte(msg->get_payload()));
    // check the database
    std::shared_ptr<DbConnection> conn = DbConnection::GetDbConnection();
    std::string where = "WHERE username = '" + login_msg.username() 
            + "' and password = '" + login_msg.password() + "'";
    std::vector<std::shared_ptr<Inversionista_identidad>> identidades 
            = Inversionista_identidad::select_multiple(where, conn);
    latinex::datafeed::LoginResponse loginResponse;
    if (identidades.size() == 1)
    {
        logged_in = true;
        loginResponse.set_response("success");
    }
    else
    {
        loginResponse.set_response("Invalid Username/Password");
    }
    std::string to_be_sent;
    loginResponse.SerializeToString(&to_be_sent);
    std::vector<char> vec(to_be_sent.begin(), to_be_sent.end());
    vec.insert(vec.begin(), 0x01);
    to_be_sent = std::string(vec.begin(), vec.end());
    s->send(get_hdl(), to_be_sent, msg->get_opcode());
    return;
}

void client_connection::onListRequest(server* s, server::message_ptr msg)
{
    if (!logged_in)
        return;
    // get the appropriate list (Portfolio or Watchlist)
    latinex::datafeed::ListRequest list_req;
    list_req.ParseFromString(removeFirstByte(msg->get_payload()));
    int32_t list_type = 0;
    // get database records
    std::shared_ptr<DbConnection> conn = DbConnection::GetDbConnection();
    std::string where = "WHERE inversionista_id = " + std::to_string(user_id) 
            + " AND list_type = " + std::to_string(list_type); 
    std::vector<std::shared_ptr<Inversionista_list> > list_items = Inversionista_list::select_multiple(where, conn);

 }

void client_connection::onOrderRequest(server* s, server::message_ptr msg)
{
    if (!logged_in)
        return;
}

void client_connection::onSubscriptionRequest(server* s, server::message_ptr msg)
{
    if (!logged_in)
        return;
}

