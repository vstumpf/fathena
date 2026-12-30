// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "ElementalDbSql.hpp"

#include <cstdlib>
#include <utility>

#include <common/mmo.hpp>

ElementalDbSql::ElementalDbSql(std::unique_ptr<ISqlHandle> sql, std::string table)
	: sql_(std::move(sql)), table_(std::move(table)) {
}

bool ElementalDbSql::create(s_elemental &ele) {
	if (SQL_ERROR == sql_->query("INSERT INTO `%s` "
								 "(`char_id`,`class`,`mode`,`hp`,`sp`,`max_hp`,`max_sp`,`atk1`"
								 ",`atk2`,`matk`,`aspd`,`def`,`mdef`,`flee`,`hit`,`life_time`)"
								 "VALUES "
								 "('%u','%d','%d','%u','%u','%u','%u','%d','%d','%d','%d','%d'"
								 ",'%d','%d','%d','%" PRtf "')",
								 table_.c_str(),
								 ele.char_id,
								 ele.class_,
								 ele.mode,
								 ele.hp,
								 ele.sp,
								 ele.max_hp,
								 ele.max_sp,
								 ele.atk,
								 ele.atk2,
								 ele.matk,
								 ele.amotion,
								 ele.def,
								 ele.mdef,
								 ele.flee,
								 ele.hit,
								 ele.life_time)) {
		SqlHandleShowDebug(sql_);
		return false;
	}
	ele.elemental_id = static_cast<int32>(sql_->lastInsertId());
	return true;
}

bool ElementalDbSql::update(const s_elemental &ele) {
	if (SQL_ERROR == sql_->query("UPDATE `%s` SET `char_id` = '%u', `class` = '%d', `mode` = '%d', "
								 "`hp` = '%u', `sp` = '%u',"
								 "`max_hp` = '%u', `max_sp` = '%u', `atk1` = '%d', `atk2` = '%d', "
								 "`matk` = '%d', `aspd` = '%d', `def` = '%d',"
								 "`mdef` = '%d', `flee` = '%d', `hit` = '%d', `life_time` = '%" PRtf
								 "' WHERE `ele_id` = '%d'",
								 table_.c_str(),
								 ele.char_id,
								 ele.class_,
								 ele.mode,
								 ele.hp,
								 ele.sp,
								 ele.max_hp,
								 ele.max_sp,
								 ele.atk,
								 ele.atk2,
								 ele.matk,
								 ele.amotion,
								 ele.def,
								 ele.mdef,
								 ele.flee,
								 ele.hit,
								 ele.life_time,
								 ele.elemental_id)) { // Update DB entry
		SqlHandleShowDebug(sql_);
		return false;
	}
	return true;
}

bool ElementalDbSql::fetch(int32 ele_id, uint32 char_id, s_elemental &ele) {
	char *data;

	ele = {};
	ele.elemental_id = ele_id;
	ele.char_id = char_id;

	if (SQL_ERROR == sql_->query("SELECT `class`, `mode`, `hp`, `sp`, `max_hp`, `max_sp`, "
								 "`atk1`, `atk2`, `matk`, `aspd`,"
								 "`def`, `mdef`, `flee`, `hit`, `life_time` FROM `%s` WHERE "
								 "`ele_id` = '%d' AND `char_id` = '%u'",
								 table_.c_str(),
								 ele_id,
								 char_id)) {
		SqlHandleShowDebug(sql_);
		return false;
	}

	if (SQL_SUCCESS != sql_->nextRow()) {
		sql_->freeResult();
		return false;
	}

	sql_->getData(0, &data, nullptr);
	ele.class_ = atoi(data);
	sql_->getData(1, &data, nullptr);
	ele.mode = atoi(data);
	sql_->getData(2, &data, nullptr);
	ele.hp = atoi(data);
	sql_->getData(3, &data, nullptr);
	ele.sp = atoi(data);
	sql_->getData(4, &data, nullptr);
	ele.max_hp = atoi(data);
	sql_->getData(5, &data, nullptr);
	ele.max_sp = atoi(data);
	sql_->getData(6, &data, nullptr);
	ele.atk = atoi(data);
	sql_->getData(7, &data, nullptr);
	ele.atk2 = atoi(data);
	sql_->getData(8, &data, nullptr);
	ele.matk = atoi(data);
	sql_->getData(9, &data, nullptr);
	ele.amotion = atoi(data);
	sql_->getData(10, &data, nullptr);
	ele.def = atoi(data);
	sql_->getData(11, &data, nullptr);
	ele.mdef = atoi(data);
	sql_->getData(12, &data, nullptr);
	ele.flee = atoi(data);
	sql_->getData(13, &data, nullptr);
	ele.hit = atoi(data);
	sql_->getData(14, &data, nullptr);
	ele.life_time = strtoll(data, nullptr, 10);
	sql_->freeResult();
	return true;
}

bool ElementalDbSql::remove(int32 ele_id) {
	if (SQL_ERROR == sql_->query("DELETE FROM `%s` WHERE `ele_id` = '%d'", table_.c_str(), ele_id)) {
		SqlHandleShowDebug(sql_);
		return false;
	}

	return true;
}
