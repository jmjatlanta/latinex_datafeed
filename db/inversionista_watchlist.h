#pragma once
#include "db_table.h"
#include "db_connection.h"
#include <cppconn/resultset.h>
#include <vector>
#include <string>
#include <cstdint>

class Inversionista_watchlist : public DbTable
{
    private:
    static std::string select_statement;
    static std::string insert_statement;
    static std::string update_statement;

    public:
    Inversionista_watchlist();
    Inversionista_watchlist(const sql::ResultSet& rs);

    uint64_t get_id() const { return id; }
    uint64_t get_valor_id() const { return valor_id; }
    bool set_valor_id(uint64_t in) { return set_value(valor_id, in); }
    uint64_t get_inversionista_id() const { return inversionista_id; }
    bool set_inversionista_id(uint64_t in) { return set_value(inversionista_id, in); }

    bool save(std::shared_ptr<DbConnection> conn);
    bool remove(std::shared_ptr<DbConnection> conn);

    static std::vector<std::shared_ptr<Inversionista_watchlist> > select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Inversionista_watchlist> select_one(uint64_t key, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Inversionista_watchlist> select_one(const std::string& where, std::shared_ptr<DbConnection> conn);

    private:
    uint64_t id = 0;
    uint64_t valor_id = 0;
    uint64_t inversionista_id = 0;
};
