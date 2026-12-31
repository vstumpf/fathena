// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "int_elemental.hpp"

#include <memory>
#include <cstring>

#include <common/mmo.hpp>
#include <common/showmsg.hpp>
#include <common/socket.hpp>
#include <common/SqlHandle.hpp>

#include "CharacterDatabases.hpp"
#include "elementaldb/ElementalDbFactory.hpp"

#include "char.hpp"
#include "inter.hpp"

static std::unique_ptr<ElementalDb> elementalDb;

static bool mapif_elemental_save(s_elemental* ele) {
	return ele->elemental_id == 0 ? elementalDb->create(*ele) : elementalDb->update(*ele);
}

static bool mapif_elemental_load(int32 ele_id, uint32 char_id, s_elemental* ele) {
	if (!elementalDb->fetch(ele_id, char_id, *ele))
		return false;

	if( charserv_config.save_log )
		ShowInfo("Elemental loaded (ID: %d / Class: %d / CID: %d).\n", ele->elemental_id, ele->class_, ele->char_id);

	return true;
}

bool mapif_elemental_delete(int32 ele_id) {
	return elementalDb->remove(ele_id);
}

void mapif_elemental_send(int32 fd, struct s_elemental *ele, unsigned char flag) {
	int32 size = sizeof(struct s_elemental) + 5;

	WFIFOHEAD(fd,size);
	WFIFOW(fd,0) = 0x387c;
	WFIFOW(fd,2) = size;
	WFIFOB(fd,4) = flag;
	memcpy(WFIFOP(fd,5),ele,sizeof(struct s_elemental));
	WFIFOSET(fd,size);
}

void mapif_parse_elemental_create(int32 fd, struct s_elemental* ele) {
	bool result = mapif_elemental_save(ele);
	mapif_elemental_send(fd, ele, result);
}

void mapif_parse_elemental_load(int32 fd, int32 ele_id, uint32 char_id) {
	struct s_elemental ele;
	bool result = mapif_elemental_load(ele_id, char_id, &ele);
	mapif_elemental_send(fd, &ele, result);
}

void mapif_elemental_deleted(int32 fd, unsigned char flag) {
	WFIFOHEAD(fd,3);
	WFIFOW(fd,0) = 0x387d;
	WFIFOB(fd,2) = flag;
	WFIFOSET(fd,3);
}

void mapif_parse_elemental_delete(int32 fd, int32 ele_id) {
	bool result = mapif_elemental_delete(ele_id);
	mapif_elemental_deleted(fd, result);
}

void mapif_elemental_saved(int32 fd, unsigned char flag) {
	WFIFOHEAD(fd,3);
	WFIFOW(fd,0) = 0x387e;
	WFIFOB(fd,2) = flag;
	WFIFOSET(fd,3);
}

void mapif_parse_elemental_save(int32 fd, struct s_elemental* ele) {
	bool result = mapif_elemental_save(ele);
	mapif_elemental_saved(fd, result);
}

void inter_elemental_sql_init(void) {
	elementalDb = makeElementalDb(characterDatabases.elemental,
        characterDatabases.elemental == DatabaseBackend::Sql ? std::make_unique<SqlHandle>(*sql_handle) : nullptr,
        characterDatabases.connection, schema_config.elemental_db);
}
void inter_elemental_sql_final(void) {
	elementalDb.reset();
}

/*==========================================
 * Inter Packets
 *------------------------------------------*/
int32 inter_elemental_parse_frommap(int32 fd) {
	uint16 cmd = RFIFOW(fd,0);

	switch( cmd ) {
		case 0x307c: mapif_parse_elemental_create(fd, (struct s_elemental*)RFIFOP(fd,4)); break;
		case 0x307d: mapif_parse_elemental_load(fd, (int32)RFIFOL(fd,2), (int32)RFIFOL(fd,6)); break;
		case 0x307e: mapif_parse_elemental_delete(fd, (int32)RFIFOL(fd,2)); break;
		case 0x307f: mapif_parse_elemental_save(fd, (struct s_elemental*)RFIFOP(fd,4)); break;
		default:
			return 0;
	}
	return 1;
}
