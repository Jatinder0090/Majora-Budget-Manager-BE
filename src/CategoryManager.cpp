#include "CategoryManager.h"
#include <iostream>
#include <algorithm>

CategoryManager::CategoryManager() {

    categories = {
        "Food",
        "Transport",
        "Shopping",
        "Bills",
        "Entertainment",
        "Healthcare",
        "Other"
    };
}

bool CategoryManager::categoryExists(
    const std::string& category) const {

    return std::find(
        categories.begin(),
        categories.end(),
        category
    ) != categories.end();
}

bool CategoryManager::addCategory(
    const std::string& category) {

    if (category.empty() || categoryExists(category)) {
        return false;
    }

    categories.push_back(category);

    return true;
}

bool CategoryManager::removeCategory(
    const std::string& category) {

    auto it = std::find(
        categories.begin(),
        categories.end(),
        category
    );

    if (it == categories.end()) {
        return false;
    }

    categories.erase(it);

    return true;
}

std::vector<std::string>
CategoryManager::getCategories() const {

    return categories;
}

void CategoryManager::displayCategories() const {

    std::cout << "\n--- MAJORA Categories ---\n";

    for (int i = 0; i < categories.size(); i++) {

        std::cout << i + 1 << ". "
                  << categories[i] << '\n';
    }
}
