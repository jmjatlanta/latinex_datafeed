#include "inversionista_status.h"
#include <cppconn/prepared_statement.h>

std::string Inversionista_status::select_statement = "SELECT `id`, `desc` FROM `inversionista_status` ";
std::string Inversionista_status::insert_statement = "INSERT INTO `inversionista_status` (`desc`) VALUES (?)";
std::string Inversionista_status::update_statement = "UPDATE `inversionista_status` set `desc` = ? WHERE id = ?";

Inversionista_status::Inversionista_status()
{ }

Inversionista_status::Inversionista_status(const sql::ResultSet& rs) : Inversionista_status()
{
    id = rs.getInt("id");
    desc = rs.getString("desc");
}

bool Inversionista_status::save(std::shared_ptr<DbConnection> conn)
{
    if (!is_dirty)
        return true;

    std::shared_ptr<sql::PreparedStatement> prepStmt = nullptr;
    if (id == 0)
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(insert_statement));
    else
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(update_statement));
    prepStmt->setString(1, desc);

    if (id != 0)
         prepStmt->setInt(2, id);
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

bool Inversionista_status::remove(std::shared_ptr<DbConnection> conn)
{
    std::string sql = "DELETE FROM `inversionista_status` WHERE id = " + std::to_string(id);
    std::shared_ptr<sql::Statement> stmt(conn->createStatement());
    if (!stmt->execute(sql))
        return stmt->getUpdateCount() == 1;
    return false;
}

std::vector<std::shared_ptr<Inversionista_status> > Inversionista_status::select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::vector<std::shared_ptr<Inversionista_status> > retVal;
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    while(rs->next())
        retVal.emplace_back( std::make_shared<Inversionista_status>( *rs ));
    return retVal;
}

std::shared_ptr<Inversionista_status> Inversionista_status::select_one(uint64_t key, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + std::string("WHERE id = ") + std::to_string(key);
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Inversionista_status>(*rs);
    return nullptr;
}

std::shared_ptr<Inversionista_status> Inversionista_status::select_one(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Inversionista_status>(*rs);
    return nullptr;
}

