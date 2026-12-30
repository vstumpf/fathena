#pragma once

#include <algorithm>
#include <iterator>

#include "questdb/QuestDb.hpp"

/**
 * Treats incoming as the character's complete quest log. Matches quests by ID,
 * inserts new quests, updates only state and counters, and removes omitted quests.
 * A failed fetch prevents all writes. If a write fails, the remaining writes
 * are still attempted.
 *
 * @return true if the fetch and all writes succeeded.
 */
inline bool reconcileQuests(QuestDb& db, uint32 charId, const std::vector<quest>& incoming) {
	std::vector<quest> existing;
	if (!db.fetch(charId, existing)) {
		return false;
	}

	bool success = true;
	for (const auto& entry : incoming) {
		auto old = std::find_if(
			existing.begin(), existing.end(), [&](const quest& q) { return q.quest_id == entry.quest_id; });
		if (old == existing.end()) {
			success &= db.create(charId, entry);
			continue;
		}
		// Expiration is fixed when the quest is created.
		if (old->state != entry.state || !std::equal(std::begin(entry.count), std::end(entry.count), old->count)) {
			success &= db.update(charId, entry);
		}
		existing.erase(old);
	}
	for (const auto& entry : existing) {
		success &= db.remove(charId, entry.quest_id);
	}
	return success;
}
