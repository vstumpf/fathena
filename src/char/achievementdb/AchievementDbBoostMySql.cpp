#include "AchievementDbBoostMySql.hpp"

#include <boost/mysql/results.hpp>
#include <boost/mysql/with_params.hpp>

#include <common/database/BoostMySqlConnection.hpp>
#include <common/mmo.hpp>

#include "../CharacterDbFields.hpp"
namespace mysql = boost::mysql;
using character_db::read;
AchievementDbBoostMySql::AchievementDbBoostMySql(BoostMySqlConnection& connection, std::string table)
	: connection_(connection), table_(std::move(table)) {
}
namespace {
std::string assignments(mysql::format_options opts, const achievement& e) {
	auto fields = mysql::format_sql(
		opts, "completed=FROM_UNIXTIME(NULLIF({},0)),rewarded=FROM_UNIXTIME(NULLIF({},0))", e.completed, e.rewarded);
	for (int i = 0; i < MAX_ACHIEVEMENT_OBJECTIVES; ++i) {
		fields += mysql::format_sql(opts, ",count{}={}", i + 1, e.count[i]);
	}
	return fields;
}
} // namespace
bool AchievementDbBoostMySql::fetch(uint32 id, std::vector<achievement>& entries) {
	entries.clear();
	return connection_.run([&](auto& db) {
		auto opts = db.format_opts().value();
		std::string query = "SELECT id, UNIX_TIMESTAMP(completed), UNIX_TIMESTAMP(rewarded)";
		for (int i = 1; i <= MAX_ACHIEVEMENT_OBJECTIVES; ++i) {
			query += mysql::format_sql(opts, ",count{}", i);
		}
		query += mysql::format_sql(opts, " FROM {:i} WHERE char_id={}", table_, id);
		mysql::results result;
		db.execute(query, result);
		std::vector<achievement> loaded;
		for (auto row : result.rows()) {
			achievement e{};
			read(row[0], e.achievement_id);
			if (!row[1].is_null()) {
				read(row[1], e.completed);
			}
			if (!row[2].is_null()) {
				read(row[2], e.rewarded);
			}
			for (int i = 0; i < MAX_ACHIEVEMENT_OBJECTIVES; ++i) {
				read(row[3 + i], e.count[i]);
			}
			loaded.push_back(e);
		}
		entries.swap(loaded);
		return true;
	});
}
bool AchievementDbBoostMySql::create(uint32 id, const achievement& e) {
	return connection_.run([&](auto& db) {
		auto opts = db.format_opts().value();
		mysql::results result;
		db.execute(mysql::format_sql(opts, "INSERT INTO {:i} SET char_id={},id={},", table_, id, e.achievement_id) +
					   assignments(opts, e),
				   result);
		return true;
	});
}
bool AchievementDbBoostMySql::update(uint32 id, const achievement& e) {
	return connection_.run([&](auto& db) {
		auto opts = db.format_opts().value();
		mysql::results result;
		db.execute(mysql::format_sql(opts, "UPDATE {:i} SET ", table_) + assignments(opts, e) +
					   mysql::format_sql(opts, " WHERE char_id={} AND id={}", id, e.achievement_id),
				   result);
		return true;
	});
}
bool AchievementDbBoostMySql::claimReward(uint32 id, int32 achievementId, time_t rewarded) {
	return rewarded != 0 && connection_.run([&](auto& db) {
		mysql::results result;
		db.execute(mysql::with_params("UPDATE {:i} SET rewarded=FROM_UNIXTIME({}) WHERE char_id={} AND id={} AND "
									  "completed IS NOT NULL AND rewarded IS NULL",
									  table_,
									  rewarded,
									  id,
									  achievementId),
				   result);
		return result.affected_rows() > 0;
	});
}
bool AchievementDbBoostMySql::remove(uint32 id, int32 achievementId) {
	return connection_.run([&](auto& db) {
		mysql::results result;
		db.execute(mysql::with_params("DELETE FROM {:i} WHERE char_id={} AND id={}", table_, id, achievementId),
				   result);
		return true;
	});
}
bool AchievementDbBoostMySql::removeAll(uint32 id) {
	return connection_.run([&](auto& db) {
		mysql::results result;
		db.execute(mysql::with_params("DELETE FROM {:i} WHERE char_id={}", table_, id), result);
		return true;
	});
}
