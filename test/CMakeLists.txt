cmake_minimum_required(VERSION 3.2)
cmake_policy(VERSION 3.25)
project(test_datafeed)

include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
)
FetchContent_MakeAvailable(googletest)

find_package( Protobuf 1.0 REQUIRED)
find_package( Threads )

file(GLOB proto_generated
    ../build/account.pb.cc
    ../build/lists.pb.cc
    ../build/login.pb.cc
    ../build/order.pb.cc
    ../build/stock.pb.cc
    ../build/subscription.pb.cc
)

file(GLOB src
    local_book_tests.cpp
    client_tests.cpp
    ../datafeed_websocket_client.cpp
    ../datafeed_server.cpp
    ../client_connection.cpp
    ../risk_module.cpp
    ../fix_client.cpp
    ../fix_session_client.cpp
    ../date_util.cpp
    ${LATINEX_EXCHANGE_DIR}/src/latinex_config.cpp
    ${LATINEX_EXCHANGE_DIR}/src/exchange_client.cpp
    ${LATINEX_EXCHANGE_DIR}/src/exchange_server.cpp
    ${LATINEX_EXCHANGE_DIR}/src/Myfix_classes.cpp
    ${LATINEX_EXCHANGE_DIR}/src/Myfix_types.cpp
    ${LATINEX_EXCHANGE_DIR}/src/Myfix_traits.cpp
    ${LATINEX_EXCHANGE_DIR}/src/server.cpp
    ${LATINEX_EXCHANGE_DIR}/src/client.cpp
    ${LATINEX_EXCHANGE_DIR}/src/helper.cpp
    ${LATINEX_EXCHANGE_DIR}/src/market.cpp
    ${LATINEX_EXCHANGE_DIR}/src/order.cpp
    ${LATINEX_EXCHANGE_DIR}/src/logger.cpp
    ../db/db_connection.cpp
    ../db/inversionista.cpp
    ../db/inversionista_identidad.cpp
    ../db/inversionista_watchlist.cpp
    ../db/valor.cpp
    ../db/emisor.cpp
    ../db/bar.cpp
    ../db/portfolio_entry.cpp
    ../db/account.cpp
    ../db/order.cpp
    ../db/order_history.cpp
    ../db/order_status.cpp
    ../db/representante.cpp
    ../latinex_exchange/nasdaq_itch_ouch/src/soup_bin_connection.cpp
    ../latinex_exchange/nasdaq_itch_ouch/src/soup_bin_timer.cpp
    ${proto_generated}
)

add_executable(test_datafeed ${src} )

target_include_directories( test_datafeed PRIVATE
    ../rapidjson/include
    ../../fix8_install/include
    ../latinex_exchange/liquibook/src
    ../latinex_exchange/nasdaq_itch_ouch/include
    ../latinex_exchange/src
    ../../websocketpp    
    ${CMAKE_CURRENT_BINARY_DIR}/..     # protobuf generated headers
    ../db
    ../
)

target_link_libraries( test_datafeed
    GTest::gtest
    GTest::gtest_main
    ${ZMQ_LIB_DIR}/libzmq${CMAKE_SHARED_LIBRARY_SUFFIX}
    ${MYSQL_LIB_DIR}/libmysqlcppconn${CMAKE_SHARED_LIBRARY_SUFFIX}
    ${FIX8_LIB_DIR}/libfix8${CMAKE_SHARED_LIBRARY_SUFFIX}
    ${POCO_LIB_DIR}/libPocoFoundation${CMAKE_SHARED_LIBRARY_SUFFIX}
    ${POCO_LIB_DIR}/libPocoNet${CMAKE_SHARED_LIBRARY_SUFFIX}
    protobuf::libprotobuf
    Threads::Threads
)
