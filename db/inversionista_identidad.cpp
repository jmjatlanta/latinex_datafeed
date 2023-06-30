#include "inversionista_identidad.h"
#include <cppconn/prepared_statement.h>

std::string Inversionista_identidad::select_statement = "SELECT `id`, `username`, `password`, `inversionista_id` FROM `inversionista_identidad` ";
std::string Inversionista_identidad::insert_statement = "INSERT INTO `inversionista_identidad` (`username`, `password`, `inversionista_id`) VALUES (?, ?, ?)";
std::string Inversionista_identidad::update_statement = "UPDATE `inversionista_identidad` set `username` = ?, `password` = ?, `inversionista_id` = ? WHERE id = ?";

Inversionista_identidad::Inversionista_identidad()
{ }

Inversionista_identidad::Inversionista_identidad(const sql::ResultSet& rs) : Inversionista_identidad()
{
    id = rs.getInt("id");
    username = rs.getString("username");
    password = rs.getString("password");
    inversionista_id = rs.getInt("inversionista_id");
}

bool Inversionista_identidad::save(std::shared_ptr<DbConnection> conn)
{
    if (!is_dirty)
        return true;

    std::shared_ptr<sql::PreparedStatement> prepStmt = nullptr;
    if (id == 0)
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(insert_statement));
    else
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(update_statement));
    prepStmt->setString(1, username);
    prepStmt->setString(2, password);
    prepStmt->setInt(3, inversionista_id);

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

bool Inversionista_identidad::remove(std::shared_ptr<DbConnection> conn)
{
    std::string sql = "DELETE FROM `inversionista_identidad` WHERE id = " + std::to_string(id);
    std::shared_ptr<sql::Statement> stmt(conn->createStatement());
    if (!stmt->execute(sql))
        return stmt->getUpdateCount() == 1;
    return false;
}

std::vector<std::shared_ptr<Inversionista_identidad> > Inversionista_identidad::select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::vector<std::shared_ptr<Inversionista_identidad> > retVal;
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    while(rs->next())
        retVal.emplace_back( std::make_shared<Inversionista_identidad>( *rs ));
    return retVal;
}

std::shared_ptr<Inversionista_identidad> Inversionista_identidad::select_one(uint64_t key, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + std::string("WHERE id = ") + std::to_string(key);
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Inversionista_identidad>(*rs);
    return nullptr;
}

std::shared_ptr<Inversionista_identidad> Inversionista_identidad::select_one(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Inversionista_identidad>(*rs);
    return nullptr;
}

