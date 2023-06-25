#pragma once
#include "db_table.h"
#include "db_connection.h"
#include <cppconn/resultset.h>
#include <vector>
#include <string>
#include <cstdint>

class Emisor_direccion : public DbTable
{
    private:
    static std::string select_statement;
    static std::string insert_statement;
    static std::string update_statement;

    public:
    Emisor_direccion();
    Emisor_direccion(const sql::ResultSet& rs);

    uint64_t get_id() const { return id; }
    std::string get_simbolo() const { return simbolo; }
    bool set_simbolo(const std::string& in) { return set_value(simbolo, in); }
    std::string get_num_linea() const { return num_linea; }
    bool set_num_linea(const std::string& in) { return set_value(num_linea, in); }
    std::string get_direccion() const { return direccion; }
    bool set_direccion(const std::string& in) { return set_value(direccion, in); }
    uint64_t get_emisor_id() const { return emisor_id; }
    bool set_emisor_id(uint64_t in) { return set_value(emisor_id, in); }

    bool save(std::shared_ptr<DbConnection> conn);
    bool remove(std::shared_ptr<DbConnection> conn);

    static std::vector<std::shared_ptr<Emisor_direccion> > select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Emisor_direccion> select_one(uint64_t key, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Emisor_direccion> select_one(const std::string& where, std::shared_ptr<DbConnection> conn);

    private:
    uint64_t id = 0;
    std::string simbolo = "";
    std::string num_linea = "";
    std::string direccion = "";
    uint64_t emisor_id = 0;
};
