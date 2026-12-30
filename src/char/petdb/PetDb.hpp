#pragma once

#include <common/cbasetypes.hpp>

struct s_pet;

class PetDb {
public:
	virtual ~PetDb() = default;

	virtual bool create(s_pet& pet) = 0;
	virtual bool update(const s_pet& pet) = 0;
	virtual bool fetch(int32 petId, s_pet& pet) = 0;
	virtual bool remove(int32 petId) = 0;
	virtual bool removeAll(uint32 charId) = 0;
};
