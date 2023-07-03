#pragma once
#include "logger.h"
#include "order_listener.h"
#include "account_listener.h"
#include "db/account.h"
#include <string>
#include <thread>
#include <memory>
#include <unordered_set>
#include <fix8/f8includes.hpp>
#include "Myfix_types.hpp"
#include "Myfix_router.hpp"
#include "Myfix_classes.hpp"
#include "fix_session_client.h"
#include <fix8/message.hpp>
#include <fix8/sessionwrapper.hpp>

/***
 * Handles communicating with a FIX server
 * NOTE: This handles the major connection. The actual
 * session is handled in FixSessionClient. Think of this
 * class as a way to connect to any (i.e. multiple)
 * FIX servers
 */

class FixClient : public FIX8::ReliableClientSession<FixSessionClient>
{
    public:
    FixClient(const std::string& configuration_xml, const std::string& dld_name);
    virtual ~FixClient();
    bool send(FIX8::Message* msg);

    void handle_execution_report(const FIX8::TEX::ExecutionReport* msg);

    void add_order_listener(uint64_t order_id, OrderListener* listener);
    void remove_order_listener(uint64_t order_id, OrderListener* listener);

    void add_account_listener(uint64_t account_id, AccountListener* listener);
    void remove_account_listener(uint64_t account_id, AccountListener* listener);
    /****
     * Update account information because of a change
     */
    void update_account(uint64_t acct);

    private:
    void run();
    /***
     * Update account information because of a change in the order
     * @param dbOrd the order record from the database
     * @param conn the database connection
     * @param qty_delta the change in the quantity
     * @param balance_delta the change to the account balance
     */
    void update_account(std::shared_ptr<Order> dbOrd, std::shared_ptr<DbConnection> conn, 
            int64_t qty_delta, int64_t price_delta);

    private:
    bool shutting_down = false;
    std::thread message_thread;
    std::map<uint64_t, std::unordered_set<OrderListener*> > order_listeners;
    std::map<uint64_t, std::unordered_set<AccountListener*> > account_listeners;
    latinex::Logger* logger;
};