#pragma once
#include <cstdint>
#include <string>
#include <string_view>

#include <common/database/DatabaseBackend.hpp>
struct IpBanDbConfig {
	DatabaseBackend backend{DatabaseBackend::Sql};
	std::string socket;
	std::string db_hostname{"127.0.0.1"};
	std::uint16_t db_port{3306};
	std::string db_username{"ragnarok"};
	std::string db_password{""};
	std::string db_database{"ragnarok"};
	std::string codepage{""};
	std::string ipban_table{"ipbanlist"};

	bool setProperty(std::string_view key, std::string_view value);
};
