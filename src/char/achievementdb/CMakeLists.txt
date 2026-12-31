add_library(achievementdb AchievementDbSql.cpp)
target_link_libraries(achievementdb PUBLIC common)

target_sources(achievementdb PRIVATE AchievementDbFactory.cpp)
if(ENABLE_BOOST_MYSQL)
    target_sources(achievementdb PRIVATE AchievementDbBoostMySql.cpp)
    target_compile_definitions(achievementdb PUBLIC ENABLE_BOOST_MYSQL)
    target_link_libraries(achievementdb PUBLIC boost_mysql_connection)
endif()
