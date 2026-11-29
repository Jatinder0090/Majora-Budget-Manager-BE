#include "BudgetManager.h"

bool BudgetManager::setMonthlyBudget(
    const std::string& month,
    double amount) {

    if (month.empty() || amount <= 0) {
        return false;
    }

    monthlyBudgets[month] = amount;

    return true;
}

bool BudgetManager::setCategoryBudget(
    const std::string& category,
    double amount) {

    if (category.empty() || amount <= 0) {
        return false;
    }

    categoryBudgets[category] = amount;

    return true;
}

double BudgetManager::getMonthlyBudget(
    const std::string& month) const {

    auto it = monthlyBudgets.find(month);

    if (it == monthlyBudgets.end()) {
        return 0;
    }

    return it->second;
}

double BudgetManager::getCategoryBudget(
    const std::string& category) const {

    auto it = categoryBudgets.find(category);

    if (it == categoryBudgets.end()) {
        return 0;
    }

    return it->second;
}

double BudgetManager::calculateRemainingBudget(
    const std::string& month,
    double totalSpent) const {

    return getMonthlyBudget(month) - totalSpent;
}

double BudgetManager::calculateBudgetPercentage(
    const std::string& month,
    double totalSpent) const {

    double budget = getMonthlyBudget(month);

    if (budget <= 0) {
        return 0;
    }

    return (totalSpent / budget) * 100;
}

std::string BudgetManager::checkBudgetStatus(
    const std::string& month,
    double totalSpent) const {

    double budget = getMonthlyBudget(month);

    if (budget <= 0) {
        return "No budget set";
    }

    double percentage =
        calculateBudgetPercentage(month, totalSpent);

    if (percentage >= 100) {
        return "Budget exceeded!";
    }
    else if (percentage >= 80) {
        return "Warning: 80% of budget reached";
    }
    else {
        return "Budget under control";
    }
}

bool BudgetManager::isCategoryOverBudget(
    const std::string& category,
    double categorySpent) const {

    double budget = getCategoryBudget(category);

    if (budget <= 0) {
        return false;
    }

    return categorySpent > budget;
}
