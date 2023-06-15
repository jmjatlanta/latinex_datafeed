#pragma once

#include <fix8/f8includes.hpp>
#include "Myfix_router.hpp" // NOTE: must include f8includes first

class FixSessionClient;

class RouterClient : public FIX8::TEX::Myfix_Router
{
    public:
    RouterClient(FixSessionClient& session) : session(session) {}

    virtual bool operator() (const FIX8::TEX::ExecutionReport* in) const;

    private:
    FixSessionClient& session;
};

class FixClient;

class FixSessionClient : public FIX8::Session
{
    public: 
    FixSessionClient(const FIX8::F8MetaCntx& ctx, const FIX8::SessionID& sid, FIX8::Persister* persist = nullptr,
            FIX8::Logger* logger = nullptr, FIX8::Logger* plogger = nullptr)
            : Session(ctx, sid, persist, logger, plogger), router(*this) {}

    /***
     * Called when a message comes in from the server
     * @param seqnum sequenct number
     * @param msg the message
     * @returns true or false
     */
    bool handle_application(const unsigned seqnum, const FIX8::Message*& msg) override;
    
    /****
     * Something has changed related to our connection to the server
     * @param before the old status
     * @param after the new status
     */
    void state_change(const FIX8::States::SessionStates before, const FIX8::States::SessionStates after) override;

    void set_parent(FixClient* parent);
    FixClient* get_parent();

    private:
    RouterClient router;
    FixClient* parent = nullptr;
};