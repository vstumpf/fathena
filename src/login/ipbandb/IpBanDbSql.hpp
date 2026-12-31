#pragma once
#include <memory>

#include <common/ISqlHandle.hpp>

#include "IpBanDb.hpp"
#include "IpBanDbConfig.hpp"

class IpBanDbSql final : public IpBanDb {
public:
	IpBanDbSql(std::unique_ptr<ISqlHandle> sql, const IpBanDbConfig& config);
	bool init() override;
	bool fetch(uint32 ip) override;
	bool create(uint32 ip, int32 durationMinutes, std::string_view reason) override;
	bool cleanup() override;

private:
	std::unique_ptr<ISqlHandle> sql_;
	IpBanDbConfig config_;
};
