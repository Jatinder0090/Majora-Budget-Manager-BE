
#include "DashboardManager.h"
#include "Database.h"

#include <sql.h>
#include <sqlext.h>

#include <string>
#include <vector>
#include <sstream>
#include <iomanip>
#include <cmath>
#include <stdexcept>

namespace
{
    // Format date as YYYY-MM-DD
    std::string makeDate(int year, int month, int day)
    {
        std::ostringstream date;

        date << std::setfill('0')
            << std::setw(4) << year << "-"
            << std::setw(2) << month << "-"
            << std::setw(2) << day;

        return date.str();
    }

    // Move between months
    void shiftMonth(int& year, int& month, int offset)
    {
        int totalMonths = year * 12 + (month - 1) + offset;

        year = totalMonths / 12;
        month = totalMonths % 12 + 1;
    }

    // Get month abbreviation
    std::string getMonthName(int month)
    {
        static const char* names[] = {
            "Jan", "Feb", "Mar", "Apr",
            "May", "Jun", "Jul", "Aug",
            "Sep", "Oct", "Nov", "Dec"
        };

        if (month < 1 || month > 12)
            return "";

        return names[month - 1];
    }

    // Round money to two decimal places
    double roundMoney(double amount)
    {
        return std::round(amount * 100.0) / 100.0;
    }

    void executeQuery(
        const Database& database,
        SQLHSTMT statement,
        const std::string& query)
    {
        SQLRETURN result = SQLExecDirectA(
            statement,
            (SQLCHAR*)query.c_str(),
            SQL_NTS
        );

        database.checkOdbcResult(
            result,
            SQL_HANDLE_STMT,
            statement,
            "Executing dashboard query"
        );
    }

    // Generate a safe SQL date condition.
    // Dates are generated internally from validated year/month values.
    std::string dateCondition(
        const std::string& column,
        const std::string& startDate,
        const std::string& endDate)
    {
        return column + " >= '" + startDate +
            "' AND " + column + " < '" + endDate + "'";
    }
}

// ==========================================
// CONSTRUCTOR
// ==========================================

DashboardManager::DashboardManager(Database& db)
{
    database = &db;
}

// ==========================================
// 1. GET MONTHLY BUDGET
// ==========================================

double DashboardManager::getMonthlyBudget() const
{
    if (database == nullptr)
        throw std::runtime_error("Dashboard database is unavailable.");

    SQLHDBC connection = database->getConnection();
    Database::Statement statement(*database, connection);
    SQLHSTMT statementHandle = statement.get();

    const char* query =
        "SELECT monthly_amount "
        "FROM dbo.budget_settings "
        "WHERE id = 1";

    double budget = 0.0;

    executeQuery(*database, statementHandle, query);
    SQLRETURN fetchResult = SQLFetch(statementHandle);
    if (fetchResult != SQL_NO_DATA)
    {
        database->checkOdbcResult(
            fetchResult, SQL_HANDLE_STMT, statementHandle,
            "Fetching monthly budget"
        );
        database->checkOdbcResult(
            SQLGetData(
                statementHandle, 1, SQL_C_DOUBLE, &budget,
                sizeof(budget), nullptr
            ),
            SQL_HANDLE_STMT,
            statementHandle,
            "Reading monthly budget"
        );
    }

    return roundMoney(budget);
}

// ==========================================
// 2. GET TOTAL MONTHLY EXPENSES
// ==========================================

double DashboardManager::getTotalExpenses(
    const std::string& startDate,
    const std::string& endDate) const
{
    if (database == nullptr)
        throw std::runtime_error("Dashboard database is unavailable.");

    SQLHDBC connection = database->getConnection();
    Database::Statement statement(*database, connection);
    SQLHSTMT statementHandle = statement.get();

    std::string query =
        "SELECT COALESCE(SUM(amount), 0) "
        "FROM dbo.transactions "
        "WHERE " +
        dateCondition("[date]", startDate, endDate);

    double total = 0.0;

    executeQuery(*database, statementHandle, query);
    SQLRETURN fetchResult = SQLFetch(statementHandle);
    database->checkOdbcResult(
        fetchResult, SQL_HANDLE_STMT, statementHandle,
        "Fetching monthly expense total"
    );
    database->checkOdbcResult(
        SQLGetData(
            statementHandle, 1, SQL_C_DOUBLE, &total,
            sizeof(total), nullptr
        ),
        SQL_HANDLE_STMT,
        statementHandle,
        "Reading monthly expense total"
    );

    return roundMoney(total);
}

// ==========================================
// 3. GET TRANSACTION COUNT
// ==========================================

int DashboardManager::getTransactionCount(
    const std::string& startDate,
    const std::string& endDate) const
{
    if (database == nullptr)
        throw std::runtime_error("Dashboard database is unavailable.");

    SQLHDBC connection = database->getConnection();
    Database::Statement statement(*database, connection);
    SQLHSTMT statementHandle = statement.get();

    std::string query =
        "SELECT COUNT(*) "
        "FROM dbo.transactions "
        "WHERE " +
        dateCondition("[date]", startDate, endDate);

    int count = 0;

    executeQuery(*database, statementHandle, query);
    SQLRETURN fetchResult = SQLFetch(statementHandle);
    database->checkOdbcResult(
        fetchResult, SQL_HANDLE_STMT, statementHandle,
        "Fetching monthly transaction count"
    );
    database->checkOdbcResult(
        SQLGetData(
            statementHandle, 1, SQL_C_SLONG, &count,
            sizeof(count), nullptr
        ),
        SQL_HANDLE_STMT,
        statementHandle,
        "Reading monthly transaction count"
    );

    return count;
}

// ==========================================
// 4. GET SPENDING BY CATEGORY
// ==========================================

std::vector<CategorySpending>
DashboardManager::getCategorySpending(
    const std::string& startDate,
    const std::string& endDate) const
{
    std::vector<CategorySpending> categories;

    if (database == nullptr)
        throw std::runtime_error("Dashboard database is unavailable.");

    SQLHDBC connection = database->getConnection();
    Database::Statement statement(*database, connection);
    SQLHSTMT statementHandle = statement.get();

    std::string query =
        "SELECT "
        "c.name, "
        "SUM(e.amount) "
        "FROM dbo.transactions e "
        "INNER JOIN dbo.categories c "
        "ON e.category_id = c.id "
        "WHERE " +
        dateCondition("e.[date]", startDate, endDate) +
        " GROUP BY c.name "
        "ORDER BY SUM(e.amount) DESC";

    executeQuery(*database, statementHandle, query);
    while (true)
    {
        SQLRETURN fetchResult = SQLFetch(statementHandle);
        if (fetchResult == SQL_NO_DATA)
            break;
        database->checkOdbcResult(
            fetchResult, SQL_HANDLE_STMT, statementHandle,
            "Fetching category spending"
        );

        CategorySpending category{};
        char categoryName[256] = {};
        double amount = 0.0;

        database->checkOdbcResult(
            SQLGetData(
                statementHandle, 1, SQL_C_CHAR,
                categoryName, sizeof(categoryName), nullptr
            ),
            SQL_HANDLE_STMT,
            statementHandle,
            "Reading category name"
        );
        database->checkOdbcResult(
            SQLGetData(
                statementHandle, 2, SQL_C_DOUBLE,
                &amount, sizeof(amount), nullptr
            ),
            SQL_HANDLE_STMT,
            statementHandle,
            "Reading category spending"
        );

        category.category = categoryName;
        category.amount = roundMoney(amount);
        categories.push_back(category);
    }

    return categories;
}

// ==========================================
// 5. GET LAST SIX MONTHS SPENDING TREND
// ==========================================

std::vector<MonthlySpending>
DashboardManager::getMonthlyTrend(
    int year,
    int month) const
{
    std::vector<MonthlySpending> trend;

    if (database == nullptr)
        throw std::runtime_error("Dashboard database is unavailable.");

    SQLHDBC connection = database->getConnection();
    if (connection == SQL_NULL_HDBC)
        throw std::runtime_error("Dashboard database connection is unavailable.");

    // Calculate first month of six-month period
    int startYear = year;
    int startMonth = month;

    shiftMonth(startYear, startMonth, -5);

    std::string startDate =
        makeDate(startYear, startMonth, 1);

    // Calculate end date
    int endYear = year;
    int endMonth = month;

    shiftMonth(endYear, endMonth, 1);

    std::string endDate =
        makeDate(endYear, endMonth, 1);

    // Initialize six months with zero
    for (int i = 0; i < 6; i++)
    {
        int currentYear = startYear;
        int currentMonth = startMonth;

        shiftMonth(currentYear, currentMonth, i);

        MonthlySpending item{};

        item.month = getMonthName(currentMonth);
        item.amount = 0.0;

        trend.push_back(item);
    }

    Database::Statement statement(*database, connection);
    SQLHSTMT statementHandle = statement.get();

    std::string query =
        "SELECT "
        "YEAR([date]), "
        "MONTH([date]), "
        "SUM(amount) "
        "FROM dbo.transactions "
        "WHERE " +
        dateCondition("[date]", startDate, endDate) +
        " GROUP BY YEAR([date]), MONTH([date]) "
        "ORDER BY YEAR([date]), MONTH([date])";

    executeQuery(*database, statementHandle, query);
    while (true)
    {
        SQLRETURN fetchResult = SQLFetch(statementHandle);
        if (fetchResult == SQL_NO_DATA)
            break;
        database->checkOdbcResult(
            fetchResult, SQL_HANDLE_STMT, statementHandle,
            "Fetching monthly spending trend"
        );

        int resultYear = 0;
        int resultMonth = 0;
        double amount = 0.0;

        database->checkOdbcResult(
            SQLGetData(
                statementHandle, 1, SQL_C_SLONG,
                &resultYear, sizeof(resultYear), nullptr
            ),
            SQL_HANDLE_STMT,
            statementHandle,
            "Reading trend year"
        );
        database->checkOdbcResult(
            SQLGetData(
                statementHandle, 2, SQL_C_SLONG,
                &resultMonth, sizeof(resultMonth), nullptr
            ),
            SQL_HANDLE_STMT,
            statementHandle,
            "Reading trend month"
        );
        database->checkOdbcResult(
            SQLGetData(
                statementHandle, 3, SQL_C_DOUBLE,
                &amount, sizeof(amount), nullptr
            ),
            SQL_HANDLE_STMT,
            statementHandle,
            "Reading trend amount"
        );

        int index =
            (resultYear - startYear) * 12 +
            (resultMonth - startMonth);

        if (index >= 0 && index < 6)
            trend[index].amount = roundMoney(amount);
    }

    return trend;
}

// ==========================================
// 6. GET COMPLETE DASHBOARD DATA
// ==========================================

DashboardData DashboardManager::getDashboardData(
    int year,
    int month) const
{
    DashboardData dashboard{};

    if (month < 1 || month > 12 ||
        year < 1 || year > 9999)
    {
        throw std::invalid_argument("Invalid dashboard month.");
    }

    if (database == nullptr)
        throw std::runtime_error("Dashboard database is unavailable.");

    auto connectionLock = database->lockConnection();
    if (database->getConnection() == SQL_NULL_HDBC)
        throw std::runtime_error("Dashboard database connection is unavailable.");

    dashboard.month =
        makeDate(year, month, 1).substr(0, 7);

    std::string startDate =
        makeDate(year, month, 1);

    int nextYear = year;
    int nextMonth = month;

    shiftMonth(nextYear, nextMonth, 1);

    std::string endDate =
        makeDate(nextYear, nextMonth, 1);

    // Monthly budget
    dashboard.monthlyBudget =
        getMonthlyBudget();

    // Total expenses
    dashboard.totalExpenses =
        getTotalExpenses(startDate, endDate);

    // Remaining budget
    dashboard.remaining = roundMoney(
        dashboard.monthlyBudget -
        dashboard.totalExpenses
    );

    // Transaction count
    dashboard.transactionCount =
        getTransactionCount(startDate, endDate);

    // Spending by category
    dashboard.categorySpending =
        getCategorySpending(startDate, endDate);

    // Six-month spending trend
    dashboard.monthlyTrend =
        getMonthlyTrend(year, month);

    return dashboard;
}
