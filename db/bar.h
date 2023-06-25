#pragma once
#include "db_table.h"
#include "db_connection.h"
#include <cppconn/resultset.h>
#include <vector>
#include <string>
#include <cstdint>

class Bar : public DbTable
{
    private:
    static std::string select_statement;
    static std::string insert_statement;
    static std::string update_statement;

    public:
    Bar();
    Bar(const sql::ResultSet& rs);

    uint64_t get_id() const { return id; }
    std::string get_start() const { return start; }
    bool set_start(const std::string& in) { return set_value(start, in); }
    double get_open() const { return open; }
    bool set_open(double in) { return set_value(open, in); }
    double get_high() const { return high; }
    bool set_high(double in) { return set_value(high, in); }
    double get_low() const { return low; }
    bool set_low(double in) { return set_value(low, in); }
    double get_close() const { return close; }
    bool set_close(double in) { return set_value(close, in); }
    uint64_t get_volume() const { return volume; }
    bool set_volume(uint64_t in) { return set_value(volume, in); }
    uint64_t get_valor_id() const { return valor_id; }
    bool set_valor_id(uint64_t in) { return set_value(valor_id, in); }
    uint64_t get_bar_length_id() const { return bar_length_id; }
    bool set_bar_length_id(uint64_t in) { return set_value(bar_length_id, in); }

    bool save(std::shared_ptr<DbConnection> conn);
    bool remove(std::shared_ptr<DbConnection> conn);

    static std::vector<std::shared_ptr<Bar> > select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Bar> select_one(uint64_t key, std::shared_ptr<DbConnection> conn);
    static std::shared_ptr<Bar> select_one(const std::string& where, std::shared_ptr<DbConnection> conn);

    private:
    uint64_t id = 0;
    std::string start = "";
    double open = 0.0;
    double high = 0.0;
    double low = 0.0;
    double close = 0.0;
    uint64_t volume = 0;
    uint64_t valor_id = 0;
    uint64_t bar_length_id = 0;
};
