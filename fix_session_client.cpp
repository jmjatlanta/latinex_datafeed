#include "fix_session_client.h"
#include "fix_client.h"

bool FixSessionClient::handle_application(const unsigned seqnum, const FIX8::Message*& msg)
{
    return enforce(seqnum, msg) || msg->process(router);
}

void FixSessionClient::state_change(const FIX8::States::SessionStates before, const FIX8::States::SessionStates after)
{
}

void FixSessionClient::set_parent(FixClient* parent) { this->parent = parent; }
FixClient* FixSessionClient::get_parent() { return parent; }

bool RouterClient::operator() (const FIX8::TEX::ExecutionReport* msg) const
{
    FixClient* client = session.get_parent();
    if (client != nullptr)
    {
        client->handle_execution_report(msg);
    }
    return true;
}