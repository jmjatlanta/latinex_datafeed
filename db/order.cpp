#include "order.h"
#include <cppconn/prepared_statement.h>

std::string Order::select_statement = "SELECT `id`, `cl_ord_id`, `quantity`, `type`, `tif`, `remaining_qty`, `limit_price`, `stop_price`, `valor_id`, `account_id`, `side`, `order_status_id`, `average_price` FROM `order` ";
std::string Order::insert_statement = "INSERT INTO `order` (`cl_ord_id`, `quantity`, `type`, `tif`, `remaining_qty`, `limit_price`, `stop_price`, `valor_id`, `account_id`, `side`, `order_status_id`, `average_price`) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)";
std::string Order::update_statement = "UPDATE `order` set `cl_ord_id` = ?, `quantity` = ?, `type` = ?, `tif` = ?, `remaining_qty` = ?, `limit_price` = ?, `stop_price` = ?, `valor_id` = ?, `account_id` = ?, `side` = ?, `order_status_id` = ?, `average_price` = ? WHERE id = ?";

Order::Order()
{ }

Order::Order(const sql::ResultSet& rs) : Order()
{
    id = rs.getInt("id");
    cl_ord_id = rs.getString("cl_ord_id");
    quantity = rs.getInt("quantity");
    type = rs.getString("type");
    tif = rs.getString("tif");
    remaining_qty = rs.getInt("remaining_qty");
    limit_price = rs.getInt("limit_price");
    stop_price = rs.getInt("stop_price");
    valor_id = rs.getInt("valor_id");
    account_id = rs.getInt("account_id");
    side = rs.getString("side");
    order_status_id = rs.getInt("order_status_id");
    average_price = rs.getInt("average_price");
}

bool Order::save(std::shared_ptr<DbConnection> conn)
{
    if (!is_dirty)
        return true;

    std::shared_ptr<sql::PreparedStatement> prepStmt = nullptr;
    if (id == 0)
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(insert_statement));
    else
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(update_statement));
    prepStmt->setString(1, cl_ord_id);
    prepStmt->setInt(2, quantity);
    prepStmt->setString(3, type);
    prepStmt->setString(4, tif);
    prepStmt->setInt(5, remaining_qty);
    prepStmt->setInt(6, limit_price);
    prepStmt->setInt(7, stop_price);
    prepStmt->setInt(8, valor_id);
    prepStmt->setInt(9, account_id);
    prepStmt->setString(10, side);
    prepStmt->setInt(11, order_status_id);
    prepStmt->setInt(12, average_price);

    if (id != 0)
         prepStmt->setInt(13, id);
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

bool Order::remove(std::shared_ptr<DbConnection> conn)
{
    std::string sql = "DELETE FROM `order` WHERE id = " + std::to_string(id);
    std::shared_ptr<sql::Statement> stmt(conn->createStatement());
    if (!stmt->execute(sql))
        return stmt->getUpdateCount() == 1;
    return false;
}

std::vector<std::shared_ptr<Order> > Order::select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::vector<std::shared_ptr<Order> > retVal;
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    while(rs->next())
        retVal.emplace_back( std::make_shared<Order>( *rs ));
    return retVal;
}

std::shared_ptr<Order> Order::select_one(uint64_t key, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + std::string("WHERE id = ") + std::to_string(key);
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Order>(*rs);
    return nullptr;
}

std::shared_ptr<Order> Order::select_one(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Order>(*rs);
    return nullptr;
}

