add_library(accountdb)


target_sources(accountdb PRIVATE
    "AccountDbConfig.cpp"
    "AccountDbFactory.cpp"
    "AccountDbSql.cpp")

target_link_libraries(accountdb PUBLIC
    common)

if(ENABLE_BOOST_MYSQL)
    target_sources(accountdb PRIVATE AccountDbBoostMySql.cpp)
    target_compile_definitions(accountdb PUBLIC ENABLE_BOOST_MYSQL)
    target_link_libraries(accountdb PUBLIC boost_mysql_connection)
endif()
