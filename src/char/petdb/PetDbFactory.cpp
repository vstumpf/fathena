#include "PetDbFactory.hpp"

#include "PetDbSql.hpp"
#ifdef ENABLE_BOOST_MYSQL
	#include "PetDbBoostMySql.hpp"
#endif
std::unique_ptr<PetDb> makePetDb(DatabaseBackend backend,
								 std::unique_ptr<ISqlHandle> sql,
								 BoostMySqlConnection* connection,
								 std::string table,
								 std::string inventory,
								 std::string cart) {
	if (backend == DatabaseBackend::Sql && sql) {
		return std::make_unique<PetDbSql>(std::move(sql), std::move(table), std::move(inventory), std::move(cart));
	}
#ifdef ENABLE_BOOST_MYSQL
	if (backend == DatabaseBackend::BoostMySql && connection) {
		return std::make_unique<PetDbBoostMySql>(*connection, std::move(table), std::move(inventory), std::move(cart));
	}
#endif
	return nullptr;
}
