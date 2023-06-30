#include "emisor_direccion.h"
#include <cppconn/prepared_statement.h>

std::string Emisor_direccion::select_statement = "SELECT `id`, `simbolo`, `num_linea`, `direccion`, `emisor_id` FROM `emisor_direccion` ";
std::string Emisor_direccion::insert_statement = "INSERT INTO `emisor_direccion` (`simbolo`, `num_linea`, `direccion`, `emisor_id`) VALUES (?, ?, ?, ?)";
std::string Emisor_direccion::update_statement = "UPDATE `emisor_direccion` set `simbolo` = ?, `num_linea` = ?, `direccion` = ?, `emisor_id` = ? WHERE id = ?";

Emisor_direccion::Emisor_direccion()
{ }

Emisor_direccion::Emisor_direccion(const sql::ResultSet& rs) : Emisor_direccion()
{
    id = rs.getInt("id");
    simbolo = rs.getString("simbolo");
    num_linea = rs.getString("num_linea");
    direccion = rs.getString("direccion");
    emisor_id = rs.getInt("emisor_id");
}

bool Emisor_direccion::save(std::shared_ptr<DbConnection> conn)
{
    if (!is_dirty)
        return true;

    std::shared_ptr<sql::PreparedStatement> prepStmt = nullptr;
    if (id == 0)
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(insert_statement));
    else
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(update_statement));
    prepStmt->setString(1, simbolo);
    prepStmt->setString(2, num_linea);
    prepStmt->setString(3, direccion);
    prepStmt->setInt(4, emisor_id);

    if (id != 0)
         prepStmt->setInt(5, id);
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

bool Emisor_direccion::remove(std::shared_ptr<DbConnection> conn)
{
    std::string sql = "DELETE FROM `emisor_direccion` WHERE id = " + std::to_string(id);
    std::shared_ptr<sql::Statement> stmt(conn->createStatement());
    if (!stmt->execute(sql))
        return stmt->getUpdateCount() == 1;
    return false;
}

std::vector<std::shared_ptr<Emisor_direccion> > Emisor_direccion::select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::vector<std::shared_ptr<Emisor_direccion> > retVal;
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    while(rs->next())
        retVal.emplace_back( std::make_shared<Emisor_direccion>( *rs ));
    return retVal;
}

std::shared_ptr<Emisor_direccion> Emisor_direccion::select_one(uint64_t key, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + std::string("WHERE id = ") + std::to_string(key);
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Emisor_direccion>(*rs);
    return nullptr;
}

std::shared_ptr<Emisor_direccion> Emisor_direccion::select_one(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Emisor_direccion>(*rs);
    return nullptr;
}

