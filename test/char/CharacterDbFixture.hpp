#pragma once
#include <common/SqlHandle.hpp>

#include "DatabaseTestFixture.hpp"
#ifdef ENABLE_BOOST_MYSQL
	#include <common/database/BoostMySqlConnection.hpp>
#endif
class BoostMySqlConnection;
class CharacterDbFixture : public DatabaseTestFixture {
protected:
	std::unique_ptr<SqlHandle> sql;
	BoostMySqlConnection* connection = nullptr;
#ifdef ENABLE_BOOST_MYSQL
	std::unique_ptr<BoostMySqlConnection> session;
#endif
	void SetUp() override {
		struct Config {
			DatabaseBackend backend;
			unsigned short db_port;
			std::string db_hostname, db_database, db_username, db_password, codepage;
		} c;
		connectObserver(c);
		if (GetParam() == DatabaseBackend::Sql) {
			sql = std::make_unique<SqlHandle>();
			ASSERT_EQ(SQL_SUCCESS,
					  sql->connect(c.db_username.c_str(),
								   c.db_password.c_str(),
								   c.db_hostname.c_str(),
								   c.db_port,
								   c.db_database.c_str()));
			ASSERT_EQ(SQL_SUCCESS, sql->setEncoding(c.codepage.c_str()));
		}
#ifdef ENABLE_BOOST_MYSQL
		else {
			session = std::make_unique<BoostMySqlConnection>(BoostMySqlOptions{
				c.db_hostname, c.db_username, c.db_password, c.db_database, "", c.codepage, c.db_port});
			connection = session.get();
		}
#endif
	}
};
