#pragma once
#include "db_table.h"
#include "db_connection.h"
#include <cppconn/resultset.h>
#include <vector>
#include <string>
#include <cstdint>

class Emisor_junta_directiva : public DbTable
{
    private:
    static std::string select_statement;
    static std::string insert_statement;
    static std::string update_statement;

    public:
    Emisor_junta_directiva();
    Emisor_junta_directiva(const sql::ResultSet& rs);

    uint64_t get_id() const { return id; }
    std::string get_nombre() const { return nombre; }
    bool set_nombre(const std::string& in) { return set_value(nombre, in); }
    std::string get_titulo() const { return titulo; }
    bool set_titulo(const std::string& in) { return set_value(titulo, in); }
    uint64_t get_emisor_id() const { return emisor_id; }
    bool set_emisor_id(uint64_t in) { return set_value(emisor_id, in); }

    bool save(std::shared_ptr<DbConnection> conn);
    bool remove(std::shared_ptr<DbConnection> conn);

    static std::vector<std::shared_ptr<Emisor_junta_directiva> > select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Emisor_junta_directiva> select_one(uint64_t key, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Emisor_junta_directiva> select_one(const std::string& where, std::shared_ptr<DbConnection> conn);

    private:
    uint64_t id = 0;
    std::string nombre = "";
    std::string titulo = "";
    uint64_t emisor_id = 0;
};
