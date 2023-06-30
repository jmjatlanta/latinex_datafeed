#include "order_status.h"
#include <cppconn/prepared_statement.h>

std::string Order_status::select_statement = "SELECT `id`, `fix_id`, `description` FROM `order_status` ";
std::string Order_status::insert_statement = "INSERT INTO `order_status` (`fix_id`, `description`) VALUES (?, ?)";
std::string Order_status::update_statement = "UPDATE `order_status` set `fix_id` = ?, `description` = ? WHERE id = ?";

Order_status::Order_status()
{ }

Order_status::Order_status(const sql::ResultSet& rs) : Order_status()
{
    id = rs.getInt("id");
    fix_id = rs.getString("fix_id");
    description = rs.getString("description");
}

bool Order_status::save(std::shared_ptr<DbConnection> conn)
{
    if (!is_dirty)
        return true;

    std::shared_ptr<sql::PreparedStatement> prepStmt = nullptr;
    if (id == 0)
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(insert_statement));
    else
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(update_statement));
    prepStmt->setString(1, fix_id);
    prepStmt->setString(2, description);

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

bool Order_status::remove(std::shared_ptr<DbConnection> conn)
{
    std::string sql = "DELETE FROM `order_status` WHERE id = " + std::to_string(id);
    std::shared_ptr<sql::Statement> stmt(conn->createStatement());
    if (!stmt->execute(sql))
        return stmt->getUpdateCount() == 1;
    return false;
}

std::vector<std::shared_ptr<Order_status> > Order_status::select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::vector<std::shared_ptr<Order_status> > retVal;
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    while(rs->next())
        retVal.emplace_back( std::make_shared<Order_status>( *rs ));
    return retVal;
}

std::shared_ptr<Order_status> Order_status::select_one(uint64_t key, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + std::string("WHERE id = ") + std::to_string(key);
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Order_status>(*rs);
    return nullptr;
}

std::shared_ptr<Order_status> Order_status::select_one(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Order_status>(*rs);
    return nullptr;
}

