#include "ClanDbBoostMySql.hpp"

#include <boost/mysql/results.hpp>
#include <boost/mysql/with_params.hpp>

#include <common/database/BoostMySqlConnection.hpp>
#include <common/mmo.hpp>

#include "../CharacterDbFields.hpp"
namespace mysql = boost::mysql;
using character_db::read;
ClanDbBoostMySql::ClanDbBoostMySql(BoostMySqlConnection& connection,
								   std::string table,
								   std::string alliances,
								   std::string characters)
	: connection_(connection),
	  table_(std::move(table)),
	  alliances_(std::move(alliances)),
	  characters_(std::move(characters)) {
}
bool ClanDbBoostMySql::fetchIds(std::vector<int32>& ids) {
	return connection_.run([&](auto& db) {
		mysql::results result;
		db.execute(mysql::with_params("SELECT clan_id FROM {:i}", table_), result);
		std::vector<int32> loaded;
		for (auto row : result.rows()) {
			int32 id;
			read(row[0], id);
			loaded.push_back(id);
		}
		ids.swap(loaded);
		return true;
	});
}
bool ClanDbBoostMySql::removeMember(uint32 id) {
	return connection_.run([&](auto& db) {
		mysql::results result;
		db.execute(mysql::with_params("UPDATE {:i} SET clan_id=0 WHERE char_id={}", characters_, id), result);
		return true;
	});
}
bool ClanDbBoostMySql::removeInactiveMembers(int32 days) {
	return connection_.run([&](auto& db) {
		mysql::results result;
		db.execute(mysql::with_params("UPDATE {:i} SET clan_id=0 WHERE online=0 AND clan_id<>0 AND last_login IS NOT "
									  "NULL AND last_login<=NOW() - INTERVAL {} DAY",
									  characters_,
									  days),
				   result);
		return true;
	});
}
bool ClanDbBoostMySql::fetch(int32 id, clan& entry) {
	return connection_.run([&](auto& db) {
		mysql::results result;
		db.execute(mysql::with_params("SELECT name,master,mapname,max_member FROM {:i} WHERE clan_id={}", table_, id),
				   result);
		if (result.rows().empty()) {
			return false;
		}
		clan loaded{};
		loaded.id = id;
		auto row = result.rows()[0];
		read(row[0], loaded.name);
		read(row[1], loaded.master);
		read(row[2], loaded.map);
		read(row[3], loaded.max_member);
		db.execute(mysql::with_params("SELECT opposition,alliance_id,name FROM {:i} WHERE clan_id={} LIMIT {}",
									  alliances_,
									  id,
									  MAX_CLANALLIANCE),
				   result);
		size_t i = 0;
		for (auto relation : result.rows()) {
			auto& a = loaded.alliance[i++];
			read(relation[0], a.opposition);
			read(relation[1], a.clan_id);
			read(relation[2], a.name);
		}
		entry = loaded;
		return true;
	});
}
