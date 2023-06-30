#pragma once
#include "db_table.h"
#include "db_connection.h"
#include <cppconn/resultset.h>
#include <vector>
#include <string>
#include <cstdint>

class Order : public DbTable
{
    private:
    static std::string select_statement;
    static std::string insert_statement;
    static std::string update_statement;

    public:
    Order();
    Order(const sql::ResultSet& rs);

    uint64_t get_id() const { return id; }
    std::string get_cl_ord_id() const { return cl_ord_id; }
    bool set_cl_ord_id(const std::string& in) { return set_value(cl_ord_id, in); }
    uint64_t get_quantity() const { return quantity; }
    bool set_quantity(uint64_t in) { return set_value(quantity, in); }
    std::string get_type() const { return type; }
    bool set_type(const std::string& in) { return set_value(type, in); }
    std::string get_tif() const { return tif; }
    bool set_tif(const std::string& in) { return set_value(tif, in); }
    uint64_t get_remaining_qty() const { return remaining_qty; }
    bool set_remaining_qty(uint64_t in) { return set_value(remaining_qty, in); }
    uint64_t get_limit_price() const { return limit_price; }
    bool set_limit_price(uint64_t in) { return set_value(limit_price, in); }
    uint64_t get_stop_price() const { return stop_price; }
    bool set_stop_price(uint64_t in) { return set_value(stop_price, in); }
    uint64_t get_valor_id() const { return valor_id; }
    bool set_valor_id(uint64_t in) { return set_value(valor_id, in); }
    uint64_t get_account_id() const { return account_id; }
    bool set_account_id(uint64_t in) { return set_value(account_id, in); }
    std::string get_side() const { return side; }
    bool set_side(const std::string& in) { return set_value(side, in); }
    uint64_t get_order_status_id() const { return order_status_id; }
    bool set_order_status_id(uint64_t in) { return set_value(order_status_id, in); }
    uint64_t get_average_price() const { return average_price; }
    bool set_average_price(uint64_t in) { return set_value(average_price, in); }

    bool save(std::shared_ptr<DbConnection> conn);
    bool remove(std::shared_ptr<DbConnection> conn);

    static std::vector<std::shared_ptr<Order> > select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Order> select_one(uint64_t key, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Order> select_one(const std::string& where, std::shared_ptr<DbConnection> conn);

    private:
    uint64_t id = 0;
    std::string cl_ord_id = "";
    uint64_t quantity = 0;
    std::string type = "";
    std::string tif = "";
    uint64_t remaining_qty = 0;
    uint64_t limit_price = 0;
    uint64_t stop_price = 0;
    uint64_t valor_id = 0;
    uint64_t account_id = 0;
    std::string side = "";
    uint64_t order_status_id = 0;
    uint64_t average_price = 0;
};
