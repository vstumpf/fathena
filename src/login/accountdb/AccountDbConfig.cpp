#include "AccountDbConfig.hpp"

#include <charconv>

#include <common/strlib.hpp>
constexpr std::string_view LOGIN_SERVER_PROPERTY_PREFIX = "login_server_";
constexpr std::string_view LOGIN_PROPERTY_PREFIX = "login_";

bool AccountDbConfig::setProperty(std::string_view key, std::string_view value) {
	if (key == "global_acc_reg_num_table" || key == "global_acc_reg_str_table") {
		if (key == "global_acc_reg_num_table") {
			global_acc_reg_num_table = value;
		}
		else {
			global_acc_reg_str_table = value;
		}
		return true;
	}
	if (key.rfind(LOGIN_SERVER_PROPERTY_PREFIX, 0) == 0) {
		key.remove_prefix(LOGIN_SERVER_PROPERTY_PREFIX.length());
		if (key == "backend") {
			backend = value == "boost_mysql" ? AccountDbBackend::BoostMySql
					  : value == "sql"       ? AccountDbBackend::Sql
											 : AccountDbBackend::Invalid;
		}
		else if (key == "socket") {
			socket = value;
		}
		else if (key == "ip") {
			db_hostname = value;
		}
		else if (key == "port") {
			std::from_chars(value.data(), value.data() + value.size(), db_port);
		}
		else if (key == "id") {
			db_username = value;
		}
		else if (key == "pw") {
			db_password = value;
		}
		else if (key == "db") {
			db_database = value;
		}
		else if (key == "account_db") {
			account_table = value;
		}
		else if (key == "global_acc_reg_str_table") {
			global_acc_reg_str_table = value;
		}
		else if (key == "global_acc_reg_num_table") {
			global_acc_reg_num_table = value;
		}
		else {
			return false;
		}
		return true;
	}

	if (key.rfind(LOGIN_PROPERTY_PREFIX, 0) == 0) {
		key.remove_prefix(LOGIN_PROPERTY_PREFIX.length());
		if (key == "codepage") {
			codepage = value;
		}
		else if (key == "case_sensitive") {
			case_sensitive = config_switch(std::string(value).c_str());
		}
		else {
			return false;
		}
		return true;
	}

	return false;
}
