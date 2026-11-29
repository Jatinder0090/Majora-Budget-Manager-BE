
#include "crow.h"
#include <iostream>

int main()
{
    // Create Crow application
    crow::SimpleApp app;

    // HOME endpoint
    CROW_ROUTE(app, "/")
        ([]() {
        return "Welcome to Majora Budget Manager API!";
            });

    // GET endpoint: Check API status
    CROW_ROUTE(app, "/api/status")
        ([]() {

        crow::json::wvalue response;

        response["status"] = "success";
        response["message"] = "API is running";
        response["application"] = "Majora Budget Manager";

        return response;
            });

    // GET endpoint: Categories
    CROW_ROUTE(app, "/api/categories")
        ([]() {

        crow::json::wvalue response;

        response["status"] = "success";
        response["message"] = "Categories endpoint is working";

        return response;
            });

    // Start server
    std::cout << "==================================" << std::endl;
    std::cout << " MAJORA BUDGET MANAGER API" << std::endl;
    std::cout << " Server: http://localhost:18080" << std::endl;
    std::cout << "==================================" << std::endl;

    app.port(18080)
        .multithreaded()
        .run();

    return 0;
}
