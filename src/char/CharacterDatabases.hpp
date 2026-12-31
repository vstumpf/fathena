#pragma once
#include <string>

#include <common/database/DatabaseBackend.hpp>
class BoostMySqlConnection;

struct CharacterDatabases {
	DatabaseBackend elemental = DatabaseBackend::Sql;
	DatabaseBackend quest = DatabaseBackend::Sql;
	DatabaseBackend clan = DatabaseBackend::Sql;
	DatabaseBackend pet = DatabaseBackend::Sql;
	DatabaseBackend achievement = DatabaseBackend::Sql;
	DatabaseBackend mercenary = DatabaseBackend::Sql;
	BoostMySqlConnection* connection = nullptr;
};
extern CharacterDatabases characterDatabases;
bool readCharacterBackend(std::string key, const std::string& value);
bool startCharacterDatabases(const std::string& host,
							 int port,
							 const std::string& user,
							 const std::string& password,
							 const std::string& database,
							 const std::string& encoding);
void stopCharacterDatabases();
