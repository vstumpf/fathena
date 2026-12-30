#include <gtest/gtest.h>

#include <login/accountdb/AccountDbFactory.hpp>
TEST(AccountDbConfigTest, DefaultsAndOverrides) {
	AccountDbConfig config;
	EXPECT_EQ(config.backend, AccountDbBackend::Sql);
	EXPECT_EQ(config.db_hostname, "127.0.0.1");
	EXPECT_EQ(config.db_port, 3306);
	EXPECT_EQ(config.account_table, "login");
	EXPECT_FALSE(config.case_sensitive);
	EXPECT_TRUE(config.setProperty("login_server_socket", "/tmp/test.sock"));
	EXPECT_EQ(config.socket, "/tmp/test.sock");
	EXPECT_TRUE(config.setProperty("login_server_port", "3307"));
	EXPECT_EQ(config.db_port, 3307);
	EXPECT_FALSE(config.setProperty("ipban_db", "other"));
	for (std::string prefix : {"login_server_", ""}) {
		EXPECT_TRUE(config.setProperty(prefix + "global_acc_reg_str_table", prefix + "str"));
		EXPECT_TRUE(config.setProperty(prefix + "global_acc_reg_num_table", prefix + "num"));
		EXPECT_EQ(config.global_acc_reg_str_table, prefix + "str");
		EXPECT_EQ(config.global_acc_reg_num_table, prefix + "num");
	}
}
TEST(AccountDbConfigTest, Selection) {
	AccountDbConfig config;
	config.setProperty("login_server_backend", "unknown");
	EXPECT_FALSE(makeAccountDb(config));
	config.setProperty("login_server_backend", "boost_mysql");
	EXPECT_EQ(config.backend, AccountDbBackend::BoostMySql);
#ifdef ENABLE_BOOST_MYSQL
	EXPECT_TRUE(makeAccountDb(config));
#else
	EXPECT_FALSE(makeAccountDb(config));
#endif
	config.setProperty("login_server_backend", "sql");
	EXPECT_TRUE(makeAccountDb(config));
}
