#pragma once

#ifndef DASHBOARD_MANAGER_H
#define DASHBOARD_MANAGER_H

#include <string>
#include <vector>
#include "BudgetManager.h"
class Database;

// Spending for one category
struct CategorySpending
{
    std::string category;
    double amount;
};

// Spending for one month
struct MonthlySpending
{
    std::string month;
    double amount;
};

// Complete dashboard data
struct DashboardData
{
    std::string month;

    double totalExpenses = 0.0;
    double monthlyBudget = 0.0;
    double remaining = 0.0;

    int transactionCount = 0;

    std::vector<CategorySpending> categorySpending;
    std::vector<MonthlySpending> monthlyTrend;
};

class DashboardManager
{
private:
    Database* database;

    double getMonthlyBudget() const;

    double getTotalExpenses(
        const std::string& startDate,
        const std::string& endDate
    ) const;

    int getTransactionCount(
        const std::string& startDate,
        const std::string& endDate
    ) const;

    std::vector<CategorySpending> getCategorySpending(
        const std::string& startDate,
        const std::string& endDate
    ) const;

    std::vector<MonthlySpending> getMonthlyTrend(
        int year,
        int month
    ) const;

public:
    explicit DashboardManager(Database& db);

    DashboardData getDashboardData(
        int year,
        int month
    ) const;
};

#endif
