cmake_minimum_required(VERSION 3.2)
set(CMAKE_CXX_STANDARD 17)

project(datafeed_server)

find_package( Boost 1.62 REQUIRED)

add_executable(datafeed_server server.cpp)
target_include_directories(datafeed_server PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../websocketpp
    ${Boost_INCLUDE_DIR}
)

