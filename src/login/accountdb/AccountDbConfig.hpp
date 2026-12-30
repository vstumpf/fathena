#pragma once
#include <cstdint>
#include <string>
#include <string_view>
enum class AccountDbBackend {
	Sql,
	BoostMySql,
	Invalid
};
struct AccountDbConfig {
	AccountDbBackend backend{AccountDbBackend::Sql};
	std::string socket;
	std::string db_hostname{"127.0.0.1"};
	std::uint16_t db_port{3306};
	std::string db_username{"ragnarok"};
	std::string db_password{""};
	std::string db_database{"ragnarok"};
	std::string codepage{""};
	// other settings
	bool case_sensitive{false};
	// table name
	std::string account_table{"login"};
	std::string global_acc_reg_num_table{"global_acc_reg_num"};
	std::string global_acc_reg_str_table{"global_acc_reg_str"};

	bool setProperty(std::string_view key, std::string_view value);
};
