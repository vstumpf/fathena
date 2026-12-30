#include "BoostMySqlConnection.hpp"

#include <algorithm>
#include <cctype>

#include <boost/mysql/is_fatal_error.hpp>
#include <boost/mysql/src.hpp>

#include <common/showmsg.hpp>

namespace mysql = boost::mysql;
BoostMySqlConnection::BoostMySqlConnection(const BoostMySqlOptions& options) {
	params_.username = options.username;
	params_.password = options.password;
	params_.database = options.database;
	if (options.socket.empty()) {
		params_.server_address.emplace_host_and_port(options.host, options.port);
	}
	else {
		params_.server_address.emplace_unix_path(options.socket);
	}
	auto encoding = options.encoding;
	std::transform(encoding.begin(), encoding.end(), encoding.begin(), [](unsigned char c) {
		return static_cast<char>(std::tolower(c));
	});
	validEncoding_ = encoding.empty() || encoding == "utf8mb4" || encoding == "utf8" || encoding == "ascii";
	if (encoding == "ascii") {
		params_.connection_collation = 11;
	}
	if (!validEncoding_) {
		ShowError("Unsupported Boost.MySQL encoding. Use utf8mb4, utf8 or ascii.\n");
	}
}

BoostMySqlConnection::~BoostMySqlConnection() {
	mysql::error_code ec;
	mysql::diagnostics diag;
	connection_.close(ec, diag);
}

bool BoostMySqlConnection::run(const std::function<bool(Native&)>& operation) {
	if (!validEncoding_) {
		return false;
	}
	try {
		if (connected_ && Clock::now() - lastUse_ > std::chrono::seconds(30)) {
			mysql::error_code ec;
			mysql::diagnostics diag;
			connection_.ping(ec, diag);
			connected_ = !ec;
		}
		if (!connected_) {
			connection_.connect(params_);
			connected_ = true;
			++generation_;
		}
		lastUse_ = Clock::now();
		return operation(connection_);
	} catch (const boost::system::system_error& error) {
		if (mysql::is_fatal_error(error.code())) {
			connected_ = false;
		}
		ShowError("Boost.MySQL operation failed (%s %d).\n", error.code().category().name(), error.code().value());
	} catch (const std::exception&) {
		connected_ = false;
		ShowError("Boost.MySQL operation failed while processing data.\n");
	}
	return false;
}
