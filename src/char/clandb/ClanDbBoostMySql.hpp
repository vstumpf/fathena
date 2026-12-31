#pragma once

#include <memory>
#include <string>
class BoostMySqlConnection;

#include "ClanDb.hpp"

class ClanDbBoostMySql final : public ClanDb {
public:
	ClanDbBoostMySql(BoostMySqlConnection& connection,
					 std::string table,
					 std::string alliances,
					 std::string characters);
	bool fetchIds(std::vector<int32>& clanIds) override;
	bool fetch(int32 clanId, clan& entry) override;
	bool removeMember(uint32 charId) override;
	bool removeInactiveMembers(int32 days) override;

private:
	BoostMySqlConnection& connection_;
	std::string table_;
	std::string alliances_;
	std::string characters_;
};
