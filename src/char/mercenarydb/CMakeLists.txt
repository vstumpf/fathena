add_library(mercenarydb MercenaryDbSql.cpp)
target_link_libraries(mercenarydb PUBLIC common)

target_sources(mercenarydb PRIVATE MercenaryDbFactory.cpp)
if(ENABLE_BOOST_MYSQL)
    target_sources(mercenarydb PRIVATE MercenaryDbBoostMySql.cpp)
    target_compile_definitions(mercenarydb PUBLIC ENABLE_BOOST_MYSQL)
    target_link_libraries(mercenarydb PUBLIC boost_mysql_connection)
endif()
