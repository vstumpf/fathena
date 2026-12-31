#pragma once
#include <chrono>
#include <functional>
#include <string>

#include <boost/asio/io_context.hpp>
#include <boost/mysql/any_connection.hpp>

struct BoostMySqlOptions {
	std::string host, username, password, database, socket, encoding;
	std::uint16_t port;
};

class BoostMySqlConnection {
public:
	explicit BoostMySqlConnection(const BoostMySqlOptions& options);
	~BoostMySqlConnection();
	using Native = boost::mysql::any_connection;
	// Each operation runs at most once. Session-local resources expire on reconnect.
	bool run(const std::function<bool(Native&)>& operation);
	void invalidate() {
		connected_ = false;
	}
	std::size_t generation() const {
		return generation_;
	}

private:
	using Clock = std::chrono::steady_clock;
	boost::asio::io_context context_;
	Native connection_{context_};
	boost::mysql::connect_params params_;
	Clock::time_point lastUse_{};
	std::size_t generation_{};
	bool connected_{};
	bool validEncoding_{};
};
