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

add_executable(nc
    src/main.cpp
    src/Cli.cpp
    src/Connection.cpp
)

target_include_directories(nc PRIVATE include)

target_link_libraries(nc PRIVATE
    Boost::headers
    Threads::Threads
    CLI11::CLI11
)

target_precompile_headers(nc PRIVATE 
    <boost/asio.hpp>
    <CLI/CLI.hpp>
)

target_compile_options(nc PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Wconversion)
