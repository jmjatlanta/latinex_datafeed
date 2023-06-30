#include "bar.h"
#include <cppconn/prepared_statement.h>

std::string Bar::select_statement = "SELECT `id`, `start`, `open`, `high`, `low`, `close`, `volume`, `valor_id`, `bar_length_id` FROM `bar` ";
std::string Bar::insert_statement = "INSERT INTO `bar` (`start`, `open`, `high`, `low`, `close`, `volume`, `valor_id`, `bar_length_id`) VALUES (?, ?, ?, ?, ?, ?, ?, ?)";
std::string Bar::update_statement = "UPDATE `bar` set `start` = ?, `open` = ?, `high` = ?, `low` = ?, `close` = ?, `volume` = ?, `valor_id` = ?, `bar_length_id` = ? WHERE id = ?";

Bar::Bar()
{ }

Bar::Bar(const sql::ResultSet& rs) : Bar()
{
    id = rs.getInt("id");
    start = rs.getString("start");
    open = rs.getDouble("open");
    high = rs.getDouble("high");
    low = rs.getDouble("low");
    close = rs.getDouble("close");
    volume = rs.getInt("volume");
    valor_id = rs.getInt("valor_id");
    bar_length_id = rs.getInt("bar_length_id");
}

bool Bar::save(std::shared_ptr<DbConnection> conn)
{
    if (!is_dirty)
        return true;

    std::shared_ptr<sql::PreparedStatement> prepStmt = nullptr;
    if (id == 0)
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(insert_statement));
    else
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(update_statement));
    prepStmt->setString(1, start);
    prepStmt->setDouble(2, open);
    prepStmt->setDouble(3, high);
    prepStmt->setDouble(4, low);
    prepStmt->setDouble(5, close);
    prepStmt->setInt(6, volume);
    prepStmt->setInt(7, valor_id);
    prepStmt->setInt(8, bar_length_id);

    if (id != 0)
         prepStmt->setInt(9, id);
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

bool Bar::remove(std::shared_ptr<DbConnection> conn)
{
    std::string sql = "DELETE FROM `bar` WHERE id = " + std::to_string(id);
    std::shared_ptr<sql::Statement> stmt(conn->createStatement());
    if (!stmt->execute(sql))
        return stmt->getUpdateCount() == 1;
    return false;
}

std::vector<std::shared_ptr<Bar> > Bar::select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::vector<std::shared_ptr<Bar> > retVal;
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    while(rs->next())
        retVal.emplace_back( std::make_shared<Bar>( *rs ));
    return retVal;
}

std::shared_ptr<Bar> Bar::select_one(uint64_t key, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + std::string("WHERE id = ") + std::to_string(key);
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Bar>(*rs);
    return nullptr;
}

std::shared_ptr<Bar> Bar::select_one(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Bar>(*rs);
    return nullptr;
}

