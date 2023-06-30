#include "bar_length.h"
#include <cppconn/prepared_statement.h>

std::string Bar_length::select_statement = "SELECT `id`, `nombre`, `breve` FROM `bar_length` ";
std::string Bar_length::insert_statement = "INSERT INTO `bar_length` (`nombre`, `breve`) VALUES (?, ?)";
std::string Bar_length::update_statement = "UPDATE `bar_length` set `nombre` = ?, `breve` = ? WHERE id = ?";

Bar_length::Bar_length()
{ }

Bar_length::Bar_length(const sql::ResultSet& rs) : Bar_length()
{
    id = rs.getInt("id");
    nombre = rs.getString("nombre");
    breve = rs.getString("breve");
}

bool Bar_length::save(std::shared_ptr<DbConnection> conn)
{
    if (!is_dirty)
        return true;

    std::shared_ptr<sql::PreparedStatement> prepStmt = nullptr;
    if (id == 0)
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(insert_statement));
    else
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(update_statement));
    prepStmt->setString(1, nombre);
    prepStmt->setString(2, breve);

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

bool Bar_length::remove(std::shared_ptr<DbConnection> conn)
{
    std::string sql = "DELETE FROM `bar_length` WHERE id = " + std::to_string(id);
    std::shared_ptr<sql::Statement> stmt(conn->createStatement());
    if (!stmt->execute(sql))
        return stmt->getUpdateCount() == 1;
    return false;
}

std::vector<std::shared_ptr<Bar_length> > Bar_length::select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::vector<std::shared_ptr<Bar_length> > retVal;
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    while(rs->next())
        retVal.emplace_back( std::make_shared<Bar_length>( *rs ));
    return retVal;
}

std::shared_ptr<Bar_length> Bar_length::select_one(uint64_t key, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + std::string("WHERE id = ") + std::to_string(key);
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Bar_length>(*rs);
    return nullptr;
}

std::shared_ptr<Bar_length> Bar_length::select_one(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Bar_length>(*rs);
    return nullptr;
}

