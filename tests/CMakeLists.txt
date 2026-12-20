FetchContent_Declare(googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.17.0
    GIT_SHALLOW TRUE
    FIND_PACKAGE_ARGS NAMES GTest
)
FetchContent_MakeAvailable(googletest)

add_executable(nc_tests
    AppTest.cpp
    CliTest.cpp
    ConnectionTest.cpp
    SessionTest.cpp
)
target_link_libraries(nc_tests PRIVATE nc_core nc_warnings GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(nc_tests PROPERTIES TIMEOUT 10)
