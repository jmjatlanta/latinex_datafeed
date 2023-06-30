#include "emisor_junta_directiva.h"
#include <cppconn/prepared_statement.h>

std::string Emisor_junta_directiva::select_statement = "SELECT `id`, `nombre`, `titulo`, `emisor_id` FROM `emisor_junta_directiva` ";
std::string Emisor_junta_directiva::insert_statement = "INSERT INTO `emisor_junta_directiva` (`nombre`, `titulo`, `emisor_id`) VALUES (?, ?, ?)";
std::string Emisor_junta_directiva::update_statement = "UPDATE `emisor_junta_directiva` set `nombre` = ?, `titulo` = ?, `emisor_id` = ? WHERE id = ?";

Emisor_junta_directiva::Emisor_junta_directiva()
{ }

Emisor_junta_directiva::Emisor_junta_directiva(const sql::ResultSet& rs) : Emisor_junta_directiva()
{
    id = rs.getInt("id");
    nombre = rs.getString("nombre");
    titulo = rs.getString("titulo");
    emisor_id = rs.getInt("emisor_id");
}

bool Emisor_junta_directiva::save(std::shared_ptr<DbConnection> conn)
{
    if (!is_dirty)
        return true;

    std::shared_ptr<sql::PreparedStatement> prepStmt = nullptr;
    if (id == 0)
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(insert_statement));
    else
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(update_statement));
    prepStmt->setString(1, nombre);
    prepStmt->setString(2, titulo);
    prepStmt->setInt(3, emisor_id);

    if (id != 0)
         prepStmt->setInt(4, id);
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

bool Emisor_junta_directiva::remove(std::shared_ptr<DbConnection> conn)
{
    std::string sql = "DELETE FROM `emisor_junta_directiva` WHERE id = " + std::to_string(id);
    std::shared_ptr<sql::Statement> stmt(conn->createStatement());
    if (!stmt->execute(sql))
        return stmt->getUpdateCount() == 1;
    return false;
}

std::vector<std::shared_ptr<Emisor_junta_directiva> > Emisor_junta_directiva::select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::vector<std::shared_ptr<Emisor_junta_directiva> > retVal;
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    while(rs->next())
        retVal.emplace_back( std::make_shared<Emisor_junta_directiva>( *rs ));
    return retVal;
}

std::shared_ptr<Emisor_junta_directiva> Emisor_junta_directiva::select_one(uint64_t key, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + std::string("WHERE id = ") + std::to_string(key);
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Emisor_junta_directiva>(*rs);
    return nullptr;
}

std::shared_ptr<Emisor_junta_directiva> Emisor_junta_directiva::select_one(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Emisor_junta_directiva>(*rs);
    return nullptr;
}

