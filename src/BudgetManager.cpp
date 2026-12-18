
#include "BudgetManager.h"
#include "Database.h"

#include <sql.h>
#include <sqlext.h>

#include <cmath>
#include <sstream>
#include <iomanip>
#include <locale>
#include <stdexcept>

// ==========================================
// CONSTRUCTOR
// ==========================================

BudgetManager::BudgetManager(Database& db)
{
    database = &db;
}

// ==========================================
// 1. GET MONTHLY BUDGET FROM DATABASE
// ==========================================

bool BudgetManager::getMonthlyBudgetFromDatabase(
    double& amount) const
{
    amount = 0.0;

    if (database == nullptr)
        throw std::runtime_error("Budget database is unavailable.");

    auto connectionLock = database->lockConnection();
    SQLHDBC connection = database->getConnection();

    if (connection == SQL_NULL_HDBC)
        throw std::runtime_error("Budget database connection is unavailable.");
    Database::Statement statement(*database, connection);
    SQLHSTMT statementHandle = statement.get();

    const char* query =
        "SELECT monthly_amount "
        "FROM dbo.budget_settings "
        "WHERE id = 1";

    database->checkOdbcResult(
        SQLExecDirectA(statementHandle, (SQLCHAR*)query, SQL_NTS),
        SQL_HANDLE_STMT,
        statementHandle,
        "Reading monthly budget"
    );

    SQLRETURN fetchResult = SQLFetch(statementHandle);
    if (fetchResult == SQL_NO_DATA)
        return true;

    database->checkOdbcResult(
        fetchResult, SQL_HANDLE_STMT, statementHandle,
        "Fetching monthly budget"
    );

    SQLLEN indicator = 0;
    database->checkOdbcResult(
        SQLGetData(
            statementHandle, 1, SQL_C_DOUBLE, &amount,
            sizeof(amount), &indicator
        ),
        SQL_HANDLE_STMT,
        statementHandle,
        "Reading monthly budget amount"
    );

    if (indicator == SQL_NULL_DATA)
        amount = 0.0;

    return true;
}

// ==========================================
// 2. UPDATE MONTHLY BUDGET IN DATABASE
// ==========================================

bool BudgetManager::updateMonthlyBudgetInDatabase(
    double amount)
{
    if (database == nullptr)
        throw std::runtime_error("Budget database is unavailable.");

    if (!std::isfinite(amount) ||
        amount <= 0 ||
        amount > 1000000000.0)
    {
        return false;
    }

    auto connectionLock = database->lockConnection();
    SQLHDBC connection = database->getConnection();

    if (connection == SQL_NULL_HDBC)
        throw std::runtime_error("Budget database connection is unavailable.");
    Database::Statement statement(*database, connection);
    SQLHSTMT statementHandle = statement.get();

    // Format amount with two decimal places
    std::ostringstream formattedAmount;

    formattedAmount.imbue(std::locale::classic());

    formattedAmount << std::fixed
        << std::setprecision(2)
        << amount;

    std::string query =
        "UPDATE dbo.budget_settings "
        "SET monthly_amount = " +
        formattedAmount.str() +
        ", updated_at = GETDATE() "
        "WHERE id = 1";

    database->checkOdbcResult(
        SQLExecDirectA(statementHandle, (SQLCHAR*)query.c_str(), SQL_NTS),
        SQL_HANDLE_STMT,
        statementHandle,
        "Updating monthly budget"
    );

    SQLLEN affectedRows = 0;
    database->checkOdbcResult(
        SQLRowCount(statementHandle, &affectedRows),
        SQL_HANDLE_STMT,
        statementHandle,
        "Checking updated budget row count"
    );
    return affectedRows > 0;
}

// ==========================================
// 3. SET MONTHLY BUDGET
// ==========================================

bool BudgetManager::setMonthlyBudget(
    const std::string& month,
    double amount)
{
    if (month.empty() ||
        !std::isfinite(amount) ||
        amount <= 0)
    {
        return false;
    }

    monthlyBudgets[month] = amount;

    return true;
}

// ==========================================
// 4. SET CATEGORY BUDGET
// ==========================================

bool BudgetManager::setCategoryBudget(
    const std::string& category,
    double amount)
{
    if (category.empty() ||
        !std::isfinite(amount) ||
        amount <= 0)
    {
        return false;
    }

    categoryBudgets[category] = amount;

    return true;
}

// ==========================================
// 5. GET MONTHLY BUDGET
// ==========================================

double BudgetManager::getMonthlyBudget(
    const std::string& month) const
{
    auto it = monthlyBudgets.find(month);

    if (it == monthlyBudgets.end())
        return 0.0;

    return it->second;
}

// ==========================================
// 6. GET CATEGORY BUDGET
// ==========================================

double BudgetManager::getCategoryBudget(
    const std::string& category) const
{
    auto it = categoryBudgets.find(category);

    if (it == categoryBudgets.end())
        return 0.0;

    return it->second;
}

// ==========================================
// 7. CALCULATE REMAINING BUDGET
// ==========================================

double BudgetManager::calculateRemainingBudget(
    const std::string& month,
    double totalSpent) const
{
    return getMonthlyBudget(month) - totalSpent;
}

// ==========================================
// 8. CALCULATE BUDGET PERCENTAGE
// ==========================================

double BudgetManager::calculateBudgetPercentage(
    const std::string& month,
    double totalSpent) const
{
    double budget = getMonthlyBudget(month);

    if (budget <= 0)
        return 0.0;

    return (totalSpent / budget) * 100.0;
}

// ==========================================
// 9. CHECK BUDGET STATUS
// ==========================================

std::string BudgetManager::checkBudgetStatus(
    const std::string& month,
    double totalSpent) const
{
    double budget = 0.0;

    // Get budget from SQL Server
    if (!getMonthlyBudgetFromDatabase(budget))
        throw std::runtime_error("Failed to retrieve monthly budget.");

    if (budget <= 0)
        return "No budget set";

    double percentage = (totalSpent / budget) * 100.0;

    if (percentage >= 100)
        return "Budget exceeded!";

    if (percentage >= 80)
        return "Warning: 80% of budget reached";

    return "Budget under control";
}

// ==========================================
// 10. CHECK CATEGORY BUDGET
// ==========================================

bool BudgetManager::isCategoryOverBudget(
    const std::string& category,
    double categorySpent) const
{
    double budget = getCategoryBudget(category);

    if (budget <= 0)
        return false;

    return categorySpent > budget;
}
