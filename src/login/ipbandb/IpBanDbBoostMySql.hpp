#pragma once
#include <memory>

#include <common/database/BoostMySqlConnection.hpp>

#include "IpBanDb.hpp"
#include "IpBanDbConfig.hpp"

class IpBanDbBoostMySql final : public IpBanDb {
public:
	IpBanDbBoostMySql(std::unique_ptr<BoostMySqlConnection> connection, const IpBanDbConfig& config);
	bool init() override;
	bool fetch(uint32 ip) override;
	bool create(uint32 ip, int32 durationMinutes, std::string_view reason) override;
	bool cleanup() override;

private:
	std::unique_ptr<BoostMySqlConnection> connection_;
	std::string table_;
	boost::mysql::statement insert_;
	std::size_t generation_{};
};
