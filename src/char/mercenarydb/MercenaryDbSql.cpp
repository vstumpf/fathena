// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "MercenaryDbSql.hpp"

#include <cstdlib>
#include <utility>

#include <common/mmo.hpp>
#include <common/showmsg.hpp>

namespace {
struct ResultGuard {
	ISqlHandle& sql;
	~ResultGuard() {
		sql.freeResult();
	}
};

template <typename T>
bool readColumn(ISqlHandle& sql, size_t index, T& value) {
	char* data = nullptr;
	if (sql.getData(index, &data, nullptr) != SQL_SUCCESS || !data) {
		return false;
	}
	value = static_cast<T>(std::strtoll(data, nullptr, 10));
	return true;
}
} // namespace

MercenaryDbSql::MercenaryDbSql(std::unique_ptr<ISqlHandle> sql,
							   std::string table,
							   std::string owners,
							   std::string cooldowns)
	: sql_(std::move(sql)), table_(std::move(table)), owners_(std::move(owners)), cooldowns_(std::move(cooldowns)) {
}

bool MercenaryDbSql::check(int32 status) const {
	if (status == SQL_SUCCESS) {
		return true;
	}
	SqlHandleShowDebug(sql_);
	return false;
}

bool MercenaryDbSql::create(s_mercenary& m) {
	if (!check(sql_->query("INSERT INTO `%s` (`char_id`,`class`,`hp`,`sp`,`kill_counter`,`life_time`) VALUES "
						   "('%u','%d','%u','%u','%u','%" PRtf "')",
						   table_.c_str(),
						   m.char_id,
						   m.class_,
						   static_cast<uint32>(m.hp),
						   static_cast<uint32>(m.sp),
						   m.kill_count,
						   m.life_time))) {
		return false;
	}
	m.mercenary_id = static_cast<int32>(sql_->lastInsertId());
	return saveCooldowns(m);
}

bool MercenaryDbSql::update(const s_mercenary& m) {
	return check(sql_->query("UPDATE `%s` SET `char_id` = '%u', `class` = '%d', `hp` = '%u', `sp` = '%u', "
							 "`kill_counter` = '%u', `life_time` = '%" PRtf "' WHERE `mer_id` = '%d'",
							 table_.c_str(),
							 m.char_id,
							 m.class_,
							 static_cast<uint32>(m.hp),
							 static_cast<uint32>(m.sp),
							 m.kill_count,
							 m.life_time,
							 m.mercenary_id)) &&
		   saveCooldowns(m);
}

bool MercenaryDbSql::fetch(int32 mercenaryId, uint32 charId, s_mercenary& m) {
	m = {};
	m.mercenary_id = mercenaryId;
	m.char_id = charId;
	if (!check(sql_->query("SELECT `class`, `hp`, `sp`, `kill_counter`, `life_time` FROM `%s` WHERE `mer_id` = '%d' "
						   "AND `char_id` = '%u'",
						   table_.c_str(),
						   mercenaryId,
						   charId))) {
		return false;
	}
	{
		ResultGuard result{*sql_};
		auto status = sql_->nextRow();
		if (status == SQL_NO_DATA) {
			return false;
		}
		if (status != SQL_SUCCESS || !readColumn(*sql_, 0, m.class_) || !readColumn(*sql_, 1, m.hp) ||
			!readColumn(*sql_, 2, m.sp) || !readColumn(*sql_, 3, m.kill_count) || !readColumn(*sql_, 4, m.life_time)) {
			SqlHandleShowDebug(sql_);
			return false;
		}
	}
	return fetchCooldowns(m);
}

bool MercenaryDbSql::fetchCooldowns(s_mercenary& m) {
	if (!check(sql_->query("SELECT `skill`,`tick` FROM `%s` WHERE `mer_id`=%d", cooldowns_.c_str(), m.mercenary_id))) {
		return false;
	}
	ResultGuard result{*sql_};
	size_t count = 0;
	int32 status;
	while ((status = sql_->nextRow()) == SQL_SUCCESS) {
		if (count == MAX_SKILLCOOLDOWN) {
			ShowWarning("Too many skillcooldowns for mercenary %d, skipping.\n", m.mercenary_id);
			return true;
		}
		int64 skill;
		if (!readColumn(*sql_, 0, skill)) {
			SqlHandleShowDebug(sql_);
			return false;
		}
		if (skill < MC_SKILLBASE || skill >= MC_SKILLBASE + MAX_MERCSKILL) {
			continue;
		}
		if (!readColumn(*sql_, 1, m.scd[count].tick)) {
			SqlHandleShowDebug(sql_);
			return false;
		}
		m.scd[count++].skill_id = static_cast<uint16>(skill);
	}
	return status == SQL_NO_DATA || check(status);
}

bool MercenaryDbSql::saveCooldowns(const s_mercenary& m) {
	if (!removeCooldowns(m.mercenary_id)) {
		return false;
	}
	auto stmt = sql_->createStatement();
	if (!stmt) {
		SqlHandleShowDebug(sql_);
		return false;
	}
	if (stmt->prepare("INSERT INTO `%s` (`mer_id`, `skill`, `tick`) VALUES (%d, ?, ?)",
					  cooldowns_.c_str(),
					  m.mercenary_id) != SQL_SUCCESS) {
		SqlStatementShowDebug(stmt);
		return false;
	}
	for (auto cooldown : m.scd) {
		if (!cooldown.skill_id || !cooldown.tick) {
			continue;
		}
		if (stmt->bindParam(0, SQLDT_UINT16, &cooldown.skill_id, 0) != SQL_SUCCESS ||
			stmt->bindParam(1, SQLDT_LONGLONG, &cooldown.tick, 0) != SQL_SUCCESS || stmt->execute() != SQL_SUCCESS) {
			SqlStatementShowDebug(stmt);
			return false;
		}
	}
	return true;
}

bool MercenaryDbSql::removeCooldowns(int32 mercenaryId) {
	return check(sql_->query("DELETE FROM `%s` WHERE `mer_id` = '%d'", cooldowns_.c_str(), mercenaryId));
}

bool MercenaryDbSql::remove(int32 mercenaryId) {
	return removeCooldowns(mercenaryId) &&
		   check(sql_->query("DELETE FROM `%s` WHERE `mer_id` = '%d'", table_.c_str(), mercenaryId));
}

bool MercenaryDbSql::fetchOwner(uint32 charId, MercenaryOwner& owner) {
	if (!check(sql_->query("SELECT `merc_id`, `arch_calls`, `arch_faith`, `spear_calls`, `spear_faith`, `sword_calls`, "
						   "`sword_faith` FROM `%s` WHERE `char_id` = '%u'",
						   owners_.c_str(),
						   charId))) {
		return false;
	}
	ResultGuard result{*sql_};
	auto status = sql_->nextRow();
	if (status == SQL_NO_DATA) {
		return false;
	}
	MercenaryOwner loaded;
	if (status != SQL_SUCCESS || !readColumn(*sql_, 0, loaded.mercenaryId) || !readColumn(*sql_, 1, loaded.archCalls) ||
		!readColumn(*sql_, 2, loaded.archFaith) || !readColumn(*sql_, 3, loaded.spearCalls) ||
		!readColumn(*sql_, 4, loaded.spearFaith) || !readColumn(*sql_, 5, loaded.swordCalls) ||
		!readColumn(*sql_, 6, loaded.swordFaith)) {
		SqlHandleShowDebug(sql_);
		return false;
	}
	owner = loaded;
	return true;
}

bool MercenaryDbSql::saveOwner(uint32 charId, const MercenaryOwner& owner) {
	return check(sql_->query(
		"REPLACE INTO `%s` (`char_id`, `merc_id`, `arch_calls`, `arch_faith`, `spear_calls`, `spear_faith`, "
		"`sword_calls`, `sword_faith`) VALUES ('%u', '%d', '%d', '%d', '%d', '%d', '%d', '%d')",
		owners_.c_str(),
		charId,
		owner.mercenaryId,
		owner.archCalls,
		owner.archFaith,
		owner.spearCalls,
		owner.spearFaith,
		owner.swordCalls,
		owner.swordFaith));
}

bool MercenaryDbSql::removeAll(uint32 charId) {
	bool success =
		check(sql_->query("DELETE FROM `%s` WHERE `mer_id` IN (SELECT `mer_id` FROM `%s` WHERE `char_id` = '%u' UNION "
						  "SELECT `merc_id` FROM `%s` WHERE `char_id` = '%u')",
						  cooldowns_.c_str(),
						  table_.c_str(),
						  charId,
						  owners_.c_str(),
						  charId));
	success &= check(sql_->query("DELETE FROM `%s` WHERE `char_id` = '%u'", owners_.c_str(), charId));
	success &= check(sql_->query("DELETE FROM `%s` WHERE `char_id` = '%u'", table_.c_str(), charId));
	return success;
}
