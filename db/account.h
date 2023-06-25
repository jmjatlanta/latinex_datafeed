#pragma once
#include "db_table.h"
#include "db_connection.h"
#include <cppconn/resultset.h>
#include <vector>
#include <string>
#include <cstdint>

class Account : public DbTable
{
    private:
    static std::string select_statement;
    static std::string insert_statement;
    static std::string update_statement;

    public:
    Account();
    Account(const sql::ResultSet& rs);

    uint64_t get_id() const { return id; }
    std::string get_desc() const { return desc; }
    bool set_desc(const std::string& in) { return set_value(desc, in); }
    uint64_t get_balance() const { return balance; }
    bool set_balance(uint64_t in) { return set_value(balance, in); }
    uint64_t get_available_balance() const { return available_balance; }
    bool set_available_balance(uint64_t in) { return set_value(available_balance, in); }
    uint64_t get_inversionista_id() const { return inversionista_id; }
    bool set_inversionista_id(uint64_t in) { return set_value(inversionista_id, in); }

    bool save(std::shared_ptr<DbConnection> conn);
    bool remove(std::shared_ptr<DbConnection> conn);

    static std::vector<std::shared_ptr<Account> > select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Account> select_one(uint64_t key, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Account> select_one(const std::string& where, std::shared_ptr<DbConnection> conn);

    private:
    uint64_t id = 0;
    std::string desc = "";
    uint64_t balance = 0;
    uint64_t available_balance = 0;
    uint64_t inversionista_id = 0;
};
