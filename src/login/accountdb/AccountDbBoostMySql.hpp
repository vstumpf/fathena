#pragma once
#include <common/database/BoostMySqlConnection.hpp>

#include "AccountDb.hpp"
#include "AccountDbConfig.hpp"
class AccountDbBoostMySql final : public AccountDb {
public:
	~AccountDbBoostMySql();
	explicit AccountDbBoostMySql(std::unique_ptr<BoostMySqlConnection> connection, AccountDbConfig config = {});
	bool init() override;
	bool create(MmoAccount& acc) override;
	bool remove(const uint32 account_id) override;
	bool enableWebToken(const uint32 account_id) override;
	bool disableWebToken(const uint32 account_id) override;
	bool removeAllWebTokens() override;
	bool save(const MmoAccount& acc) override;
	bool loadFromAccountId(MmoAccount& acc, const uint32 account_id) override;
	bool loadFromUsername(MmoAccount& acc, const char* userid) override;
	bool refreshWebToken(MmoAccount& acc) override;
	std::vector<AccountRegVesselNum> loadGlobalAccRegNum(uint32 account_id) override;
	std::vector<AccountRegVesselStr> loadGlobalAccRegStr(uint32 account_id) override;
	void saveGlobalAccRegNum(uint32 account_id, std::string_view key, uint32 index, uint64 value) override;
	void saveGlobalAccRegStr(uint32 account_id, std::string_view key, uint32 index, std::string_view value) override;
	void deleteGlobalAccRegNum(uint32 account_id, std::string_view key, uint32 index) override;
	void deleteGlobalAccRegStr(uint32 account_id, std::string_view key, uint32 index) override;

private:
	bool persist(const MmoAccount& account, bool insert);
	bool setTokenEnabled(uint32 id, bool enabled);
	void deleteRegistry(const std::string& table, uint32 id, std::string_view key, uint32 index);
	std::unique_ptr<BoostMySqlConnection> connection_;
	AccountDbConfig config_;
	bool initialized_{};
	std::size_t generation_{};
	boost::mysql::statement insert_, update_;
};
