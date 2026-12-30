#pragma once

#include <common/cbasetypes.hpp>

struct s_elemental;

class ElementalDb {
public:
	virtual ~ElementalDb() = default;

	virtual bool create(s_elemental& elemental) = 0;
	virtual bool update(const s_elemental& elemental) = 0;
	virtual bool fetch(int32 elementalId, uint32 charId, s_elemental& elemental) = 0;
	virtual bool remove(int32 elementalId) = 0;
};
