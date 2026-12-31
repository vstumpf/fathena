#include <cstdlib>

#include <login/ipbandb/IpBanDbFactory.hpp>

#include "DatabaseTestFixture.hpp"

namespace {
constexpr uint32 ip = 0xc0a80a2a; // 192.168.10.42

class IpBanDbContractTest : public DatabaseTestFixture {
protected:
	IpBanDbConfig config;
	std::unique_ptr<IpBanDb> db;
	void open() {
		db = makeIpBanDb(config);
		ASSERT_TRUE(db);
		ASSERT_TRUE(db->init());
	}
	void SetUp() override {
		ASSERT_NO_FATAL_FAILURE(connectObserver(config));
		config.ipban_table = "contract_bans";
		cloneTable(config.ipban_table, "ipbanlist");
		ASSERT_NO_FATAL_FAILURE(open());
	}
	void add(const std::string& pattern, int minutes = 10) {
		execute("INSERT INTO contract_bans (`list`,btime,rtime) VALUES ('" + pattern + "',NOW(),NOW() + INTERVAL " +
				std::to_string(minutes) + " MINUTE)");
	}
};

TEST_P(IpBanDbContractTest, AddressPatterns) {
	EXPECT_FALSE(db->fetch(ip));
	for (auto pattern : {"192.*.*.*", "192.168.*.*", "192.168.10.*", "192.168.10.42"}) {
		SCOPED_TRACE(pattern);
		add(pattern);
		EXPECT_TRUE(db->fetch(ip));
		EXPECT_FALSE(db->fetch(0xc1a80a2a));
		execute("DELETE FROM contract_bans");
	}
	add("192.168.10.43");
	add("192.168.11.*");
	add("192.169.*.*");
	EXPECT_FALSE(db->fetch(ip));
}
TEST_P(IpBanDbContractTest, ExpirationAndCleanup) {
	add("192.168.10.42", -1);
	add("192.*.*.*", 0);
	EXPECT_FALSE(db->fetch(ip));
	add("192.168.*.*");
	EXPECT_TRUE(db->fetch(ip));
	add("192.168.10.*");
	EXPECT_TRUE(db->fetch(ip));
	ASSERT_TRUE(db->cleanup());
	EXPECT_EQ(scalar("SELECT COUNT(*) FROM contract_bans"), "2");
	EXPECT_EQ(scalar("SELECT COUNT(*) FROM contract_bans WHERE rtime<=NOW()"), "0");
	EXPECT_TRUE(db->cleanup());
	EXPECT_TRUE(db->fetch(ip));
}
TEST_P(IpBanDbContractTest, CreateOnCustomTable) {
	std::string reason = "O'Neil \\ 猫";
	execute("SET @started=NOW()");
	ASSERT_TRUE(db->create(ip, 17, reason));
	EXPECT_EQ(scalar("SELECT `list` FROM contract_bans"), "192.168.10.*");
	EXPECT_EQ(scalar("SELECT reason FROM contract_bans"), reason);
	EXPECT_EQ(scalar("SELECT btime BETWEEN @started AND NOW() AND rtime=btime + INTERVAL 17 MINUTE FROM contract_bans"),
			  "1");
	EXPECT_TRUE(db->fetch(ip + 1));
	EXPECT_FALSE(db->fetch(ip + 256));
}
TEST_P(IpBanDbContractTest, MissingTable) {
	execute("DROP TABLE contract_bans");
	EXPECT_TRUE(db->fetch(ip));
	EXPECT_FALSE(db->create(ip, 1, "test"));
	EXPECT_FALSE(db->cleanup());
}
TEST_P(IpBanDbContractTest, SessionRecovery) {
	ASSERT_TRUE(db->create(ip + 256, 1, "before disconnect"));
	// Legacy clients may reconnect transparently and read the active ban.
	if (GetParam() == DatabaseBackend::Sql) {
		add("192.168.10.*");
	}
	disconnectBackend();
	EXPECT_TRUE(db->fetch(ip));
	execute("DELETE FROM contract_bans");
	EXPECT_FALSE(db->fetch(ip));
	ASSERT_TRUE(db->create(ip, 1, "after disconnect"));
	EXPECT_TRUE(db->fetch(ip));
}
TEST_P(IpBanDbContractTest, UnixSocket) {
	if (GetParam() != DatabaseBackend::BoostMySql || !std::getenv("FATHENA_TEST_SOCKET")) {
		GTEST_SKIP();
	}
	config.socket = std::getenv("FATHENA_TEST_SOCKET");
	config.db_port = 1;
	ASSERT_NO_FATAL_FAILURE(open());
	EXPECT_FALSE(db->fetch(ip));
}
INSTANTIATE_TEST_SUITE_P(Backends, IpBanDbContractTest, databaseBackends());
} // namespace
