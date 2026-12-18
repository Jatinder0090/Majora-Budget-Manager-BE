
#include "crow.h"
#include "CategoryManager.h"
#include "Database.h"
#include <iostream>
#include "ExpenseRoutes.h"
#include "ExpenseManager.h"
int main()
{
    crow::SimpleApp app;

    // 1. Create database object
    Database db;

    // Connect to SQL Server
    if (!db.connect())
    {
        std::cout << "Could not connect to database!"
            << std::endl;
        return 1;
    }

    // 2. Create CategoryManager using database connection
    CategoryManager categoryManager(db);

	// 3. Create ExpenseManager using database connection
     ExpenseManager expenseManager(db);

    registerExpenseRoutes(app, expenseManager);
    // Server status endpoint
    CROW_ROUTE(app, "/api/status")
        ([]() {

        crow::json::wvalue response;

        response["status"] = "success";
        response["message"] = "Majora Budget Manager API is running";

        return response;
            });

    // 3. Get categories from SQL Server
    CROW_ROUTE(app, "/api/categories")
        ([&categoryManager]() {

        crow::json::wvalue response;

        std::vector<Category> categories =
            categoryManager.getCategoriesFromDatabase();

        crow::json::wvalue::list categoryList;

        for (const auto& category : categories)
        {
            crow::json::wvalue item;

            item["id"] = category.id;
            item["name"] = category.name;
            item["color"] = category.color;
            item["tint"] = category.tint;
            item["text_color"] = category.text_color;

            categoryList.push_back(std::move(item));
        }

        response["status"] = "success";
        response["message"] = "Categories retrieved successfully";
        response["categories"] = std::move(categoryList);

        return response;
            });

    // Add a new category to SQL Server
    CROW_ROUTE(app, "/api/categories")
        .methods(crow::HTTPMethod::POST)
        ([&categoryManager](const crow::request& req) {

        // Read JSON request body
        auto body = crow::json::load(req.body);

        if (!body) {
            return crow::response(400, "Invalid JSON");
        }

        // Check required fields
        if (!body.has("name") ||
            !body.has("color") ||
            !body.has("tint") ||
            !body.has("text_color")) {

            return crow::response(400, "Missing category fields");
        }

        // Create Category object
        Category category;

        category.name = body["name"].s();
        category.color = body["color"].s();
        category.tint = body["tint"].s();
        category.text_color = body["text_color"].s();

        // Insert into database
        if (!categoryManager.addCategoryToDatabase(category)) {

            return crow::response(500, "Failed to add category");
        }

        // Success response
        crow::json::wvalue response;

        response["status"] = "success";
        response["message"] = "Category added successfully";

        return crow::response(201, response);
            });


    std::cout << "Majora Budget Manager API running"
        << std::endl;

    app.port(18080)
        .multithreaded()
        .run();

    return 0;
}
