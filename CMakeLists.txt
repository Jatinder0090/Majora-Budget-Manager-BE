
cmake_minimum_required(VERSION 3.16)

set(CMAKE_TOOLCHAIN_FILE
    "C:/vcpkg/scripts/buildsystems/vcpkg.cmake"
    CACHE STRING ""
)

project(MAJORA_Person2)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Crow CONFIG REQUIRED)

set(PROJECT_SOURCES
    src/Analytics.cpp
    src/CategoryManager.cpp
    src/BudgetManager.cpp
)

# Existing tests
add_executable(MAJORA_Person2
    tests/test_main.cpp
    ${PROJECT_SOURCES}
)

target_include_directories(MAJORA_Person2 PRIVATE include)

# API executable
add_executable(MAJORA_API
    src/api_main.cpp
    ${PROJECT_SOURCES}
)

target_include_directories(MAJORA_API PRIVATE include)

target_link_libraries(MAJORA_API PRIVATE Crow::Crow)
