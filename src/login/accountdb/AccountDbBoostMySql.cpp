#include "AccountDbBoostMySql.hpp"

#include <algorithm>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <type_traits>

#include <boost/mysql/common_server_errc.hpp>
#include <boost/mysql/results.hpp>
#include <boost/mysql/with_params.hpp>

namespace mysql = boost::mysql;
namespace {
using Native = BoostMySqlConnection::Native;

template <class T>
T number(mysql::field_view field) {
	using Limits = std::numeric_limits<T>;
	if (field.is_uint64()) {
		auto value = field.as_uint64();
		if (value <= static_cast<std::uint64_t>((Limits::max)())) {
			return static_cast<T>(value);
		}
	}
	else {
		auto value = field.as_int64();
		if constexpr (std::is_unsigned_v<T>) {
			if (value >= 0 && static_cast<std::uint64_t>(value) <= (Limits::max)()) {
				return static_cast<T>(value);
			}
		}
		else if (value >= (Limits::min)() && value <= (Limits::max)()) {
			return static_cast<T>(value);
		}
	}
	throw std::out_of_range("Account column outside destination range");
}

template <size_t N>
void copyField(char (&dest)[N], mysql::field_view field) {
	auto value = field.is_null() ? mysql::string_view{} : field.as_string();
	auto size = std::min(N - 1, value.size());
	if (size) {
		std::memcpy(dest, value.data(), size);
	}
	dest[size] = '\0';
}

mysql::field_view nullable(const char* value) {
	return *value ? mysql::field_view(value) : mysql::field_view(nullptr);
}

bool load(Native& db, const std::string& table, uint32 id, MmoAccount& account) {
	mysql::results result;
	db.execute(
		mysql::with_params(
			"SELECT account_id,userid,user_pass,sex,email,group_id,state,unban_time,expiration_time,"
			"logincount,CAST(lastlogin AS CHAR),last_ip,CAST(birthdate AS CHAR),character_slots,pincode,pincode_change"
#ifdef VIP_ENABLE
			",vip_time,old_group"
#endif
			" FROM {:i} WHERE account_id={}",
			table,
			id),
		result);
	if (result.rows().size() != 1) {
		return false;
	}
	auto row = result.rows().at(0);
	MmoAccount a{};
	a.account_id = number<uint32>(row[0]);
	copyField(a.userid, row[1]);
	copyField(a.pass, row[2]);
	a.sex = row[3].as_string().at(0);
	copyField(a.email, row[4]);
	a.group_id = number<uint32>(row[5]);
	a.state = number<uint32>(row[6]);
	a.unban_time = number<time_t>(row[7]);
	a.expiration_time = number<time_t>(row[8]);
	a.logincount = number<uint32>(row[9]);
	copyField(a.lastlogin, row[10]);
	copyField(a.last_ip, row[11]);
	copyField(a.birthdate, row[12]);
	a.char_slots = number<uint8>(row[13]);
	copyField(a.pincode, row[14]);
	a.pincode_change = number<time_t>(row[15]);
#ifdef VIP_ENABLE
	a.vip_time = number<time_t>(row[16]);
	a.old_group = number<int32>(row[17]);
#endif
	account = a;
	return true;
}
} // namespace

AccountDbBoostMySql::AccountDbBoostMySql(std::unique_ptr<BoostMySqlConnection> connection, AccountDbConfig config)
	: connection_(std::move(connection)), config_(std::move(config)) {
}

bool AccountDbBoostMySql::init() {
	if (!initialized_ && connection_) {
		initialized_ = removeAllWebTokens();
	}
	return initialized_;
}

AccountDbBoostMySql::~AccountDbBoostMySql() {
	if (initialized_) {
		connection_->run([&](Native& db) {
			mysql::results result;
			db.execute(mysql::with_params("UPDATE {:i} SET web_auth_token=NULL", config_.account_table), result);
			return true;
		});
	}
}

bool AccountDbBoostMySql::create(MmoAccount& a) {
	if (a.account_id == uint32(-1)) {
		if (!connection_->run([&](Native& db) {
				mysql::results result;
				db.execute(mysql::with_params("SELECT MAX(account_id)+1 FROM {:i}", config_.account_table), result);
				auto field = result.rows().at(0).at(0);
				auto id =
					field.is_null() ? START_ACCOUNT_NUM : std::max<uint32>(START_ACCOUNT_NUM, number<uint32>(field));
				if (id > END_ACCOUNT_NUM) {
					return false;
				}
				a.account_id = id;
				return true;
			})) {
			return false;
		}
	}
	return a.account_id && a.account_id <= END_ACCOUNT_NUM && persist(a, true);
}

bool AccountDbBoostMySql::save(const MmoAccount& a) {
	return persist(a, false);
}

bool AccountDbBoostMySql::persist(const MmoAccount& a, bool insert) {
	return connection_->run([&](Native& db) {
		// The session owns both prepared statements and releases them on close.
		if (generation_ != connection_->generation()) {
			insert_ = {};
			update_ = {};
			generation_ = connection_->generation();
		}
		auto& statement = insert ? insert_ : update_;
		if (!statement.valid()) {
			auto sql = mysql::format_sql(
				db.format_opts().value(),
				"{:r} {:i} SET "
				"userid=?,user_pass=?,sex=?,email=?,group_id=?,state=?,unban_time=?,expiration_time=?,logincount=?,"
				"lastlogin=?,last_ip=?,birthdate=?,character_slots=?,pincode=?,pincode_change=?"
#ifdef VIP_ENABLE
				",vip_time=?,old_group=?"
#endif
				"{:r}account_id=?",
				(insert ? "INSERT INTO" : "UPDATE"),
				config_.account_table,
				(insert ? "," : " WHERE "));
			statement = db.prepare_statement(sql);
		}
		mysql::results result;
		db.execute(statement.bind(a.userid,
								  a.pass,
								  mysql::string_view(&a.sex, 1),
								  a.email,
								  a.group_id,
								  a.state,
								  a.unban_time,
								  a.expiration_time,
								  a.logincount,
								  nullable(a.lastlogin),
								  a.last_ip,
								  nullable(a.birthdate),
								  a.char_slots,
								  a.pincode,
								  a.pincode_change,
#ifdef VIP_ENABLE
								  a.vip_time,
								  a.old_group,
#endif
								  a.account_id),
				   result);
		return true;
	});
}

bool AccountDbBoostMySql::loadFromAccountId(MmoAccount& a, uint32 id) {
	return connection_->run([&](Native& db) { return load(db, config_.account_table, id, a); });
}

bool AccountDbBoostMySql::loadFromUsername(MmoAccount& a, const char* name) {
	return connection_->run([&](Native& db) {
		mysql::results result;
		db.execute(mysql::with_params("SELECT account_id FROM {:i} WHERE userid={:r} {} LIMIT 2",
									  config_.account_table,
									  (config_.case_sensitive ? "BINARY" : ""),
									  name),
				   result);
		return result.rows().size() == 1 && load(db, config_.account_table, number<uint32>(result.rows()[0][0]), a);
	});
}

bool AccountDbBoostMySql::remove(uint32 id) {
	return connection_->run([&](Native& db) {
		mysql::results result;
		db.execute("START TRANSACTION", result);
		try {
			for (auto table :
				 {&config_.account_table, &config_.global_acc_reg_num_table, &config_.global_acc_reg_str_table}) {
				db.execute(mysql::with_params("DELETE FROM {:i} WHERE account_id={}", *table, id), result);
			}
			db.execute("COMMIT", result);
		} catch (...) {
			mysql::error_code ec;
			mysql::diagnostics diag;
			db.execute("ROLLBACK", result, ec, diag);
			if (ec) {
				connection_->invalidate();
			}
			throw;
		}
		return true;
	});
}

namespace {
template <class Vessel>
std::vector<Vessel> loadRegistry(BoostMySqlConnection& connection, const std::string& table, uint32 id) {
	std::vector<Vessel> rows;
	if (!connection.run([&](Native& db) {
			mysql::results result;
			db.execute(mysql::with_params("SELECT `key`,`index`,`value` FROM {:i} WHERE account_id={}", table, id),
					   result);
			for (auto row : result.rows()) {
				Vessel item{};
				item.key = row[0].as_string();
				item.index = number<uint32>(row[1]);
				if constexpr (std::is_same_v<Vessel, AccountRegVesselNum>) {
					item.value = static_cast<uint64>(number<int64_t>(row[2]));
				}
				else {
					item.value = row[2].as_string();
				}
				rows.push_back(std::move(item));
			}
			return true;
		})) {
		return {};
	}
	return rows;
}

template <class T>
void replaceRegistry(BoostMySqlConnection& connection,
					 const std::string& table,
					 uint32 id,
					 std::string_view key,
					 uint32 index,
					 T value) {
	connection.run([&](Native& db) {
		mysql::results result;
		db.execute(mysql::with_params("REPLACE INTO {:i} (account_id,`key`,`index`,`value`) VALUES ({},{},{},{})",
									  table,
									  id,
									  key,
									  index,
									  value),
				   result);
		return true;
	});
}
} // namespace
std::vector<AccountRegVesselNum> AccountDbBoostMySql::loadGlobalAccRegNum(uint32 id) {
	return loadRegistry<AccountRegVesselNum>(*connection_, config_.global_acc_reg_num_table, id);
}

std::vector<AccountRegVesselStr> AccountDbBoostMySql::loadGlobalAccRegStr(uint32 id) {
	return loadRegistry<AccountRegVesselStr>(*connection_, config_.global_acc_reg_str_table, id);
}

void AccountDbBoostMySql::saveGlobalAccRegNum(uint32 id, std::string_view key, uint32 index, uint64 value) {
	if (!value) {
		return deleteGlobalAccRegNum(id, key, index);
	}
	replaceRegistry(*connection_, config_.global_acc_reg_num_table, id, key, index, static_cast<int64_t>(value));
}

void AccountDbBoostMySql::saveGlobalAccRegStr(uint32 id, std::string_view key, uint32 index, std::string_view value) {
	if (value.empty()) {
		return deleteGlobalAccRegStr(id, key, index);
	}
	replaceRegistry(*connection_, config_.global_acc_reg_str_table, id, key, index, value);
}

void AccountDbBoostMySql::deleteRegistry(const std::string& table, uint32 id, std::string_view key, uint32 index) {
	connection_->run([&](Native& db) {
		mysql::results result;
		db.execute(mysql::with_params(
					   "DELETE FROM {:i} WHERE account_id={} AND `key`={} AND `index`={}", table, id, key, index),
				   result);
		return true;
	});
}

void AccountDbBoostMySql::deleteGlobalAccRegNum(uint32 id, std::string_view key, uint32 index) {
	deleteRegistry(config_.global_acc_reg_num_table, id, key, index);
}

void AccountDbBoostMySql::deleteGlobalAccRegStr(uint32 id, std::string_view key, uint32 index) {
	deleteRegistry(config_.global_acc_reg_str_table, id, key, index);
}

bool AccountDbBoostMySql::setTokenEnabled(uint32 id, bool enabled) {
	return connection_->run([&](Native& db) {
		mysql::results result;
		db.execute(mysql::with_params("UPDATE {:i} SET web_auth_token_enabled={} WHERE account_id={}",
									  config_.account_table,
									  int(enabled),
									  id),
				   result);
		return true;
	});
}

bool AccountDbBoostMySql::enableWebToken(uint32 id) {
	return setTokenEnabled(id, true);
}

bool AccountDbBoostMySql::disableWebToken(uint32 id) {
	return setTokenEnabled(id, false);
}

bool AccountDbBoostMySql::removeAllWebTokens() {
	return connection_->run([&](Native& db) {
		mysql::results result;
		db.execute(
			mysql::with_params("UPDATE {:i} SET web_auth_token=NULL,web_auth_token_enabled=0", config_.account_table),
			result);
		return true;
	});
}

bool AccountDbBoostMySql::refreshWebToken(MmoAccount& account) {
	return connection_->run([&](Native& db) {
		mysql::results result;
		for (int retry = 0;; ++retry) {
			try {
				db.execute(mysql::with_params("UPDATE {:i} SET "
											  "web_auth_token=LEFT(SHA2(CONCAT(UUID(),RAND()),256),{}),web_auth_token_"
											  "enabled=1 WHERE account_id={}",
											  config_.account_table,
											  WEB_AUTH_TOKEN_LENGTH - 1,
											  account.account_id),
						   result);
				break;
			} catch (const boost::system::system_error& error) {
				if (error.code() != mysql::common_server_errc::er_dup_entry || retry >= 20) {
					throw;
				}
			}
		}
		db.execute(
			mysql::with_params(
				"SELECT web_auth_token FROM {:i} WHERE account_id={}", config_.account_table, account.account_id),
			result);
		if (result.rows().empty() || result.rows()[0][0].is_null()) {
			return false;
		}
		copyField(account.web_auth_token, result.rows()[0][0]);
		return true;
	});
}
