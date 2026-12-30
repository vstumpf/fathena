// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "PetDbSql.hpp"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <utility>

#include <common/mmo.hpp>

PetDbSql::PetDbSql(std::unique_ptr<ISqlHandle> sql, std::string table, std::string inventory, std::string cart)
	: sql_(std::move(sql)), table_(std::move(table)), inventory_(std::move(inventory)), cart_(std::move(cart)) {
}

bool PetDbSql::create(s_pet& pet) {
	const auto name = sql_->escapeString({pet.name, strnlen(pet.name, NAME_LENGTH)});
	if (SQL_ERROR == sql_->query("INSERT INTO `%s` "
								 "(`class`,`name`,`account_id`,`char_id`,`level`,`egg_id`,`equip`,`intimate`,`hungry`,`"
								 "rename_flag`,`incubate`,`autofeed`) "
								 "VALUES ('%d', '%s', '%u', '%u', '%d', '%u', '%u', '%d', '%d', '%d', '%d', '%d')",
								 table_.c_str(),
								 pet.class_,
								 name.c_str(),
								 pet.account_id,
								 pet.char_id,
								 pet.level,
								 pet.egg_id,
								 pet.equip,
								 pet.intimate,
								 pet.hungry,
								 pet.rename_flag,
								 pet.incubate,
								 pet.autofeed)) {
		SqlHandleShowDebug(sql_);
		return false;
	}
	pet.pet_id = static_cast<int32>(sql_->lastInsertId());
	return true;
}

bool PetDbSql::update(const s_pet& pet) {
	const auto name = sql_->escapeString({pet.name, strnlen(pet.name, NAME_LENGTH)});
	if (SQL_ERROR ==
		sql_->query("UPDATE `%s` SET `class`='%d',`name`='%s',`account_id`='%u',`char_id`='%u',"
					"`level`='%d',`egg_id`='%u',`equip`='%u',`intimate`='%d',`hungry`='%d',`rename_flag`='%d',"
					"`incubate`='%d',`autofeed`='%d' WHERE `pet_id`='%d'",
					table_.c_str(),
					pet.class_,
					name.c_str(),
					pet.account_id,
					pet.char_id,
					pet.level,
					pet.egg_id,
					pet.equip,
					pet.intimate,
					pet.hungry,
					pet.rename_flag,
					pet.incubate,
					pet.autofeed,
					pet.pet_id)) {
		SqlHandleShowDebug(sql_);
		return false;
	}
	return true;
}

bool PetDbSql::fetch(int32 petId, s_pet& pet) {
	pet = {};
	if (SQL_ERROR ==
		sql_->query("SELECT `class`,`name`,`account_id`,`char_id`,`level`,`egg_id`,`equip`,"
					"`intimate`,`hungry`,`rename_flag`,`incubate`,`autofeed` FROM `%s` WHERE `pet_id`='%d'",
					table_.c_str(),
					petId)) {
		SqlHandleShowDebug(sql_);
		return false;
	}
	const auto result = sql_->nextRow();
	if (result != SQL_SUCCESS) {
		if (result == SQL_ERROR) {
			SqlHandleShowDebug(sql_);
		}
		sql_->freeResult();
		return false;
	}

	char* fields[12]{};
	size_t nameLength = 0;
	for (size_t i = 0; i < std::size(fields); ++i) {
		if (SQL_SUCCESS != sql_->getData(i, &fields[i], i == 1 ? &nameLength : nullptr) || !fields[i]) {
			SqlHandleShowDebug(sql_);
			sql_->freeResult();
			return false;
		}
	}

	pet.pet_id = petId;
	pet.class_ = atoi(fields[0]);
	memcpy(pet.name, fields[1], std::min(nameLength, sizeof(pet.name)));
	pet.account_id = strtoul(fields[2], nullptr, 10);
	pet.char_id = strtoul(fields[3], nullptr, 10);
	pet.level = atoi(fields[4]);
	pet.egg_id = strtoul(fields[5], nullptr, 10);
	pet.equip = strtoul(fields[6], nullptr, 10);
	pet.intimate = atoi(fields[7]);
	pet.hungry = atoi(fields[8]);
	pet.rename_flag = atoi(fields[9]);
	pet.incubate = atoi(fields[10]);
	pet.autofeed = atoi(fields[11]) != 0;
	sql_->freeResult();
	return true;
}

bool PetDbSql::remove(int32 petId) {
	if (SQL_ERROR == sql_->query("DELETE FROM `%s` WHERE `pet_id`='%d'", table_.c_str(), petId)) {
		SqlHandleShowDebug(sql_);
		return false;
	}
	return true;
}

bool PetDbSql::removeAll(uint32 charId) {
	bool success = true;
	if (SQL_ERROR ==
		sql_->query("DELETE FROM `%s` WHERE `char_id`='%u' AND `incubate` = '0'", table_.c_str(), charId)) {
		SqlHandleShowDebug(sql_);
		success = false;
	}
	for (const auto* storage : {inventory_.c_str(), cart_.c_str()}) {
		if (SQL_ERROR == sql_->query("DELETE FROM `%s` USING `%s` JOIN `%s` ON `pet_id` = `card1`|`card2`<<16 "
									 "WHERE `%s`.char_id = '%u' AND card0 = 256",
									 table_.c_str(),
									 table_.c_str(),
									 storage,
									 storage,
									 charId)) {
			SqlHandleShowDebug(sql_);
			success = false;
		}
	}
	return success;
}
