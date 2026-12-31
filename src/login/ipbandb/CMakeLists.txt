add_library(ipbandb)


target_sources(ipbandb PRIVATE
    "IpBanDbConfig.cpp"
    "IpBanDbSql.cpp")

target_link_libraries(ipbandb PUBLIC
    common)
