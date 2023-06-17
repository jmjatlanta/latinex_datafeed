#include "representante.h"
#include <cppconn/prepared_statement.h>

std::string Representante::select_statement = "SELECT `id`, `nombre`, `telefono`, `fax`, `correo_electronico`, `tipo`, `miembro_id` FROM `representante` ";
std::string Representante::insert_statement = "INSERT INTO `representante` (`nombre`, `telefono`, `fax`, `correo_electronico`, `tipo`, `miembro_id`) VALUES (?, ?, ?, ?, ?, ?)";
std::string Representante::update_statement = "UPDATE `representante` set nombre = ?, telefono = ?, fax = ?, correo_electronico = ?, tipo = ?, miembro_id = ? WHERE id = ?";

Representante::Representante()
{ }

Representante::Representante(const sql::ResultSet& rs) : Representante()
{
    id = rs.getInt("id");
    nombre = rs.getString("nombre");
    telefono = rs.getString("telefono");
    fax = rs.getString("fax");
    correo_electronico = rs.getString("correo_electronico");
    tipo = rs.getString("tipo");
    miembro_id = rs.getInt("miembro_id");
}

bool Representante::save(std::shared_ptr<DbConnection> conn)
{
    if (!is_dirty)
        return true;

    std::shared_ptr<sql::PreparedStatement> prepStmt = nullptr;
    if (id == 0)
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(insert_statement));
    else
        prepStmt = std::shared_ptr<sql::PreparedStatement>(conn->prepareStatement(update_statement));
    prepStmt->setString(1, nombre);
    prepStmt->setString(2, telefono);
    prepStmt->setString(3, fax);
    prepStmt->setString(4, correo_electronico);
    prepStmt->setString(5, tipo);
    prepStmt->setInt(6, miembro_id);

    if (id != 0)
         prepStmt->setInt(7, id);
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

std::vector<std::shared_ptr<Representante> > Representante::select_multiple(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::vector<std::shared_ptr<Representante> > retVal;
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    while(rs->next())
        retVal.emplace_back( std::make_shared<Representante>( *rs ));
    return retVal;
}

std::shared_ptr<Representante> Representante::select_one(uint64_t key, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + std::string("WHERE id = ") + std::to_string(key);
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Representante>(*rs);
    return nullptr;
}

std::shared_ptr<Representante> Representante::select_one(const std::string& where, std::shared_ptr<DbConnection> conn)
{
    std::string sql = select_statement + where;
    std::shared_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(sql));
    std::shared_ptr<sql::ResultSet> rs(stmt->executeQuery());
    if (rs->next())
        return std::make_shared<Representante>(*rs);
    return nullptr;
}

