#include "ElementalDbFactory.hpp"

#include "ElementalDbSql.hpp"
#ifdef ENABLE_BOOST_MYSQL
	#include "ElementalDbBoostMySql.hpp"
#endif
std::unique_ptr<ElementalDb> makeElementalDb(DatabaseBackend backend,
											 std::unique_ptr<ISqlHandle> sql,
											 BoostMySqlConnection* connection,
											 std::string table) {
	if (backend == DatabaseBackend::Sql && sql) {
		return std::make_unique<ElementalDbSql>(std::move(sql), std::move(table));
	}
#ifdef ENABLE_BOOST_MYSQL
	if (backend == DatabaseBackend::BoostMySql && connection) {
		return std::make_unique<ElementalDbBoostMySql>(*connection, std::move(table));
	}
#endif
	return nullptr;
}
