#include "emisor.h"
#include <cppconn/prepared_statement.h>

std::string Emisor::select_statement = "SELECT `id`, `simbolo`, `nombre`, `desc`, `pais`, `sitio_web`, `num_trabajadores`, `sector` FROM `emisor` ";
std::string Emisor::insert_statement = "INSERT INTO `emisor` (`simbolo`, `nombre`, `desc`, `pais`, `sitio_web`, `num_trabajadores`, `sector`) VALUES (?, ?, ?, ?, ?, ?, ?)";
std::string Emisor::update_statement = "UPDATE `emisor` set `simbolo` = ?, `nombre` = ?, `desc` = ?, `pais` = ?, `sitio_web` = ?, `num_trabajadores` = ?, `sector` = ? WHERE id = ?";

Emisor::Emisor()
{ }

Emisor::Emisor(const sql::ResultSet& rs) : Emisor()
{
    id = rs.getInt("id");
    simbolo = rs.getString("simbolo");
    nombre = rs.getString("nombre");
    desc = rs.getString("desc");
    pais = rs.getString("pais");
    sitio_web = rs.getString("sitio_web");
    num_trabajadores = rs.getInt("num_trabajadores");
    sector = rs.getString("sector");
}

bool Emisor::save(std::shared_ptr<DbConnection> conn)
{
    if (!is_dirty)
        return true;

    std::shared_ptr<sql::PreparedStatement> prepStmt = nullptr;
    if (id == 0)
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(insert_statement));
    else
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(update_statement));
    prepStmt->setString(1, simbolo);
    prepStmt->setString(2, nombre);
    prepStmt->setString(3, desc);
    prepStmt->setString(4, pais);
    prepStmt->setString(5, sitio_web);
    prepStmt->setInt(6, num_trabajadores);
    prepStmt->setString(7, sector);

    if (id != 0)
         prepStmt->setInt(8, id);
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

bool Emisor::remove(std::shared_ptr<DbConnection> conn)
{
    std::string sql = "DELETE FROM `emisor` WHERE id = " + std::to_string(id);
    std::shared_ptr<sql::Statement> stmt(conn->createStatement());
    if (!stmt->execute(sql))
        return stmt->getUpdateCount() == 1;
    return false;
}

std::vector<std::shared_ptr<Emisor> > Emisor::select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::vector<std::shared_ptr<Emisor> > retVal;
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    while(rs->next())
        retVal.emplace_back( std::make_shared<Emisor>( *rs ));
    return retVal;
}

std::shared_ptr<Emisor> Emisor::select_one(uint64_t key, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + std::string("WHERE id = ") + std::to_string(key);
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Emisor>(*rs);
    return nullptr;
}

std::shared_ptr<Emisor> Emisor::select_one(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Emisor>(*rs);
    return nullptr;
}

