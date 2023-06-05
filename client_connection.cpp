#include "client_connection.h"
#include "db/inversionista_identidad.h"
#include "proto/login.pb.h"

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
        case WSMessageType::LOGIN:
            attemptLogin(msg);
    }
}

void client_connection::attemptLogin(server::message_ptr msg) 
{
    // take of the first byte
    std::string msg_str = msg->get_payload().substr(1);
    // parse the request
    latinex::datafeed::LoginRequest login_msg;
    login_msg.ParseFromString(msg_str);
    // check the database
    std::shared_ptr<DbConnection> conn = DbConnection::GetDbConnection();
    std::string where = "WHERE username = '" + login_msg.username() + "' and password = '" + login_msg.password() + "'";
    std::vector<std::shared_ptr<Inversionista_identidad>> identidades = Inversionista_identidad::select_multiple(where, conn);
    if (identidades.size() == 1)
        logged_in = true;
    return;
}

