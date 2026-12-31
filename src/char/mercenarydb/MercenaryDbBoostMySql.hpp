#pragma once
#include <memory>
#include <string>

#include <boost/mysql/statement.hpp>
class BoostMySqlConnection;

#include "MercenaryDb.hpp"

class MercenaryDbBoostMySql final : public MercenaryDb {
public:
	MercenaryDbBoostMySql(BoostMySqlConnection& connection,
						  std::string table,
						  std::string owners,
						  std::string cooldowns);
	bool create(s_mercenary& mercenary) override;
	bool update(const s_mercenary& mercenary) override;
	bool fetch(int32 mercenaryId, uint32 charId, s_mercenary& mercenary) override;
	bool remove(int32 mercenaryId) override;
	bool fetchOwner(uint32 charId, MercenaryOwner& owner) override;
	bool saveOwner(uint32 charId, const MercenaryOwner& owner) override;
	bool removeAll(uint32 charId) override;

private:
	bool saveCooldowns(const s_mercenary& m);
	boost::mysql::statement insert_;
	std::size_t generation_{};
	BoostMySqlConnection& connection_;
	std::string table_;
	std::string owners_;
	std::string cooldowns_;
};
