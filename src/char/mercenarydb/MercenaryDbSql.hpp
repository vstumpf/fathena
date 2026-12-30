#pragma once
#include <memory>
#include <string>

#include <common/ISqlHandle.hpp>

#include "MercenaryDb.hpp"

class MercenaryDbSql final : public MercenaryDb {
public:
	MercenaryDbSql(std::unique_ptr<ISqlHandle> sql, std::string table, std::string owners, std::string cooldowns);
	bool create(s_mercenary& mercenary) override;
	bool update(const s_mercenary& mercenary) override;
	bool fetch(int32 mercenaryId, uint32 charId, s_mercenary& mercenary) override;
	bool remove(int32 mercenaryId) override;
	bool fetchOwner(uint32 charId, MercenaryOwner& owner) override;
	bool saveOwner(uint32 charId, const MercenaryOwner& owner) override;
	bool removeAll(uint32 charId) override;

private:
	bool fetchCooldowns(s_mercenary& mercenary);
	bool saveCooldowns(const s_mercenary& mercenary);
	bool removeCooldowns(int32 mercenaryId);
	bool check(int32 status) const;
	std::unique_ptr<ISqlHandle> sql_;
	std::string table_;
	std::string owners_;
	std::string cooldowns_;
};
