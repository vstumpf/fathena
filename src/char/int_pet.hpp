// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#ifndef INT_PET_HPP
#define INT_PET_HPP

#include <common/cbasetypes.hpp>

int32 inter_pet_sql_init(void);
void inter_pet_sql_final(void);
bool inter_pet_remove_all(uint32 charId);
int32 inter_pet_parse_frommap(int32 fd);

#endif /* INT_PET_HPP */
