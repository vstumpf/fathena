#include <gtest/gtest.h>

#include <login/accountdb/AccountDbConfig.hpp>
#include <login/ipbandb/IpBanDbFactory.hpp>

TEST(IpBanDbConfigTest, DefaultsAndOverrides) {
	IpBanDbConfig c;
	EXPECT_EQ(c.backend, DatabaseBackend::Sql);
	EXPECT_EQ(c.db_hostname, "127.0.0.1");
	EXPECT_EQ(c.db_port, 3306);
	EXPECT_EQ(c.db_username, "ragnarok");
	EXPECT_TRUE(c.db_password.empty());
	EXPECT_EQ(c.db_database, "ragnarok");
	EXPECT_EQ(c.ipban_table, "ipbanlist");
	EXPECT_FALSE(c.setProperty("ipban_enable", "yes"));
	c.setProperty("ipban_db_ip", "localhost");
	c.setProperty("ipban_db_port", "3307");
	c.setProperty("ipban_db_id", "user");
	c.setProperty("ipban_db_pw", "secret");
	c.setProperty("ipban_db_db", "bans");
	c.setProperty("ipban_db_socket", "/tmp/test.sock");
	c.setProperty("ipban_codepage", "ascii");
	EXPECT_EQ(c.db_hostname, "localhost");
	EXPECT_EQ(c.db_port, 3307);
	EXPECT_EQ(c.db_username, "user");
	EXPECT_EQ(c.db_password, "secret");
	EXPECT_EQ(c.db_database, "bans");
	EXPECT_EQ(c.socket, "/tmp/test.sock");
	EXPECT_EQ(c.codepage, "ascii");
	for (auto key : {"ipban_db_ipban_table", "ipban_table", "ipban_ipban_table"}) {
		EXPECT_TRUE(c.setProperty(key, key));
		EXPECT_EQ(c.ipban_table, key);
	}
}
TEST(IpBanDbConfigTest, IndependentSelection) {
	AccountDbConfig accounts;
	IpBanDbConfig bans;
	EXPECT_FALSE(accounts.setProperty("ipban_db_backend", "boost_mysql"));
	EXPECT_FALSE(bans.setProperty("login_server_backend", "boost_mysql"));
	bans.setProperty("ipban_db_backend", "unknown");
	EXPECT_FALSE(makeIpBanDb(bans));
	bans.setProperty("ipban_db_backend", "boost_mysql");
	EXPECT_EQ(accounts.backend, DatabaseBackend::Sql);
	EXPECT_EQ(bans.backend, DatabaseBackend::BoostMySql);
#ifdef ENABLE_BOOST_MYSQL
	EXPECT_TRUE(makeIpBanDb(bans));
#else
	EXPECT_FALSE(makeIpBanDb(bans));
#endif
	bans.setProperty("ipban_db_backend", "sql");
	EXPECT_TRUE(makeIpBanDb(bans));
}
