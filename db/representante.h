#pragma once
#include "db_table.h"
#include "db_connection.h"
#include <cppconn/resultset.h>
#include <vector>
#include <string>
#include <cstdint>

class Representante : public DbTable
{
    private:
    static std::string select_statement;
    static std::string insert_statement;
    static std::string update_statement;

    public:
    Representante();
    Representante(const sql::ResultSet& rs);

    uint64_t get_id() const { return id; }
    std::string get_nombre() const { return nombre; }
    bool set_nombre(const std::string& in) { return set_value(nombre, in); }
    std::string get_apellido() const { return apellido; }
    bool set_apellido(const std::string& in) { return set_value(apellido, in); }
    std::string get_contrasena() const { return contrasena; }
    bool set_contrasena(const std::string& in) { return set_value(contrasena, in); }
    std::string get_telefono() const { return telefono; }
    bool set_telefono(const std::string& in) { return set_value(telefono, in); }
    std::string get_fax() const { return fax; }
    bool set_fax(const std::string& in) { return set_value(fax, in); }
    std::string get_correo_electronico() const { return correo_electronico; }
    bool set_correo_electronico(const std::string& in) { return set_value(correo_electronico, in); }
    std::string get_tipo() const { return tipo; }
    bool set_tipo(const std::string& in) { return set_value(tipo, in); }
    uint64_t get_miembro_id() const { return miembro_id; }
    bool set_miembro_id(uint64_t in) { return set_value(miembro_id, in); }

    bool save(std::shared_ptr<DbConnection> conn);
    bool remove(std::shared_ptr<DbConnection> conn);

    static std::vector<std::shared_ptr<Representante> > select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Representante> select_one(uint64_t key, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Representante> select_one(const std::string& where, std::shared_ptr<DbConnection> conn);

    private:
    uint64_t id = 0;
    std::string nombre = "";
    std::string apellido = "";
    std::string contrasena = "";
    std::string telefono = "";
    std::string fax = "";
    std::string correo_electronico = "";
    std::string tipo = "";
    uint64_t miembro_id = 0;
};
