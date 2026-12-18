
cmake_minimum_required(VERSION 3.16)

set(CMAKE_TOOLCHAIN_FILE
    "C:/vcpkg/scripts/buildsystems/vcpkg.cmake"
    CACHE STRING ""
)

project(MAJORA_Person2)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Dependencies
find_package(Crow CONFIG REQUIRED)
find_package(ODBC REQUIRED)


# ==========================================
# TEST EXECUTABLE
# ==========================================

add_executable(MAJORA_Person2
    tests/test_main.cpp
    ${PROJECT_SOURCES}
)

target_include_directories(MAJORA_Person2 PRIVATE include)

# ==========================================
# API EXECUTABLE
# ==========================================

add_executable(MAJORA_API
    src/api_main.cpp
    ${PROJECT_SOURCES}
    src/Database.cpp
    src/CategoryManager.cpp
    src/ExpenseManager.cpp
    src/ExpenseRoutes.cpp
    src/DashboardManager.cpp
    src/DashboardRoutes.cpp
src/BudgetManager.cpp
src/BudgetRoutes.cpp
src/AnalyticsManager.cpp
src/AnalyticsRoutes.cpp
)

target_include_directories(MAJORA_API PRIVATE include)

target_link_libraries(MAJORA_API PRIVATE
    Crow::Crow
    ODBC::ODBC
)

target_link_libraries(MAJORA_Person2 PRIVATE
    ODBC::ODBC
)
