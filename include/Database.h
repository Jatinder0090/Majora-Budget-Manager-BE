#ifndef DATABASE_H
#define DATABASE_H

#include <Windows.h>
#include <sql.h>
#include <sqlext.h>

class Database {

private:
    SQLHENV environment;
    SQLHDBC connection;

public:
    Database();
    ~Database();

    bool connect();
    void disconnect();
    SQLHDBC getConnection() const;

};

#endif