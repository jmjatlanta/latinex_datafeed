#include "inversionista_watchlist.h"
#include <cppconn/prepared_statement.h>

std::string Inversionista_watchlist::select_statement = "SELECT `id`, `valor_id`, `inversionista_id` FROM `inversionista_watchlist` ";
std::string Inversionista_watchlist::insert_statement = "INSERT INTO `inversionista_watchlist` (`valor_id`, `inversionista_id`) VALUES (?, ?)";
std::string Inversionista_watchlist::update_statement = "UPDATE `inversionista_watchlist` set `valor_id` = ?, `inversionista_id` = ? WHERE id = ?";

Inversionista_watchlist::Inversionista_watchlist()
{ }

Inversionista_watchlist::Inversionista_watchlist(const sql::ResultSet& rs) : Inversionista_watchlist()
{
    id = rs.getInt("id");
    valor_id = rs.getInt("valor_id");
    inversionista_id = rs.getInt("inversionista_id");
}

bool Inversionista_watchlist::save(std::shared_ptr<DbConnection> conn)
{
    if (!is_dirty)
        return true;

    std::shared_ptr<sql::PreparedStatement> prepStmt = nullptr;
    if (id == 0)
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(insert_statement));
    else
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(update_statement));
    prepStmt->setInt(1, valor_id);
    prepStmt->setInt(2, inversionista_id);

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

bool Inversionista_watchlist::remove(std::shared_ptr<DbConnection> conn)
{
    std::string sql = "DELETE FROM `inversionista_watchlist` WHERE id = " + std::to_string(id);
    std::shared_ptr<sql::Statement> stmt(conn->createStatement());
    if (!stmt->execute(sql))
        return stmt->getUpdateCount() == 1;
    return false;
}

std::vector<std::shared_ptr<Inversionista_watchlist> > Inversionista_watchlist::select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::vector<std::shared_ptr<Inversionista_watchlist> > retVal;
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    while(rs->next())
        retVal.emplace_back( std::make_shared<Inversionista_watchlist>( *rs ));
    return retVal;
}

std::shared_ptr<Inversionista_watchlist> Inversionista_watchlist::select_one(uint64_t key, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + std::string("WHERE id = ") + std::to_string(key);
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Inversionista_watchlist>(*rs);
    return nullptr;
}

std::shared_ptr<Inversionista_watchlist> Inversionista_watchlist::select_one(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Inversionista_watchlist>(*rs);
    return nullptr;
}

