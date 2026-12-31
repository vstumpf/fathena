#include "CharacterDatabases.hpp"

#include <algorithm>
#include <cctype>
#include <memory>
#include <optional>
#include <string>

#include <common/showmsg.hpp>
#ifdef ENABLE_BOOST_MYSQL
	#include <common/database/BoostMySqlConnection.hpp>
#endif

CharacterDatabases characterDatabases;
namespace {
DatabaseBackend fallback = DatabaseBackend::Sql;
std::string socketPath;
struct Selection {
	const char* name;
	DatabaseBackend& selected;
	std::optional<DatabaseBackend> overrideBackend;
};
Selection selections[] = {
	{"mercenary", characterDatabases.mercenary, {}},
	{"achievement", characterDatabases.achievement, {}},
	{"pet", characterDatabases.pet, {}},
	{"clan", characterDatabases.clan, {}},
	{"quest", characterDatabases.quest, {}},
	{"elemental", characterDatabases.elemental, {}},
};
#ifdef ENABLE_BOOST_MYSQL
std::unique_ptr<BoostMySqlConnection> connection;
#endif
} // namespace

bool readCharacterBackend(std::string key, const std::string& value) {
	std::transform(key.begin(), key.end(), key.begin(), [](unsigned char c) { return std::tolower(c); });
	if (key == "char_server_backend") {
		fallback = parseDatabaseBackend(value);
	}
	else if (key == "char_server_socket") {
		socketPath = value;
	}
	else {
		for (auto& s : selections) {
			if (key == std::string(s.name) + "_db_backend") {
				s.overrideBackend = parseDatabaseBackend(value);
				return true;
			}
		}
		return false;
	}
	return true;
}

bool startCharacterDatabases(const std::string& host,
							 int port,
							 const std::string& user,
							 const std::string& password,
							 const std::string& database,
							 const std::string& encoding) {
	if (fallback == DatabaseBackend::Invalid) {
		ShowError("Invalid char_server_backend\n");
		return false;
	}
	bool needsBoost = false;
	for (auto& s : selections) {
		s.selected = s.overrideBackend.value_or(fallback);
		ShowInfo("%s database backend: %s\n", s.name, databaseBackendName(s.selected));
		if (s.selected == DatabaseBackend::Invalid) {
			return false;
		}
		needsBoost |= s.selected == DatabaseBackend::BoostMySql;
	}
	if (!needsBoost) {
		return true;
	}
#ifdef ENABLE_BOOST_MYSQL
	if (port < 0 || port > 65535) {
		return false;
	}
	connection = std::make_unique<BoostMySqlConnection>(
		BoostMySqlOptions{host, user, password, database, socketPath, encoding, static_cast<std::uint16_t>(port)});
	if (!connection->run([](auto&) { return true; })) {
		return false;
	}
	characterDatabases.connection = connection.get();
	ShowInfo("Connected shared character Boost.MySQL session\n");
	return true;
#else
	ShowError("Character Boost.MySQL backend unavailable in this build\n");
	return false;
#endif
}
void stopCharacterDatabases() {
#ifdef ENABLE_BOOST_MYSQL
	characterDatabases.connection = nullptr;
	connection.reset();
#endif
}
