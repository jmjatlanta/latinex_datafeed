#include "valor.h"
#include <cppconn/prepared_statement.h>

std::string Valor::select_statement = "SELECT `id`, `ticker`, `tipo`, `vencimiento`, `precio`, `emisor_id` FROM `valor` ";
std::string Valor::insert_statement = "INSERT INTO `valor` (`ticker`, `tipo`, `vencimiento`, `precio`, `emisor_id`) VALUES (?, ?, ?, ?, ?)";
std::string Valor::update_statement = "UPDATE `valor` set `ticker` = ?, `tipo` = ?, `vencimiento` = ?, `precio` = ?, `emisor_id` = ? WHERE id = ?";

Valor::Valor()
{ }

Valor::Valor(const sql::ResultSet& rs) : Valor()
{
    id = rs.getInt("id");
    ticker = rs.getString("ticker");
    tipo = rs.getString("tipo");
    vencimiento = rs.getString("vencimiento");
    precio = rs.getDouble("precio");
    emisor_id = rs.getInt("emisor_id");
}

bool Valor::save(std::shared_ptr<DbConnection> conn)
{
    if (!is_dirty)
        return true;

    std::shared_ptr<sql::PreparedStatement> prepStmt = nullptr;
    if (id == 0)
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(insert_statement));
    else
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(update_statement));
    prepStmt->setString(1, ticker);
    prepStmt->setString(2, tipo);
    prepStmt->setString(3, vencimiento);
    prepStmt->setDouble(4, precio);
    prepStmt->setInt(5, emisor_id);

    if (id != 0)
         prepStmt->setInt(6, id);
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

bool Valor::remove(std::shared_ptr<DbConnection> conn)
{
    std::string sql = "DELETE FROM `valor` WHERE id = " + std::to_string(id);
    std::shared_ptr<sql::Statement> stmt(conn->createStatement());
    if (!stmt->execute(sql))
        return stmt->getUpdateCount() == 1;
    return false;
}

std::vector<std::shared_ptr<Valor> > Valor::select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::vector<std::shared_ptr<Valor> > retVal;
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    while(rs->next())
        retVal.emplace_back( std::make_shared<Valor>( *rs ));
    return retVal;
}

std::shared_ptr<Valor> Valor::select_one(uint64_t key, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + std::string("WHERE id = ") + std::to_string(key);
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Valor>(*rs);
    return nullptr;
}

std::shared_ptr<Valor> Valor::select_one(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Valor>(*rs);
    return nullptr;
}

