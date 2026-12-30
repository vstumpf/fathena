// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#ifndef INT_ACHIEVEMENT_HPP
#define INT_ACHIEVEMENT_HPP

#include <common/cbasetypes.hpp>

void inter_achievement_sql_init();
void inter_achievement_sql_final();
void inter_achievement_remove_all(uint32 char_id);
int32 inter_achievement_parse_frommap(int32 fd);

#endif /* INT_ACHIEVEMENT_HPP */
