
#include "Database.h"
#include <iostream>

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

Database::~Database() {

    disconnect();

}

