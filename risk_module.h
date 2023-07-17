#pragma once
#include <cstdint>

class DatafeedServer;

class RiskModule
{
    public:
    RiskModule(DatafeedServer* datafeedServer) : datafeedServer(datafeedServer) {}

    /***
     * We should evaluate a new order coming in
     * @param db_key the key to the record in the order table
     */
    void new_order(uint64_t db_key);

    private:
    DatafeedServer* datafeedServer;
};