#include "QuestDbBoostMySql.hpp"

#include <boost/mysql/results.hpp>
#include <boost/mysql/with_params.hpp>

#include <common/database/BoostMySqlConnection.hpp>
#include <common/mmo.hpp>

#include "../CharacterDbFields.hpp"
namespace mysql = boost::mysql;
using character_db::read;
QuestDbBoostMySql::QuestDbBoostMySql(BoostMySqlConnection& connection, std::string table)
	: connection_(connection), table_(std::move(table)) {
}
bool QuestDbBoostMySql::create(uint32 id, const quest& e) {
	return connection_.run([&](auto& db) {
		mysql::results result;
		db.execute(
			mysql::with_params(
				"INSERT INTO {:i} (quest_id,char_id,state,time,count1,count2,count3) VALUES ({},{},{},{},{},{},{})",
				table_,
				e.quest_id,
				id,
				std::to_string(e.state),
				e.time,
				e.count[0],
				e.count[1],
				e.count[2]),
			result);
		return true;
	});
}
bool QuestDbBoostMySql::update(uint32 id, const quest& e) {
	return connection_.run([&](auto& db) {
		mysql::results result;
		db.execute(mysql::with_params(
					   "UPDATE {:i} SET state={},count1={},count2={},count3={} WHERE quest_id={} AND char_id={}",
					   table_,
					   std::to_string(e.state),
					   e.count[0],
					   e.count[1],
					   e.count[2],
					   e.quest_id,
					   id),
				   result);
		return true;
	});
}
bool QuestDbBoostMySql::remove(uint32 id, int32 questId) {
	return connection_.run([&](auto& db) {
		mysql::results result;
		db.execute(mysql::with_params("DELETE FROM {:i} WHERE quest_id={} AND char_id={}", table_, questId, id),
				   result);
		return true;
	});
}
bool QuestDbBoostMySql::removeAll(uint32 id) {
	return connection_.run([&](auto& db) {
		mysql::results result;
		db.execute(mysql::with_params("DELETE FROM {:i} WHERE char_id={}", table_, id), result);
		return true;
	});
}
bool QuestDbBoostMySql::fetch(uint32 id, std::vector<quest>& quests) {
	quests.clear();
	return connection_.run([&](auto& db) {
		mysql::results result;
		db.execute(mysql::with_params(
					   "SELECT quest_id,state,time,count1,count2,count3 FROM {:i} WHERE char_id={}", table_, id),
				   result);
		std::vector<quest> entries;
		for (auto row : result.rows()) {
			quest e{};
			read(row[0], e.quest_id);
			auto state = row[1].as_string();
			if (state.size() != 1 || state[0] < '0' || state[0] > '2') {
				return false;
			}
			e.state = static_cast<e_quest_state>(state[0] - '0');
			read(row[2], e.time);
			for (size_t i = 0; i < 3; ++i) {
				read(row[3 + i], e.count[i]);
			}
			entries.push_back(e);
		}
		quests.swap(entries);
		return true;
	});
}
