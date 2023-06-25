#pragma once
#include "db_table.h"
#include "db_connection.h"
#include <cppconn/resultset.h>
#include <vector>
#include <string>
#include <cstdint>

class Bar_length : public DbTable
{
    private:
    static std::string select_statement;
    static std::string insert_statement;
    static std::string update_statement;

    public:
    Bar_length();
    Bar_length(const sql::ResultSet& rs);

    uint64_t get_id() const { return id; }
    std::string get_nombre() const { return nombre; }
    bool set_nombre(const std::string& in) { return set_value(nombre, in); }
    std::string get_breve() const { return breve; }
    bool set_breve(const std::string& in) { return set_value(breve, in); }

    bool save(std::shared_ptr<DbConnection> conn);
    bool remove(std::shared_ptr<DbConnection> conn);

    static std::vector<std::shared_ptr<Bar_length> > select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Bar_length> select_one(uint64_t key, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Bar_length> select_one(const std::string& where, std::shared_ptr<DbConnection> conn);

    private:
    uint64_t id = 0;
    std::string nombre = "";
    std::string breve = "";
};
