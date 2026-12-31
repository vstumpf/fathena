#include "QuestDbFactory.hpp"

#include "QuestDbSql.hpp"
#ifdef ENABLE_BOOST_MYSQL
	#include "QuestDbBoostMySql.hpp"
#endif
std::unique_ptr<QuestDb> makeQuestDb(DatabaseBackend backend,
									 std::unique_ptr<ISqlHandle> sql,
									 BoostMySqlConnection* connection,
									 std::string table) {
	if (backend == DatabaseBackend::Sql && sql) {
		return std::make_unique<QuestDbSql>(std::move(sql), std::move(table));
	}
#ifdef ENABLE_BOOST_MYSQL
	if (backend == DatabaseBackend::BoostMySql && connection) {
		return std::make_unique<QuestDbBoostMySql>(*connection, std::move(table));
	}
#endif
	return nullptr;
}
