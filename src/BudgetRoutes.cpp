
#include "BudgetRoutes.h"
#include "BudgetManager.h"

#include <cmath>
#include <exception>

// ==========================================
// REGISTER BUDGET ROUTES
// ==========================================

void registerBudgetRoutes(
    crow::SimpleApp& app,
    BudgetManager& budgetManager)
{
    // ======================================
    // GET MONTHLY BUDGET
    // GET /api/budget
    // ======================================

    CROW_ROUTE(app, "/api/budget")
        .methods(crow::HTTPMethod::GET)
        ([&budgetManager]()
            {
                double amount = 0.0;

                try
                {
                    if (!budgetManager.getMonthlyBudgetFromDatabase(amount))
                    {
                        crow::json::wvalue error;

                        error["success"] = false;
                        error["message"] =
                            "Failed to retrieve monthly budget";

                        return crow::response(500, error);
                    }
                }
                catch (const std::exception& error)
                {
                    crow::json::wvalue response;
                    response["success"] = false;
                    response["message"] = error.what();
                    return crow::response(500, response);
                }

                crow::json::wvalue response;

                response["success"] = true;
                response["monthlyAmount"] = amount;

                return crow::response(200, response);
            });


    // ======================================
    // UPDATE MONTHLY BUDGET
    // PUT /api/budget
    // ======================================

    CROW_ROUTE(app, "/api/budget")
        .methods(crow::HTTPMethod::PUT)
        ([&budgetManager](const crow::request& req)
            {
                auto body = crow::json::load(req.body);

                if (!body)
                {
                    return crow::response(400, "Invalid JSON request");
                }

                if (!body.has("monthlyAmount"))
                {
                    return crow::response(400, "monthlyAmount is required");
                }

                double amount = 0.0;

                try
                {
                    amount = body["monthlyAmount"].d();
                }
                catch (...)
                {
                    return crow::response(
                        400,
                        "monthlyAmount must be a number"
                    );
                }

                if (!std::isfinite(amount) ||
                    amount <= 0 ||
                    amount > 1000000000.0)
                {
                    return crow::response(
                        400,
                        "Invalid budget amount"
                    );
                }

                try
                {
                    if (!budgetManager.updateMonthlyBudgetInDatabase(amount))
                    {
                        crow::json::wvalue error;

                        error["success"] = false;
                        error["message"] =
                            "Failed to update monthly budget";

                        return crow::response(500, error);
                    }
                }
                catch (const std::exception& error)
                {
                    crow::json::wvalue response;
                    response["success"] = false;
                    response["message"] = error.what();
                    return crow::response(500, response);
                }

                crow::json::wvalue response;

                response["success"] = true;
                response["message"] =
                    "Monthly budget updated successfully";

                response["monthlyAmount"] = amount;

                return crow::response(200, response);
            });
}
