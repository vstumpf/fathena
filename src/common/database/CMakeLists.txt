find_package(Boost 1.88 REQUIRED COMPONENTS charconv)
find_package(OpenSSL REQUIRED)
find_package(Threads REQUIRED)

add_library(boost_mysql_connection BoostMySqlConnection.cpp)
target_compile_definitions(boost_mysql_connection PUBLIC BOOST_MYSQL_SEPARATE_COMPILATION)
target_link_libraries(boost_mysql_connection PUBLIC Boost::charconv OpenSSL::SSL Threads::Threads common)
