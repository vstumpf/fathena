#include <cstdlib>
#include <cstring>

#include <login/accountdb/AccountDbFactory.hpp>

#include "DatabaseTestFixture.hpp"
namespace {
class AccountDbContractTest : public DatabaseTestFixture {
protected:
	AccountDbConfig config;
	std::unique_ptr<AccountDb> db;
	void open() {
		db.reset();
		db = makeAccountDb(config);
		ASSERT_TRUE(db);
		ASSERT_TRUE(db->init());
	}
	void SetUp() override {
		ASSERT_NO_FATAL_FAILURE(connectObserver(config));
		config.account_table = "contract_login";
		config.global_acc_reg_num_table = "contract_num";
		config.global_acc_reg_str_table = "contract_str";
		cloneTable(config.account_table, "login");
		cloneTable(config.global_acc_reg_num_table, "global_acc_reg_num");
		cloneTable(config.global_acc_reg_str_table, "global_acc_reg_str");
		ASSERT_NO_FATAL_FAILURE(open());
	}
	void TearDown() override {
		db.reset();
		DatabaseTestFixture::TearDown();
	}
	MmoAccount account(uint32 id = 42) {
		MmoAccount a{};
		a.account_id = id;
		std::strcpy(a.userid, "O'Neil猫");
		std::strcpy(a.pass, "test");
		a.sex = 'M';
		return a;
	}
};

TEST_P(AccountDbContractTest, Identifiers) {
	auto a = account(0);
	EXPECT_FALSE(db->create(a));
	a.account_id = END_ACCOUNT_NUM + 1;
	EXPECT_FALSE(db->create(a));
	a.account_id = uint32(-1);
	ASSERT_TRUE(db->create(a));
	EXPECT_EQ(a.account_id, START_ACCOUNT_NUM);
	EXPECT_FALSE(db->create(a));
	a.account_id = uint32(-1);
	ASSERT_TRUE(db->create(a));
	EXPECT_EQ(a.account_id, START_ACCOUNT_NUM + 1);
	a.account_id = END_ACCOUNT_NUM;
	ASSERT_TRUE(db->create(a));
	a.account_id = uint32(-1);
	EXPECT_FALSE(db->create(a));
}
TEST_P(AccountDbContractTest, Lookup) {
	auto a = account();
	MmoAccount found{};
	EXPECT_FALSE(db->loadFromAccountId(found, 42));
	EXPECT_FALSE(db->loadFromUsername(found, "missing"));
	ASSERT_TRUE(db->create(a));
	ASSERT_TRUE(db->loadFromUsername(found, "o'neil猫"));
	EXPECT_EQ(found.account_id, 42);
	config.case_sensitive = true;
	ASSERT_NO_FATAL_FAILURE(open());
	EXPECT_FALSE(db->loadFromUsername(found, "o'neil猫"));
	EXPECT_TRUE(db->loadFromUsername(found, a.userid));
	a.account_id = 43;
	ASSERT_TRUE(db->create(a));
	EXPECT_FALSE(db->loadFromUsername(found, a.userid));
}
TEST_P(AccountDbContractTest, RoundTrip) {
	auto a = account();
	ASSERT_TRUE(db->create(a));
	EXPECT_EQ(scalar("SELECT lastlogin IS NULL AND birthdate IS NULL FROM contract_login"), "1");
	MmoAccount found{};
	ASSERT_TRUE(db->loadFromAccountId(found, 42));
	EXPECT_STREQ(found.birthdate, "");
	EXPECT_STREQ(found.lastlogin, "");
	std::strcpy(a.userid, "12345678901234567890123");
	std::strcpy(a.pass, "12345678901234567890123456789012");
	std::strcpy(a.email, "test@example.com");
	std::strcpy(a.last_ip, "127.0.0.1");
	std::strcpy(a.pincode, "1234");
	std::strcpy(a.lastlogin, "2024-01-02 03:04:05");
	std::strcpy(a.birthdate, "1994-02-15");
	a.sex = 'F';
	a.char_slots = 7;
	a.group_id = 12;
	a.state = 4000000000u;
	a.logincount = 7654;
	a.unban_time = 1710000001;
	a.expiration_time = 1710000002;
	a.pincode_change = 1710000003;
#ifdef VIP_ENABLE
	a.vip_time = 1710000004;
	a.old_group = 3;
#endif
	ASSERT_TRUE(db->save(a));
	ASSERT_TRUE(db->loadFromAccountId(found, 42));
	EXPECT_STREQ(found.userid, a.userid);
	EXPECT_STREQ(found.pass, a.pass);
	EXPECT_STREQ(found.email, a.email);
	EXPECT_STREQ(found.last_ip, a.last_ip);
	EXPECT_STREQ(found.pincode, a.pincode);
	EXPECT_STREQ(found.lastlogin, a.lastlogin);
	EXPECT_STREQ(found.birthdate, a.birthdate);
	EXPECT_EQ(found.sex, a.sex);
	EXPECT_EQ(found.char_slots, a.char_slots);
	EXPECT_EQ(found.group_id, a.group_id);
	EXPECT_EQ(found.state, a.state);
	EXPECT_EQ(found.logincount, a.logincount);
	EXPECT_EQ(found.unban_time, a.unban_time);
	EXPECT_EQ(found.expiration_time, a.expiration_time);
	EXPECT_EQ(found.pincode_change, a.pincode_change);
#ifdef VIP_ENABLE
	EXPECT_EQ(found.vip_time, a.vip_time);
	EXPECT_EQ(found.old_group, a.old_group);
#endif
}
TEST_P(AccountDbContractTest, Registries) {
	const std::string key = "k'猫";
	for (int64_t v : {INT64_MAX, INT64_MIN}) {
		db->saveGlobalAccRegNum(42, key, 7, static_cast<uint64>(v));
		auto rows = db->loadGlobalAccRegNum(42);
		ASSERT_EQ(rows.size(), 1);
		EXPECT_EQ(rows[0].key, key);
		EXPECT_EQ(rows[0].index, 7);
		EXPECT_EQ(rows[0].value, static_cast<uint64>(v));
		EXPECT_EQ(scalar("SELECT value FROM contract_num"), std::to_string(v));
	}
	db->saveGlobalAccRegNum(42, key, 7, 0);
	EXPECT_TRUE(db->loadGlobalAccRegNum(42).empty());
	db->saveGlobalAccRegStr(42, key, 1, "initial");
	db->saveGlobalAccRegStr(42, key, 1, "'猫\\");
	auto rows = db->loadGlobalAccRegStr(42);
	ASSERT_EQ(rows.size(), 1);
	EXPECT_EQ(rows[0].value, "'猫\\");
	db->saveGlobalAccRegStr(42, key, 1, "");
	EXPECT_TRUE(db->loadGlobalAccRegStr(42).empty());
}
TEST_P(AccountDbContractTest, Tokens) {
	auto a = account();
	ASSERT_TRUE(db->create(a));
	ASSERT_TRUE(db->refreshWebToken(a));
	EXPECT_STRNE(a.web_auth_token, "");
	EXPECT_EQ(scalar("SELECT web_auth_token FROM contract_login"), a.web_auth_token);
	ASSERT_TRUE(db->disableWebToken(42));
	EXPECT_EQ(scalar("SELECT web_auth_token_enabled FROM contract_login"), "0");
	ASSERT_TRUE(db->enableWebToken(42));
	EXPECT_EQ(scalar("SELECT web_auth_token_enabled FROM contract_login"), "1");
	db.reset();
	EXPECT_EQ(scalar("SELECT web_auth_token FROM contract_login"), "NULL");
	execute("UPDATE contract_login SET web_auth_token='old',web_auth_token_enabled=1");
	ASSERT_NO_FATAL_FAILURE(open());
	EXPECT_EQ(scalar("SELECT web_auth_token IS NULL AND web_auth_token_enabled=0 FROM contract_login"), "1");
}
TEST_P(AccountDbContractTest, AtomicRemoval) {
	auto a = account();
	ASSERT_TRUE(db->create(a));
	db->saveGlobalAccRegNum(42, "key", 1, 9);
	db->saveGlobalAccRegStr(42, "key", 1, "value");
	execute(
		"CREATE TRIGGER reject_removal BEFORE DELETE ON contract_str FOR EACH ROW SIGNAL SQLSTATE '45000' SET "
		"MESSAGE_TEXT='test failure'");
	EXPECT_FALSE(db->remove(42));
	for (auto table : {"contract_login", "contract_num", "contract_str"}) {
		EXPECT_EQ(scalar(std::string("SELECT COUNT(*) FROM ") + table), "1");
	}
	execute("DROP TRIGGER reject_removal");
	EXPECT_TRUE(db->remove(42));
	for (auto table : {"contract_login", "contract_num", "contract_str"}) {
		EXPECT_EQ(scalar(std::string("SELECT COUNT(*) FROM ") + table), "0");
	}
}
#ifdef ENABLE_BOOST_MYSQL
TEST_P(AccountDbContractTest, SessionRecovery) {
	if (GetParam() != DatabaseBackend::BoostMySql) {
		GTEST_SKIP();
	}
	auto a = account();
	ASSERT_TRUE(db->create(a));
	ASSERT_TRUE(db->save(a));
	disconnectBackend();
	a.logincount = 8;
	EXPECT_FALSE(db->save(a));
	EXPECT_EQ(scalar("SELECT logincount FROM contract_login"), "0");
	EXPECT_TRUE(db->save(a));
	EXPECT_EQ(scalar("SELECT logincount FROM contract_login"), "8");
}
TEST_P(AccountDbContractTest, SocketAndEncoding) {
	if (GetParam() != DatabaseBackend::BoostMySql || !std::getenv("FATHENA_TEST_SOCKET")) {
		GTEST_SKIP();
	}
	config.socket = std::getenv("FATHENA_TEST_SOCKET");
	config.db_port = 1;
	ASSERT_NO_FATAL_FAILURE(open());
	config.codepage = "unsupported";
	db = makeAccountDb(config);
	EXPECT_FALSE(db->init());
}
#endif
INSTANTIATE_TEST_SUITE_P(Backends, AccountDbContractTest, databaseBackends());
} // namespace
