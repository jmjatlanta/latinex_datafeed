#include "inversionista.h"
#include <cppconn/prepared_statement.h>

std::string Inversionista::select_statement = "SELECT `id`, `miembro_id`, `representante_id`, `nombre`, `cedula`, `inversionista_status_id` FROM `inversionista` ";
std::string Inversionista::insert_statement = "INSERT INTO `inversionista` (`miembro_id`, `representante_id`, `nombre`, `cedula`, `inversionista_status_id`) VALUES (?, ?, ?, ?, ?)";
std::string Inversionista::update_statement = "UPDATE `inversionista` set `miembro_id` = ?, `representante_id` = ?, `nombre` = ?, `cedula` = ?, `inversionista_status_id` = ? WHERE id = ?";

Inversionista::Inversionista()
{ }

Inversionista::Inversionista(const sql::ResultSet& rs) : Inversionista()
{
    id = rs.getInt("id");
    miembro_id = rs.getInt("miembro_id");
    representante_id = rs.getInt("representante_id");
    nombre = rs.getString("nombre");
    cedula = rs.getString("cedula");
    inversionista_status_id = rs.getInt("inversionista_status_id");
}

bool Inversionista::save(std::shared_ptr<DbConnection> conn)
{
    if (!is_dirty)
        return true;

    std::shared_ptr<sql::PreparedStatement> prepStmt = nullptr;
    if (id == 0)
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(insert_statement));
    else
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(update_statement));
    prepStmt->setInt(1, miembro_id);
    prepStmt->setInt(2, representante_id);
    prepStmt->setString(3, nombre);
    prepStmt->setString(4, cedula);
    prepStmt->setInt(5, inversionista_status_id);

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

bool Inversionista::remove(std::shared_ptr<DbConnection> conn)
{
    std::string sql = "DELETE FROM `inversionista` WHERE id = " + std::to_string(id);
    std::shared_ptr<sql::Statement> stmt(conn->createStatement());
    if (!stmt->execute(sql))
        return stmt->getUpdateCount() == 1;
    return false;
}

std::vector<std::shared_ptr<Inversionista> > Inversionista::select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::vector<std::shared_ptr<Inversionista> > retVal;
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    while(rs->next())
        retVal.emplace_back( std::make_shared<Inversionista>( *rs ));
    return retVal;
}

std::shared_ptr<Inversionista> Inversionista::select_one(uint64_t key, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + std::string("WHERE id = ") + std::to_string(key);
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Inversionista>(*rs);
    return nullptr;
}

std::shared_ptr<Inversionista> Inversionista::select_one(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Inversionista>(*rs);
    return nullptr;
}

