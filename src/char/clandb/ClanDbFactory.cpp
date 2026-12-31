#include "ClanDbFactory.hpp"

#include "ClanDbSql.hpp"
#ifdef ENABLE_BOOST_MYSQL
	#include "ClanDbBoostMySql.hpp"
#endif
std::unique_ptr<ClanDb> makeClanDb(DatabaseBackend backend,
								   std::unique_ptr<ISqlHandle> sql,
								   BoostMySqlConnection* connection,
								   std::string table,
								   std::string alliances,
								   std::string characters) {
	if (backend == DatabaseBackend::Sql && sql) {
		return std::make_unique<ClanDbSql>(
			std::move(sql), std::move(table), std::move(alliances), std::move(characters));
	}
#ifdef ENABLE_BOOST_MYSQL
	if (backend == DatabaseBackend::BoostMySql && connection) {
		return std::make_unique<ClanDbBoostMySql>(
			*connection, std::move(table), std::move(alliances), std::move(characters));
	}
#endif
	return nullptr;
}
