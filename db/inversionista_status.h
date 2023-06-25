#pragma once
#include "db_table.h"
#include "db_connection.h"
#include <cppconn/resultset.h>
#include <vector>
#include <string>
#include <cstdint>

class Inversionista_status : public DbTable
{
    private:
    static std::string select_statement;
    static std::string insert_statement;
    static std::string update_statement;

    public:
    Inversionista_status();
    Inversionista_status(const sql::ResultSet& rs);

    uint64_t get_id() const { return id; }
    std::string get_desc() const { return desc; }
    bool set_desc(const std::string& in) { return set_value(desc, in); }

    bool save(std::shared_ptr<DbConnection> conn);
    bool remove(std::shared_ptr<DbConnection> conn);

    static std::vector<std::shared_ptr<Inversionista_status> > select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Inversionista_status> select_one(uint64_t key, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Inversionista_status> select_one(const std::string& where, std::shared_ptr<DbConnection> conn);

    private:
    uint64_t id = 0;
    std::string desc = "";
};
