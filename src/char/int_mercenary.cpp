// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "int_mercenary.hpp"

#include <cstring>
#include <memory>

#include <common/SqlHandle.hpp>
#include <common/mmo.hpp>
#include <common/showmsg.hpp>
#include <common/socket.hpp>

#include "char.hpp"
#include "inter.hpp"
#include "CharacterDatabases.hpp"
#include "mercenarydb/MercenaryDbFactory.hpp"

static std::unique_ptr<MercenaryDb> mercenaryDb;

bool mercenary_owner_fromsql(uint32 char_id, struct mmo_charstatus *status)
{
	MercenaryOwner owner;
	if (!mercenaryDb->fetchOwner(char_id, owner))
		return false;

	status->mer_id = owner.mercenaryId;
	status->arch_calls = owner.archCalls;
	status->arch_faith = owner.archFaith;
	status->spear_calls = owner.spearCalls;
	status->spear_faith = owner.spearFaith;
	status->sword_calls = owner.swordCalls;
	status->sword_faith = owner.swordFaith;
	return true;
}

bool mercenary_owner_tosql(uint32 char_id, struct mmo_charstatus *status)
{
	return mercenaryDb->saveOwner(char_id, {status->mer_id, status->arch_calls, status->arch_faith,
		status->spear_calls, status->spear_faith, status->sword_calls, status->sword_faith});
}

bool mercenary_owner_delete(uint32 char_id)
{
	return mercenaryDb->removeAll(char_id);
}

bool mapif_mercenary_save(struct s_mercenary* merc)
{
	return merc->mercenary_id == 0 ? mercenaryDb->create(*merc) : mercenaryDb->update(*merc);
}

bool mapif_mercenary_load(int32 merc_id, uint32 char_id, struct s_mercenary *merc)
{
	if (!mercenaryDb->fetch(merc_id, char_id, *merc))
		return false;

	if( charserv_config.save_log )
		ShowInfo("Mercenary loaded (ID: %d / Class: %d / CID: %d).\n", merc->mercenary_id, merc->class_, merc->char_id);

	return true;
}

bool mapif_mercenary_delete(int32 merc_id)
{
	return mercenaryDb->remove(merc_id);
}

void mapif_mercenary_send(int32 fd, struct s_mercenary *merc, unsigned char flag)
{
	int32 size = sizeof(struct s_mercenary) + 5;

	WFIFOHEAD(fd,size);
	WFIFOW(fd,0) = 0x3870;
	WFIFOW(fd,2) = size;
	WFIFOB(fd,4) = flag;
	memcpy(WFIFOP(fd,5),merc,sizeof(struct s_mercenary));
	WFIFOSET(fd,size);
}

void mapif_parse_mercenary_create(int32 fd, struct s_mercenary* merc)
{
	bool result = mapif_mercenary_save(merc);
	mapif_mercenary_send(fd, merc, result);
}

void mapif_parse_mercenary_load(int32 fd, int32 merc_id, uint32 char_id)
{
	struct s_mercenary merc;
	bool result = mapif_mercenary_load(merc_id, char_id, &merc);
	mapif_mercenary_send(fd, &merc, result);
}

void mapif_mercenary_deleted(int32 fd, unsigned char flag)
{
	WFIFOHEAD(fd,3);
	WFIFOW(fd,0) = 0x3871;
	WFIFOB(fd,2) = flag;
	WFIFOSET(fd,3);
}

void mapif_parse_mercenary_delete(int32 fd, int32 merc_id)
{
	bool result = mapif_mercenary_delete(merc_id);
	mapif_mercenary_deleted(fd, result);
}

void mapif_mercenary_saved(int32 fd, unsigned char flag)
{
	WFIFOHEAD(fd,3);
	WFIFOW(fd,0) = 0x3872;
	WFIFOB(fd,2) = flag;
	WFIFOSET(fd,3);
}

void mapif_parse_mercenary_save(int32 fd, struct s_mercenary* merc)
{
	bool result = mapif_mercenary_save(merc);
	mapif_mercenary_saved(fd, result);
}

int32 inter_mercenary_sql_init(void)
{
	mercenaryDb = makeMercenaryDb(
		characterDatabases.mercenary,
		characterDatabases.mercenary == DatabaseBackend::Sql ? std::make_unique<SqlHandle>(*sql_handle) : nullptr,
		characterDatabases.connection,
		schema_config.mercenary_db,
		schema_config.mercenary_owner_db,
		schema_config.skillcooldown_mercenary_db);
	return 0;
}
void inter_mercenary_sql_final(void)
{
	mercenaryDb.reset();
}

/*==========================================
 * Inter Packets
 *------------------------------------------*/
int32 inter_mercenary_parse_frommap(int32 fd)
{
	uint16 cmd = RFIFOW(fd,0);

	switch( cmd )
	{
		case 0x3070: mapif_parse_mercenary_create(fd, (struct s_mercenary*)RFIFOP(fd,4)); break;
		case 0x3071: mapif_parse_mercenary_load(fd, (int32)RFIFOL(fd,2), (int32)RFIFOL(fd,6)); break;
		case 0x3072: mapif_parse_mercenary_delete(fd, (int32)RFIFOL(fd,2)); break;
		case 0x3073: mapif_parse_mercenary_save(fd, (struct s_mercenary*)RFIFOP(fd,4)); break;
		default:
			return 0;
	}
	return 1;
}
