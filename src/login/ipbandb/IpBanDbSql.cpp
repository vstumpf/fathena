#include "IpBanDbSql.hpp"

#include <common/showmsg.hpp>
#include <common/sql.hpp>

#include "IpBanPatterns.hpp"

IpBanDbSql::IpBanDbSql(std::unique_ptr<ISqlHandle> sql, const IpBanDbConfig& config)
	: sql_(std::move(sql)), config_(config) {
}

bool IpBanDbSql::init() {
	if (!sql_) {
		return false;
	}
	if (sql_->connect(config_.db_username.c_str(),
					  config_.db_password.c_str(),
					  config_.db_hostname.c_str(),
					  config_.db_port,
					  config_.db_database.c_str()) != SQL_SUCCESS) {
		SqlHandleShowDebug(sql_);
		sql_.reset();
		return false;
	}
	if (!config_.codepage.empty() && sql_->setEncoding(config_.codepage.c_str()) == SQL_ERROR) {
		ShowWarning("Couldn't set IP ban database encoding.\n");
		SqlHandleShowDebug(sql_);
	}
	return true;
}

bool IpBanDbSql::fetch(uint32 ip) {
	if (!sql_) {
		return true;
	}
	IpBanPatterns p(ip);
	char* data = nullptr;
	size_t length = 0;
	bool ok = sql_->query(
				  "SELECT COUNT(*) FROM `%s` WHERE `rtime` > NOW() AND (`list` = '%s' OR `list` = '%s' OR `list` = "
				  "'%s' OR `list` = '%s')",
				  config_.ipban_table.c_str(),
				  p.first.c_str(),
				  p.second.c_str(),
				  p.third.c_str(),
				  p.exact.c_str()) == SQL_SUCCESS &&
			  sql_->nextRow() == SQL_SUCCESS && sql_->getData(0, &data, &length) == SQL_SUCCESS;
	if (!ok) {
		SqlHandleShowDebug(sql_);
	}
	// Only a valid zero count permits access.
	bool allowed = ok && data && length == 1 && data[0] == '0';
	sql_->freeResult();
	return !allowed;
}

bool IpBanDbSql::create(uint32 ip, int32 durationMinutes, std::string_view reason) {
	if (!sql_) {
		return false;
	}
	if (sql_->query("INSERT INTO `%s`(`list`, `btime`, `rtime`, `reason`) VALUES ('%s', NOW(), NOW() + INTERVAL %d "
					"MINUTE, '%s')",
					config_.ipban_table.c_str(),
					IpBanPatterns(ip).third.c_str(),
					durationMinutes,
					sql_->escapeString(reason).c_str()) != SQL_SUCCESS) {
		SqlHandleShowDebug(sql_);
		return false;
	}
	return true;
}
bool IpBanDbSql::cleanup() {
	if (!sql_) {
		return false;
	}
	if (sql_->query("DELETE FROM `%s` WHERE `rtime` <= NOW()", config_.ipban_table.c_str()) != SQL_SUCCESS) {
		SqlHandleShowDebug(sql_);
		return false;
	}
	return true;
}
