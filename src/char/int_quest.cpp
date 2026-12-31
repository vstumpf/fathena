// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "int_quest.hpp"

#include <cstring>
#include <memory>

#include <common/SqlHandle.hpp>
#include <common/socket.hpp>

#include "QuestReconciliation.hpp"
#include "char.hpp"
#include "inter.hpp"
#include "CharacterDatabases.hpp"
#include "questdb/QuestDbFactory.hpp"

static std::unique_ptr<QuestDb> questDb;

void inter_quest_sql_init() {
	questDb = makeQuestDb(characterDatabases.quest,
        characterDatabases.quest == DatabaseBackend::Sql ? std::make_unique<SqlHandle>(*sql_handle) : nullptr,
        characterDatabases.connection, schema_config.quest_db);
}

void inter_quest_sql_final() {
	questDb.reset();
}

void inter_quest_remove_all(uint32 char_id) {
	questDb->removeAll(char_id);
}

/**
 * Handles the save request from mapserver for a character's questlog.
 *
 * Received quests are saved, and an ack is sent back to the map server.
 *
 * @see inter_parse_frommap
 */
int32 mapif_parse_quest_save(int32 fd) {
	uint32 char_id = RFIFOL(fd,4);
	const size_t length = RFIFOW(fd,2);
	std::vector<quest> incoming(length >= 8 ? (length - 8) / sizeof(quest) : 0);
	if (!incoming.empty())
		memcpy(incoming.data(), RFIFOP(fd,8), incoming.size() * sizeof(quest));
	const bool success = length >= 8 && reconcileQuests(*questDb, char_id, incoming);

	//Send ack
	WFIFOHEAD(fd,7);
	WFIFOW(fd,0) = 0x3861;
	WFIFOL(fd,2) = char_id;
	WFIFOB(fd,6) = success ? 1 : 0;
	WFIFOSET(fd,7);

	return 0;
}

/**
 * Sends questlog to the map server
 *
 * NOTE: Completed quests (state == Q_COMPLETE) are guaranteed to be sent last
 * and the map server relies on this behavior (once the first Q_COMPLETE quest,
 * all of them are considered to be Q_COMPLETE)
 *
 * @see inter_parse_frommap
 */
int32 mapif_parse_quest_load(int32 fd) {
	uint32 char_id = RFIFOL(fd,2);
	std::vector<quest> quests;
	if (!questDb->fetch(char_id, quests))
		quests.clear();
	const size_t num_quests = quests.size();

	WFIFOHEAD(fd,num_quests * sizeof(struct quest) + 8);
	WFIFOW(fd,0) = 0x3860;
	WFIFOW(fd,2) = static_cast<int16>( num_quests * sizeof( struct quest ) + 8 );
	WFIFOL(fd,4) = char_id;

	if( num_quests > 0 )
		memcpy(WFIFOP(fd,8), quests.data(), sizeof(struct quest) * num_quests);

	WFIFOSET(fd,num_quests * sizeof(struct quest) + 8);

	return 0;
}

/**
 * Parses questlog related packets from the map server.
 *
 * @see inter_parse_frommap
 */
int32 inter_quest_parse_frommap(int32 fd) {
	switch(RFIFOW(fd,0)) {
		case 0x3060: mapif_parse_quest_load(fd); break;
		case 0x3061: mapif_parse_quest_save(fd); break;
		default:
			return 0;
	}
	return 1;
}
