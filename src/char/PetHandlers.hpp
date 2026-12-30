#pragma once

#include <algorithm>

#include <common/mmo.hpp>

#include "petdb/PetDb.hpp"

namespace pet_handler {
inline void clampStats(s_pet& pet) {
	pet.hungry = std::clamp<int16>(pet.hungry, 0, 100);
	pet.intimate = std::clamp<int16>(pet.intimate, 0, 1000);
}

inline bool prepareForOwner(s_pet& pet, uint32 accountId, uint32 charId) {
	if (pet.incubate == 1) {
		pet.account_id = pet.char_id = 0;
		return true;
	}
	return pet.account_id == accountId && pet.char_id == charId;
}

inline bool save(PetDb& db, s_pet& pet) {
	clampStats(pet);
	return pet.pet_id == -1 ? db.create(pet) : db.update(pet);
}

inline uint8 acknowledgement(bool success) {
	return success ? 0 : 1;
}
} // namespace pet_handler
