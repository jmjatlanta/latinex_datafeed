#pragma once
#include "db_table.h"
#include "db_connection.h"
#include <cppconn/resultset.h>
#include <vector>
#include <string>
#include <cstdint>

class Portfolio_entry : public DbTable
{
    private:
    static std::string select_statement;
    static std::string insert_statement;
    static std::string update_statement;

    public:
    Portfolio_entry();
    Portfolio_entry(const sql::ResultSet& rs);

    uint64_t get_id() const { return id; }
    uint64_t get_quantity() const { return quantity; }
    bool set_quantity(uint64_t in) { return set_value(quantity, in); }
    uint64_t get_valor_id() const { return valor_id; }
    bool set_valor_id(uint64_t in) { return set_value(valor_id, in); }
    uint64_t get_account_id() const { return account_id; }
    bool set_account_id(uint64_t in) { return set_value(account_id, in); }
    uint64_t get_total_price() const { return total_price; }
    bool set_total_price(uint64_t in) { return set_value(total_price, in); }
    uint64_t get_net_price() const { return net_price; }
    bool set_net_price(uint64_t in) { return set_value(net_price, in); }

    bool save(std::shared_ptr<DbConnection> conn);
    bool remove(std::shared_ptr<DbConnection> conn);

    static std::vector<std::shared_ptr<Portfolio_entry> > select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Portfolio_entry> select_one(uint64_t key, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Portfolio_entry> select_one(const std::string& where, std::shared_ptr<DbConnection> conn);

    private:
    uint64_t id = 0;
    uint64_t quantity = 0;
    uint64_t valor_id = 0;
    uint64_t account_id = 0;
    uint64_t total_price = 0;
    uint64_t net_price = 0;
};
