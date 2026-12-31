add_login_test(AccountDbSql_test)
add_login_test(AccountDbConfig_test)

set(LOGIN_TESTS ${LOGIN_TESTS} PARENT_SCOPE)
if(ENABLE_DB_INTEGRATION_TESTS)
    add_database_contract_test(AccountDbContract login)
endif()
