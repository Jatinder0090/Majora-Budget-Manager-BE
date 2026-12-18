#pragma once

#ifndef ANALYTICS_MANAGER_H
#define ANALYTICS_MANAGER_H

#include <string>
#include <vector>

class Database;

struct AnalyticsCategory
{
    int categoryId;
    std::string category;
    std::string color;
    std::string tint;
    std::string text_color;
    double amount;
};

struct AnalyticsData
{
    std::string month;
    double total;
    std::vector<AnalyticsCategory> categories;
};

class AnalyticsManager
{
private:
    Database* database;

public:
    explicit AnalyticsManager(Database& db);

    AnalyticsData getCategoryAnalytics(
        int year,
        int month
    ) const;
};

#endif
