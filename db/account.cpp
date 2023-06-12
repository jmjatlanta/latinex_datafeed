#include "account.h"
#include <cppconn/prepared_statement.h>

std::string Account::select_statement = "SELECT `id`, `desc`, `inversionista_id` FROM account ";
std::string Account::insert_statement = "INSERT INTO account (`desc`, `inversionista_id`) VALUES (?, ?)";
std::string Account::update_statement = "UPDATE account set desc = ?, inversionista_id = ? WHERE id = ?";

Account::Account()
{ }

Account::Account(const sql::ResultSet& rs) : Account()
{
    id = rs.getInt("id");
    desc = rs.getString("desc");
    inversionista_id = rs.getInt("inversionista_id");
}

bool Account::save(std::shared_ptr<DbConnection> conn)
{
    if (!is_dirty)
        return true;

    std::shared_ptr<sql::PreparedStatement> prepStmt = nullptr;
    try
    {
        if (id == 0)
            prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(insert_statement));
        else
            prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(update_statement));
        prepStmt->setString(1, desc);
        prepStmt->setInt(2, inversionista_id);

        if (id != 0)
             prepStmt->setInt(3, id);
        is_dirty = false;
        if (id == 0)
        {
            std::shared_ptr<sql::Statement> ids(conn->createStatement());
            std::shared_ptr<sql::ResultSet> rs(ids->executeQuery("SELECT LAST_INSERT_ID()"));
            if (rs->next())
                this->id = rs->getInt(1);
        }
    } catch (const sql::SQLException& e) {
        return false;
    }
    return true;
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

