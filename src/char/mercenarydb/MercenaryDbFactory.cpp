#include "MercenaryDbFactory.hpp"

#include "MercenaryDbSql.hpp"
#ifdef ENABLE_BOOST_MYSQL
	#include "MercenaryDbBoostMySql.hpp"
#endif
std::unique_ptr<MercenaryDb> makeMercenaryDb(DatabaseBackend backend,
											 std::unique_ptr<ISqlHandle> sql,
											 BoostMySqlConnection* connection,
											 std::string table,
											 std::string owners,
											 std::string cooldowns) {
	if (backend == DatabaseBackend::Sql && sql) {
		return std::make_unique<MercenaryDbSql>(
			std::move(sql), std::move(table), std::move(owners), std::move(cooldowns));
	}
#ifdef ENABLE_BOOST_MYSQL
	if (backend == DatabaseBackend::BoostMySql && connection) {
		return std::make_unique<MercenaryDbBoostMySql>(
			*connection, std::move(table), std::move(owners), std::move(cooldowns));
	}
#endif
	return nullptr;
}
