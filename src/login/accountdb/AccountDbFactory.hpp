#pragma once
#include "AccountDb.hpp"
#include "AccountDbConfig.hpp"

std::unique_ptr<AccountDb> makeAccountDb(const AccountDbConfig& config);
