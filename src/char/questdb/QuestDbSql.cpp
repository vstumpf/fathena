// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "QuestDbSql.hpp"

#include <utility>

QuestDbSql::QuestDbSql(std::unique_ptr<ISqlHandle> sql, std::string table)
	: sql_(std::move(sql)), table_(std::move(table)) {
}

bool QuestDbSql::fetch(uint32 charId, std::vector<quest>& quests) {
	quests.clear();
	quest entry{};
	auto stmt = sql_->createStatement();
	if (SQL_SUCCESS !=
			stmt->prepare(
				"SELECT `quest_id`, `state`, `time`, `count1`, `count2`, `count3` FROM `%s` WHERE `char_id`=?",
				table_.c_str()) ||
		SQL_SUCCESS != stmt->bindParam(0, SQLDT_UINT32, &charId, 0) || SQL_SUCCESS != stmt->execute() ||
		SQL_SUCCESS != stmt->bindColumn(0, SQLDT_INT32, &entry.quest_id, 0) ||
		SQL_SUCCESS != stmt->bindColumn(1, SQLDT_UINT8, &entry.state, 0) ||
		SQL_SUCCESS != stmt->bindColumn(2, SQLDT_UINT32, &entry.time, 0) ||
		SQL_SUCCESS != stmt->bindColumn(3, SQLDT_INT32, &entry.count[0], 0) ||
		SQL_SUCCESS != stmt->bindColumn(4, SQLDT_INT32, &entry.count[1], 0) ||
		SQL_SUCCESS != stmt->bindColumn(5, SQLDT_INT32, &entry.count[2], 0)) {
		SqlStatementShowDebug(stmt);
		return false;
	}
	int32 status;
	while ((status = stmt->nextRow()) == SQL_SUCCESS) {
		quests.push_back(entry);
	}
	if (status != SQL_NO_DATA) {
		SqlStatementShowDebug(stmt);
		quests.clear();
		return false;
	}
	return true;
}

bool QuestDbSql::create(uint32 charId, const quest& entry) {
	if (SQL_ERROR == sql_->query("INSERT INTO `%s`(`quest_id`, `char_id`, `state`, `time`, `count1`, `count2`, "
								 "`count3`) VALUES ('%d', '%u', '%d', '%u', '%d', '%d', '%d')",
								 table_.c_str(),
								 entry.quest_id,
								 charId,
								 entry.state,
								 entry.time,
								 entry.count[0],
								 entry.count[1],
								 entry.count[2])) {
		SqlHandleShowDebug(sql_);
		return false;
	}
	return true;
}

bool QuestDbSql::update(uint32 charId, const quest& entry) {
	if (SQL_ERROR == sql_->query("UPDATE `%s` SET `state`='%d', `count1`='%d', `count2`='%d', `count3`='%d' WHERE "
								 "`quest_id` = '%d' AND `char_id` = '%u'",
								 table_.c_str(),
								 entry.state,
								 entry.count[0],
								 entry.count[1],
								 entry.count[2],
								 entry.quest_id,
								 charId)) {
		SqlHandleShowDebug(sql_);
		return false;
	}
	return true;
}

bool QuestDbSql::remove(uint32 charId, int32 questId) {
	if (SQL_ERROR ==
		sql_->query("DELETE FROM `%s` WHERE `quest_id` = '%d' AND `char_id` = '%u'", table_.c_str(), questId, charId)) {
		SqlHandleShowDebug(sql_);
		return false;
	}
	return true;
}

bool QuestDbSql::removeAll(uint32 charId) {
	if (SQL_ERROR == sql_->query("DELETE FROM `%s` WHERE `char_id` = '%u'", table_.c_str(), charId)) {
		SqlHandleShowDebug(sql_);
		return false;
	}
	return true;
}
