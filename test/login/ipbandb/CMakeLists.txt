add_login_test(IpBanDbSql_test)
add_login_test(IpBanDbConfig_test)

set(LOGIN_TESTS ${LOGIN_TESTS} PARENT_SCOPE)

if(ENABLE_DB_INTEGRATION_TESTS)
    add_database_contract_test(IpBanDbContract login)
endif()
