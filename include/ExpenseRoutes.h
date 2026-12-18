#pragma once

#ifndef EXPENSE_ROUTES_H
#define EXPENSE_ROUTES_H

#include "crow.h"

class ExpenseManager;

// Register all expense-related API routes
void registerExpenseRoutes(crow::SimpleApp& app, ExpenseManager& expenseManager);

#endif
