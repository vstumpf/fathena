#pragma once

#include <memory>
#include <string>

#include <common/ISqlHandle.hpp>

#include "ElementalDb.hpp"

class ElementalDbSql final : public ElementalDb {
public:
	ElementalDbSql(std::unique_ptr<ISqlHandle> sql, std::string table);

	bool create(s_elemental& elemental) override;
	bool update(const s_elemental& elemental) override;
	bool fetch(int32 elementalId, uint32 charId, s_elemental& elemental) override;
	bool remove(int32 elementalId) override;

private:
	std::unique_ptr<ISqlHandle> sql_;
	std::string table_;
};
