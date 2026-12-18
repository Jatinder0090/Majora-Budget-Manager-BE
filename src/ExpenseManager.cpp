
#include "ExpenseManager.h"
#include "Database.h"

#include <sql.h>
#include <sqlext.h>

#include <cstdio>
#include <string>
#include <stdexcept>

namespace
{
    bool isSuccess(SQLRETURN result)
    {
        return result == SQL_SUCCESS ||
            result == SQL_SUCCESS_WITH_INFO;
    }

    bool parseDate(const std::string& date, SQL_DATE_STRUCT& sqlDate)
    {
        int year, month, day;

        if (std::sscanf(date.c_str(), "%d-%d-%d",
            &year, &month, &day) != 3)
        {
            return false;
        }

        if (year < 1 || month < 1 || month > 12 ||
            day < 1 || day > 31)
        {
            return false;
        }

        sqlDate.year = static_cast<SQLSMALLINT>(year);
        sqlDate.month = static_cast<SQLUSMALLINT>(month);
        sqlDate.day = static_cast<SQLUSMALLINT>(day);

        return true;
    }
}

// ==========================================
// CONSTRUCTOR
// ==========================================

ExpenseManager::ExpenseManager(Database& db)
{
    database = &db;
}

// ==========================================
// 1. GET ALL EXPENSES
// ==========================================

std::vector<DatabaseExpense>
ExpenseManager::getExpensesFromDatabase() const
{
    std::vector<DatabaseExpense> expenses;

    if (database == nullptr)
        throw std::runtime_error("Expense database is unavailable.");

    auto connectionLock = database->lockConnection();
    SQLHDBC connection = database->getConnection();

    if (connection == SQL_NULL_HDBC)
        throw std::runtime_error("Expense database connection is unavailable.");
    Database::Statement statement(*database, connection);
    SQLHSTMT statementHandle = statement.get();

    const char* query =
        "SELECT "
        "e.id, "
        "e.description, "
        "e.amount, "
        "e.category_id, "
        "c.name AS category_name, "
        "CONVERT(varchar(10), e.[date], 23) AS expense_date "
        "FROM dbo.transactions e "
        "INNER JOIN dbo.categories c "
        "ON e.category_id = c.id "
        "ORDER BY e.[date] DESC";

    SQLRETURN result = SQLExecDirectA(
        statementHandle,
        (SQLCHAR*)query,
        SQL_NTS
    );
    database->checkOdbcResult(
        result, SQL_HANDLE_STMT, statementHandle,
        "Executing expense query"
    );

    while (true)
    {
        result = SQLFetch(statementHandle);
        if (result == SQL_NO_DATA)
            break;
        database->checkOdbcResult(
            result, SQL_HANDLE_STMT, statementHandle,
            "Fetching expenses"
        );

        DatabaseExpense expense{};

        // ID
        database->checkOdbcResult(
            SQLGetData(
                statementHandle, 1, SQL_C_SLONG,
                &expense.id, sizeof(expense.id), nullptr
            ),
            SQL_HANDLE_STMT,
            statementHandle,
            "Reading expense ID"
        );

        // Description
        char description[256] = {};

        database->checkOdbcResult(
            SQLGetData(
                statementHandle, 2, SQL_C_CHAR,
                description, sizeof(description), nullptr
            ),
            SQL_HANDLE_STMT,
            statementHandle,
            "Reading expense description"
        );
        expense.description = description;

        // Amount
        database->checkOdbcResult(
            SQLGetData(
                statementHandle, 3, SQL_C_DOUBLE,
                &expense.amount, sizeof(expense.amount), nullptr
            ),
            SQL_HANDLE_STMT,
            statementHandle,
            "Reading expense amount"
        );

        // Category ID
        database->checkOdbcResult(
            SQLGetData(
                statementHandle, 4, SQL_C_SLONG,
                &expense.category_id,
                sizeof(expense.category_id), nullptr
            ),
            SQL_HANDLE_STMT,
            statementHandle,
            "Reading expense category ID"
        );

        // Category name
        char categoryName[256] = {};

        database->checkOdbcResult(
            SQLGetData(
                statementHandle, 5, SQL_C_CHAR,
                categoryName, sizeof(categoryName), nullptr
            ),
            SQL_HANDLE_STMT,
            statementHandle,
            "Reading expense category"
        );
        expense.category_name = categoryName;

        // Date
        char date[11] = {};

        database->checkOdbcResult(
            SQLGetData(
                statementHandle, 6, SQL_C_CHAR,
                date, sizeof(date), nullptr
            ),
            SQL_HANDLE_STMT,
            statementHandle,
            "Reading expense date"
        );
        expense.date = date;
        expenses.push_back(expense);
    }

    return expenses;
}

// ==========================================
// 2. ADD EXPENSE
// ==========================================

bool ExpenseManager::addExpenseToDatabase(
    const DatabaseExpense& expense)
{
    if (database == nullptr)
        return false;

    auto connectionLock = database->lockConnection();
    SQLHDBC connection = database->getConnection();

    if (connection == SQL_NULL_HDBC)
        return false;

    SQL_DATE_STRUCT sqlDate{};

    if (!parseDate(expense.date, sqlDate))
        return false;

    Database::Statement statement(*database, connection);
    SQLHSTMT statementHandle = statement.get();

    const char* query =
        "INSERT INTO dbo.transactions "
        "(description, amount, category_id, [date]) "
        "VALUES (?, ?, ?, ?)";

    bool success = isSuccess(SQLPrepareA(
        statementHandle, (SQLCHAR*)query, SQL_NTS
    ));

    SQLLEN descriptionLength =
        static_cast<SQLLEN>(expense.description.size());

    SQLLEN amountLength = 0;
    SQLLEN categoryLength = 0;
    SQLLEN dateLength = 0;

    if (success)
        success = isSuccess(SQLBindParameter(
            statementHandle, 1, SQL_PARAM_INPUT,
            SQL_C_CHAR, SQL_VARCHAR,
            255, 0,
            (SQLPOINTER)expense.description.c_str(),
            static_cast<SQLLEN>(expense.description.size() + 1),
            &descriptionLength
        ));

    if (success)
        success = isSuccess(SQLBindParameter(
            statementHandle, 2, SQL_PARAM_INPUT,
            SQL_C_DOUBLE, SQL_DOUBLE,
            15, 2,
            (SQLPOINTER)&expense.amount,
            sizeof(expense.amount),
            &amountLength
        ));

    if (success)
        success = isSuccess(SQLBindParameter(
            statementHandle, 3, SQL_PARAM_INPUT,
            SQL_C_SLONG, SQL_INTEGER,
            10, 0,
            (SQLPOINTER)&expense.category_id,
            sizeof(expense.category_id),
            &categoryLength
        ));

    if (success)
        success = isSuccess(SQLBindParameter(
            statementHandle, 4, SQL_PARAM_INPUT,
            SQL_C_TYPE_DATE, SQL_TYPE_DATE,
            10, 0,
            (SQLPOINTER)&sqlDate,
            sizeof(sqlDate),
            &dateLength
        ));

    if (success)
        success = isSuccess(SQLExecute(statementHandle));

    return success;
}

// ==========================================
// 3. UPDATE EXPENSE
// ==========================================

bool ExpenseManager::updateExpenseInDatabase(
    const DatabaseExpense& expense)
{
    if (database == nullptr)
        return false;

    auto connectionLock = database->lockConnection();
    SQLHDBC connection = database->getConnection();

    if (connection == SQL_NULL_HDBC)
        return false;

    SQL_DATE_STRUCT sqlDate{};

    if (!parseDate(expense.date, sqlDate))
        return false;

    Database::Statement statement(*database, connection);
    SQLHSTMT statementHandle = statement.get();

    const char* query =
        "UPDATE dbo.transactions "
        "SET description = ?, "
        "amount = ?, "
        "category_id = ?, "
        "[date] = ?, "
        "updated_at = GETDATE() "
        "WHERE id = ?";

    bool success = isSuccess(SQLPrepareA(
        statementHandle, (SQLCHAR*)query, SQL_NTS
    ));

    SQLLEN descriptionLength =
        static_cast<SQLLEN>(expense.description.size());

    SQLLEN amountLength = 0;
    SQLLEN categoryLength = 0;
    SQLLEN dateLength = 0;
    SQLLEN idLength = 0;

    if (success)
        success = isSuccess(SQLBindParameter(
            statementHandle, 1, SQL_PARAM_INPUT,
            SQL_C_CHAR, SQL_VARCHAR,
            255, 0,
            (SQLPOINTER)expense.description.c_str(),
            static_cast<SQLLEN>(expense.description.size() + 1),
            &descriptionLength
        ));

    if (success)
        success = isSuccess(SQLBindParameter(
            statementHandle, 2, SQL_PARAM_INPUT,
            SQL_C_DOUBLE, SQL_DOUBLE,
            15, 2,
            (SQLPOINTER)&expense.amount,
            sizeof(expense.amount),
            &amountLength
        ));

    if (success)
        success = isSuccess(SQLBindParameter(
            statementHandle, 3, SQL_PARAM_INPUT,
            SQL_C_SLONG, SQL_INTEGER,
            10, 0,
            (SQLPOINTER)&expense.category_id,
            sizeof(expense.category_id),
            &categoryLength
        ));

    if (success)
        success = isSuccess(SQLBindParameter(
            statementHandle, 4, SQL_PARAM_INPUT,
            SQL_C_TYPE_DATE, SQL_TYPE_DATE,
            10, 0,
            (SQLPOINTER)&sqlDate,
            sizeof(sqlDate),
            &dateLength
        ));

    if (success)
        success = isSuccess(SQLBindParameter(
            statementHandle, 5, SQL_PARAM_INPUT,
            SQL_C_SLONG, SQL_INTEGER,
            10, 0,
            (SQLPOINTER)&expense.id,
            sizeof(expense.id),
            &idLength
        ));

    if (success)
        success = isSuccess(SQLExecute(statementHandle));

    return success;
}

// ==========================================
// 4. DELETE EXPENSE
// ==========================================

bool ExpenseManager::deleteExpenseFromDatabase(int id)
{
    if (database == nullptr)
        return false;

    auto connectionLock = database->lockConnection();
    SQLHDBC connection = database->getConnection();

    if (connection == SQL_NULL_HDBC)
        return false;

    Database::Statement statement(*database, connection);
    SQLHSTMT statementHandle = statement.get();

    const char* query =
        "DELETE FROM dbo.transactions WHERE id = ?";

    bool success = isSuccess(SQLPrepareA(
        statementHandle, (SQLCHAR*)query, SQL_NTS
    ));

    SQLLEN idLength = 0;

    if (success)
        success = isSuccess(SQLBindParameter(
            statementHandle, 1, SQL_PARAM_INPUT,
            SQL_C_SLONG, SQL_INTEGER,
            10, 0,
            (SQLPOINTER)&id,
            sizeof(id),
            &idLength
        ));

    if (success)
        success = isSuccess(SQLExecute(statementHandle));

    return success;
}
