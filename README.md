# MAJORA – Personal Expense Tracker

## Person 2: Analytics, Categories and Budget Management

### Project Description

This module is responsible for financial calculations,
expense categories, budget management and spending statistics
within the MAJORA Personal Expense Tracker.

### 1. Analytics

The Analytics module provides:

- Calculate total expenses.
- Calculate monthly expenses.
- Calculate average transaction amount.
- Calculate spending per category.
- Identify the biggest spending category.
- Generate monthly financial summaries.
- Sort expenses by amount.

### 2. Category Management

The CategoryManager module provides:

- Display default categories.
- Add custom categories.
- Remove categories.
- Check whether a category exists.

Default categories:

- Food
- Transport
- Shopping
- Bills
- Entertainment
- Healthcare
- Other

### 3. Budget Management

The BudgetManager module provides:

- Set monthly budgets.
- Set category budgets.
- Calculate remaining budget.
- Calculate budget usage percentage.
- Display budget warnings.
- Check category budget limits.

### Technologies

- C++17
- Standard C++ Library
- Vectors
- Structs
- Functions
- Classes
- Loops and conditions
- Maps
- Sorting

### Date Format

All expense dates must use:

YYYY-MM-DD

Monthly calculations use:

YYYY-MM

Example:

2026-11

### Compilation

Create a build folder:

mkdir build

Navigate to it:

cd build

Configure the project:

cmake ..

Compile:

cmake --build .

Run the generated executable.

### Integration with Other Members

This module receives expense records through a shared
vector of Expense structures.

The Expense structure must be identical to the one
used by Person 1.

The Analytics and BudgetManager modules can be connected
to Person 3's Crow API.

### Important Integration Notes

The current budget information is stored in memory.

To preserve budgets after restarting the application,
budget information should eventually be saved through
the shared CSV file management system.

### Author

MAJORA – Person 2

Responsibilities:
- Analytics
- Category Management
- Budget Management
