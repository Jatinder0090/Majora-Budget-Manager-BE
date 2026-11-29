#ifndef CATEGORY_MANAGER_H
#define CATEGORY_MANAGER_H

#include <vector>
#include <string>

class CategoryManager {

private:
    std::vector<std::string> categories;

public:

    CategoryManager();

    bool addCategory(const std::string& category);

    bool removeCategory(const std::string& category);

    bool categoryExists(const std::string& category) const;

    std::vector<std::string> getCategories() const;

    void displayCategories() const;
};

#endif
