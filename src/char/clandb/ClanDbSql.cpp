// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "ClanDbSql.hpp"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <utility>

#include <common/mmo.hpp>

namespace {
struct ResultGuard {
	ISqlHandle& sql;
	~ResultGuard() {
		sql.freeResult();
	}
};

template <size_t N>
bool readColumn(ISqlHandle& sql, size_t col, char (&value)[N]) {
	char* data = nullptr;
	size_t len = 0;
	if (sql.getData(col, &data, &len) != SQL_SUCCESS || !data) {
		return false;
	}
	memcpy(value, data, std::min(N, len));
	return true;
}

template <typename T>
bool readColumn(ISqlHandle& sql, size_t col, T& value) {
	char* data = nullptr;
	if (sql.getData(col, &data, nullptr) != SQL_SUCCESS || !data) {
		return false;
	}
	value = static_cast<T>(std::atoi(data));
	return true;
}
} // namespace

ClanDbSql::ClanDbSql(std::unique_ptr<ISqlHandle> sql, std::string table, std::string alliances, std::string characters)
	: sql_(std::move(sql)),
	  table_(std::move(table)),
	  alliances_(std::move(alliances)),
	  characters_(std::move(characters)) {
}

bool ClanDbSql::fetchIds(std::vector<int32>& clanIds) {
	if (sql_->query("SELECT `clan_id` FROM `%s`", table_.c_str()) != SQL_SUCCESS) {
		SqlHandleShowDebug(sql_);
		return false;
	}
	ResultGuard result{*sql_};
	std::vector<int32> ids;
	int32 status;
	while ((status = sql_->nextRow()) == SQL_SUCCESS) {
		int32 id;
		if (!readColumn(*sql_, 0, id)) {
			SqlHandleShowDebug(sql_);
			return false;
		}
		ids.push_back(id);
	}
	if (status != SQL_NO_DATA) {
		SqlHandleShowDebug(sql_);
		return false;
	}
	clanIds = std::move(ids);
	return true;
}

bool ClanDbSql::fetch(int32 clanId, clan& entry) {
	clan loaded{};
	loaded.id = clanId;
	if (sql_->query("SELECT `name`, `master`, `mapname`, `max_member` FROM `%s` WHERE `clan_id`='%d'",
					table_.c_str(),
					clanId) != SQL_SUCCESS) {
		SqlHandleShowDebug(sql_);
		return false;
	}
	{
		ResultGuard result{*sql_};
		const auto status = sql_->nextRow();
		if (status == SQL_NO_DATA) {
			return false;
		}
		if (status != SQL_SUCCESS || !readColumn(*sql_, 0, loaded.name) || !readColumn(*sql_, 1, loaded.master) ||
			!readColumn(*sql_, 2, loaded.map) || !readColumn(*sql_, 3, loaded.max_member)) {
			SqlHandleShowDebug(sql_);
			return false;
		}
	}
	if (sql_->query("SELECT `opposition`,`alliance_id`,`name` FROM `%s` WHERE `clan_id`='%d'",
					alliances_.c_str(),
					clanId) != SQL_SUCCESS) {
		SqlHandleShowDebug(sql_);
		return false;
	}
	ResultGuard result{*sql_};
	for (auto& alliance : loaded.alliance) {
		const auto status = sql_->nextRow();
		if (status == SQL_NO_DATA) {
			break;
		}
		if (status != SQL_SUCCESS || !readColumn(*sql_, 0, alliance.opposition) ||
			!readColumn(*sql_, 1, alliance.clan_id) || !readColumn(*sql_, 2, alliance.name)) {
			SqlHandleShowDebug(sql_);
			return false;
		}
	}
	entry = loaded;
	return true;
}

bool ClanDbSql::removeMember(uint32 charId) {
	if (sql_->query("UPDATE `%s` SET `clan_id` = '0' WHERE `char_id` = '%u'", characters_.c_str(), charId) !=
		SQL_SUCCESS) {
		SqlHandleShowDebug(sql_);
		return false;
	}
	return true;
}

bool ClanDbSql::removeInactiveMembers(int32 days) {
	if (sql_->query("UPDATE `%s` SET `clan_id`='0' WHERE `online`='0' AND `clan_id`<>'0' AND `last_login` IS NOT NULL "
					"AND `last_login` <= NOW() - INTERVAL %d DAY",
					characters_.c_str(),
					days) != SQL_SUCCESS) {
		SqlHandleShowDebug(sql_);
		return false;
	}
	return true;
}
