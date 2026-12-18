
#ifndef EXPENSE_MANAGER_H
#define EXPENSE_MANAGER_H

#include <vector>
#include <string>

class Database;

struct DatabaseExpense
{
    int id;
    std::string description;
    double amount;
    int category_id;
    std::string category_name;
    std::string date;
};

class ExpenseManager
{
private:
    Database* database;

public:
    ExpenseManager(Database& db);

    std::vector<DatabaseExpense> getExpensesFromDatabase() const;

    bool addExpenseToDatabase(const DatabaseExpense& expense);

    bool updateExpenseInDatabase(const DatabaseExpense& expense);

    bool deleteExpenseFromDatabase(int id);
};

#endif
