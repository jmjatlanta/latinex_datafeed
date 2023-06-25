#pragma once
#include "db_table.h"
#include "db_connection.h"
#include <cppconn/resultset.h>
#include <vector>
#include <string>
#include <cstdint>

class Emisor_correo_electronico : public DbTable
{
    private:
    static std::string select_statement;
    static std::string insert_statement;
    static std::string update_statement;

    public:
    Emisor_correo_electronico();
    Emisor_correo_electronico(const sql::ResultSet& rs);

    uint64_t get_id() const { return id; }
    std::string get_nombre() const { return nombre; }
    bool set_nombre(const std::string& in) { return set_value(nombre, in); }
    std::string get_correo_electronico() const { return correo_electronico; }
    bool set_correo_electronico(const std::string& in) { return set_value(correo_electronico, in); }
    std::string get_tipo() const { return tipo; }
    bool set_tipo(const std::string& in) { return set_value(tipo, in); }
    uint64_t get_emisor_id() const { return emisor_id; }
    bool set_emisor_id(uint64_t in) { return set_value(emisor_id, in); }

    bool save(std::shared_ptr<DbConnection> conn);
    bool remove(std::shared_ptr<DbConnection> conn);

    static std::vector<std::shared_ptr<Emisor_correo_electronico> > select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Emisor_correo_electronico> select_one(uint64_t key, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Emisor_correo_electronico> select_one(const std::string& where, std::shared_ptr<DbConnection> conn);

    private:
    uint64_t id = 0;
    std::string nombre = "";
    std::string correo_electronico = "";
    std::string tipo = "";
    uint64_t emisor_id = 0;
};
