#pragma once
#include "db_table.h"
#include "db_connection.h"
#include <cppconn/resultset.h>
#include <vector>
#include <string>
#include <cstdint>

class Inversionista_identidad : public DbTable
{
    private:
    static std::string select_statement;
    static std::string insert_statement;
    static std::string update_statement;

    public:
    Inversionista_identidad();
    Inversionista_identidad(const sql::ResultSet& rs);

    uint64_t get_id() const { return id; }
    std::string get_username() const { return username; }
    bool set_username(const std::string& in) { return set_value(username, in); }
    std::string get_password() const { return password; }
    bool set_password(const std::string& in) { return set_value(password, in); }
    uint64_t get_inversionista_id() const { return inversionista_id; }
    bool set_inversionista_id(uint64_t in) { return set_value(inversionista_id, in); }

    bool save(std::shared_ptr<DbConnection> conn);
    bool remove(std::shared_ptr<DbConnection> conn);

    static std::vector<std::shared_ptr<Inversionista_identidad> > select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Inversionista_identidad> select_one(uint64_t key, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Inversionista_identidad> select_one(const std::string& where, std::shared_ptr<DbConnection> conn);

    private:
    uint64_t id = 0;
    std::string username = "";
    std::string password = "";
    uint64_t inversionista_id = 0;
};
