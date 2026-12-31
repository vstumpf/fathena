#include "ElementalDbBoostMySql.hpp"

#include <boost/mysql/results.hpp>
#include <boost/mysql/with_params.hpp>

#include <common/database/BoostMySqlConnection.hpp>
#include <common/mmo.hpp>

#include "../CharacterDbFields.hpp"
namespace mysql = boost::mysql;
using character_db::read;
ElementalDbBoostMySql::ElementalDbBoostMySql(BoostMySqlConnection& connection, std::string table)
	: connection_(connection), table_(std::move(table)) {
}
bool ElementalDbBoostMySql::create(s_elemental& e) {
	return connection_.run([&](auto& db) {
		mysql::results result;
		db.execute(
			mysql::with_params("INSERT INTO {:i} SET "
							   "`char_id`={},`class`={},`mode`={},`hp`={},`sp`={},`max_hp`={},`max_sp`={},`atk1`={},`"
							   "atk2`={},`matk`={},`aspd`={},`def`={},`mdef`={},`flee`={},`hit`={},`life_time`={}",
							   table_,
							   e.char_id,
							   e.class_,
							   e.mode,
							   e.hp,
							   e.sp,
							   e.max_hp,
							   e.max_sp,
							   e.atk,
							   e.atk2,
							   e.matk,
							   e.amotion,
							   e.def,
							   e.mdef,
							   e.flee,
							   e.hit,
							   e.life_time),
			result);
		e.elemental_id = boost::numeric_cast<int32>(result.last_insert_id());
		return true;
	});
}
bool ElementalDbBoostMySql::update(const s_elemental& e) {
	return connection_.run([&](auto& db) {
		mysql::results result;
		db.execute(mysql::with_params(
					   "UPDATE {:i} SET "
					   "`char_id`={},`class`={},`mode`={},`hp`={},`sp`={},`max_hp`={},`max_sp`={},`atk1`={},`atk2`={},`"
					   "matk`={},`aspd`={},`def`={},`mdef`={},`flee`={},`hit`={},`life_time`={} WHERE ele_id={}",
					   table_,
					   e.char_id,
					   e.class_,
					   e.mode,
					   e.hp,
					   e.sp,
					   e.max_hp,
					   e.max_sp,
					   e.atk,
					   e.atk2,
					   e.matk,
					   e.amotion,
					   e.def,
					   e.mdef,
					   e.flee,
					   e.hit,
					   e.life_time,
					   e.elemental_id),
				   result);
		return true;
	});
}
bool ElementalDbBoostMySql::fetch(int32 id, uint32 owner, s_elemental& e) {
	e = {};
	e.elemental_id = id;
	e.char_id = owner;
	return connection_.run([&](auto& db) {
		mysql::results result;
		db.execute(mysql::with_params("SELECT "
									  "`class`,`mode`,`hp`,`sp`,`max_hp`,`max_sp`,`atk1`,`atk2`,`matk`,`aspd`,`def`,`"
									  "mdef`,`flee`,`hit`,`life_time` FROM {:i} WHERE ele_id={} AND char_id={}",
									  table_,
									  id,
									  owner),
				   result);
		if (result.rows().empty()) {
			return false;
		}
		auto row = result.rows()[0];
		auto value = e;
		read(row[0], value.class_);
		read(row[1], value.mode);
		read(row[2], value.hp);
		read(row[3], value.sp);
		read(row[4], value.max_hp);
		read(row[5], value.max_sp);
		read(row[6], value.atk);
		read(row[7], value.atk2);
		read(row[8], value.matk);
		read(row[9], value.amotion);
		read(row[10], value.def);
		read(row[11], value.mdef);
		read(row[12], value.flee);
		read(row[13], value.hit);
		read(row[14], value.life_time);
		e = value;
		return true;
	});
}
bool ElementalDbBoostMySql::remove(int32 id) {
	return connection_.run([&](auto& db) {
		mysql::results result;
		db.execute(mysql::with_params("DELETE FROM {:i} WHERE ele_id={}", table_, id), result);
		return true;
	});
}
