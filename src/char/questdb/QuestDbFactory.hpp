#pragma once
#include <memory>
#include <string>

#include <common/ISqlHandle.hpp>
#include <common/database/DatabaseBackend.hpp>

#include "QuestDb.hpp"
class BoostMySqlConnection;
std::unique_ptr<QuestDb> makeQuestDb(DatabaseBackend backend,
									 std::unique_ptr<ISqlHandle> sql,
									 BoostMySqlConnection* connection,
									 std::string table);
