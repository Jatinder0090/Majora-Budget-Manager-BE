
#include "DashboardRoutes.h"
#include "DashboardManager.h"
#include "BudgetManager.h"

#include <string>
#include <sstream>
#include <iomanip>
#include <ctime>
#include <cstdio>
#include <exception>

namespace
{
    // Get current year and month
    void getCurrentYearMonth(int& year, int& month)
    {
        std::time_t now = std::time(nullptr);

        std::tm localTime{};

        localtime_s(&localTime, &now);

        year = localTime.tm_year + 1900;
        month = localTime.tm_mon + 1;
    }

    // Validate YYYY-MM format
    bool parseMonth(
        const std::string& value,
        int& year,
        int& month)
    {
        if (value.size() != 7 || value[4] != '-')
            return false;

        for (int i = 0; i < 7; i++)
        {
            if (i == 4)
                continue;

            if (value[i] < '0' || value[i] > '9')
                return false;
        }

        if (std::sscanf(
            value.c_str(),
            "%4d-%2d",
            &year,
            &month) != 2)
        {
            return false;
        }

        return year >= 1 && year <= 9999 &&
            month >= 1 && month <= 12;
    }
}

// ==========================================
// REGISTER DASHBOARD ROUTES
// ==========================================

void registerDashboardRoutes(
    crow::SimpleApp& app,
    DashboardManager& dashboardManager,
    BudgetManager& budgetManager)
{
    CROW_ROUTE(app, "/api/dashboard")
        .methods(crow::HTTPMethod::GET)
        (
            [&dashboardManager, &budgetManager](const crow::request& req)
            {
                int year = 0;
                int month = 0;

                // Get selected month from URL
                const char* monthParameter =
                    req.url_params.get("month");

                if (monthParameter != nullptr)
                {
                    std::string selectedMonth = monthParameter;

                    if (!parseMonth(
                        selectedMonth,
                        year,
                        month))
                    {
                        crow::json::wvalue error;

                        error["success"] = false;
                        error["message"] =
                            "Invalid month format. Use YYYY-MM.";

                        crow::response response(
                            400,
                            error.dump()
                        );

                        response.set_header(
                            "Content-Type",
                            "application/json"
                        );

                        return response;
                    }
                }
                else
                {
                    // Default to current month
                    getCurrentYearMonth(year, month);
                }

                // Get dashboard data from database
                DashboardData dashboard{};
                std::string budgetStatus;
                try
                {
                    dashboard = dashboardManager.getDashboardData(
                        year,
                        month
                    );
                    budgetStatus = budgetManager.checkBudgetStatus(
                        dashboard.month,
                        dashboard.totalExpenses
                    );
                }
                catch (const std::exception& error)
                {
                    crow::json::wvalue response;
                    response["success"] = false;
                    response["message"] = error.what();
                    return crow::response(500, response);
                }

                // Build JSON response
                crow::json::wvalue result;

                result["success"] = true;

                result["month"] = dashboard.month;

                result["totalExpenses"] =
                    dashboard.totalExpenses;

                result["monthlyBudget"] =
                    dashboard.monthlyBudget;

                result["remaining"] =
                    dashboard.remaining;

                // Budget status
                result["budgetStatus"] = budgetStatus;

                result["transactionCount"] =
                    dashboard.transactionCount;

                // Category spending
                crow::json::wvalue::list categoryList;

                for (const auto& category :
                    dashboard.categorySpending)
                {
                    crow::json::wvalue item;

                    item["category"] = category.category;
                    item["amount"] = category.amount;

                    categoryList.push_back(std::move(item));
                }

                result["categorySpending"] =
                    std::move(categoryList);

                // Monthly spending trend
                crow::json::wvalue::list trendList;

                for (const auto& monthly :
                    dashboard.monthlyTrend)
                {
                    crow::json::wvalue item;

                    item["month"] = monthly.month;
                    item["amount"] = monthly.amount;

                    trendList.push_back(std::move(item));
                }

                result["monthlyTrend"] =
                    std::move(trendList);

                // Return response
                crow::response response(result);

                response.set_header(
                    "Content-Type",
                    "application/json"
                );

                return response;
            }
            );
}
