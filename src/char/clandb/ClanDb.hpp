#pragma once

#include <vector>

#include <common/cbasetypes.hpp>

struct clan;

class ClanDb {
public:
	virtual ~ClanDb() = default;
	virtual bool fetchIds(std::vector<int32>& clanIds) = 0;
	virtual bool fetch(int32 clanId, clan& entry) = 0;
	virtual bool removeMember(uint32 charId) = 0;
	virtual bool removeInactiveMembers(int32 days) = 0;
};
