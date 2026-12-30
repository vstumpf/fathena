// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#ifndef INT_QUEST_HPP
#define INT_QUEST_HPP

#include <common/cbasetypes.hpp>

void inter_quest_sql_init();
void inter_quest_sql_final();
void inter_quest_remove_all(uint32 char_id);
int32 inter_quest_parse_frommap(int32 fd);

#endif /* INT_QUEST_HPP */
