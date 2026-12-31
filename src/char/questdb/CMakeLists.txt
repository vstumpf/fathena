add_library(questdb QuestDbSql.cpp)
target_link_libraries(questdb PUBLIC common)

target_sources(questdb PRIVATE QuestDbFactory.cpp)
if(ENABLE_BOOST_MYSQL)
    target_sources(questdb PRIVATE QuestDbBoostMySql.cpp)
    target_compile_definitions(questdb PUBLIC ENABLE_BOOST_MYSQL)
    target_link_libraries(questdb PUBLIC boost_mysql_connection)
endif()
