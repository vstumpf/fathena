#include "AccountDbFactory.hpp"

#include <common/showmsg.hpp>

#include "AccountDbSql.hpp"

std::unique_ptr<AccountDb> makeAccountDb(const AccountDbConfig& config) {
	switch (config.backend) {
		case AccountDbBackend::Sql:
			ShowInfo("Account database backend: sql\n");
			return std::make_unique<AccountDbSql>(std::make_unique<SqlHandle>(), config);
		case AccountDbBackend::BoostMySql:
			ShowError("boost_mysql requires a build with ENABLE_BOOST_MYSQL.\n");
			return nullptr;
		default:
			ShowError("Unknown login_server_backend. Expected sql or boost_mysql.\n");
			return nullptr;
	}
}
