#include "IpBanDbBoostMySql.hpp"

#include <boost/mysql/results.hpp>
#include <boost/mysql/with_params.hpp>

#include "IpBanPatterns.hpp"

namespace mysql = boost::mysql;
IpBanDbBoostMySql::IpBanDbBoostMySql(std::unique_ptr<BoostMySqlConnection> connection, const IpBanDbConfig& config)
	: connection_(std::move(connection)), table_(config.ipban_table) {
}

bool IpBanDbBoostMySql::init() {
	return connection_ && connection_->run([](auto&) { return true; });
}

bool IpBanDbBoostMySql::fetch(uint32 ip) {
	// Fail closed unless the database positively reports no match.
	return !connection_ || !connection_->run([&](auto& db) {
		IpBanPatterns p(ip);
		mysql::results result;
		db.execute(
			mysql::with_params("SELECT EXISTS(SELECT 1 FROM {:i} WHERE rtime > NOW() AND `list` IN ({},{},{},{}))",
							   table_,
							   p.first,
							   p.second,
							   p.third,
							   p.exact),
			result);
		auto rows = result.rows();
		if (rows.size() != 1 || rows[0].size() != 1) {
			return false;
		}
		auto found = rows[0][0];
		return (found.is_int64() && found.as_int64() == 0) || (found.is_uint64() && found.as_uint64() == 0);
	});
}
bool IpBanDbBoostMySql::create(uint32 ip, int32 durationMinutes, std::string_view reason) {
	return connection_ && connection_->run([&](auto& db) {
		if (!insert_.valid() || generation_ != connection_->generation()) {
			insert_ = db.prepare_statement(mysql::format_sql(
				db.format_opts().value(),
				"INSERT INTO {:i} (`list`,btime,rtime,reason) VALUES (?,NOW(),NOW() + INTERVAL ? MINUTE,?)",
				table_));
			generation_ = connection_->generation();
		}
		mysql::results result;
		db.execute(insert_.bind(IpBanPatterns(ip).third, durationMinutes, reason), result);
		return true;
	});
}
bool IpBanDbBoostMySql::cleanup() {
	return connection_ && connection_->run([&](auto& db) {
		mysql::results result;
		db.execute(mysql::with_params("DELETE FROM {:i} WHERE rtime <= NOW()", table_), result);
		return true;
	});
}
