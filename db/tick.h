#pragma once
#include "db_table.h"
#include "db_connection.h"
#include <cppconn/resultset.h>
#include <vector>
#include <string>
#include <cstdint>

class Tick : public DbTable
{
    private:
    static std::string select_statement;
    static std::string insert_statement;
    static std::string update_statement;

    public:
    Tick();
    Tick(const sql::ResultSet& rs);

    uint64_t get_id() const { return id; }
    uint64_t get_precio() const { return precio; }
    bool set_precio(uint64_t in) { return set_value(precio, in); }
    uint64_t get_valor_id() const { return valor_id; }
    bool set_valor_id(uint64_t in) { return set_value(valor_id, in); }

    bool save(std::shared_ptr<DbConnection> conn);
    bool remove(std::shared_ptr<DbConnection> conn);

    static std::vector<std::shared_ptr<Tick> > select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Tick> select_one(uint64_t key, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Tick> select_one(const std::string& where, std::shared_ptr<DbConnection> conn);

    private:
    uint64_t id = 0;
    uint64_t precio = 0;
    uint64_t valor_id = 0;
};
