#pragma once

#include <string>
class BoostMySqlConnection;

#include "AchievementDb.hpp"

class AchievementDbBoostMySql final : public AchievementDb {
public:
	AchievementDbBoostMySql(BoostMySqlConnection& connection, std::string table);
	bool fetch(uint32 charId, std::vector<achievement>& achievements) override;
	bool create(uint32 charId, const achievement& entry) override;
	bool update(uint32 charId, const achievement& entry) override;
	bool remove(uint32 charId, int32 achievementId) override;
	bool removeAll(uint32 charId) override;
	bool claimReward(uint32 charId, int32 achievementId, time_t rewarded) override;

private:
	BoostMySqlConnection& connection_;
	std::string table_;
};
