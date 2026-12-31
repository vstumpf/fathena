#ifdef ENABLE_BOOST_MYSQL
	#include "AccountDbBoostMySql.hpp"
#endif
#include <common/showmsg.hpp>

#include "AccountDbFactory.hpp"
#include "AccountDbSql.hpp"

std::unique_ptr<AccountDb> makeAccountDb(const AccountDbConfig& config) {
	switch (config.backend) {
		case DatabaseBackend::Sql:
			ShowInfo("Account database backend: %s\n", databaseBackendName(config.backend));
			return std::make_unique<AccountDbSql>(std::make_unique<SqlHandle>(), config);
		case DatabaseBackend::BoostMySql:
#ifdef ENABLE_BOOST_MYSQL
			ShowInfo("Account database backend: %s\n", databaseBackendName(config.backend));
			return std::make_unique<AccountDbBoostMySql>(
				std::make_unique<BoostMySqlConnection>(BoostMySqlOptions{config.db_hostname,
																		 config.db_username,
																		 config.db_password,
																		 config.db_database,
																		 config.socket,
																		 config.codepage,
																		 config.db_port}),
				config);
#else
			ShowError("boost_mysql requires a build with ENABLE_BOOST_MYSQL.\n");
			return nullptr;
#endif
		default:
			ShowError("Unknown login_server_backend. Expected sql or boost_mysql.\n");
			return nullptr;
	}
}
