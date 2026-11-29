#include "Analytics.h"
#include <algorithm>

double Analytics::calculateTotal(
    const std::vector<Expense>& expenses) {

    double total = 0;

    for (const Expense& expense : expenses) {
        total += expense.amount;
    }

    return total;
}

double Analytics::calculateMonthlyTotal(
    const std::vector<Expense>& expenses,
    const std::string& month) {

    double total = 0;

    for (const Expense& expense : expenses) {

        if (expense.date.size() >= 7 &&
            expense.date.substr(0, 7) == month) {

            total += expense.amount;
        }
    }

    return total;
}

double Analytics::calculateAverage(
    const std::vector<Expense>& expenses) {

    if (expenses.empty()) {
        return 0;
    }

    return calculateTotal(expenses) / expenses.size();
}

std::vector<CategorySpending>
Analytics::calculateCategorySpending(
    const std::vector<Expense>& expenses,
    const std::string& month) {

    std::vector<CategorySpending> results;

    for (const Expense& expense : expenses) {

        if (expense.date.size() < 7 ||
            expense.date.substr(0, 7) != month) {
            continue;
        }

        bool found = false;

        for (CategorySpending& item : results) {

            if (item.category == expense.category) {
                item.total += expense.amount;
                found = true;
                break;
            }
        }

        if (!found) {
            results.push_back({
                expense.category,
                expense.amount
            });
        }
    }

    return results;
}

std::string Analytics::findBiggestCategory(
    const std::vector<Expense>& expenses,
    const std::string& month) {

    std::vector<CategorySpending> categories =
        calculateCategorySpending(expenses, month);

    if (categories.empty()) {
        return "No expenses";
    }

    CategorySpending biggest = categories[0];

    for (const CategorySpending& item : categories) {

        if (item.total > biggest.total) {
            biggest = item;
        }
    }

    return biggest.category;
}

MonthlySummary Analytics::generateMonthlySummary(
    const std::vector<Expense>& expenses,
    const std::string& month) {

    MonthlySummary summary{};

    std::vector<Expense> monthlyExpenses;

    for (const Expense& expense : expenses) {

        if (expense.date.size() >= 7 &&
            expense.date.substr(0, 7) == month) {

            monthlyExpenses.push_back(expense);
        }
    }

    summary.totalSpent =
        calculateTotal(monthlyExpenses);

    summary.transactionCount =
        static_cast<int>(monthlyExpenses.size());

    summary.averageExpense =
        calculateAverage(monthlyExpenses);

    summary.biggestCategory =
        findBiggestCategory(expenses, month);

    std::vector<CategorySpending> categories =
        calculateCategorySpending(expenses, month);

    summary.biggestCategoryAmount = 0;

    for (const CategorySpending& item : categories) {

        if (item.total > summary.biggestCategoryAmount) {
            summary.biggestCategoryAmount = item.total;
        }
    }

    return summary;
}

std::vector<Expense> Analytics::sortByAmount(
    const std::vector<Expense>& expenses,
    bool descending) {

    std::vector<Expense> sorted = expenses;

    std::sort(
        sorted.begin(),
        sorted.end(),
        [descending](const Expense& a, const Expense& b) {

            if (descending) {
                return a.amount > b.amount;
            }

            return a.amount < b.amount;
        }
    );

    return sorted;
}
