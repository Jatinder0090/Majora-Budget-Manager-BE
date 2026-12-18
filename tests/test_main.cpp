
#include <iostream>
#include <iomanip>

#include "BudgetManager.h"

int main()
{
    BudgetManager budgetManager;

    std::string month = "2026-11";

    std::cout << std::fixed << std::setprecision(2);

    // BUDGET MANAGEMENT

    std::cout << "\n===== MAJORA BUDGET MANAGER =====\n";

    budgetManager.setMonthlyBudget(month, 200.00);
    budgetManager.setCategoryBudget("Food", 50.00);

    // Example spending amount
    double totalSpent = 97.40;

    double remaining =
        budgetManager.calculateRemainingBudget(
            month,
            totalSpent
        );

    double percentage =
        budgetManager.calculateBudgetPercentage(
            month,
            totalSpent
        );

    std::cout << "Monthly budget: EUR 200.00\n";

    std::cout << "Total spent: EUR "
        << totalSpent << '\n';

    std::cout << "Remaining budget: EUR "
        << remaining << '\n';

    std::cout << "Budget used: "
        << percentage << "%\n";

    std::cout << "Budget status: "
        << budgetManager.checkBudgetStatus(
            month,
            totalSpent
        ) << '\n';

    std::cout << "\n===== TEST COMPLETE =====\n";

    return 0;
}
