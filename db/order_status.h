#pragma once
#include "db_table.h"
#include "db_connection.h"
#include <cppconn/resultset.h>
#include <vector>
#include <string>
#include <cstdint>

class Order_status : public DbTable
{
    private:
    static std::string select_statement;
    static std::string insert_statement;
    static std::string update_statement;

    public:
    Order_status();
    Order_status(const sql::ResultSet& rs);

    uint64_t get_id() const { return id; }
    std::string get_fix_id() const { return fix_id; }
    bool set_fix_id(const std::string& in) { return set_value(fix_id, in); }
    std::string get_description() const { return description; }
    bool set_description(const std::string& in) { return set_value(description, in); }

    bool save(std::shared_ptr<DbConnection> conn);
    bool remove(std::shared_ptr<DbConnection> conn);

    static std::vector<std::shared_ptr<Order_status> > select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Order_status> select_one(uint64_t key, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Order_status> select_one(const std::string& where, std::shared_ptr<DbConnection> conn);

    private:
    uint64_t id = 0;
    std::string fix_id = "";
    std::string description = "";
};
