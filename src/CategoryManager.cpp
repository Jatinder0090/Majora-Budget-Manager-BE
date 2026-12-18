
#include "CategoryManager.h"
#include "Database.h"

#include <sql.h>
#include <sqlext.h>

CategoryManager::CategoryManager(Database& db)
{
    database = &db;
}

// Get all categories from SQL Server
std::vector<Category> CategoryManager::getCategoriesFromDatabase() const
{
    std::vector<Category> categories;

    SQLHSTMT statement = SQL_NULL_HSTMT;
    SQLHDBC connection = database->getConnection();

    if (connection == SQL_NULL_HDBC)
        return categories;

    if (SQLAllocHandle(SQL_HANDLE_STMT, connection, &statement) != SQL_SUCCESS)
        return categories;

    const char* query =
        "SELECT id, name, color, tint, text_color FROM dbo.categories";

    if (SQLExecDirectA(statement, (SQLCHAR*)query, SQL_NTS) == SQL_SUCCESS)
    {
        while (SQLFetch(statement) == SQL_SUCCESS)
        {
            Category category{};

            SQLGetData(statement, 1, SQL_C_SLONG,
                &category.id, sizeof(category.id), nullptr);

            char name[256] = {};
            char color[100] = {};
            char tint[100] = {};
            char textColor[100] = {};

            SQLGetData(statement, 2, SQL_C_CHAR, name, sizeof(name), nullptr);
            SQLGetData(statement, 3, SQL_C_CHAR, color, sizeof(color), nullptr);
            SQLGetData(statement, 4, SQL_C_CHAR, tint, sizeof(tint), nullptr);
            SQLGetData(statement, 5, SQL_C_CHAR, textColor, sizeof(textColor), nullptr);

            category.name = name;
            category.color = color;
            category.tint = tint;
            category.text_color = textColor;

            categories.push_back(category);
        }
    }

    SQLFreeHandle(SQL_HANDLE_STMT, statement);

    return categories;
}

// Add a category to SQL Server
bool CategoryManager::addCategoryToDatabase(const Category& category)
{
    SQLHSTMT statement = SQL_NULL_HSTMT;
    SQLHDBC connection = database->getConnection();

    if (connection == SQL_NULL_HDBC)
        return false;

    if (SQLAllocHandle(SQL_HANDLE_STMT, connection, &statement) != SQL_SUCCESS)
        return false;

    const char* query =
        "INSERT INTO dbo.categories (name, color, tint, text_color) "
        "VALUES (?, ?, ?, ?)";

    if (SQLPrepareA(statement, (SQLCHAR*)query, SQL_NTS) != SQL_SUCCESS)
    {
        SQLFreeHandle(SQL_HANDLE_STMT, statement);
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
        SQLFreeHandle(SQL_HANDLE_STMT, statement);
        return false;
    }

    bool success = SQLExecute(statement) == SQL_SUCCESS;

    SQLFreeHandle(SQL_HANDLE_STMT, statement);

    return success;
}
