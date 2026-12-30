#pragma once

#include <memory>
#include <string>

#include <common/ISqlHandle.hpp>

#include "ClanDb.hpp"

class ClanDbSql final : public ClanDb {
public:
	ClanDbSql(std::unique_ptr<ISqlHandle> sql, std::string table, std::string alliances, std::string characters);
	bool fetchIds(std::vector<int32>& clanIds) override;
	bool fetch(int32 clanId, clan& entry) override;
	bool removeMember(uint32 charId) override;
	bool removeInactiveMembers(int32 days) override;

private:
	std::unique_ptr<ISqlHandle> sql_;
	std::string table_;
	std::string alliances_;
	std::string characters_;
};
