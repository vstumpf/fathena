add_library(clandb ClanDbSql.cpp)
target_link_libraries(clandb PUBLIC common)

target_sources(clandb PRIVATE ClanDbFactory.cpp)
if(ENABLE_BOOST_MYSQL)
    target_sources(clandb PRIVATE ClanDbBoostMySql.cpp)
    target_compile_definitions(clandb PUBLIC ENABLE_BOOST_MYSQL)
    target_link_libraries(clandb PUBLIC boost_mysql_connection)
endif()
