#pragma once
#include <common/cbasetypes.hpp>

struct s_mercenary;

struct MercenaryOwner {
	int32 mercenaryId{};
	int32 archCalls{};
	int32 archFaith{};
	int32 spearCalls{};
	int32 spearFaith{};
	int32 swordCalls{};
	int32 swordFaith{};
};

class MercenaryDb {
public:
	virtual ~MercenaryDb() = default;
	virtual bool create(s_mercenary& mercenary) = 0;
	virtual bool update(const s_mercenary& mercenary) = 0;
	virtual bool fetch(int32 mercenaryId, uint32 charId, s_mercenary& mercenary) = 0;
	virtual bool remove(int32 mercenaryId) = 0;
	virtual bool fetchOwner(uint32 charId, MercenaryOwner& owner) = 0;
	virtual bool saveOwner(uint32 charId, const MercenaryOwner& owner) = 0;
	virtual bool removeAll(uint32 charId) = 0;
};
