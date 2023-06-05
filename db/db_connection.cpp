/*
 * DBConnection.cpp
 *
 *  Created on: Sep 11, 2017
 *      Author: JohnJones
 */

#include <cppconn/driver.h>
#include <cppconn/exception.h>
#include "db_connection.h"

DbConnection::DbConnection(const std::string &url, const std::string &userName, 
        const std::string &password, const std::string &schema)
      : url(url), user(userName), password(password), schema(schema)
{
   if (!attemptConnect(false))
      throw sql::SQLException("Unable to connect to database");
}

DbConnection::~DbConnection() {
	delete conn;
}

std::shared_ptr<DbConnection> DbConnection::GetDbConnection()
{
    // TODO: Get from pool
    return std::make_shared<DbConnection>("localhost", "latinex", "asdfjiklj;lkj", "latinex");
}

bool DbConnection::attemptConnect(bool reconnect)
{
	try {
		driver = get_driver_instance();
		conn = driver->connect(url, user, password);
		conn->setSchema(schema);
        return true;
	} catch (sql::SQLException &e) {
		conn = nullptr;
	}
   return false;
}

sql::PreparedStatement* DbConnection::prepareStatement(const std::string& in)
{
    return conn->prepareStatement(in);
}

sql::Statement* DbConnection::createStatement()
{
    return conn->createStatement();
}

