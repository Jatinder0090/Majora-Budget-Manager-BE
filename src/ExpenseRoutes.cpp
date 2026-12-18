
#include "ExpenseRoutes.h"
#include "ExpenseManager.h"

#include <string>
#include <utility>

#ifdef DELETE
#undef DELETE
#endif

void registerExpenseRoutes(crow::SimpleApp& app, ExpenseManager& expenseManager)
{
    // GET: Display all expenses
    CROW_ROUTE(app, "/api/expenses")
        .methods(crow::HTTPMethod::GET)
        ([&expenseManager]()
            {
                auto expenses = expenseManager.getExpensesFromDatabase();

                crow::json::wvalue result;
                crow::json::wvalue::list expensesJson;

                for (const auto& expense : expenses)
                {
                    crow::json::wvalue item;

                    item["id"] = expense.id;
                    item["description"] = expense.description;
                    item["amount"] = expense.amount;
                    item["category_id"] = expense.category_id;
                    item["category_name"] = expense.category_name;
                    item["date"] = expense.date;

                    expensesJson.push_back(std::move(item));
                }

                result["expenses"] = std::move(expensesJson);

                return result;
            });

    // POST: Add an expense
    CROW_ROUTE(app, "/api/expenses")
        .methods(crow::HTTPMethod::POST)
        ([&expenseManager](const crow::request& req)
            {
                auto body = crow::json::load(req.body);

                if (!body)
                    return crow::response(400, "Invalid JSON");

                if (!body.has("description") ||
                    !body.has("amount") ||
                    !body.has("category_id") ||
                    !body.has("date"))
                {
                    return crow::response(400, "Missing required fields");
                }

                if (body["description"].t() != crow::json::type::String ||
                    body["amount"].t() != crow::json::type::Number ||
                    body["category_id"].t() != crow::json::type::Number ||
                    body["date"].t() != crow::json::type::String)
                {
                    return crow::response(400, "Invalid field types");
                }

                DatabaseExpense expense{};

                expense.description = body["description"].s();
                expense.amount = body["amount"].d();
                expense.category_id = body["category_id"].i();
                expense.date = body["date"].s();

                if (expense.description.empty() ||
                    expense.amount <= 0 ||
                    expense.category_id <= 0)
                {
                    return crow::response(400, "Invalid expense values");
                }

                if (expenseManager.addExpenseToDatabase(expense))
                {
                    crow::json::wvalue result;
                    result["status"] = "success";
                    result["message"] = "Expense added successfully";

                    return crow::response(201, result);
                }

                return crow::response(500, "Failed to add expense");
            });

    // PUT: Edit an expense
    CROW_ROUTE(app, "/api/expenses/<int>")
        .methods(crow::HTTPMethod::PUT)
        ([&expenseManager](const crow::request& req, int id)
            {
                if (id <= 0)
                    return crow::response(400, "Invalid expense ID");

                auto body = crow::json::load(req.body);

                if (!body)
                    return crow::response(400, "Invalid JSON");

                if (!body.has("description") ||
                    !body.has("amount") ||
                    !body.has("category_id") ||
                    !body.has("date"))
                {
                    return crow::response(400, "Missing required fields");
                }

                if (body["description"].t() != crow::json::type::String ||
                    body["amount"].t() != crow::json::type::Number ||
                    body["category_id"].t() != crow::json::type::Number ||
                    body["date"].t() != crow::json::type::String)
                {
                    return crow::response(400, "Invalid field types");
                }

                DatabaseExpense expense{};

                expense.id = id;
                expense.description = body["description"].s();
                expense.amount = body["amount"].d();
                expense.category_id = body["category_id"].i();
                expense.date = body["date"].s();

                if (expense.description.empty() ||
                    expense.amount <= 0 ||
                    expense.category_id <= 0)
                {
                    return crow::response(400, "Invalid expense values");
                }

                if (expenseManager.updateExpenseInDatabase(expense))
                {
                    crow::json::wvalue result;
                    result["status"] = "success";
                    result["message"] = "Expense updated successfully";

                    return crow::response(200, result);
                }

                return crow::response(500, "Failed to update expense");
            });

    // DELETE: Delete an expense
    CROW_ROUTE(app, "/api/expenses/<int>")
        .methods(crow::HTTPMethod::DELETE)
        ([&expenseManager](int id)
            {
                if (id <= 0)
                    return crow::response(400, "Invalid expense ID");

                if (expenseManager.deleteExpenseFromDatabase(id))
                {
                    crow::json::wvalue result;
                    result["status"] = "success";
                    result["message"] = "Expense deleted successfully";

                    return crow::response(200, result);
                }

                return crow::response(500, "Failed to delete expense");
            });
}
