#pragma once

#include <common/ISqlHandle.hpp>

#include "AchievementDb.hpp"

class AchievementDbSql final : public AchievementDb {
public:
	AchievementDbSql(std::unique_ptr<ISqlHandle> sql, std::string table);
	bool fetch(uint32 charId, std::vector<achievement>& achievements) override;
	bool create(uint32 charId, const achievement& entry) override;
	bool update(uint32 charId, const achievement& entry) override;
	bool remove(uint32 charId, int32 achievementId) override;
	bool removeAll(uint32 charId) override;
	bool claimReward(uint32 charId, int32 achievementId, time_t rewarded) override;

private:
	bool execute(const std::string& query);
	std::unique_ptr<ISqlHandle> sql_;
	std::string table_;
};
