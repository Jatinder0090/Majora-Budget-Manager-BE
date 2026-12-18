
#include "AnalyticsManager.h"
#include "Database.h"

#include <sql.h>
#include <sqlext.h>

#include <string>
#include <sstream>
#include <iomanip>
#include <cmath>
#include <stdexcept>

// ==========================================
// CONSTRUCTOR
// ==========================================

AnalyticsManager::AnalyticsManager(Database& db)
    : database(&db)
{
}

// ==========================================
// GET CATEGORY ANALYTICS FROM DATABASE
// ==========================================

AnalyticsData AnalyticsManager::getCategoryAnalytics(
    int year,
    int month) const
{
    AnalyticsData result{};

    // Validate date
    if (year < 1 || year > 9999 ||
        month < 1 || month > 12)
    {
        throw std::invalid_argument("Invalid analytics month.");
    }

    auto connectionLock = database->lockConnection();
    SQLHDBC connection = database->getConnection();

    // Format selected month
    std::ostringstream monthStream;

    monthStream << std::setfill('0')
        << std::setw(4) << year
        << "-"
        << std::setw(2) << month;

    result.month = monthStream.str();

    // Calculate first day of selected month
    std::ostringstream startDate;

    startDate << std::setfill('0')
        << std::setw(4) << year
        << "-"
        << std::setw(2) << month
        << "-01";

    // Calculate first day of next month
    int nextYear = year;
    int nextMonth = month + 1;

    if (nextMonth > 12)
    {
        nextMonth = 1;
        nextYear++;
    }

    std::ostringstream endDate;

    endDate << std::setfill('0')
        << std::setw(4) << nextYear
        << "-"
        << std::setw(2) << nextMonth
        << "-01";

    // Build SQL query
    std::string query =
        "SELECT "
        "c.id, "
        "c.name, "
        "c.color, "
        "c.tint, "
        "c.text_color, "
        "COALESCE(SUM(t.amount), 0) AS totalAmount "
        "FROM dbo.categories c "
        "LEFT JOIN dbo.transactions t "
        "ON c.id = t.category_id "
        "AND t.[date] >= '" + startDate.str() + "' "
        "AND t.[date] < '" + endDate.str() + "' "
        "GROUP BY c.id, c.name, c.color, c.tint, c.text_color "
        "ORDER BY c.name";

    Database::Statement statement(*database, connection);
    SQLHSTMT statementHandle = statement.get();

    // Execute query
    SQLRETURN returnCode = SQLExecDirectA(
        statementHandle,
        (SQLCHAR*)query.c_str(),
        SQL_NTS
    );
    database->checkOdbcResult(
        returnCode, SQL_HANDLE_STMT, statementHandle,
        "Executing category analytics query"
    );

    // Read results
    while (true)
    {
        returnCode = SQLFetch(statementHandle);

        if (returnCode == SQL_NO_DATA)
            break;

        database->checkOdbcResult(
            returnCode, SQL_HANDLE_STMT, statementHandle,
            "Fetching category analytics"
        );

        AnalyticsCategory category{};

        SQLLEN idIndicator = 0;
        SQLLEN nameIndicator = 0;
        SQLLEN colorIndicator = 0;
        SQLLEN tintIndicator = 0;
        SQLLEN textColorIndicator = 0;
        SQLLEN amountIndicator = 0;

        char categoryName[256] = {};
        char color[100] = {};
        char tint[100] = {};
        char textColor[100] = {};

        // Category ID
        returnCode = SQLGetData(
            statementHandle,
            1,
            SQL_C_SLONG,
            &category.categoryId,
            sizeof(category.categoryId),
            &idIndicator
        );

        database->checkOdbcResult(
            returnCode, SQL_HANDLE_STMT, statementHandle,
            "Reading analytics category ID"
        );

        // Category name
        returnCode = SQLGetData(
            statementHandle,
            2,
            SQL_C_CHAR,
            categoryName,
            sizeof(categoryName),
            &nameIndicator
        );

        database->checkOdbcResult(
            returnCode, SQL_HANDLE_STMT, statementHandle,
            "Reading analytics category name"
        );

        returnCode = SQLGetData(
            statementHandle,
            3,
            SQL_C_CHAR,
            color,
            sizeof(color),
            &colorIndicator
        );
        database->checkOdbcResult(
            returnCode, SQL_HANDLE_STMT, statementHandle,
            "Reading analytics category color"
        );

        returnCode = SQLGetData(
            statementHandle,
            4,
            SQL_C_CHAR,
            tint,
            sizeof(tint),
            &tintIndicator
        );
        database->checkOdbcResult(
            returnCode, SQL_HANDLE_STMT, statementHandle,
            "Reading analytics category tint"
        );

        returnCode = SQLGetData(
            statementHandle,
            5,
            SQL_C_CHAR,
            textColor,
            sizeof(textColor),
            &textColorIndicator
        );
        database->checkOdbcResult(
            returnCode, SQL_HANDLE_STMT, statementHandle,
            "Reading analytics category text color"
        );

        // Category total
        returnCode = SQLGetData(
            statementHandle,
            6,
            SQL_C_DOUBLE,
            &category.amount,
            sizeof(category.amount),
            &amountIndicator
        );

        database->checkOdbcResult(
            returnCode, SQL_HANDLE_STMT, statementHandle,
            "Reading analytics category total"
        );

        if (amountIndicator == SQL_NULL_DATA)
            category.amount = 0.0;

        category.category = categoryName;
        category.color = color;
        category.tint = tint;
        category.text_color = textColor;

        if (!std::isfinite(category.amount))
            throw std::runtime_error("Analytics returned a non-finite category amount.");

        // Round to two decimal places
        category.amount =
            std::round(category.amount * 100.0) / 100.0;

        result.total += category.amount;

        result.categories.push_back(category);
    }

    // Round total
    result.total =
        std::round(result.total * 100.0) / 100.0;

    return result;
}
