#pragma once

#include <memory>
#include <string>
class BoostMySqlConnection;

#include "ElementalDb.hpp"

class ElementalDbBoostMySql final : public ElementalDb {
public:
	ElementalDbBoostMySql(BoostMySqlConnection& connection, std::string table);

	bool create(s_elemental& elemental) override;
	bool update(const s_elemental& elemental) override;
	bool fetch(int32 elementalId, uint32 charId, s_elemental& elemental) override;
	bool remove(int32 elementalId) override;

private:
	BoostMySqlConnection& connection_;
	std::string table_;
};
