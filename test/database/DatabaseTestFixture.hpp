#pragma once
#include <memory>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <mysql.h>

#include <common/database/DatabaseBackend.hpp>

static auto databaseBackends() {
#ifdef ENABLE_BOOST_MYSQL
	return testing::Values(DatabaseBackend::Sql, DatabaseBackend::BoostMySql);
#else
	return testing::Values(DatabaseBackend::Sql);
#endif
}

class DatabaseTestFixture : public testing::TestWithParam<DatabaseBackend> {
protected:
	static void SetUpTestSuite();
	static void TearDownTestSuite();
	template <class Config>
	void connectObserver(Config& config) {
		config.backend = GetParam();
		config.db_port = testPort();
		config.db_hostname = "127.0.0.1";
		config.db_database = "fathena_contract";
		config.db_username = "contract";
		config.db_password = "local-contract";
		config.codepage = "utf8mb4";
		ASSERT_TRUE(observer);
		ASSERT_TRUE(mysql_real_connect(observer.get(),
									   config.db_hostname.c_str(),
									   config.db_username.c_str(),
									   config.db_password.c_str(),
									   config.db_database.c_str(),
									   config.db_port,
									   nullptr,
									   0))
			<< mysql_error(observer.get());
		ASSERT_EQ(mysql_set_character_set(observer.get(), "utf8mb4"), 0);
	}
	void execute(const std::string& sql);
	std::string scalar(const std::string& sql);
	void cloneTable(const std::string& target, const std::string& source);
	void TearDown() override;
	void disconnectBackend();

private:
	static unsigned short testPort();
	std::unique_ptr<MYSQL, decltype(&mysql_close)> observer{mysql_init(nullptr), mysql_close};
	std::vector<std::string> tables;
};
