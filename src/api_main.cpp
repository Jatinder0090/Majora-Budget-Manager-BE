
#include "crow.h"

#include "CategoryManager.h"
#include "Database.h"
#include "ExpenseRoutes.h"
#include "ExpenseManager.h"
#include "DashboardManager.h"
#include "DashboardRoutes.h"
#include "BudgetManager.h"
#include "BudgetRoutes.h"
#include "AnalyticsManager.h"
#include "AnalyticsRoutes.h"

#include <iostream>
#include <vector>
#include <string>
#include <exception>

int main()
{
    crow::SimpleApp app;

    // ==========================================
    // 1. CREATE DATABASE OBJECT
    // ==========================================

    Database db;

    if (!db.connect())
    {
        std::cout << "Could not connect to database!"
            << std::endl;
        return 1;
    }

    // ==========================================
    // 2. CREATE MANAGERS
    // ==========================================

    CategoryManager categoryManager(db);
    ExpenseManager expenseManager(db);
    DashboardManager dashboardManager(db);
    BudgetManager budgetManager(db);
    AnalyticsManager analyticsManager(db);

    // ==========================================
    // 3. REGISTER API ROUTES
    // ==========================================

    registerBudgetRoutes(app, budgetManager);
    registerExpenseRoutes(app, expenseManager);

    registerDashboardRoutes(
        app,
        dashboardManager,
        budgetManager
    );

    registerAnalyticsRoutes(app, analyticsManager);

    // ==========================================
    // 4. SERVER STATUS
    // ==========================================

    CROW_ROUTE(app, "/api/status")
        ([]()
            {
                crow::json::wvalue response;

                response["status"] = "success";
                response["message"] =
                    "Majora Budget Manager API is running";

                return response;
            });

    // ==========================================
    // 5. GET CATEGORIES
    // ==========================================

    CROW_ROUTE(app, "/api/categories")
        ([&categoryManager]()
            {
                try
                {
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
                    response["message"] =
                        "Categories retrieved successfully";

                    response["categories"] = std::move(categoryList);

                    return crow::response(200, response);
                }
                catch (const std::exception& error)
                {
                    crow::json::wvalue response;
                    response["success"] = false;
                    response["message"] = error.what();
                    return crow::response(500, response);
                }
            });

    // ==========================================
    // 6. ADD NEW CATEGORY
    // ==========================================

    CROW_ROUTE(app, "/api/categories")
        .methods(crow::HTTPMethod::POST)
        ([&categoryManager](const crow::request& req)
            {
                auto body = crow::json::load(req.body);

                if (!body)
                    return crow::response(400, "Invalid JSON");

                if (!body.has("name") ||
                    !body.has("color") ||
                    !body.has("tint") ||
                    !body.has("text_color"))
                {
                    return crow::response(
                        400,
                        "Missing category fields"
                    );
                }

                Category category;

                category.name = body["name"].s();
                category.color = body["color"].s();
                category.tint = body["tint"].s();
                category.text_color = body["text_color"].s();

                try
                {
                    if (!categoryManager.addCategoryToDatabase(category))
                    {
                        return crow::response(
                            500,
                            "Failed to add category"
                        );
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

                response["status"] = "success";
                response["message"] =
                    "Category added successfully";

                return crow::response(201, response);
            });

    // ==========================================
    // 7. OPENAPI JSON SPECIFICATION
    // ==========================================

    CROW_ROUTE(app, "/api/openapi.json")
        ([]()
            {
                const std::string openApiJson = R"json(
{
    "openapi": "3.0.0",
    "info": {
        "title": "Majora Budget Manager API",
        "description": "API documentation for Majora Budget Manager",
        "version": "1.0.0"
    },
    "servers": [
        {
            "url": "http://localhost:18080"
        }
    ],
    "tags": [
        {"name": "System"},
        {"name": "Categories"},
        {"name": "Expenses"},
        {"name": "Budget"},
        {"name": "Dashboard"},
        {"name": "Analytics"}
    ],
    "paths": {
        "/api/status": {
            "get": {
                "tags": ["System"],
                "summary": "Check API status",
                "responses": {
                    "200": {
                        "description": "API is running"
                    }
                }
            }
        },
        "/api/categories": {
            "get": {
                "tags": ["Categories"],
                "summary": "Get all categories",
                "responses": {
                    "200": {
                        "description": "Categories retrieved"
                    }
                }
            },
            "post": {
                "tags": ["Categories"],
                "summary": "Create a category",
                "requestBody": {
                    "required": true,
                    "content": {
                        "application/json": {
                            "schema": {
                                "type": "object",
                                "required": [
                                    "name",
                                    "color",
                                    "tint",
                                    "text_color"
                                ],
                                "properties": {
                                    "name": {"type": "string"},
                                    "color": {"type": "string"},
                                    "tint": {"type": "string"},
                                    "text_color": {"type": "string"}
                                }
                            }
                        }
                    }
                },
                "responses": {
                    "201": {"description": "Category created"},
                    "400": {"description": "Invalid request"},
                    "500": {"description": "Failed to add category"}
                }
            }
        },
        "/api/expenses": {
            "get": {
                "tags": ["Expenses"],
                "summary": "Get all expenses",
                "responses": {
                    "200": {
                        "description": "Expenses retrieved successfully",
                        "content": {
                            "application/json": {
                                "schema": {
                                    "type": "object",
                                    "properties": {
                                        "expenses": {
                                            "type": "array",
                                            "items": {
                                                "$ref": "#/components/schemas/Expense"
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            },
            "post": {
                "tags": ["Expenses"],
                "summary": "Add a new expense",
                "requestBody": {
                    "required": true,
                    "content": {
                        "application/json": {
                            "schema": {
                                "$ref": "#/components/schemas/ExpenseInput"
                            },
                            "example": {
                                "description": "Lunch",
                                "amount": 12.5,
                                "category_id": 1,
                                "date": "2026-12-18"
                            }
                        }
                    }
                },
                "responses": {
                    "201": {"description": "Expense added successfully"},
                    "400": {"description": "Invalid request"},
                    "500": {"description": "Failed to add expense"}
                }
            }
        },
        "/api/expenses/{id}": {
            "put": {
                "tags": ["Expenses"],
                "summary": "Update an expense",
                "parameters": [
                    {
                        "name": "id",
                        "in": "path",
                        "required": true,
                        "schema": {"type": "integer"},
                        "description": "Expense ID"
                    }
                ],
                "requestBody": {
                    "required": true,
                    "content": {
                        "application/json": {
                            "schema": {
                                "$ref": "#/components/schemas/ExpenseInput"
                            },
                            "example": {
                                "description": "Updated lunch",
                                "amount": 15,
                                "category_id": 1,
                                "date": "2026-12-18"
                            }
                        }
                    }
                },
                "responses": {
                    "200": {"description": "Expense updated successfully"},
                    "400": {"description": "Invalid request or ID"},
                    "500": {"description": "Failed to update expense"}
                }
            },
            "delete": {
                "tags": ["Expenses"],
                "summary": "Delete an expense",
                "parameters": [
                    {
                        "name": "id",
                        "in": "path",
                        "required": true,
                        "schema": {"type": "integer"},
                        "description": "Expense ID"
                    }
                ],
                "responses": {
                    "200": {"description": "Expense deleted successfully"},
                    "400": {"description": "Invalid expense ID"},
                    "500": {"description": "Failed to delete expense"}
                }
            }
        },
        "/api/budget": {
            "get": {
                "tags": ["Budget"],
                "summary": "Get monthly budget",
                "responses": {
                    "200": {"description": "Budget retrieved"}
                }
            },
            "put": {
                "tags": ["Budget"],
                "summary": "Update monthly budget",
                "requestBody": {
                    "required": true,
                    "content": {
                        "application/json": {
                            "schema": {
                                "type": "object",
                                "required": ["monthlyAmount"],
                                "properties": {
                                    "monthlyAmount": {
                                        "type": "number",
                                        "example": 1800
                                    }
                                }
                            }
                        }
                    }
                },
                "responses": {
                    "200": {"description": "Budget updated"},
                    "400": {"description": "Invalid amount"},
                    "500": {"description": "Failed to update budget"}
                }
            }
        },
        "/api/dashboard": {
            "get": {
                "tags": ["Dashboard"],
                "summary": "Get dashboard information",
                "parameters": [
                    {
                        "name": "month",
                        "in": "query",
                        "required": false,
                        "description": "Selected month in YYYY-MM format",
                        "schema": {
                            "type": "string",
                            "example": "2026-11"
                        }
                    }
                ],
                "responses": {
                    "200": {
                        "description": "Dashboard data including budget status"
                    },
                    "400": {
                        "description": "Invalid month format"
                    }
                }
            }
        },
        "/api/analytics/categories": {
            "get": {
                "tags": ["Analytics"],
                "summary": "Get spending by category",
                "parameters": [
                    {
                        "name": "month",
                        "in": "query",
                        "required": false,
                        "description": "Selected month in YYYY-MM format",
                        "schema": {
                            "type": "string",
                            "example": "2026-11"
                        }
                    }
                ],
                "responses": {
                    "200": {
                        "description": "Category analytics retrieved"
                    },
                    "400": {
                        "description": "Invalid month format"
                    }
                }
            }
        }
    },
    "components": {
        "schemas": {
            "ExpenseInput": {
                "type": "object",
                "required": [
                    "description",
                    "amount",
                    "category_id",
                    "date"
                ],
                "properties": {
                    "description": {
                        "type": "string",
                        "example": "Lunch"
                    },
                    "amount": {
                        "type": "number",
                        "example": 12.5
                    },
                    "category_id": {
                        "type": "integer",
                        "example": 1
                    },
                    "date": {
                        "type": "string",
                        "format": "date",
                        "example": "2026-12-18"
                    }
                }
            },
            "Expense": {
                "allOf": [
                    {
                        "$ref": "#/components/schemas/ExpenseInput"
                    },
                    {
                        "type": "object",
                        "properties": {
                            "id": {"type": "integer"},
                            "category_name": {"type": "string"}
                        }
                    }
                ]
            }
        }
    }
}
        )json";

                crow::response response(openApiJson);

                response.set_header(
                    "Content-Type",
                    "application/json"
                );

                return response;
            });

    // ==========================================
    // 8. SWAGGER UI
    // ==========================================

    CROW_ROUTE(app, "/api/docs")
        ([]()
            {
                const std::string html = R"html(
<!DOCTYPE html>
<html>
<head>
    <title>Majora Budget Manager API</title>

    <link rel="stylesheet"
        href="https://unpkg.com/swagger-ui-dist@5/swagger-ui.css">
</head>

<body>
    <div id="swagger-ui"></div>

    <script src="https://unpkg.com/swagger-ui-dist@5/swagger-ui-bundle.js">
    </script>

    <script>
        window.onload = function()
        {
            SwaggerUIBundle({
                url: "/api/openapi.json",
                dom_id: "#swagger-ui",
                deepLinking: true,
                presets: [
                    SwaggerUIBundle.presets.apis
                ],
                layout: "BaseLayout"
            });
        };
    </script>
</body>
</html>
        )html";

                crow::response response(html);

                response.set_header(
                    "Content-Type",
                    "text/html; charset=utf-8"
                );

                return response;
            });

    // ==========================================
    // 9. START SERVER
    // ==========================================

    std::cout << "Majora Budget Manager API running"
        << std::endl;

    std::cout << "Swagger UI: http://localhost:18080/api/docs"
        << std::endl;

    app.port(18080)
        .multithreaded()
        .run();

    return 0;
}
