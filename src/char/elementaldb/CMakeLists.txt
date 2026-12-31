add_library(elementaldb ElementalDbSql.cpp)
target_link_libraries(elementaldb PUBLIC common)

target_sources(elementaldb PRIVATE ElementalDbFactory.cpp)
if(ENABLE_BOOST_MYSQL)
    target_sources(elementaldb PRIVATE ElementalDbBoostMySql.cpp)
    target_compile_definitions(elementaldb PUBLIC ENABLE_BOOST_MYSQL)
    target_link_libraries(elementaldb PUBLIC boost_mysql_connection)
endif()
