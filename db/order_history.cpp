#include "order_history.h"
#include <cppconn/prepared_statement.h>

std::string Order_history::select_statement = "SELECT `id`, `order_id`, `date`, `order_status_id` FROM `order_history` ";
std::string Order_history::insert_statement = "INSERT INTO `order_history` (`order_id`, `date`, `order_status_id`) VALUES (?, ?, ?)";
std::string Order_history::update_statement = "UPDATE `order_history` set `order_id` = ?, `date` = ?, `order_status_id` = ? WHERE id = ?";

Order_history::Order_history()
{ }

Order_history::Order_history(const sql::ResultSet& rs) : Order_history()
{
    id = rs.getInt("id");
    order_id = rs.getInt("order_id");
    date = rs.getString("date");
    order_status_id = rs.getInt("order_status_id");
}

bool Order_history::save(std::shared_ptr<DbConnection> conn)
{
    if (!is_dirty)
        return true;

    std::shared_ptr<sql::PreparedStatement> prepStmt = nullptr;
    if (id == 0)
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(insert_statement));
    else
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(update_statement));
    prepStmt->setInt(1, order_id);
    prepStmt->setString(2, date);
    prepStmt->setInt(3, order_status_id);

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

bool Order_history::remove(std::shared_ptr<DbConnection> conn)
{
    std::string sql = "DELETE FROM `order_history` WHERE id = " + std::to_string(id);
    std::shared_ptr<sql::Statement> stmt(conn->createStatement());
    if (!stmt->execute(sql))
        return stmt->getUpdateCount() == 1;
    return false;
}

std::vector<std::shared_ptr<Order_history> > Order_history::select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::vector<std::shared_ptr<Order_history> > retVal;
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    while(rs->next())
        retVal.emplace_back( std::make_shared<Order_history>( *rs ));
    return retVal;
}

std::shared_ptr<Order_history> Order_history::select_one(uint64_t key, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + std::string("WHERE id = ") + std::to_string(key);
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Order_history>(*rs);
    return nullptr;
}

std::shared_ptr<Order_history> Order_history::select_one(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Order_history>(*rs);
    return nullptr;
}

