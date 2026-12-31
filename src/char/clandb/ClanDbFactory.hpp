#pragma once
#include <memory>
#include <string>

#include <common/ISqlHandle.hpp>
#include <common/database/DatabaseBackend.hpp>

#include "ClanDb.hpp"
class BoostMySqlConnection;
std::unique_ptr<ClanDb> makeClanDb(DatabaseBackend backend,
								   std::unique_ptr<ISqlHandle> sql,
								   BoostMySqlConnection* connection,
								   std::string table,
								   std::string alliances,
								   std::string characters);
