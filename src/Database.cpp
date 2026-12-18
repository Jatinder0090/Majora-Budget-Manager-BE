
#include "Database.h"
#include <iostream>
#include <sstream>
#include <stdexcept>

Database::Database() {

    environment = SQL_NULL_HENV;
    connection = SQL_NULL_HDBC;

}

bool Database::connect() {

    // 1. Create ODBC environment
    SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &environment);

    // 2. Set ODBC version
    SQLSetEnvAttr(
        environment,
        SQL_ATTR_ODBC_VERSION,
        (SQLPOINTER)SQL_OV_ODBC3,
        0
    );

    // 3. Create database connection handle
    SQLAllocHandle(
        SQL_HANDLE_DBC,
        environment,
        &connection
    );

    // 4. Connection string
    SQLCHAR connectionString[] =
        "Driver={ODBC Driver 18 for SQL Server};"
        "Server=localhost;"
        "Database=expense_tracker;"
        "Trusted_Connection=yes;"
        "Encrypt=yes;"
        "TrustServerCertificate=yes;";

    // 5. Connect to SQL Server
    SQLRETURN result = SQLDriverConnectA(
        connection,
        NULL,
        connectionString,
        SQL_NTS,
        NULL,
        0,
        NULL,
        SQL_DRIVER_NOPROMPT
    );

    if (SQL_SUCCEEDED(result)) {

        std::cout << "Connected to SQL Server successfully!"
            << std::endl;

        return true;
    }

    std::cout << "Database connection failed!" << std::endl;

    return false;
}

void Database::disconnect() {

    if (connection != SQL_NULL_HDBC) {
        SQLDisconnect(connection);
        SQLFreeHandle(SQL_HANDLE_DBC, connection);
        connection = SQL_NULL_HDBC;
    }

    if (environment != SQL_NULL_HENV) {
        SQLFreeHandle(SQL_HANDLE_ENV, environment);
        environment = SQL_NULL_HENV;
    }
}
SQLHDBC Database::getConnection() const {

    return connection;

}

std::unique_lock<std::mutex> Database::lockConnection() const
{
    return std::unique_lock<std::mutex>(connectionMutex);
}

void Database::checkOdbcResult(
    SQLRETURN result,
    SQLSMALLINT handleType,
    SQLHANDLE handle,
    const std::string& operation) const
{
    if (SQL_SUCCEEDED(result))
        return;

    std::ostringstream message;
    message << operation << " failed";

    for (SQLSMALLINT record = 1; record <= 8; ++record)
    {
        SQLCHAR state[6] = {};
        SQLINTEGER nativeError = 0;
        SQLCHAR detail[1024] = {};
        SQLSMALLINT detailLength = 0;

        SQLRETURN diagnosticResult = SQLGetDiagRecA(
            handleType,
            handle,
            record,
            state,
            &nativeError,
            detail,
            static_cast<SQLSMALLINT>(sizeof(detail)),
            &detailLength
        );

        if (diagnosticResult == SQL_NO_DATA)
            break;
        if (!SQL_SUCCEEDED(diagnosticResult))
            continue;

        message << " [" << reinterpret_cast<const char*>(state)
            << " / " << nativeError << "] "
            << reinterpret_cast<const char*>(detail);
    }

    throw std::runtime_error(message.str());
}

Database::Statement::Statement(
    const Database& database,
    SQLHDBC connection)
    : handle(SQL_NULL_HSTMT)
{
    if (connection == SQL_NULL_HDBC)
        throw std::runtime_error("Database connection is unavailable.");

    SQLRETURN result = SQLAllocHandle(
        SQL_HANDLE_STMT,
        connection,
        &handle
    );
    if (!SQL_SUCCEEDED(result) && handle != SQL_NULL_HSTMT)
    {
        SQLFreeHandle(SQL_HANDLE_STMT, handle);
        handle = SQL_NULL_HSTMT;
    }
    database.checkOdbcResult(
        result,
        SQL_HANDLE_DBC,
        connection,
        "Allocating database statement"
    );
}

Database::Statement::~Statement()
{
    if (handle != SQL_NULL_HSTMT)
        SQLFreeHandle(SQL_HANDLE_STMT, handle);
}

SQLHSTMT Database::Statement::get() const
{
    return handle;
}

Database::~Database() {

    disconnect();

}

