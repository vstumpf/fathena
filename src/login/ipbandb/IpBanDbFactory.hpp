#pragma once
#include <memory>

#include "IpBanDb.hpp"
#include "IpBanDbConfig.hpp"

std::unique_ptr<IpBanDb> makeIpBanDb(const IpBanDbConfig& config);
