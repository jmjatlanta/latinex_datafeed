#pragma once
#include "logger.h"
#include <string>
#include <thread>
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

    private:
    void run();

    private:
    bool shutting_down = false;
    std::thread message_thread;
    latinex::Logger* logger;
};