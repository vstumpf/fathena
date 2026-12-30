#pragma once

#include <vector>

#include <common/mmo.hpp>

class AchievementDb {
public:
	virtual ~AchievementDb() = default;
	virtual bool fetch(uint32 charId, std::vector<achievement>& achievements) = 0;
	virtual bool create(uint32 charId, const achievement& entry) = 0;
	virtual bool update(uint32 charId, const achievement& entry) = 0;
	virtual bool remove(uint32 charId, int32 achievementId) = 0;
	virtual bool removeAll(uint32 charId) = 0;
	virtual bool claimReward(uint32 charId, int32 achievementId, time_t rewarded) = 0;
};
