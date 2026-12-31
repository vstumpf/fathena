#include "DatabaseTestFixture.hpp"

#include <cstdlib>
#include <stdexcept>

#include <common/timer.hpp>
void DatabaseTestFixture::SetUpTestSuite() {
	timer_init();
}
void DatabaseTestFixture::TearDownTestSuite() {
	timer_final();
}
void DatabaseTestFixture::execute(const std::string& sql) {
	if (mysql_query(observer.get(), sql.c_str())) {
		throw std::runtime_error(mysql_error(observer.get()));
	}
}
std::string DatabaseTestFixture::scalar(const std::string& sql) {
	execute(sql);
	std::unique_ptr<MYSQL_RES, decltype(&mysql_free_result)> result(mysql_store_result(observer.get()),
																	mysql_free_result);
	if (!result || mysql_num_rows(result.get()) != 1) {
		throw std::runtime_error("Expected a single row");
	}
	auto row = mysql_fetch_row(result.get());
	return row[0] ? row[0] : "NULL";
}
void DatabaseTestFixture::disconnectBackend() {
	auto id = scalar(
		"SELECT ID FROM information_schema.PROCESSLIST WHERE DB=DATABASE() AND USER='contract' AND "
		"ID<>CONNECTION_ID()");
	execute("KILL CONNECTION " + id);
}
unsigned short DatabaseTestFixture::testPort() {
	auto value = std::getenv("FATHENA_TEST_PORT");
	auto port = value ? std::stoul(value) : 0;
	if (!port || port > 65535) {
		throw std::runtime_error("Set FATHENA_TEST_PORT to a disposable local database port");
	}
	return static_cast<unsigned short>(port);
}
void DatabaseTestFixture::cloneTable(const std::string& target, const std::string& source) {
	execute("DROP TABLE IF EXISTS " + target);
	execute("CREATE TABLE " + target + " LIKE " + source);
	tables.push_back(target);
}
void DatabaseTestFixture::TearDown() {
	for (const auto& table : tables) {
		execute("DROP TABLE IF EXISTS " + table);
	}
}
