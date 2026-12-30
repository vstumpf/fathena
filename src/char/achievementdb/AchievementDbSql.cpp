// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "AchievementDbSql.hpp"

#include <utility>

namespace {
std::string timestampSql(time_t value) {
	return value == 0 ? "NULL" : "FROM_UNIXTIME(" + std::to_string(value) + ")";
}

std::string counterColumn(int index) {
	return "`count" + std::to_string(index + 1) + "`";
}

std::string entryFilter(uint32 charId, int32 achievementId) {
	return " WHERE `char_id`=" + std::to_string(charId) + " AND `id`=" + std::to_string(achievementId);
}
} // namespace

AchievementDbSql::AchievementDbSql(std::unique_ptr<ISqlHandle> sql, std::string table)
	: sql_(std::move(sql)), table_(std::move(table)) {
}

bool AchievementDbSql::fetch(uint32 charId, std::vector<achievement>& achievements) {
	achievements.clear();
	std::string query = "SELECT `id`, COALESCE(UNIX_TIMESTAMP(`completed`),0), COALESCE(UNIX_TIMESTAMP(`rewarded`),0)";
	for (int i = 0; i < MAX_ACHIEVEMENT_OBJECTIVES; ++i) {
		query += ", " + counterColumn(i);
	}
	query += " FROM `" + table_ + "` WHERE `char_id`=?";

	achievement entry{};
	uint64 completed = 0, rewarded = 0;
	auto stmt = sql_->createStatement();
	if (stmt->prepareStr(query.c_str()) != SQL_SUCCESS || stmt->bindParam(0, SQLDT_UINT32, &charId, 0) != SQL_SUCCESS ||
		stmt->execute() != SQL_SUCCESS || stmt->bindColumn(0, SQLDT_INT32, &entry.achievement_id, 0) != SQL_SUCCESS ||
		stmt->bindColumn(1, SQLDT_UINT64, &completed, 0) != SQL_SUCCESS ||
		stmt->bindColumn(2, SQLDT_UINT64, &rewarded, 0) != SQL_SUCCESS) {
		SqlStatementShowDebug(stmt);
		return false;
	}
	for (int i = 0; i < MAX_ACHIEVEMENT_OBJECTIVES; ++i) {
		if (stmt->bindColumn(3 + i, SQLDT_INT32, &entry.count[i], 0) != SQL_SUCCESS) {
			SqlStatementShowDebug(stmt);
			return false;
		}
	}

	int32 status;
	while ((status = stmt->nextRow()) == SQL_SUCCESS) {
		entry.completed = static_cast<time_t>(completed);
		entry.rewarded = static_cast<time_t>(rewarded);
		achievements.push_back(entry);
	}
	if (status != SQL_NO_DATA) {
		SqlStatementShowDebug(stmt);
		achievements.clear();
		return false;
	}
	return true;
}

bool AchievementDbSql::execute(const std::string& query) {
	if (sql_->queryStr(query.c_str()) != SQL_SUCCESS) {
		SqlHandleShowDebug(sql_);
		return false;
	}
	return true;
}

bool AchievementDbSql::create(uint32 charId, const achievement& entry) {
	std::string query = "INSERT INTO `" + table_ + "` (`char_id`, `id`, `completed`, `rewarded`";
	for (int i = 0; i < MAX_ACHIEVEMENT_OBJECTIVES; ++i) {
		query += ", " + counterColumn(i);
	}
	query += ") VALUES (" + std::to_string(charId) + ", " + std::to_string(entry.achievement_id) + ", " +
			 timestampSql(entry.completed) + ", " + timestampSql(entry.rewarded);
	for (auto count : entry.count) {
		query += ", " + std::to_string(count);
	}
	return execute(query + ")");
}

bool AchievementDbSql::update(uint32 charId, const achievement& entry) {
	std::string query = "UPDATE `" + table_ + "` SET `completed`=" + timestampSql(entry.completed) +
						", `rewarded`=" + timestampSql(entry.rewarded);
	for (int i = 0; i < MAX_ACHIEVEMENT_OBJECTIVES; ++i) {
		query += ", " + counterColumn(i) + "=" + std::to_string(entry.count[i]);
	}
	return execute(query + entryFilter(charId, entry.achievement_id));
}

bool AchievementDbSql::remove(uint32 charId, int32 achievementId) {
	return execute("DELETE FROM `" + table_ + "`" + entryFilter(charId, achievementId));
}

bool AchievementDbSql::removeAll(uint32 charId) {
	return execute("DELETE FROM `" + table_ + "` WHERE `char_id`=" + std::to_string(charId));
}

bool AchievementDbSql::claimReward(uint32 charId, int32 achievementId, time_t rewarded) {
	return rewarded != 0 &&
		   execute("UPDATE `" + table_ + "` SET `rewarded`=" + timestampSql(rewarded) +
				   entryFilter(charId, achievementId) + " AND `completed` IS NOT NULL AND `rewarded` IS NULL") &&
		   sql_->numRowsAffected() > 0;
}
