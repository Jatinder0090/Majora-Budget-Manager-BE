#include <iostream>
#include <iomanip>
#include <vector>

#include "Expense.h"
#include "Analytics.h"
#include "CategoryManager.h"
#include "BudgetManager.h"

int main() {

    std::vector<Expense> expenses = {

        {1, 12.50, "Food", "Lunch", "2026-11-19"},

        {2, 4.00, "Transport", "Bus", "2026-11-19"},

        {3, 45.90, "Shopping", "Jacket", "2026-11-18"},

        {4, 20.00, "Entertainment", "Cinema", "2026-11-18"},

        {5, 15.00, "Food", "Dinner", "2026-10-15"}
    };

    Analytics analytics;

    CategoryManager categoryManager;

    BudgetManager budgetManager;

    std::string month = "2026-11";

    std::cout << std::fixed << std::setprecision(2);

    // ANALYTICS

    std::cout << "\n===== MAJORA ANALYTICS =====\n";

    MonthlySummary summary =
        analytics.generateMonthlySummary(expenses, month);

    std::cout << "Monthly spending: EUR "
              << summary.totalSpent << '\n';

    std::cout << "Average expense: EUR "
              << summary.averageExpense << '\n';

    std::cout << "Transactions: "
              << summary.transactionCount << '\n';

    std::cout << "Biggest category: "
              << summary.biggestCategory << '\n';

    // CATEGORY SPENDING

    std::cout << "\n===== CATEGORY SPENDING =====\n";

    auto categories =
        analytics.calculateCategorySpending(expenses, month);

    for (const auto& item : categories) {

        std::cout << item.category
                  << ": EUR "
                  << item.total << '\n';
    }

    // CATEGORY MANAGEMENT

    std::cout << "\n===== CATEGORY MANAGEMENT =====\n";

    categoryManager.displayCategories();

    std::cout << "\nAdding Travel category: ";

    if (categoryManager.addCategory("Travel")) {
        std::cout << "Successful\n";
    }
    else {
        std::cout << "Failed\n";
    }

    categoryManager.displayCategories();

    // BUDGET MANAGEMENT

    std::cout << "\n===== BUDGET MANAGEMENT =====\n";

    budgetManager.setMonthlyBudget(month, 200.00);

    budgetManager.setCategoryBudget("Food", 50.00);

    double remaining =
        budgetManager.calculateRemainingBudget(
            month,
            summary.totalSpent
        );

    double percentage =
        budgetManager.calculateBudgetPercentage(
            month,
            summary.totalSpent
        );

    std::cout << "Monthly budget: EUR 200.00\n";

    std::cout << "Total spent: EUR "
              << summary.totalSpent << '\n';

    std::cout << "Remaining budget: EUR "
              << remaining << '\n';

    std::cout << "Budget used: "
              << percentage << "%\n";

    std::cout << "Budget status: "
              << budgetManager.checkBudgetStatus(
                     month,
                     summary.totalSpent
                 ) << '\n';

    // SORTING

    std::cout << "\n===== SORTED EXPENSES =====\n";

    auto sorted =
        analytics.sortByAmount(expenses, true);

    for (const Expense& expense : sorted) {

        std::cout << expense.description
                  << " - EUR "
                  << expense.amount << '\n';
    }

    std::cout << "\n===== MAJORA TEST COMPLETE =====\n";

    return 0;
}
