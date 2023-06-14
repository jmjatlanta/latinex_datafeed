#pragma once
#include <cstdint>

class datafeed_server;

class RiskModule
{
    public:
    RiskModule(datafeed_server* datafeedServer) : datafeedServer(datafeedServer) {}

    /***
     * We should evaluate a new order coming in
     * @param db_key the key to the record in the order table
     */
    void new_order(uint64_t db_key);

    private:
    datafeed_server* datafeedServer;
};