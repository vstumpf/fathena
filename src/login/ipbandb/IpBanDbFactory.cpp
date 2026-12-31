#include <common/SqlHandle.hpp>
#ifdef ENABLE_BOOST_MYSQL
	#include "IpBanDbBoostMySql.hpp"
#endif
#include <common/showmsg.hpp>

#include "IpBanDbFactory.hpp"
#include "IpBanDbSql.hpp"

std::unique_ptr<IpBanDb> makeIpBanDb(const IpBanDbConfig& config) {
	switch (config.backend) {
		case DatabaseBackend::Sql:
			ShowInfo("IP ban database backend: %s\n", databaseBackendName(config.backend));
			return std::make_unique<IpBanDbSql>(std::make_unique<SqlHandle>(), config);
		case DatabaseBackend::BoostMySql:
#ifdef ENABLE_BOOST_MYSQL
			ShowInfo("IP ban database backend: %s\n", databaseBackendName(config.backend));
			return std::make_unique<IpBanDbBoostMySql>(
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
			ShowError("Unknown ipban_db_backend. Expected sql or boost_mysql.\n");
			return nullptr;
	}
}
