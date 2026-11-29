#ifndef BUDGET_MANAGER_H
#define BUDGET_MANAGER_H

#include <string>
#include <map>

class BudgetManager {

private:
    std::map<std::string, double> monthlyBudgets;
    std::map<std::string, double> categoryBudgets;

public:

    bool setMonthlyBudget(
        const std::string& month,
        double amount
    );

    bool setCategoryBudget(
        const std::string& category,
        double amount
    );

    double getMonthlyBudget(
        const std::string& month
    ) const;

    double getCategoryBudget(
        const std::string& category
    ) const;

    double calculateRemainingBudget(
        const std::string& month,
        double totalSpent
    ) const;

    double calculateBudgetPercentage(
        const std::string& month,
        double totalSpent
    ) const;

    std::string checkBudgetStatus(
        const std::string& month,
        double totalSpent
    ) const;

    bool isCategoryOverBudget(
        const std::string& category,
        double categorySpent
    ) const;
};

#endif
