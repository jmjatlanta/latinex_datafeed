#pragma once

/*
 * DBConnection.h
 *
 *  Created on: Sep 11, 2017
 *      Author: JohnJones
 */

#include "mysql_connection.h"
#include <cppconn/driver.h>

class DbConnection {
public:
    static std::shared_ptr<DbConnection> GetDbConnection();

	DbConnection(const std::string &url, const std::string &user, const std::string &password, 
            const std::string &schema);
	virtual ~DbConnection();

	sql::Connection* getConnection() { return conn; }

    sql::PreparedStatement* prepareStatement(const std::string& in);
    sql::Statement* createStatement();

	bool isConnected() { return conn != nullptr; }

   /***
    * used by constructor to do the actual connection. Called by others to reset
    * the connection if the original goes bad
    * @param reconnect true if we're attempting to reset a connection
    * @returns true on success
    */
   bool attemptConnect(bool reconnect = true);

private:
	sql::Driver *driver;
	sql::Connection *conn;
    std::string url;
    std::string user;
    std::string password;
    std::string schema;
};
