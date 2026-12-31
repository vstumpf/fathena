add_library(database_fixture DatabaseTestFixture.cpp)
target_link_libraries(database_fixture PUBLIC common GTest::gtest)
target_include_directories(database_fixture PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")

add_custom_target(database-tests DEPENDS login-server char-server)

function(add_database_contract_test name implementation)
    add_executable(${name}_test ${name}_test.cpp)
    target_link_libraries(${name}_test PRIVATE ${implementation} database_fixture GTest::gtest_main)
    add_test(NAME ${name} COMMAND ${name}_test)
    set_tests_properties(${name} PROPERTIES LABELS database RUN_SERIAL TRUE)
    add_dependencies(database-tests ${name}_test)
endfunction()
