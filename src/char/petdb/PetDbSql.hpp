#pragma once

#include <memory>
#include <string>

#include <common/ISqlHandle.hpp>

#include "PetDb.hpp"

class PetDbSql final : public PetDb {
public:
	PetDbSql(std::unique_ptr<ISqlHandle> sql, std::string table, std::string inventory, std::string cart);

	bool create(s_pet& pet) override;
	bool update(const s_pet& pet) override;
	bool fetch(int32 petId, s_pet& pet) override;
	bool remove(int32 petId) override;
	bool removeAll(uint32 charId) override;

private:
	std::unique_ptr<ISqlHandle> sql_;
	std::string table_;
	std::string inventory_;
	std::string cart_;
};
