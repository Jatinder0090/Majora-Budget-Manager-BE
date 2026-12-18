
#ifndef ANALYTICS_ROUTES_H
#define ANALYTICS_ROUTES_H

#include "crow.h"

class AnalyticsManager;

void registerAnalyticsRoutes(
    crow::SimpleApp& app,
    AnalyticsManager& analyticsManager
);

#endif
