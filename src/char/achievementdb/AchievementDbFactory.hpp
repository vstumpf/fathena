#pragma once
#include <memory>
#include <string>

#include <common/ISqlHandle.hpp>
#include <common/database/DatabaseBackend.hpp>

#include "AchievementDb.hpp"
class BoostMySqlConnection;
std::unique_ptr<AchievementDb> makeAchievementDb(DatabaseBackend backend,
												 std::unique_ptr<ISqlHandle> sql,
												 BoostMySqlConnection* connection,
												 std::string table);
