cmake_minimum_required(VERSION 3.2)
set(CMAKE_CXX_STANDARD 17)

project(datafeed_server)

set(LATINEX_EXCHANGE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/latinex_exchange)
if (APPLE)
    set(MYSQL_DIR /usr/local/mysql-connector-c++-8.0.16)
    set(MYSQL_INCLUDE_DIR ${MYSQL_DIR})
    set(MYSQL_LIB_DIR ${MYSQL_DIR}/lib64)
    set(ZMQ_LIB_DIR /usr/local/Cellar/zeromq/4.3.4/lib)
else(APPLE)
    set(ZMQ_LIB_DIR /usr/lib/x86_64-linux-gnu)
    set(MYSQL_LIB_DIR ${ZMQ_LIB_DIR})
    set(FIX8_DIR /home/jmjatlanta/Development/cpp/fix8_install)
    set(FIX8_LIB_DIR ${FIX8_DIR}/lib)
    set(POCO_DIR /home/jmjatlanta/Development/cpp/poco)
    set(POCO_LIB_DIR ${POCO_DIR}/cmake-build/lib)
endif(APPLE)

#add_subdirectory(db)
add_subdirectory(test)
add_subdirectory(latinex_exchange)
add_subdirectory(latinex_website)

find_package( Boost 1.62 REQUIRED)
find_package( Protobuf 1.0 REQUIRED)

protobuf_generate_cpp(PROTO_SRCS PROTO_HDRS 
    proto/login.proto
    proto/lists.proto
    proto/order.proto
    proto/subscription.proto
    proto/stock.proto
    proto/account.proto
)

add_executable(datafeed_server
    main.cpp
    datafeed_server.cpp 
    client_connection.cpp
    risk_module.cpp
    fix_client.cpp
    fix_session_client.cpp
    date_util.cpp
    db/db_connection.cpp
    db/inversionista.cpp
    db/inversionista_identidad.cpp
    db/inversionista_watchlist.cpp
    db/valor.cpp
    db/emisor.cpp
    db/bar.cpp
    db/portfolio_entry.cpp
    db/account.cpp
    db/order.cpp
    db/order_history.cpp
    db/order_status.cpp
    db/representante.cpp
    ${LATINEX_EXCHANGE_DIR}/src/latinex_config.cpp
    ${LATINEX_EXCHANGE_DIR}/src/exchange_client.cpp
    ${LATINEX_EXCHANGE_DIR}/src/Myfix_classes.cpp
    ${LATINEX_EXCHANGE_DIR}/src/Myfix_types.cpp
    ${LATINEX_EXCHANGE_DIR}/src/Myfix_traits.cpp
    ${LATINEX_EXCHANGE_DIR}/src/client.cpp
    ${LATINEX_EXCHANGE_DIR}/src/helper.cpp
    ${LATINEX_EXCHANGE_DIR}/src/logger.cpp
    ${LATINEX_EXCHANGE_DIR}/nasdaq_itch_ouch/src/soup_bin_connection.cpp
    ${LATINEX_EXCHANGE_DIR}/nasdaq_itch_ouch/src/soup_bin_timer.cpp
    ${PROTO_SRCS}
    ${PROTO_HDRS}
)

target_include_directories(datafeed_server PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../websocketpp
    ${CMAKE_CURRENT_BINARY_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/rapidjson/include
    ${Boost_INCLUDE_DIR}
    ${MYSQL_INCLUDE_DIR}
    ${MYSQL_DIR}/include/jdbc
    ${LATINEX_EXCHANGE_DIR}/src
    ${LATINEX_EXCHANGE_DIR}/liquibook/src
    ${LATINEX_EXCHANGE_DIR}/nasdaq_itch_ouch/include
    ${POCO_INCLUDE_DIR}
    ${FIX8_DIR}/include
)

target_link_libraries(datafeed_server
    ${ZMQ_LIB_DIR}/libzmq${CMAKE_SHARED_LIBRARY_SUFFIX}
    ${MYSQL_LIB_DIR}/libmysqlcppconn${CMAKE_SHARED_LIBRARY_SUFFIX}
    ${FIX8_LIB_DIR}/libfix8${CMAKE_SHARED_LIBRARY_SUFFIX}
    ${POCO_LIB_DIR}/libPocoFoundation${CMAKE_SHARED_LIBRARY_SUFFIX}
    ${POCO_LIB_DIR}/libPocoNet${CMAKE_SHARED_LIBRARY_SUFFIX}
    protobuf::libprotobuf
)

