
#include "AnalyticsRoutes.h"
#include "AnalyticsManager.h"

#include <string>
#include <cstdio>
#include <ctime>
#include <exception>

// ==========================================
// HELPER FUNCTIONS
// ==========================================

// Get current year and month
namespace
{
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
// REGISTER ANALYTICS ROUTES
// ==========================================

void registerAnalyticsRoutes(
    crow::SimpleApp& app,
    AnalyticsManager& analyticsManager)
{
    CROW_ROUTE(app, "/api/analytics/categories")
        .methods(crow::HTTPMethod::GET)
        (
            [&analyticsManager](const crow::request& req)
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

                // Get analytics from database
                AnalyticsData analytics{};
                try
                {
                    analytics = analyticsManager.getCategoryAnalytics(
                        year,
                        month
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
                result["month"] = analytics.month;
                result["total"] = analytics.total;

                // Category list
                crow::json::wvalue::list categoryList;

                for (const auto& category : analytics.categories)
                {
                    crow::json::wvalue item;

                    item["categoryId"] = category.categoryId;
                    item["category"] = category.category;
                    item["color"] = category.color;
                    item["tint"] = category.tint;
                    item["text_color"] = category.text_color;
                    item["amount"] = category.amount;

                    categoryList.push_back(std::move(item));
                }

                result["categories"] = std::move(categoryList);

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
