// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "int_achievement.hpp"

#include <cstring>
#include <memory>

#include <common/SqlHandle.hpp>
#include <common/showmsg.hpp>
#include <common/socket.hpp>
#include <common/strlib.hpp>

#include "AchievementReconciliation.hpp"
#include "CharacterDatabases.hpp"
#include "achievementdb/AchievementDbFactory.hpp"
#include "char.hpp"
#include "inter.hpp"
#include "int_mail.hpp"

static std::unique_ptr<AchievementDb> achievementDb;

void inter_achievement_sql_init() {
	achievementDb = makeAchievementDb(
		characterDatabases.achievement,
		characterDatabases.achievement == DatabaseBackend::Sql ? std::make_unique<SqlHandle>(*sql_handle) : nullptr,
		characterDatabases.connection,
		schema_config.achievement_table);
}

void inter_achievement_sql_final() {
	achievementDb.reset();
}

void inter_achievement_remove_all(uint32 char_id) {
	achievementDb->removeAll(char_id);
}

/**
 * Notifies the map-server of the result of saving a character's achievementlog.
 */
void mapif_achievement_save( int32 fd, uint32 char_id, bool success ){
	WFIFOHEAD(fd, 7);
	WFIFOW(fd, 0) = 0x3863;
	WFIFOL(fd, 2) = char_id;
	WFIFOB(fd, 6) = success;
	WFIFOSET(fd, 7);
}

/**
 * Handles the save request from mapserver for a character's achievementlog.
 * Received achievements are saved, and an ack is sent back to the map server.
 * @see inter_parse_frommap
 */
int32 mapif_parse_achievement_save(int32 fd)
{
	const size_t length = RFIFOW(fd, 2);
	const uint32 char_id = length >= 8 ? RFIFOL(fd, 4) : 0;
	bool success = false;
	if (validAchievementSnapshotLength(length)) {
		std::vector<achievement> incoming((length - 8) / sizeof(achievement));
		if (!incoming.empty())
			memcpy(incoming.data(), RFIFOP(fd, 8), length - 8);
		success = reconcileAchievements(*achievementDb, char_id, incoming);
	}

	mapif_achievement_save(fd, char_id, success);

	return 0;
}

/**
 * Sends the achievementlog of a character to the map-server.
 */
void mapif_achievement_load( int32 fd, uint32 char_id ){
	std::vector<achievement> achievements;
	if (achievementDb->fetch(char_id, achievements))
		ShowInfo("achievement load complete from DB - id: %u (total: %zu)\n", char_id, achievements.size());
	else
		achievements.clear();

	const size_t length = 8 + achievements.size() * sizeof(achievement);
	WFIFOHEAD(fd, length);
	WFIFOW(fd, 0) = 0x3862;
	WFIFOW(fd, 2) = static_cast<uint16>(length);
	WFIFOL(fd, 4) = char_id;
	if (!achievements.empty())
		memcpy(WFIFOP(fd, 8), achievements.data(), length - 8);
	WFIFOSET(fd, length);
}

/**
 * Sends achievementlog to the map server
 * NOTE: Achievements sent to the player are only completed ones
 * @see inter_parse_frommap
 */
int32 mapif_parse_achievement_load(int32 fd)
{
	mapif_achievement_load( fd, RFIFOL(fd, 2) );

	return 0;
}

/**
 * Notify the map-server if claiming the reward has succeeded.
 */
void mapif_achievement_reward( int32 fd, uint32 char_id, int32 achievement_id, time_t rewarded ){
	WFIFOHEAD(fd, 14);
	WFIFOW(fd, 0) = 0x3864;
	WFIFOL(fd, 2) = char_id;
	WFIFOL(fd, 6) = achievement_id;
	WFIFOL(fd, 10) = (uint32)rewarded;
	WFIFOSET(fd, 14);
}

/**
 * Request of the map-server that a player claimed his achievement rewards.
 * @see inter_parse_frommap
 */
int32 mapif_parse_achievement_reward(int32 fd){
	time_t current = time(nullptr);
	uint32 char_id = RFIFOL(fd, 2);
	int32 achievement_id = RFIFOL(fd, 6);

	if( !achievementDb->claimReward(char_id, achievement_id, current) ){
		current = 0;
	}else if( RFIFOW(fd,10) > 0 ){ // Do not send a mail if no item reward
		char mail_sender[NAME_LENGTH];
		char mail_receiver[NAME_LENGTH];
		char mail_title[MAIL_TITLE_LENGTH];
		char mail_text[MAIL_BODY_LENGTH];
		struct item item;

		memset(&item, 0, sizeof(struct item));
		item.nameid = RFIFOL(fd, 10);
		item.amount = RFIFOW(fd, 14);
		item.identify = 1;

		safesnprintf(mail_sender, NAME_LENGTH, char_msg_txt(227)); // 227: GM
		safestrncpy(mail_receiver, RFIFOCP(fd,16), NAME_LENGTH);
		safesnprintf(mail_title, MAIL_TITLE_LENGTH, char_msg_txt(228)); // 228: Achievement Reward Mail
		safesnprintf(mail_text, MAIL_BODY_LENGTH, char_msg_txt(229), RFIFOCP(fd,16+NAME_LENGTH) ); // 229: [%s] Achievement Reward.

		if( !mail_sendmail(0, mail_sender, char_id, mail_receiver, mail_title, mail_text, 0, &item, 1) ){
			current = 0;
		}
	}

	mapif_achievement_reward(fd, char_id, achievement_id, current);

	return 0;
}

/**
 * Parses achievementlog related packets from the map server.
 * @see inter_parse_frommap
 */
int32 inter_achievement_parse_frommap(int32 fd)
{
	switch (RFIFOW(fd, 0)) {
		case 0x3062: mapif_parse_achievement_load(fd); break;
		case 0x3063: mapif_parse_achievement_save(fd); break;
		case 0x3064: mapif_parse_achievement_reward(fd); break;
		default:
			return 0;
	}
	return 1;
}
