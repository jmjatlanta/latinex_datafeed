#include "portfolio_entry.h"
#include <cppconn/prepared_statement.h>

std::string Portfolio_entry::select_statement = "SELECT `id`, `quantity`, `valor_id`, `account_id`, `total_price`, `net_price` FROM `portfolio_entry` ";
std::string Portfolio_entry::insert_statement = "INSERT INTO `portfolio_entry` (`quantity`, `valor_id`, `account_id`, `total_price`, `net_price`) VALUES (?, ?, ?, ?, ?)";
std::string Portfolio_entry::update_statement = "UPDATE `portfolio_entry` set `quantity` = ?, `valor_id` = ?, `account_id` = ?, `total_price` = ?, `net_price` = ? WHERE id = ?";

Portfolio_entry::Portfolio_entry()
{ }

Portfolio_entry::Portfolio_entry(const sql::ResultSet& rs) : Portfolio_entry()
{
    id = rs.getInt("id");
    quantity = rs.getInt("quantity");
    valor_id = rs.getInt("valor_id");
    account_id = rs.getInt("account_id");
    total_price = rs.getInt("total_price");
    net_price = rs.getInt("net_price");
}

bool Portfolio_entry::save(std::shared_ptr<DbConnection> conn)
{
    if (!is_dirty)
        return true;

    std::shared_ptr<sql::PreparedStatement> prepStmt = nullptr;
    if (id == 0)
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(insert_statement));
    else
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(update_statement));
    prepStmt->setInt(1, quantity);
    prepStmt->setInt(2, valor_id);
    prepStmt->setInt(3, account_id);
    prepStmt->setInt(4, total_price);
    prepStmt->setInt(5, net_price);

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

bool Portfolio_entry::remove(std::shared_ptr<DbConnection> conn)
{
    std::string sql = "DELETE FROM `portfolio_entry` WHERE id = " + std::to_string(id);
    std::shared_ptr<sql::Statement> stmt(conn->createStatement());
    if (!stmt->execute(sql))
        return stmt->getUpdateCount() == 1;
    return false;
}

std::vector<std::shared_ptr<Portfolio_entry> > Portfolio_entry::select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::vector<std::shared_ptr<Portfolio_entry> > retVal;
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    while(rs->next())
        retVal.emplace_back( std::make_shared<Portfolio_entry>( *rs ));
    return retVal;
}

std::shared_ptr<Portfolio_entry> Portfolio_entry::select_one(uint64_t key, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + std::string("WHERE id = ") + std::to_string(key);
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Portfolio_entry>(*rs);
    return nullptr;
}

std::shared_ptr<Portfolio_entry> Portfolio_entry::select_one(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Portfolio_entry>(*rs);
    return nullptr;
}

