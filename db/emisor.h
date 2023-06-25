#pragma once
#include "db_table.h"
#include "db_connection.h"
#include <cppconn/resultset.h>
#include <vector>
#include <string>
#include <cstdint>

class Emisor : public DbTable
{
    private:
    static std::string select_statement;
    static std::string insert_statement;
    static std::string update_statement;

    public:
    Emisor();
    Emisor(const sql::ResultSet& rs);

    uint64_t get_id() const { return id; }
    std::string get_simbolo() const { return simbolo; }
    bool set_simbolo(const std::string& in) { return set_value(simbolo, in); }
    std::string get_nombre() const { return nombre; }
    bool set_nombre(const std::string& in) { return set_value(nombre, in); }
    std::string get_desc() const { return desc; }
    bool set_desc(const std::string& in) { return set_value(desc, in); }
    std::string get_pais() const { return pais; }
    bool set_pais(const std::string& in) { return set_value(pais, in); }
    std::string get_sitio_web() const { return sitio_web; }
    bool set_sitio_web(const std::string& in) { return set_value(sitio_web, in); }
    uint64_t get_num_trabajadores() const { return num_trabajadores; }
    bool set_num_trabajadores(uint64_t in) { return set_value(num_trabajadores, in); }
    std::string get_sector() const { return sector; }
    bool set_sector(const std::string& in) { return set_value(sector, in); }

    bool save(std::shared_ptr<DbConnection> conn);
    bool remove(std::shared_ptr<DbConnection> conn);

    static std::vector<std::shared_ptr<Emisor> > select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Emisor> select_one(uint64_t key, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Emisor> select_one(const std::string& where, std::shared_ptr<DbConnection> conn);

    private:
    uint64_t id = 0;
    std::string simbolo = "";
    std::string nombre = "";
    std::string desc = "";
    std::string pais = "";
    std::string sitio_web = "";
    uint64_t num_trabajadores = 0;
    std::string sector = "";
};
