#include "PetDbBoostMySql.hpp"

#include <boost/mysql/results.hpp>
#include <boost/mysql/with_params.hpp>

#include <common/database/BoostMySqlConnection.hpp>
#include <common/mmo.hpp>

#include "../CharacterDbFields.hpp"
namespace mysql = boost::mysql;
using character_db::read;
PetDbBoostMySql::PetDbBoostMySql(BoostMySqlConnection& connection,
								 std::string table,
								 std::string inventory,
								 std::string cart)
	: connection_(connection), table_(std::move(table)), inventory_(std::move(inventory)), cart_(std::move(cart)) {
}
bool PetDbBoostMySql::create(s_pet& p) {
	return connection_.run([&](auto& db) {
		mysql::results result;
		db.execute(mysql::with_params("INSERT INTO {:i} "
									  "(`class`,name,account_id,char_id,level,egg_id,equip,intimate,hungry,rename_flag,"
									  "incubate,autofeed) VALUES ({},{},{},{},{},{},{},{},{},{},{},{})",
									  table_,
									  p.class_,
									  std::string_view(p.name, strnlen(p.name, NAME_LENGTH)),
									  p.account_id,
									  p.char_id,
									  p.level,
									  p.egg_id,
									  p.equip,
									  p.intimate,
									  p.hungry,
									  int(p.rename_flag),
									  int(p.incubate),
									  p.autofeed),
				   result);
		p.pet_id = boost::numeric_cast<int32>(result.last_insert_id());
		return true;
	});
}
bool PetDbBoostMySql::update(const s_pet& p) {
	return connection_.run([&](auto& db) {
		mysql::results result;
		db.execute(mysql::with_params("UPDATE {:i} SET "
									  "`class`={},name={},account_id={},char_id={},level={},egg_id={},equip={},"
									  "intimate={},hungry={},rename_flag={},incubate={},autofeed={} WHERE pet_id={}",
									  table_,
									  p.class_,
									  std::string_view(p.name, strnlen(p.name, NAME_LENGTH)),
									  p.account_id,
									  p.char_id,
									  p.level,
									  p.egg_id,
									  p.equip,
									  p.intimate,
									  p.hungry,
									  int(p.rename_flag),
									  int(p.incubate),
									  p.autofeed,
									  p.pet_id),
				   result);
		return true;
	});
}
bool PetDbBoostMySql::fetch(int32 id, s_pet& pet) {
	pet = {};
	return connection_.run([&](auto& db) {
		mysql::results result;
		db.execute(mysql::with_params("SELECT "
									  "`class`,name,account_id,char_id,level,egg_id,equip,intimate,hungry,rename_flag,"
									  "incubate,autofeed FROM {:i} WHERE pet_id={}",
									  table_,
									  id),
				   result);
		if (result.rows().empty()) {
			return false;
		}
		auto row = result.rows()[0];
		s_pet p{};
		p.pet_id = id;
		read(row[0], p.class_);
		read(row[1], p.name);
		read(row[2], p.account_id);
		read(row[3], p.char_id);
		read(row[4], p.level);
		read(row[5], p.egg_id);
		read(row[6], p.equip);
		read(row[7], p.intimate);
		read(row[8], p.hungry);
		read(row[9], p.rename_flag);
		read(row[10], p.incubate);
		int32 feed;
		read(row[11], feed);
		p.autofeed = feed != 0;
		pet = p;
		return true;
	});
}
bool PetDbBoostMySql::remove(int32 id) {
	return connection_.run([&](auto& db) {
		mysql::results result;
		db.execute(mysql::with_params("DELETE FROM {:i} WHERE pet_id={}", table_, id), result);
		return true;
	});
}
bool PetDbBoostMySql::removeAll(uint32 id) {
	bool success = connection_.run([&](auto& db) {
		mysql::results result;
		db.execute(mysql::with_params("DELETE FROM {:i} WHERE char_id={} AND incubate=0", table_, id), result);
		return true;
	});
	for (auto storage : {&inventory_, &cart_}) {
		success &= connection_.run([&](auto& db) {
			mysql::results result;
			db.execute(mysql::with_params("DELETE p FROM {:i} AS p JOIN {:i} AS s ON p.pet_id=(s.card1 | (s.card2 << "
										  "16)) WHERE s.char_id={} AND s.card0=256",
										  table_,
										  *storage,
										  id),
					   result);
			return true;
		});
	}
	return success;
}
