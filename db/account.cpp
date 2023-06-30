#include "account.h"
#include <cppconn/prepared_statement.h>

std::string Account::select_statement = "SELECT `id`, `desc`, `balance`, `available_balance`, `inversionista_id` FROM `account` ";
std::string Account::insert_statement = "INSERT INTO `account` (`desc`, `balance`, `available_balance`, `inversionista_id`) VALUES (?, ?, ?, ?)";
std::string Account::update_statement = "UPDATE `account` set `desc` = ?, `balance` = ?, `available_balance` = ?, `inversionista_id` = ? WHERE id = ?";

Account::Account()
{ }

Account::Account(const sql::ResultSet& rs) : Account()
{
    id = rs.getInt("id");
    desc = rs.getString("desc");
    balance = rs.getInt("balance");
    available_balance = rs.getInt("available_balance");
    inversionista_id = rs.getInt("inversionista_id");
}

bool Account::save(std::shared_ptr<DbConnection> conn)
{
    if (!is_dirty)
        return true;

    std::shared_ptr<sql::PreparedStatement> prepStmt = nullptr;
    if (id == 0)
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(insert_statement));
    else
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(update_statement));
    prepStmt->setString(1, desc);
    prepStmt->setInt(2, balance);
    prepStmt->setInt(3, available_balance);
    prepStmt->setInt(4, inversionista_id);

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

bool Account::remove(std::shared_ptr<DbConnection> conn)
{
    std::string sql = "DELETE FROM `account` WHERE id = " + std::to_string(id);
    std::shared_ptr<sql::Statement> stmt(conn->createStatement());
    if (!stmt->execute(sql))
        return stmt->getUpdateCount() == 1;
    return false;
}

std::vector<std::shared_ptr<Account> > Account::select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::vector<std::shared_ptr<Account> > retVal;
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    while(rs->next())
        retVal.emplace_back( std::make_shared<Account>( *rs ));
    return retVal;
}

std::shared_ptr<Account> Account::select_one(uint64_t key, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + std::string("WHERE id = ") + std::to_string(key);
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Account>(*rs);
    return nullptr;
}

std::shared_ptr<Account> Account::select_one(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Account>(*rs);
    return nullptr;
}

