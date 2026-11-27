cmake_minimum_required(VERSION 3.20)
project(MobileMoneyDesktop LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SQLite3 REQUIRED)
add_executable(MobileMoneyDesktop WIN32 main.cpp)
target_link_libraries(MobileMoneyDesktop PRIVATE SQLite::SQLite3 comctl32)
target_compile_definitions(MobileMoneyDesktop PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
