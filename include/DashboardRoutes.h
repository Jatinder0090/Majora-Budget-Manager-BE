#ifndef DASHBOARD_ROUTES_H
#define DASHBOARD_ROUTES_H

#include "crow.h"

class DashboardManager;
class BudgetManager;

void registerDashboardRoutes(
    crow::SimpleApp& app,
    DashboardManager& dashboardManager,
    BudgetManager& budgetManager
);

#endif