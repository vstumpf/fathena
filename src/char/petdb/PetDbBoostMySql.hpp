#pragma once

#include <memory>
#include <string>
class BoostMySqlConnection;

#include "PetDb.hpp"

class PetDbBoostMySql final : public PetDb {
public:
	PetDbBoostMySql(BoostMySqlConnection& connection, std::string table, std::string inventory, std::string cart);

	bool create(s_pet& pet) override;
	bool update(const s_pet& pet) override;
	bool fetch(int32 petId, s_pet& pet) override;
	bool remove(int32 petId) override;
	bool removeAll(uint32 charId) override;

private:
	BoostMySqlConnection& connection_;
	std::string table_;
	std::string inventory_;
	std::string cart_;
};
