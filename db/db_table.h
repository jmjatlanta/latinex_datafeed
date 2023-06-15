#pragma once
#include <cppconn/prepared_statement.h>
#include <cppconn/connection.h>
#include <memory>

class DbTable
{

    public:
    static std::string epoch_to_string(time_t time)
    {
        tm* timeResult = gmtime(&time);
        char strResult[100];
        strftime(&strResult[0], 99, "%F %T", timeResult);
        return std::string(strResult);
    }

    protected:

    template<class T>
    bool set_value(T& out, const T& in)
    {
        if (in == out)
            return false;
        out = in;
        is_dirty = true;
        return true;
    }

    bool Save(std::shared_ptr<sql::PreparedStatement> prepStmt) 
    {
	    bool retVal = prepStmt->execute();
	    prepStmt->getConnection()->commit();
	    if (retVal)
	    	is_dirty = false;
	    return retVal;
    }

    bool is_dirty = false;
};
