#include "MercenaryDbBoostMySql.hpp"

#include <boost/mysql/results.hpp>
#include <boost/mysql/with_params.hpp>

#include <common/database/BoostMySqlConnection.hpp>
#include <common/mmo.hpp>
#include <common/showmsg.hpp>

#include "../CharacterDbFields.hpp"
namespace mysql = boost::mysql;
using character_db::read;
MercenaryDbBoostMySql::MercenaryDbBoostMySql(BoostMySqlConnection& connection,
											 std::string table,
											 std::string owners,
											 std::string cooldowns)
	: connection_(connection), table_(std::move(table)), owners_(std::move(owners)), cooldowns_(std::move(cooldowns)) {
}
bool MercenaryDbBoostMySql::create(s_mercenary& m) {
	return connection_.run([&](auto& db) {
		mysql::results result;
		db.execute(mysql::with_params(
					   "INSERT INTO {:i} (char_id,`class`,hp,sp,kill_counter,life_time) VALUES ({},{},{},{},{},{})",
					   table_,
					   m.char_id,
					   m.class_,
					   static_cast<uint32>(m.hp),
					   static_cast<uint32>(m.sp),
					   m.kill_count,
					   m.life_time),
				   result);
		m.mercenary_id = boost::numeric_cast<int32>(result.last_insert_id());
		return true;
	}) && saveCooldowns(m);
}
bool MercenaryDbBoostMySql::update(const s_mercenary& m) {
	return connection_.run([&](auto& db) {
		mysql::results result;
		db.execute(mysql::with_params(
					   "UPDATE {:i} SET char_id={},`class`={},hp={},sp={},kill_counter={},life_time={} WHERE mer_id={}",
					   table_,
					   m.char_id,
					   m.class_,
					   static_cast<uint32>(m.hp),
					   static_cast<uint32>(m.sp),
					   m.kill_count,
					   m.life_time,
					   m.mercenary_id),
				   result);
		return true;
	}) && saveCooldowns(m);
}
bool MercenaryDbBoostMySql::fetchOwner(uint32 id, MercenaryOwner& owner) {
	return connection_.run([&](auto& db) {
		mysql::results result;
		db.execute(
			mysql::with_params("SELECT merc_id,arch_calls,arch_faith,spear_calls,spear_faith,sword_calls,sword_faith "
							   "FROM {:i} WHERE char_id={}",
							   owners_,
							   id),
			result);
		if (result.rows().empty()) {
			return false;
		}
		auto row = result.rows()[0];
		MercenaryOwner o;
		read(row[0], o.mercenaryId);
		read(row[1], o.archCalls);
		read(row[2], o.archFaith);
		read(row[3], o.spearCalls);
		read(row[4], o.spearFaith);
		read(row[5], o.swordCalls);
		read(row[6], o.swordFaith);
		owner = o;
		return true;
	});
}
bool MercenaryDbBoostMySql::saveOwner(uint32 id, const MercenaryOwner& o) {
	return connection_.run([&](auto& db) {
		mysql::results result;
		db.execute(mysql::with_params("REPLACE INTO {:i} "
									  "(char_id,merc_id,arch_calls,arch_faith,spear_calls,spear_faith,sword_calls,"
									  "sword_faith) VALUES ({},{},{},{},{},{},{},{})",
									  owners_,
									  id,
									  o.mercenaryId,
									  o.archCalls,
									  o.archFaith,
									  o.spearCalls,
									  o.spearFaith,
									  o.swordCalls,
									  o.swordFaith),
				   result);
		return true;
	});
}
bool MercenaryDbBoostMySql::saveCooldowns(const s_mercenary& m) {
	return connection_.run([&](auto& db) {
		mysql::results result;
		db.execute(mysql::with_params("DELETE FROM {:i} WHERE mer_id={}", cooldowns_, m.mercenary_id), result);
		if (!insert_.valid() || generation_ != connection_.generation()) {
			insert_ = db.prepare_statement(mysql::format_sql(
				db.format_opts().value(), "INSERT INTO {:i} (mer_id,skill,tick) VALUES (?,?,?)", cooldowns_));
			generation_ = connection_.generation();
		}
		for (auto cd : m.scd) {
			if (cd.skill_id && cd.tick) {
				db.execute(insert_.bind(m.mercenary_id, cd.skill_id, cd.tick), result);
			}
		}
		return true;
	});
}
bool MercenaryDbBoostMySql::fetch(int32 id, uint32 charId, s_mercenary& m) {
	m = {};
	m.mercenary_id = id;
	m.char_id = charId;
	return connection_.run([&](auto& db) {
		mysql::results result;
		db.execute(
			mysql::with_params("SELECT `class`,hp,sp,kill_counter,life_time FROM {:i} WHERE mer_id={} AND char_id={}",
							   table_,
							   id,
							   charId),
			result);
		if (result.rows().empty()) {
			return false;
		}
		auto loaded = m;
		auto row = result.rows()[0];
		read(row[0], loaded.class_);
		read(row[1], loaded.hp);
		read(row[2], loaded.sp);
		read(row[3], loaded.kill_count);
		read(row[4], loaded.life_time);
		db.execute(mysql::with_params("SELECT skill,tick FROM {:i} WHERE mer_id={}", cooldowns_, id), result);
		size_t count = 0;
		for (auto cd : result.rows()) {
			if (count == MAX_SKILLCOOLDOWN) {
				ShowWarning("Too many skillcooldowns for mercenary %d, skipping.\n", id);
				break;
			}
			uint16 skill;
			read(cd[0], skill);
			if (skill < MC_SKILLBASE || skill >= MC_SKILLBASE + MAX_MERCSKILL) {
				continue;
			}
			loaded.scd[count].skill_id = skill;
			read(cd[1], loaded.scd[count].tick);
			++count;
		}
		m = loaded;
		return true;
	});
}
bool MercenaryDbBoostMySql::remove(int32 id) {
	return connection_.run([&](auto& db) {
		mysql::results result;
		db.execute(mysql::with_params("DELETE FROM {:i} WHERE mer_id={}", cooldowns_, id), result);
		db.execute(mysql::with_params("DELETE FROM {:i} WHERE mer_id={}", table_, id), result);
		return true;
	});
}
bool MercenaryDbBoostMySql::removeAll(uint32 id) {
	bool success = connection_.run([&](auto& db) {
		mysql::results result;
		db.execute(mysql::with_params("DELETE FROM {:i} WHERE mer_id IN (SELECT mer_id FROM {:i} WHERE char_id={} "
									  "UNION SELECT merc_id FROM {:i} WHERE char_id={})",
									  cooldowns_,
									  table_,
									  id,
									  owners_,
									  id),
				   result);
		return true;
	});
	for (auto table : {&owners_, &table_}) {
		success &= connection_.run([&](auto& db) {
			mysql::results result;
			db.execute(mysql::with_params("DELETE FROM {:i} WHERE char_id={}", *table, id), result);
			return true;
		});
	}
	return success;
}
