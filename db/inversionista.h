#pragma once
#include "db_table.h"
#include "db_connection.h"
#include <cppconn/resultset.h>
#include <vector>
#include <string>
#include <cstdint>

class Inversionista : public DbTable
{
    private:
    static std::string select_statement;
    static std::string insert_statement;
    static std::string update_statement;

    public:
    Inversionista();
    Inversionista(const sql::ResultSet& rs);

    uint64_t get_id() const { return id; }
    uint64_t get_miembro_id() const { return miembro_id; }
    bool set_miembro_id(uint64_t in) { return set_value(miembro_id, in); }
    uint64_t get_representante_id() const { return representante_id; }
    bool set_representante_id(uint64_t in) { return set_value(representante_id, in); }
    std::string get_nombre() const { return nombre; }
    bool set_nombre(const std::string& in) { return set_value(nombre, in); }
    std::string get_cedula() const { return cedula; }
    bool set_cedula(const std::string& in) { return set_value(cedula, in); }
    uint64_t get_inversionista_status_id() const { return inversionista_status_id; }
    bool set_inversionista_status_id(uint64_t in) { return set_value(inversionista_status_id, in); }

    bool save(std::shared_ptr<DbConnection> conn);
    bool remove(std::shared_ptr<DbConnection> conn);

    static std::vector<std::shared_ptr<Inversionista> > select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Inversionista> select_one(uint64_t key, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Inversionista> select_one(const std::string& where, std::shared_ptr<DbConnection> conn);

    private:
    uint64_t id = 0;
    uint64_t miembro_id = 0;
    uint64_t representante_id = 0;
    std::string nombre = "";
    std::string cedula = "";
    uint64_t inversionista_status_id = 0;
};
