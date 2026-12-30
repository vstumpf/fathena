add_library(accountdb)


target_sources(accountdb PRIVATE
    "AccountDbConfig.cpp"
    "AccountDbFactory.cpp"
    "AccountDbSql.cpp")

target_link_libraries(accountdb PUBLIC
    common)
