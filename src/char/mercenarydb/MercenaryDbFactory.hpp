#pragma once
#include <memory>
#include <string>

#include <common/ISqlHandle.hpp>
#include <common/database/DatabaseBackend.hpp>

#include "MercenaryDb.hpp"
class BoostMySqlConnection;
std::unique_ptr<MercenaryDb> makeMercenaryDb(DatabaseBackend backend,
											 std::unique_ptr<ISqlHandle> sql,
											 BoostMySqlConnection* connection,
											 std::string table,
											 std::string owners,
											 std::string cooldowns);
