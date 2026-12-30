#include "AccountDbSql.hpp"

#include <algorithm>
#include <charconv>
#include <memory>
#include <string>

#include <config/core.hpp>

#include <common/cbasetypes.hpp>
#include <common/mmo.hpp>
#include <common/showmsg.hpp>
#include <common/ISqlHandle.hpp>
#include <common/SqlStatement.hpp>
#include <common/strlib.hpp>

#include "AccountDb.hpp"
#include "MmoAccount.hpp"

AccountDbSql::AccountDbSql(std::unique_ptr<ISqlHandle> sql, AccountDbConfig config)
 : accounts_(std::move(sql)), config_(std::move(config)) {}

AccountDbSql::~AccountDbSql() {
	if (!initialized_) {
		return;
	}
	if (SQL_ERROR == accounts_->query("UPDATE `%s` SET `web_auth_token` = NULL", config_.account_table.c_str())) {
		SqlHandleShowDebug(accounts_);
	}

	accounts_.reset();
}

bool AccountDbSql::init() {
	if (!accounts_ || initialized_) return initialized_;

	if (SQL_ERROR == accounts_->connect(config_.db_username.c_str(), config_.db_password.c_str(), config_.db_hostname.c_str(), config_.db_port, config_.db_database.c_str())) {
		ShowError("Account database connection failed.\n");
		SqlHandleShowDebug(accounts_);
		accounts_.reset();
		return false;
	}

	if (config_.codepage.empty() == false && SQL_ERROR == accounts_->setEncoding(config_.codepage.c_str())) {
		ShowWarning("Couldn't set encoding to %s\n", config_.codepage.c_str());
		SqlHandleShowDebug(accounts_);
	}

	initialized_ = removeAllWebTokens();
	return initialized_;
}

bool AccountDbSql::create(MmoAccount& acc) {
	uint32 account_id;
	if (acc.account_id != -1) {
		account_id = acc.account_id;
	}
	else {
		// TODO: We should let the INSERT create a new account_id instead of doing it manually.
		// possible race condition
		if (SQL_SUCCESS != accounts_->query("SELECT MAX(`account_id`)+1 FROM `%s`", config_.account_table.c_str())) {
			SqlHandleShowDebug(accounts_);
			return false;
		}
		if (SQL_SUCCESS != accounts_->nextRow()) {
			SqlHandleShowDebug(accounts_);
			accounts_->freeResult();
			return false;
		}

		char* data;
		size_t len;
		accounts_->getData(0, &data, &len);
		account_id = (data != nullptr) ? atoi(data) : 0;
		accounts_->freeResult();
		account_id = std::max<uint32>(START_ACCOUNT_NUM, account_id);
	}

	if (account_id == 0 || account_id > END_ACCOUNT_NUM) {
		return false;
	}

	acc.account_id = account_id;
	return save(acc, true /* is_new */);
}

bool AccountDbSql::remove(const uint32 account_id) {
	bool result = false;

	if (SQL_SUCCESS != accounts_->queryStr("START TRANSACTION") ||
		SQL_SUCCESS !=
			accounts_->query("DELETE FROM `%s` WHERE `account_id` = %d", config_.account_table.c_str(), account_id) ||
		SQL_SUCCESS !=
			accounts_->query(
				"DELETE FROM `%s` WHERE `account_id` = %d", config_.global_acc_reg_num_table.c_str(), account_id) ||
		SQL_SUCCESS !=
			accounts_->query(
				"DELETE FROM `%s` WHERE `account_id` = %d", config_.global_acc_reg_str_table.c_str(), account_id)) {
		SqlHandleShowDebug(accounts_);
	}
	else {
		result = true;
	}

	result &= (SQL_SUCCESS == accounts_->queryStr((result == true) ? "COMMIT" : "ROLLBACK"));

	return result;
}

bool AccountDbSql::enableWebToken(const uint32 account_id) {
	if (SQL_ERROR == accounts_->query("UPDATE `%s` SET `web_auth_token_enabled` = "
							   "'1' WHERE `account_id` = %d",
							   config_.account_table.c_str(),
							   account_id)) {
		SqlHandleShowDebug(accounts_);
		return false;
	}
	return true;
}

bool AccountDbSql::disableWebToken(const uint32 account_id) {
	if (SQL_ERROR == accounts_->query("UPDATE `%s` SET `web_auth_token_enabled` = "
							   "'0' WHERE `account_id` = %d",
							   config_.account_table.c_str(),
							   account_id)) {
		SqlHandleShowDebug(accounts_);
		return false;
	}
	return true;
}

bool AccountDbSql::removeAllWebTokens() {
	if (SQL_ERROR == accounts_->query("UPDATE `%s` SET `web_auth_token` = NULL, "
							   "`web_auth_token_enabled` = '0'",
							   config_.account_table.c_str())) {
		SqlHandleShowDebug(accounts_);
		return false;
	}
	return true;
}

bool AccountDbSql::refreshWebToken(MmoAccount& acc) {
	static bool initialized = false;
	static const char* query;

	if (SQL_SUCCESS == accounts_->query("SELECT SHA2( 'test', 256 )")) {
		query =
			"UPDATE `%s` SET `web_auth_token` = LEFT( "
			"SHA2( CONCAT( UUID(), RAND() ), 256 ), %d ), "
			"`web_auth_token_enabled` = '1' WHERE "
			"`account_id` = '%d'";
		initialized = true;
	}
	else if (SQL_SUCCESS == accounts_->query("SELECT MD5( 'test' )")) {
		query =
			"UPDATE `%s` SET `web_auth_token` = LEFT( MD5( "
			"CONCAT( UUID(), RAND() ) ), %d ), "
			"`web_auth_token_enabled` = '1' WHERE "
			"`account_id` = '%d'";
		initialized = true;
	}
	else {
		ShowWarning("Your MySQL does not support SHA2 and MD5 - no hashing will be used for login token creation.\n");
		ShowWarning("If you are using an old version of MySQL consider upgrading to a newer release.\n");
		query =
			"UPDATE `%s` SET `web_auth_token` = LEFT( CONCAT( "
			"UUID(), RAND() ), %d ), `web_auth_token_enabled` = "
			"'1' WHERE `account_id` = '%d'";
		initialized = true;
	}

	const int32 MAX_RETRIES = 20;
	int32 i = 0;

	// Retry it for a maximum number of retries
	do {
		if (SQL_SUCCESS == accounts_->query(query, config_.account_table.c_str(), WEB_AUTH_TOKEN_LENGTH - 1, acc.account_id)) {
			char* data;
			if (SQL_SUCCESS != accounts_->query("SELECT `web_auth_token` FROM `%s` WHERE `account_id` = %d",
										 config_.account_table.c_str(),
										 acc.account_id) ||
				SQL_SUCCESS != accounts_->nextRow() || SQL_SUCCESS != accounts_->getData(0, &data, nullptr)) {
				break;
			}
			safestrncpy(acc.web_auth_token, data, sizeof(acc.web_auth_token));
			return true;
		}
		if (i == MAX_RETRIES || accounts_->getError() != 1062) break;
		++i;
	} while (true);

	if (i == MAX_RETRIES) {
		ShowError("Failed to generate a unique web_auth_token with %d retries...\n", i);
	}
	else {
		SqlHandleShowDebug(accounts_);
	}

	return false;
}

bool AccountDbSql::save(const MmoAccount& acc) {
	return save(acc, false);
}

bool AccountDbSql::loadFromAccountId(MmoAccount& acc, const uint32 account_id) {
	return load(acc, account_id);
}

bool AccountDbSql::loadFromUsername(MmoAccount& acc, const char* userid) {
	if (SQL_SUCCESS != accounts_->query("SELECT `account_id` FROM `%s` WHERE `userid` = %s '%s'",
								 config_.account_table.c_str(),
								 config_.case_sensitive ? "BINARY" : "",
								 accounts_->escapeString(userid).c_str())) {
		SqlHandleShowDebug(accounts_);
		return false;
	}
	if (accounts_->numRows() > 1) {
		ShowError("account_db_sql_load_str: multiple accounts found when retrieving data for account '%s'!\n", userid);
		accounts_->freeResult();
		return false;
	}
	if (SQL_SUCCESS != accounts_->nextRow()) {
		accounts_->freeResult();
		return false;
	}
	char* data;
	accounts_->getData(0, &data, nullptr);
	return load(acc, atoi(data));
}

std::vector<AccountRegVesselStr> AccountDbSql::loadGlobalAccRegStr(uint32 account_id) {
	if (SQL_SUCCESS != accounts_->query("SELECT `key`, `index`, `value` FROM `%s` WHERE `account_id` = %d",
								 config_.global_acc_reg_str_table.c_str(),
								 account_id)) {
		SqlHandleShowDebug(accounts_);
		return {};
	}

	std::vector<AccountRegVesselStr> regs;

	while (SQL_SUCCESS == accounts_->nextRow()) {
		AccountRegVesselStr reg;
		char* data;

		accounts_->getData(0, &data, nullptr);
		reg.key = data;
		accounts_->getData(1, &data, nullptr);
		reg.index = std::strtoul(data, nullptr, 10);
		accounts_->getData(2, &data, nullptr);
		reg.value = data;
		regs.push_back(reg);
	}
	accounts_->freeResult();
	return regs;
}

std::vector<AccountRegVesselNum> AccountDbSql::loadGlobalAccRegNum(uint32 account_id) {
	if (SQL_SUCCESS != accounts_->query("SELECT `key`, `index`, `value` FROM `%s` WHERE `account_id` = %d",
								 config_.global_acc_reg_num_table.c_str(),
								 account_id)) {
		SqlHandleShowDebug(accounts_);
		return {};
	}

	std::vector<AccountRegVesselNum> regs;

	while (SQL_SUCCESS == accounts_->nextRow()) {
		AccountRegVesselNum reg;
		char* data;

		accounts_->getData(0, &data, nullptr);
		reg.key = data;
		accounts_->getData(1, &data, nullptr);
		reg.index = std::strtoul(data, nullptr, 10);
		accounts_->getData(2, &data, nullptr);
		reg.value = static_cast<uint64>(std::strtoll(data, nullptr, 10));
		regs.push_back(reg);
	}

	accounts_->freeResult();
	return regs;
}

void AccountDbSql::saveGlobalAccRegNum(uint32 account_id, std::string_view key, uint32 index, uint64 value) {
	std::string esc_key = accounts_->escapeString(key);

	if (value) {
		if (SQL_ERROR == accounts_->query("REPLACE INTO `%s` (`account_id`, `key`, `index`, "
								   "`value`) VALUES (%" PRIu32 ", '%s', %" PRIu32 ", %" PRId64 ")",
								   config_.global_acc_reg_num_table.c_str(),
								   account_id,
								   esc_key.c_str(),
								   index,
								   static_cast<int64_t>(value))) {
			SqlHandleShowDebug(accounts_);
		}
	}
	else {
		if (SQL_ERROR == accounts_->query("DELETE FROM `%s` WHERE `account_id` = %"  PRIu32 " "
								   "AND `key` = '%s' AND `index` = %" PRIu32 " LIMIT 1",
								   config_.global_acc_reg_num_table.c_str(),
								   account_id,
								   esc_key.c_str(),
								   index)) {
			SqlHandleShowDebug(accounts_);
		}
	}
}

void AccountDbSql::saveGlobalAccRegStr(uint32 account_id, std::string_view key, uint32 index, std::string_view value) {
	std::string esc_key = accounts_->escapeString(key);

	if (value.empty()) {
		if (SQL_ERROR == accounts_->query("DELETE FROM `%s` WHERE `account_id` = %" PRIu32 " "
								   "AND `key` = '%s' AND `index` = %" PRIu32 " LIMIT 1",
								   config_.global_acc_reg_str_table.c_str(),
								   account_id,
								   esc_key.c_str(),
								   index)) {
			SqlHandleShowDebug(accounts_);
		}
	}
	else {
		std::string esc_value = accounts_->escapeString(value);
		if (SQL_ERROR == accounts_->query("REPLACE INTO `%s` (`account_id`, `key`, `index`, "
								   "`value`) VALUES (%" PRIu32 ", '%s', %" PRIu32 ", '%s')",
								   config_.global_acc_reg_str_table.c_str(),
								   account_id,
								   esc_key.c_str(),
								   index,
								   esc_value.c_str())) {
			SqlHandleShowDebug(accounts_);
		}
	}
}

void AccountDbSql::deleteGlobalAccRegNum(uint32 account_id, std::string_view key, uint32 index) {
	std::string esc_key = accounts_->escapeString(key);

	if (SQL_ERROR == accounts_->query("DELETE FROM `%s` WHERE `account_id` = %" PRIu32 " AND "
							   "`key` = '%s' AND `index` = %" PRIu32 " LIMIT 1",
							   config_.global_acc_reg_num_table.c_str(),
							   account_id,
							   esc_key.c_str(),
							   index)) {
		SqlHandleShowDebug(accounts_);
	}
}

void AccountDbSql::deleteGlobalAccRegStr(uint32 account_id, std::string_view key, uint32 index) {
	std::string esc_key = accounts_->escapeString(key);

	if (SQL_ERROR == accounts_->query("DELETE FROM `%s` WHERE `account_id` = %" PRIu32 " AND "
							   "`key` = '%s' AND `index` = %" PRIu32 " LIMIT 1",
							   config_.global_acc_reg_str_table.c_str(),
							   account_id,
							   esc_key.c_str(),
							   index)) {
		SqlHandleShowDebug(accounts_);
	}
}

bool AccountDbSql::load(MmoAccount& acc, uint32 account_id) {
	if (SQL_ERROR == accounts_->query(
#ifdef VIP_ENABLE
							   "SELECT "
							   "`account_id`,`userid`,`user_pass`,`sex`,`email`,`group_id`,`state`"
							   ",`unban_time`,`expiration_time`,`logincount`,`lastlogin`,`last_ip`"
							   ",`birthdate`,`character_slots`,`pincode`, `pincode_change`, "
							   "`vip_time`, `old_group` FROM `%s` WHERE `account_id` = %" PRIu32,
#else
							   "SELECT "
							   "`account_id`,`userid`,`user_pass`,`sex`,`email`,`group_id`,`state`"
							   ",`unban_time`,`expiration_time`,`logincount`,`lastlogin`,`last_ip`"
							   ",`birthdate`,`character_slots`,`pincode`, `pincode_change` FROM "
							   "`%s` WHERE `account_id` = %" PRIu32,
#endif
							   config_.account_table.c_str(),
							   account_id)) {
		SqlHandleShowDebug(accounts_);
		return false;
	}

	if (SQL_SUCCESS != accounts_->nextRow()) {
		accounts_->freeResult();
		return false;
	}

	char* data;
	accounts_->getData(0, &data, nullptr);
	acc.account_id = atoi(data);
	accounts_->getData(1, &data, nullptr);
	safestrncpy(acc.userid, data, sizeof(acc.userid));
	accounts_->getData(2, &data, nullptr);
	safestrncpy(acc.pass, data, sizeof(acc.pass));
	accounts_->getData(3, &data, nullptr);
	acc.sex = data[0];
	accounts_->getData(4, &data, nullptr);
	safestrncpy(acc.email, data, sizeof(acc.email));
	accounts_->getData(5, &data, nullptr);
	acc.group_id = strtoul(data, nullptr, 10);
	accounts_->getData(6, &data, nullptr);
	acc.state = strtoul(data, nullptr, 10);
	accounts_->getData(7, &data, nullptr);
	acc.unban_time = strtoull(data, nullptr, 10);
	accounts_->getData(8, &data, nullptr);
	acc.expiration_time = strtoull(data, nullptr, 10);
	accounts_->getData(9, &data, nullptr);
	acc.logincount = strtoul(data, nullptr, 10);
	accounts_->getData(10, &data, nullptr);
	safestrncpy(acc.lastlogin, data ? data : "", sizeof(acc.lastlogin));
	accounts_->getData(11, &data, nullptr);
	safestrncpy(acc.last_ip, data, sizeof(acc.last_ip));
	accounts_->getData(12, &data, nullptr);
	safestrncpy(acc.birthdate, data ? data : "", sizeof(acc.birthdate));
	accounts_->getData(13, &data, nullptr);
	acc.char_slots = atoi(data);
	accounts_->getData(14, &data, nullptr);
	safestrncpy(acc.pincode, data, sizeof(acc.pincode));
	accounts_->getData(15, &data, nullptr);
	acc.pincode_change = strtoull(data, nullptr, 10);
#ifdef VIP_ENABLE
	accounts_->getData(16, &data, nullptr);
	acc.vip_time = strtoull(data, nullptr, 10);
	accounts_->getData(17, &data, nullptr);
	acc.old_group = atoi(data);
#endif
	accounts_->freeResult();
	acc.web_auth_token[0] = '\0';

	return true;
}

bool AccountDbSql::save(const MmoAccount& acc, bool is_new) {
	auto stmt = accounts_->createStatement();

	if (is_new) {
		if (SQL_SUCCESS != stmt->prepare(
#ifdef VIP_ENABLE
							   "INSERT INTO `%s` (`account_id`, `userid`, `user_pass`, `sex`, `email`, `group_id`, "
							   "`state`, `unban_time`, `expiration_time`, `logincount`, `lastlogin`, `last_ip`, "
							   "`birthdate`, `character_slots`, `pincode`, `pincode_change`, `vip_time`, `old_group`) "
							   "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
#else
							   "INSERT INTO `%s` (`account_id`, `userid`, `user_pass`, `sex`, `email`, `group_id`, "
							   "`state`, `unban_time`, `expiration_time`, `logincount`, `lastlogin`, `last_ip`, "
							   "`birthdate`, `character_slots`, `pincode`, `pincode_change`) VALUES (?, ?, ?, ?, ?, ?, "
							   "?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
#endif
							   config_.account_table.c_str()) ||
			SQL_SUCCESS != stmt->bindParam(0, SQLDT_INT32, (void*)&acc.account_id, sizeof(acc.account_id)) ||
			SQL_SUCCESS != stmt->bindParam(1, SQLDT_STRING, (void*)acc.userid, strlen(acc.userid)) ||
			SQL_SUCCESS != stmt->bindParam(2, SQLDT_STRING, (void*)acc.pass, strlen(acc.pass)) ||
			SQL_SUCCESS != stmt->bindParam(3, SQLDT_ENUM, (void*)&acc.sex, sizeof(acc.sex)) ||
			SQL_SUCCESS != stmt->bindParam(4, SQLDT_STRING, (void*)&acc.email, strlen(acc.email)) ||
			SQL_SUCCESS != stmt->bindParam(5, SQLDT_INT32, (void*)&acc.group_id, sizeof(acc.group_id)) ||
			SQL_SUCCESS != stmt->bindParam(6, SQLDT_UINT32, (void*)&acc.state, sizeof(acc.state)) ||
			SQL_SUCCESS != stmt->bindParam(7, SQLDT_LONG, (void*)&acc.unban_time, sizeof(acc.unban_time)) ||
			SQL_SUCCESS != stmt->bindParam(8, SQLDT_LONG, (void*)&acc.expiration_time, sizeof(acc.expiration_time)) ||
			SQL_SUCCESS != stmt->bindParam(9, SQLDT_UINT32, (void*)&acc.logincount, sizeof(acc.logincount)) ||
			SQL_SUCCESS !=
				stmt->bindParam(
					10, acc.lastlogin[0] ? SQLDT_STRING : SQLDT_NULL, (void*)acc.lastlogin, strlen(acc.lastlogin)) ||
			SQL_SUCCESS != stmt->bindParam(11, SQLDT_STRING, (void*)acc.last_ip, strlen(acc.last_ip)) ||
			SQL_SUCCESS !=
				stmt->bindParam(
					12, acc.birthdate[0] ? SQLDT_STRING : SQLDT_NULL, (void*)acc.birthdate, strlen(acc.birthdate)) ||
			SQL_SUCCESS != stmt->bindParam(13, SQLDT_UCHAR, (void*)&acc.char_slots, sizeof(acc.char_slots)) ||
			SQL_SUCCESS != stmt->bindParam(14, SQLDT_STRING, (void*)acc.pincode, strlen(acc.pincode)) ||
			SQL_SUCCESS != stmt->bindParam(15, SQLDT_LONG, (void*)&acc.pincode_change, sizeof(acc.pincode_change))
#ifdef VIP_ENABLE

			|| SQL_SUCCESS != stmt->bindParam(16, SQLDT_LONG, (void*)&acc.vip_time, sizeof(acc.vip_time)) ||
			SQL_SUCCESS != stmt->bindParam(17, SQLDT_INT32, (void*)&acc.old_group, sizeof(acc.old_group))
#endif
			|| SQL_SUCCESS != stmt->execute()) {
			SqlStatementShowDebug(stmt);
			return false;
		}
	}
	else {
		if (SQL_SUCCESS !=
				stmt->prepare(
#ifdef VIP_ENABLE
					"UPDATE `%s` SET "
					"`userid`=?,`user_pass`=?,`sex`=?,`email`=?,`group_id`=?,`state`=?,`unban_time`=?,"
					"`expiration_time`=?,`logincount`=?,`lastlogin`=?,`last_ip`=?,`birthdate`=?,`character_slots`=?,"
					"`pincode`=?,`pincode_change`=?,`vip_time`=?,`old_group`=? WHERE `account_id` = '%d'",
#else
					"UPDATE `%s` SET "
					"`userid`=?,`user_pass`=?,`sex`=?,`email`=?,`group_id`=?,`state`=?,`unban_time`=?,"
					"`expiration_time`=?,`logincount`=?,`lastlogin`=?,`last_ip`=?,`birthdate`=?,`character_slots`=?,"
					"`pincode`=?,`pincode_change`=? WHERE `account_id` = '%d'",
#endif
					config_.account_table.c_str(),
					acc.account_id) ||
			SQL_SUCCESS != stmt->bindParam(0, SQLDT_STRING, (void*)acc.userid, strlen(acc.userid)) ||
			SQL_SUCCESS != stmt->bindParam(1, SQLDT_STRING, (void*)acc.pass, strlen(acc.pass)) ||
			SQL_SUCCESS != stmt->bindParam(2, SQLDT_ENUM, (void*)&acc.sex, sizeof(acc.sex)) ||
			SQL_SUCCESS != stmt->bindParam(3, SQLDT_STRING, (void*)acc.email, strlen(acc.email)) ||
			SQL_SUCCESS != stmt->bindParam(4, SQLDT_INT32, (void*)&acc.group_id, sizeof(acc.group_id)) ||
			SQL_SUCCESS != stmt->bindParam(5, SQLDT_UINT32, (void*)&acc.state, sizeof(acc.state)) ||
			SQL_SUCCESS != stmt->bindParam(6, SQLDT_LONG, (void*)&acc.unban_time, sizeof(acc.unban_time)) ||
			SQL_SUCCESS != stmt->bindParam(7, SQLDT_LONG, (void*)&acc.expiration_time, sizeof(acc.expiration_time)) ||
			SQL_SUCCESS != stmt->bindParam(8, SQLDT_UINT32, (void*)&acc.logincount, sizeof(acc.logincount)) ||
			SQL_SUCCESS !=
				stmt->bindParam(
					9, acc.lastlogin[0] ? SQLDT_STRING : SQLDT_NULL, (void*)&acc.lastlogin, strlen(acc.lastlogin)) ||
			SQL_SUCCESS != stmt->bindParam(10, SQLDT_STRING, (void*)&acc.last_ip, strlen(acc.last_ip)) ||
			SQL_SUCCESS !=
				stmt->bindParam(
					11, acc.birthdate[0] ? SQLDT_STRING : SQLDT_NULL, (void*)&acc.birthdate, strlen(acc.birthdate)) ||
			SQL_SUCCESS != stmt->bindParam(12, SQLDT_UCHAR, (void*)&acc.char_slots, sizeof(acc.char_slots)) ||
			SQL_SUCCESS != stmt->bindParam(13, SQLDT_STRING, (void*)&acc.pincode, strlen(acc.pincode)) ||
			SQL_SUCCESS != stmt->bindParam(14, SQLDT_LONG, (void*)&acc.pincode_change, sizeof(acc.pincode_change))
#ifdef VIP_ENABLE
			|| SQL_SUCCESS != stmt->bindParam(15, SQLDT_LONG, (void*)&acc.vip_time, sizeof(acc.vip_time)) ||
			SQL_SUCCESS != stmt->bindParam(16, SQLDT_INT32, (void*)&acc.old_group, sizeof(acc.old_group))
#endif
			|| SQL_SUCCESS != stmt->execute()) {
			SqlStatementShowDebug(stmt);
			return false;
		}
	}

	return true;
}
