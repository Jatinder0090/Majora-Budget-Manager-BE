#pragma once

#ifndef BUDGET_ROUTES_H
#define BUDGET_ROUTES_H

#include "crow.h"

class BudgetManager;

void registerBudgetRoutes(
    crow::SimpleApp& app,
    BudgetManager& budgetManager
);

#endif
