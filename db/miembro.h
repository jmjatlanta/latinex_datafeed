#pragma once
#include "db_table.h"
#include "db_connection.h"
#include <cppconn/resultset.h>
#include <vector>
#include <string>
#include <cstdint>

class Miembro : public DbTable
{
    private:
    static std::string select_statement;
    static std::string insert_statement;
    static std::string update_statement;

    public:
    Miembro();
    Miembro(const sql::ResultSet& rs);

    uint64_t get_id() const { return id; }
    uint64_t get_puesto() const { return puesto; }
    bool set_puesto(uint64_t in) { return set_value(puesto, in); }
    std::string get_telefono() const { return telefono; }
    bool set_telefono(const std::string& in) { return set_value(telefono, in); }
    std::string get_fax() const { return fax; }
    bool set_fax(const std::string& in) { return set_value(fax, in); }
    std::string get_sitio_web() const { return sitio_web; }
    bool set_sitio_web(const std::string& in) { return set_value(sitio_web, in); }
    std::string get_direccion() const { return direccion; }
    bool set_direccion(const std::string& in) { return set_value(direccion, in); }
    std::string get_latinex_url() const { return latinex_url; }
    bool set_latinex_url(const std::string& in) { return set_value(latinex_url, in); }
    std::string get_logo_url() const { return logo_url; }
    bool set_logo_url(const std::string& in) { return set_value(logo_url, in); }

    bool save(std::shared_ptr<DbConnection> conn);
    bool remove(std::shared_ptr<DbConnection> conn);

    static std::vector<std::shared_ptr<Miembro> > select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Miembro> select_one(uint64_t key, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Miembro> select_one(const std::string& where, std::shared_ptr<DbConnection> conn);

    private:
    uint64_t id = 0;
    uint64_t puesto = 0;
    std::string telefono = "";
    std::string fax = "";
    std::string sitio_web = "";
    std::string direccion = "";
    std::string latinex_url = "";
    std::string logo_url = "";
};
