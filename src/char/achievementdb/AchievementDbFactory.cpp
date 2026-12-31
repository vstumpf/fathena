#include "AchievementDbFactory.hpp"

#include "AchievementDbSql.hpp"
#ifdef ENABLE_BOOST_MYSQL
	#include "AchievementDbBoostMySql.hpp"
#endif
std::unique_ptr<AchievementDb> makeAchievementDb(DatabaseBackend backend,
												 std::unique_ptr<ISqlHandle> sql,
												 BoostMySqlConnection* connection,
												 std::string table) {
	if (backend == DatabaseBackend::Sql && sql) {
		return std::make_unique<AchievementDbSql>(std::move(sql), std::move(table));
	}
#ifdef ENABLE_BOOST_MYSQL
	if (backend == DatabaseBackend::BoostMySql && connection) {
		return std::make_unique<AchievementDbBoostMySql>(*connection, std::move(table));
	}
#endif
	return nullptr;
}
