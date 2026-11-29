#ifndef ANALYTICS_H
#define ANALYTICS_H

#include "Expense.h"
#include <vector>
#include <string>

struct CategorySpending {
    std::string category;
    double total;
};

struct MonthlySummary {
    double totalSpent;
    double averageExpense;
    int transactionCount;
    std::string biggestCategory;
    double biggestCategoryAmount;
};

class Analytics {
public:

    double calculateTotal(
        const std::vector<Expense>& expenses
    );

    double calculateMonthlyTotal(
        const std::vector<Expense>& expenses,
        const std::string& month
    );

    double calculateAverage(
        const std::vector<Expense>& expenses
    );

    std::vector<CategorySpending> calculateCategorySpending(
        const std::vector<Expense>& expenses,
        const std::string& month
    );

    std::string findBiggestCategory(
        const std::vector<Expense>& expenses,
        const std::string& month
    );

    MonthlySummary generateMonthlySummary(
        const std::vector<Expense>& expenses,
        const std::string& month
    );

    std::vector<Expense> sortByAmount(
        const std::vector<Expense>& expenses,
        bool descending = true
    );
};

#endif
