add_library(petdb PetDbSql.cpp)
target_link_libraries(petdb PUBLIC common)

target_sources(petdb PRIVATE PetDbFactory.cpp)
if(ENABLE_BOOST_MYSQL)
    target_sources(petdb PRIVATE PetDbBoostMySql.cpp)
    target_compile_definitions(petdb PUBLIC ENABLE_BOOST_MYSQL)
    target_link_libraries(petdb PUBLIC boost_mysql_connection)
endif()
