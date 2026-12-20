cmake_minimum_required(VERSION 4.2.3)
project(nc CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Boost 1.90 CONFIG REQUIRED)
find_package(Threads REQUIRED)

include(FetchContent)
FetchContent_Declare(CLI11
    GIT_REPOSITORY https://github.com/CLIUtils/CLI11.git
    GIT_TAG v2.7.2
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(CLI11)

add_library(nc_warnings INTERFACE)
target_compile_options(nc_warnings INTERFACE -Wall -Wextra -Wpedantic -Wshadow -Wconversion)

add_subdirectory(src)
add_subdirectory(app)

option(BUILD_TESTS "Build unit tests" OFF)
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
