#include "tick.h"
#include <cppconn/prepared_statement.h>

std::string Tick::select_statement = "SELECT `id`, `precio`, `valor_id` FROM `tick` ";
std::string Tick::insert_statement = "INSERT INTO `tick` (`precio`, `valor_id`) VALUES (?, ?)";
std::string Tick::update_statement = "UPDATE `tick` set `precio` = ?, `valor_id` = ? WHERE id = ?";

Tick::Tick()
{ }

Tick::Tick(const sql::ResultSet& rs) : Tick()
{
    id = rs.getInt("id");
    precio = rs.getInt("precio");
    valor_id = rs.getInt("valor_id");
}

bool Tick::save(std::shared_ptr<DbConnection> conn)
{
    if (!is_dirty)
        return true;

    std::shared_ptr<sql::PreparedStatement> prepStmt = nullptr;
    if (id == 0)
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(insert_statement));
    else
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(update_statement));
    prepStmt->setInt(1, precio);
    prepStmt->setInt(2, valor_id);

    if (id != 0)
         prepStmt->setInt(3, id);
    DbTable::Save(prepStmt);
    is_dirty = false;
    if (id == 0)
    {
        std::shared_ptr<sql::Statement> ids(conn->createStatement());
        std::shared_ptr<sql::ResultSet> rs(ids->executeQuery("SELECT LAST_INSERT_ID()"));
        if (rs->next())
            this->id = rs->getInt(1);
    }
    return true;
}

bool Tick::remove(std::shared_ptr<DbConnection> conn)
{
    std::string sql = "DELETE FROM `tick` WHERE id = " + std::to_string(id);
    std::shared_ptr<sql::Statement> stmt(conn->createStatement());
    if (!stmt->execute(sql))
        return stmt->getUpdateCount() == 1;
    return false;
}

std::vector<std::shared_ptr<Tick> > Tick::select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::vector<std::shared_ptr<Tick> > retVal;
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    while(rs->next())
        retVal.emplace_back( std::make_shared<Tick>( *rs ));
    return retVal;
}

std::shared_ptr<Tick> Tick::select_one(uint64_t key, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + std::string("WHERE id = ") + std::to_string(key);
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Tick>(*rs);
    return nullptr;
}

std::shared_ptr<Tick> Tick::select_one(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Tick>(*rs);
    return nullptr;
}

