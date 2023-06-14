cmake_minimum_required(VERSION 3.2)
cmake_policy(VERSION 3.25)
project(test_datafeed)

include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
)
FetchContent_MakeAvailable(googletest)

file(GLOB src
    local_book_tests.cpp
    ../latinex_config.cpp
)

add_executable(test_datafeed ${src} )

target_link_libraries( test_datafeed
    GTest::gtest
    GTest::gtest_main
)
