add_library(nc_core STATIC
    App.cpp
    Cli.cpp
    Connection.cpp
    Session.cpp
)

target_include_directories(nc_core PUBLIC ${PROJECT_SOURCE_DIR}/include)

target_link_libraries(nc_core
    PUBLIC
        Boost::headers
        Threads::Threads
        CLI11::CLI11
    PRIVATE
        nc_warnings
)

target_precompile_headers(nc_core PRIVATE
    <boost/asio.hpp>
    <CLI/CLI.hpp>
)
