#pragma once

#include <algorithm>
#include <iterator>

#include "achievementdb/AchievementDb.hpp"

inline bool validAchievementSnapshotLength(size_t length) {
	return length >= 8 && (length - 8) % sizeof(achievement) == 0;
}

// Only a complete snapshot can establish which stored achievements were omitted.
// Stop at the first failure, leaving previous successful writes in place.
inline bool reconcileAchievements(AchievementDb& db, uint32 charId, const std::vector<achievement>& incoming) {
	std::vector<achievement> existing;
	if (!db.fetch(charId, existing)) {
		return false;
	}
	for (const auto& entry : incoming) {
		auto old = std::find_if(existing.begin(), existing.end(), [&](const achievement& a) {
			return a.achievement_id == entry.achievement_id;
		});
		if (old == existing.end()) {
			if (entry.achievement_id == 0 ||
				(!entry.completed && !entry.rewarded &&
				 std::all_of(std::begin(entry.count), std::end(entry.count), [](int32 count) { return count == 0; }))) {
				continue;
			}
			if (!db.create(charId, entry)) {
				return false;
			}
			continue;
		}
		if (entry.completed != old->completed || entry.rewarded != old->rewarded ||
			!std::equal(std::begin(entry.count), std::end(entry.count), old->count)) {
			if (!db.update(charId, entry)) {
				return false;
			}
		}
		existing.erase(old);
	}
	for (const auto& entry : existing) {
		if (!db.remove(charId, entry.achievement_id)) {
			return false;
		}
	}
	return true;
}
