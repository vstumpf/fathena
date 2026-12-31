add_library(ipbandb)


target_sources(ipbandb PRIVATE
    "IpBanDbConfig.cpp"
    "IpBanDbFactory.cpp"
    "IpBanDbSql.cpp")

target_link_libraries(ipbandb PUBLIC
    common)

if(ENABLE_BOOST_MYSQL)
    target_sources(ipbandb PRIVATE IpBanDbBoostMySql.cpp)
    target_compile_definitions(ipbandb PUBLIC ENABLE_BOOST_MYSQL)
    target_link_libraries(ipbandb PUBLIC boost_mysql_connection)
endif()
