#include "IpBanDbConfig.hpp"

#include <charconv>

#include <common/showmsg.hpp>

bool IpBanDbConfig::setProperty(std::string_view key, std::string_view value) {
	if (key == "ipban_db_backend") {
		backend = parseDatabaseBackend(value);
	}
	else if (key == "ipban_db_socket") {
		socket = value;
	}
	else if (key == "ipban_db_ip") {
		db_hostname = value;
	}
	else if (key == "ipban_db_port") {
		std::from_chars(value.data(), value.data() + value.size(), db_port);
	}
	else if (key == "ipban_db_id") {
		db_username = value;
	}
	else if (key == "ipban_db_pw") {
		db_password = value;
	}
	else if (key == "ipban_db_db") {
		db_database = value;
	}
	else if (key == "ipban_codepage") {
		codepage = value;
	}
	else if (key == "ipban_db_ipban_table" || key == "ipban_table" || key == "ipban_ipban_table") {
		if (key == "ipban_ipban_table") {
			ShowWarning("ipban_ipban_table is deprecated. Use ipban_db_ipban_table.\n");
		}
		ipban_table = value;
	}
	else {
		return false;
	}
	return true;
}
