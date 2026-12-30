#pragma once

#include <common/ISqlHandle.hpp>

#include "QuestDb.hpp"

class QuestDbSql final : public QuestDb {
public:
	QuestDbSql(std::unique_ptr<ISqlHandle> sql, std::string table);
	bool fetch(uint32 charId, std::vector<quest>& quests) override;
	bool create(uint32 charId, const quest& entry) override;
	bool update(uint32 charId, const quest& entry) override;
	bool remove(uint32 charId, int32 questId) override;
	bool removeAll(uint32 charId) override;

private:
	std::unique_ptr<ISqlHandle> sql_;
	std::string table_;
};
