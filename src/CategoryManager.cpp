
#include "CategoryManager.h"
#include "Database.h"

#include <sql.h>
#include <sqlext.h>

#include <stdexcept>

CategoryManager::CategoryManager(Database& db)
{
    database = &db;
}

// Get all categories from SQL Server
std::vector<Category> CategoryManager::getCategoriesFromDatabase() const
{
    std::vector<Category> categories;

    auto connectionLock = database->lockConnection();
    SQLHSTMT statement = SQL_NULL_HSTMT;
    SQLHDBC connection = database->getConnection();

    if (connection == SQL_NULL_HDBC)
        throw std::runtime_error("Category database connection is unavailable.");

    Database::Statement statementGuard(*database, connection);
    statement = statementGuard.get();

    const char* query =
        "SELECT id, name, color, tint, text_color FROM dbo.categories";

    database->checkOdbcResult(
        SQLExecDirectA(statement, (SQLCHAR*)query, SQL_NTS),
        SQL_HANDLE_STMT,
        statement,
        "Executing categories query"
    );

    while (true)
    {
        SQLRETURN fetchResult = SQLFetch(statement);
        if (fetchResult == SQL_NO_DATA)
            break;
        database->checkOdbcResult(
            fetchResult, SQL_HANDLE_STMT, statement,
            "Fetching categories"
        );

        Category category{};

        database->checkOdbcResult(
            SQLGetData(statement, 1, SQL_C_SLONG,
                &category.id, sizeof(category.id), nullptr),
            SQL_HANDLE_STMT,
            statement,
            "Reading category ID"
        );

        char name[256] = {};
        char color[100] = {};
        char tint[100] = {};
        char textColor[100] = {};

        database->checkOdbcResult(
            SQLGetData(statement, 2, SQL_C_CHAR, name, sizeof(name), nullptr),
            SQL_HANDLE_STMT,
            statement,
            "Reading category name"
        );
        database->checkOdbcResult(
            SQLGetData(statement, 3, SQL_C_CHAR, color, sizeof(color), nullptr),
            SQL_HANDLE_STMT,
            statement,
            "Reading category color"
        );
        database->checkOdbcResult(
            SQLGetData(statement, 4, SQL_C_CHAR, tint, sizeof(tint), nullptr),
            SQL_HANDLE_STMT,
            statement,
            "Reading category tint"
        );
        database->checkOdbcResult(
            SQLGetData(statement, 5, SQL_C_CHAR, textColor, sizeof(textColor), nullptr),
            SQL_HANDLE_STMT,
            statement,
            "Reading category text color"
        );

        category.name = name;
        category.color = color;
        category.tint = tint;
        category.text_color = textColor;
        categories.push_back(category);
    }

    return categories;
}

// Add a category to SQL Server
bool CategoryManager::addCategoryToDatabase(const Category& category)
{
    SQLHSTMT statement = SQL_NULL_HSTMT;
    auto connectionLock = database->lockConnection();
    SQLHDBC connection = database->getConnection();

    if (connection == SQL_NULL_HDBC)
        return false;

    Database::Statement statementGuard(*database, connection);
    statement = statementGuard.get();

    const char* query =
        "INSERT INTO dbo.categories (name, color, tint, text_color) "
        "VALUES (?, ?, ?, ?)";

    if (SQLPrepareA(statement, (SQLCHAR*)query, SQL_NTS) != SQL_SUCCESS)
    {
        return false;
    }

    SQLLEN nameLength = SQL_NTS;
    SQLLEN colorLength = SQL_NTS;
    SQLLEN tintLength = SQL_NTS;
    SQLLEN textColorLength = SQL_NTS;

    bool parametersBound =
        SQLBindParameter(statement, 1, SQL_PARAM_INPUT, SQL_C_CHAR,
            SQL_VARCHAR, 255, 0, (SQLPOINTER)category.name.c_str(),
            0, &nameLength) == SQL_SUCCESS
        &&
        SQLBindParameter(statement, 2, SQL_PARAM_INPUT, SQL_C_CHAR,
            SQL_VARCHAR, 100, 0, (SQLPOINTER)category.color.c_str(),
            0, &colorLength) == SQL_SUCCESS
        &&
        SQLBindParameter(statement, 3, SQL_PARAM_INPUT, SQL_C_CHAR,
            SQL_VARCHAR, 100, 0, (SQLPOINTER)category.tint.c_str(),
            0, &tintLength) == SQL_SUCCESS
        &&
        SQLBindParameter(statement, 4, SQL_PARAM_INPUT, SQL_C_CHAR,
            SQL_VARCHAR, 100, 0, (SQLPOINTER)category.text_color.c_str(),
            0, &textColorLength) == SQL_SUCCESS;

    if (!parametersBound)
    {
        return false;
    }

    bool success = SQL_SUCCEEDED(SQLExecute(statement));

    return success;
}
