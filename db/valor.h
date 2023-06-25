#pragma once
#include "db_table.h"
#include "db_connection.h"
#include <cppconn/resultset.h>
#include <vector>
#include <string>
#include <cstdint>

class Valor : public DbTable
{
    private:
    static std::string select_statement;
    static std::string insert_statement;
    static std::string update_statement;

    public:
    Valor();
    Valor(const sql::ResultSet& rs);

    uint64_t get_id() const { return id; }
    std::string get_ticker() const { return ticker; }
    bool set_ticker(const std::string& in) { return set_value(ticker, in); }
    std::string get_tipo() const { return tipo; }
    bool set_tipo(const std::string& in) { return set_value(tipo, in); }
    std::string get_vencimiento() const { return vencimiento; }
    bool set_vencimiento(const std::string& in) { return set_value(vencimiento, in); }
    double get_precio() const { return precio; }
    bool set_precio(double in) { return set_value(precio, in); }
    uint64_t get_emisor_id() const { return emisor_id; }
    bool set_emisor_id(uint64_t in) { return set_value(emisor_id, in); }

    bool save(std::shared_ptr<DbConnection> conn);
    bool remove(std::shared_ptr<DbConnection> conn);

    static std::vector<std::shared_ptr<Valor> > select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Valor> select_one(uint64_t key, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Valor> select_one(const std::string& where, std::shared_ptr<DbConnection> conn);

    private:
    uint64_t id = 0;
    std::string ticker = "";
    std::string tipo = "";
    std::string vencimiento = "";
    double precio = 0.0;
    uint64_t emisor_id = 0;
};
