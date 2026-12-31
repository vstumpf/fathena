add_custom_target(char-tests)

function(add_char_db_test library name)
    add_executable(${name} ${library}/${name}.cpp)
    target_link_libraries(${name} PRIVATE ${library} GTest::gtest_main mocks)
    target_include_directories(${name} PRIVATE ${RA_INCLUDE_DIRS})
    set_target_properties(${name} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/test")
    gtest_discover_tests(${name})
    add_dependencies(char-tests ${name})
endfunction()

add_char_db_test(achievementdb AchievementDbSql_test)
add_char_db_test(clandb ClanDbSql_test)
add_char_db_test(elementaldb ElementalDbSql_test)
add_char_db_test(mercenarydb MercenaryDbSql_test)
add_char_db_test(petdb PetDbSql_test)
add_char_db_test(questdb QuestDbSql_test)

if(ENABLE_DB_INTEGRATION_TESTS)
    add_database_contract_test(ElementalDbContract elementaldb)
endif()

if(ENABLE_DB_INTEGRATION_TESTS)
    add_database_contract_test(QuestDbContract questdb)
endif()

if(ENABLE_DB_INTEGRATION_TESTS)
    add_database_contract_test(ClanDbContract clandb)
endif()

if(ENABLE_DB_INTEGRATION_TESTS)
    add_database_contract_test(PetDbContract petdb)
endif()

if(ENABLE_DB_INTEGRATION_TESTS)
    add_database_contract_test(AchievementDbContract achievementdb)
endif()

if(ENABLE_DB_INTEGRATION_TESTS)
    add_database_contract_test(MercenaryDbContract mercenarydb)
endif()
