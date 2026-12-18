#ifndef DATABASE_H
#define DATABASE_H

#include <Windows.h>
#include <sql.h>
#include <sqlext.h>
#include <mutex>
#include <string>

class Database {

private:
    SQLHENV environment;
    SQLHDBC connection;
    mutable std::mutex connectionMutex;

public:
    class Statement
    {
    private:
        SQLHSTMT handle;

    public:
        Statement(const Database& database, SQLHDBC connection);
        ~Statement();

        Statement(const Statement&) = delete;
        Statement& operator=(const Statement&) = delete;

        SQLHSTMT get() const;
    };

    Database();
    ~Database();

    bool connect();
    void disconnect();
    SQLHDBC getConnection() const;
    std::unique_lock<std::mutex> lockConnection() const;
    void checkOdbcResult(
        SQLRETURN result,
        SQLSMALLINT handleType,
        SQLHANDLE handle,
        const std::string& operation
    ) const;

};

#endif