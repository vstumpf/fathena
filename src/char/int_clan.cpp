// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "int_clan.hpp"

#include <cstring>
#include <memory>
#include <unordered_map>
#include <vector>

#include <common/cbasetypes.hpp>
#include <common/SqlHandle.hpp>
#include <common/mmo.hpp>
#include <common/showmsg.hpp>
#include <common/socket.hpp>

#include "char.hpp"
#include "char_mapif.hpp"
#include "inter.hpp"
#include "CharacterDatabases.hpp"
#include "clandb/ClanDbFactory.hpp"

static std::unique_ptr<ClanDb> clanDb;
static std::unordered_map<int32, std::shared_ptr<struct clan>> clanCache;

using namespace rathena;

void inter_clan_remove_inactive_members(int32 days){
	clanDb->removeInactiveMembers(days);
}

static std::shared_ptr<struct clan> inter_clan_fromsql(int32 clan_id){
	if( clan_id <= 0 )
		return nullptr;

	std::shared_ptr<struct clan> clan = util::umap_find( clanCache, clan_id );

	if( clan ){
		return clan;
	}

	clan = std::make_shared<struct clan>();
	if( !clanDb->fetch(clan_id, *clan) ){
		return nullptr;
	}

	if( clan->max_member > MAX_CLAN ){
		ShowWarning("Clan %d:%.*s specifies higher capacity (%d) than MAX_CLAN (%d)\n", clan_id, NAME_LENGTH, clan->name, clan->max_member, MAX_CLAN);
		clan->max_member = MAX_CLAN;
	}

	clanCache[clan->id] = clan;

	if (charserv_config.save_log)
		ShowInfo("Clan loaded (%d - %.*s)\n", clan_id, NAME_LENGTH, clan->name);

	return clan;
}

int32 mapif_clan_info( int32 fd ){
	size_t offset = 4;
	size_t length = offset + clanCache.size() * sizeof( struct clan );

	WFIFOHEAD( fd, length );
	WFIFOW( fd, 0 ) = 0x38A0;
	WFIFOW( fd, 2 ) = static_cast<int16>( length );

	for( const auto& pair : clanCache ){
		std::shared_ptr<struct clan> clan = pair.second;

		memcpy( WFIFOP( fd, offset ), clan.get(), sizeof( struct clan ) );
		offset += sizeof( struct clan );
	}

	WFIFOSET( fd, length );

	return 0;
}

static int32 mapif_parse_clan_request( int32 fd ){
	mapif_clan_info( fd );

	return 0;
}

static int32 mapif_parse_clan_message( int32 fd ){
	unsigned char buf[500];
	uint16 len;

	len = RFIFOW(fd,2);

	WBUFW(buf,0) = 0x38A1;
	memcpy( WBUFP(buf,2), RFIFOP(fd,2), len-2 );

	chmapif_sendallwos( fd, buf, len );

	return 0;
}

static void mapif_clan_refresh_onlinecount( int32 fd, std::shared_ptr<struct clan> clan ){
	unsigned char buf[8];

	WBUFW(buf,0) = 0x38A2;
	WBUFL(buf,2) = clan->id;
	WBUFW(buf,6) = clan->connect_member;

	chmapif_sendallwos( fd, buf, 8 );
}

static void mapif_parse_clan_member_left( int32 fd ){
	std::shared_ptr<struct clan> clan = util::umap_find( clanCache, static_cast<int32>( RFIFOL( fd, 2 ) ) );

	// Unknown clan
	if( clan == nullptr ){
		return;
	}

	if( clan->connect_member > 0 ){
		clan->connect_member--;

		mapif_clan_refresh_onlinecount( fd, clan );
	}
}

static void mapif_parse_clan_member_joined( int32 fd ){
	std::shared_ptr<struct clan> clan = util::umap_find( clanCache, static_cast<int32>( RFIFOL( fd, 2 ) ) );

	// Unknown clan
	if( clan == nullptr ){
		return;
	}

	clan->connect_member++;

	mapif_clan_refresh_onlinecount( fd, clan );
}

// Communication from the map server
// - Can analyzed only one by one packet
// Data packet length that you set to inter.cpp
//- Shouldn't do checking and packet length, RFIFOSKIP is done by the caller
// Must Return
//	1 : ok
//  0 : error
int32 inter_clan_parse_frommap( int32 fd ){
	switch(RFIFOW(fd,0)) {
		case 0x30A0:
			mapif_parse_clan_request( fd );
			return 1;
		case 0x30A1:
			mapif_parse_clan_message( fd );
			return 1;
		case 0x30A2:
			mapif_parse_clan_member_left( fd );
			return 1;
		case 0x30A3:
			mapif_parse_clan_member_joined( fd );
			return 1;
		default:
			return 0;
	}
}

// Initialize clan sql
int32 inter_clan_init(void){
	clanDb = makeClanDb(characterDatabases.clan,
        characterDatabases.clan == DatabaseBackend::Sql ? std::make_unique<SqlHandle>(*sql_handle) : nullptr,
        characterDatabases.connection, schema_config.clan_table,
		schema_config.clan_alliance_table, schema_config.char_db);

	std::vector<int32> clan_ids;
	if( !clanDb->fetchIds(clan_ids) ){
		return 1;
	}

	for( int32 clan_id : clan_ids ){
		inter_clan_fromsql( clan_id );
	}

	return 0;
}

void inter_clan_final(){
	clanCache.clear();
	clanDb.reset();
}
