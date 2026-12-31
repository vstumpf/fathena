#pragma once
#include <string_view>

enum class DatabaseBackend {
	Sql,
	BoostMySql,
	Invalid
};

constexpr DatabaseBackend parseDatabaseBackend(std::string_view name) {
	if (name == "sql") {
		return DatabaseBackend::Sql;
	}
	if (name == "boost_mysql") {
		return DatabaseBackend::BoostMySql;
	}
	return DatabaseBackend::Invalid;
}

constexpr const char* databaseBackendName(DatabaseBackend backend) {
	switch (backend) {
		case DatabaseBackend::Sql:
			return "sql";
		case DatabaseBackend::BoostMySql:
			return "boost_mysql";
		default:
			return "invalid";
	}
}
