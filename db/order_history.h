#pragma once
#include "db_table.h"
#include "db_connection.h"
#include <cppconn/resultset.h>
#include <vector>
#include <string>
#include <cstdint>

class Order_history : public DbTable
{
    private:
    static std::string select_statement;
    static std::string insert_statement;
    static std::string update_statement;

    public:
    Order_history();
    Order_history(const sql::ResultSet& rs);

    uint64_t get_id() const { return id; }
    uint64_t get_order_id() const { return order_id; }
    bool set_order_id(uint64_t in) { return set_value(order_id, in); }
    std::string get_date() const { return date; }
    bool set_date(const std::string& in) { return set_value(date, in); }
    uint64_t get_order_status_id() const { return order_status_id; }
    bool set_order_status_id(uint64_t in) { return set_value(order_status_id, in); }

    bool save(std::shared_ptr<DbConnection> conn);
    bool remove(std::shared_ptr<DbConnection> conn);

    static std::vector<std::shared_ptr<Order_history> > select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Order_history> select_one(uint64_t key, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Order_history> select_one(const std::string& where, std::shared_ptr<DbConnection> conn);

    private:
    uint64_t id = 0;
    uint64_t order_id = 0;
    std::string date = "";
    uint64_t order_status_id = 0;
};
