
#ifndef CATEGORY_MANAGER_H
#define CATEGORY_MANAGER_H

#include <vector>
#include <string>

class Database;

struct Category {
    int id;
    std::string name;
    std::string color;
    std::string tint;
    std::string text_color;
};

class CategoryManager {

private:
    Database* database;

public:
    CategoryManager(Database& db);

    std::vector<Category> getCategoriesFromDatabase() const;

    bool addCategoryToDatabase(const Category& category);
};

#endif
