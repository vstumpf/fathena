#pragma once
#include <memory>
#include <string>

#include <common/ISqlHandle.hpp>
#include <common/database/DatabaseBackend.hpp>

#include "PetDb.hpp"
class BoostMySqlConnection;
std::unique_ptr<PetDb> makePetDb(DatabaseBackend backend,
								 std::unique_ptr<ISqlHandle> sql,
								 BoostMySqlConnection* connection,
								 std::string table,
								 std::string inventory,
								 std::string cart);
