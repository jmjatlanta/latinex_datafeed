#include "emisor_correo_electronico.h"
#include <cppconn/prepared_statement.h>

std::string Emisor_correo_electronico::select_statement = "SELECT `id`, `nombre`, `correo_electronico`, `tipo`, `emisor_id` FROM `emisor_correo_electronico` ";
std::string Emisor_correo_electronico::insert_statement = "INSERT INTO `emisor_correo_electronico` (`nombre`, `correo_electronico`, `tipo`, `emisor_id`) VALUES (?, ?, ?, ?)";
std::string Emisor_correo_electronico::update_statement = "UPDATE `emisor_correo_electronico` set `nombre` = ?, `correo_electronico` = ?, `tipo` = ?, `emisor_id` = ? WHERE id = ?";

Emisor_correo_electronico::Emisor_correo_electronico()
{ }

Emisor_correo_electronico::Emisor_correo_electronico(const sql::ResultSet& rs) : Emisor_correo_electronico()
{
    id = rs.getInt("id");
    nombre = rs.getString("nombre");
    correo_electronico = rs.getString("correo_electronico");
    tipo = rs.getString("tipo");
    emisor_id = rs.getInt("emisor_id");
}

bool Emisor_correo_electronico::save(std::shared_ptr<DbConnection> conn)
{
    if (!is_dirty)
        return true;

    std::shared_ptr<sql::PreparedStatement> prepStmt = nullptr;
    if (id == 0)
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(insert_statement));
    else
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(update_statement));
    prepStmt->setString(1, nombre);
    prepStmt->setString(2, correo_electronico);
    prepStmt->setString(3, tipo);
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

bool Emisor_correo_electronico::remove(std::shared_ptr<DbConnection> conn)
{
    std::string sql = "DELETE FROM `emisor_correo_electronico` WHERE id = " + std::to_string(id);
    std::shared_ptr<sql::Statement> stmt(conn->createStatement());
    if (!stmt->execute(sql))
        return stmt->getUpdateCount() == 1;
    return false;
}

std::vector<std::shared_ptr<Emisor_correo_electronico> > Emisor_correo_electronico::select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::vector<std::shared_ptr<Emisor_correo_electronico> > retVal;
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    while(rs->next())
        retVal.emplace_back( std::make_shared<Emisor_correo_electronico>( *rs ));
    return retVal;
}

std::shared_ptr<Emisor_correo_electronico> Emisor_correo_electronico::select_one(uint64_t key, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + std::string("WHERE id = ") + std::to_string(key);
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Emisor_correo_electronico>(*rs);
    return nullptr;
}

std::shared_ptr<Emisor_correo_electronico> Emisor_correo_electronico::select_one(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Emisor_correo_electronico>(*rs);
    return nullptr;
}

