#include "miembro.h"
#include <cppconn/prepared_statement.h>

std::string Miembro::select_statement = "SELECT `id`, `puesto`, `telefono`, `fax`, `sitio_web`, `direccion`, `latinex_url`, `logo_url` FROM `miembro` ";
std::string Miembro::insert_statement = "INSERT INTO `miembro` (`puesto`, `telefono`, `fax`, `sitio_web`, `direccion`, `latinex_url`, `logo_url`) VALUES (?, ?, ?, ?, ?, ?, ?)";
std::string Miembro::update_statement = "UPDATE `miembro` set `puesto` = ?, `telefono` = ?, `fax` = ?, `sitio_web` = ?, `direccion` = ?, `latinex_url` = ?, `logo_url` = ? WHERE id = ?";

Miembro::Miembro()
{ }

Miembro::Miembro(const sql::ResultSet& rs) : Miembro()
{
    id = rs.getInt("id");
    puesto = rs.getInt("puesto");
    telefono = rs.getString("telefono");
    fax = rs.getString("fax");
    sitio_web = rs.getString("sitio_web");
    direccion = rs.getString("direccion");
    latinex_url = rs.getString("latinex_url");
    logo_url = rs.getString("logo_url");
}

bool Miembro::save(std::shared_ptr<DbConnection> conn)
{
    if (!is_dirty)
        return true;

    std::shared_ptr<sql::PreparedStatement> prepStmt = nullptr;
    if (id == 0)
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(insert_statement));
    else
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(update_statement));
    prepStmt->setInt(1, puesto);
    prepStmt->setString(2, telefono);
    prepStmt->setString(3, fax);
    prepStmt->setString(4, sitio_web);
    prepStmt->setString(5, direccion);
    prepStmt->setString(6, latinex_url);
    prepStmt->setString(7, logo_url);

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

bool Miembro::remove(std::shared_ptr<DbConnection> conn)
{
    std::string sql = "DELETE FROM `miembro` WHERE id = " + std::to_string(id);
    std::shared_ptr<sql::Statement> stmt(conn->createStatement());
    if (!stmt->execute(sql))
        return stmt->getUpdateCount() == 1;
    return false;
}

std::vector<std::shared_ptr<Miembro> > Miembro::select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::vector<std::shared_ptr<Miembro> > retVal;
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    while(rs->next())
        retVal.emplace_back( std::make_shared<Miembro>( *rs ));
    return retVal;
}

std::shared_ptr<Miembro> Miembro::select_one(uint64_t key, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + std::string("WHERE id = ") + std::to_string(key);
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Miembro>(*rs);
    return nullptr;
}

std::shared_ptr<Miembro> Miembro::select_one(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Miembro>(*rs);
    return nullptr;
}

