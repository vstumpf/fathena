#pragma once

#include <string>
class BoostMySqlConnection;

#include "QuestDb.hpp"

class QuestDbBoostMySql final : public QuestDb {
public:
	QuestDbBoostMySql(BoostMySqlConnection& connection, std::string table);
	bool fetch(uint32 charId, std::vector<quest>& quests) override;
	bool create(uint32 charId, const quest& entry) override;
	bool update(uint32 charId, const quest& entry) override;
	bool remove(uint32 charId, int32 questId) override;
	bool removeAll(uint32 charId) override;

private:
	BoostMySqlConnection& connection_;
	std::string table_;
};
