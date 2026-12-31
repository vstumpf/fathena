// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "int_pet.hpp"

#include <memory>
#include <cstring>

#include <common/mmo.hpp>
#include <common/showmsg.hpp>
#include <common/socket.hpp>
#include <common/SqlHandle.hpp>
#include <common/strlib.hpp>

#include "char.hpp"
#include "inter.hpp"

#include "CharacterDatabases.hpp"
#include "petdb/PetDbFactory.hpp"
#include "PetHandlers.hpp"

static std::unique_ptr<PetDb> petDb;
int32 mapif_load_pet(int32 fd, uint32 account_id, uint32 char_id, int32 pet_id);

int32 inter_pet_sql_init(void) {
	petDb =
		makePetDb(characterDatabases.pet,
				  characterDatabases.pet == DatabaseBackend::Sql ? std::make_unique<SqlHandle>(*sql_handle) : nullptr,
				  characterDatabases.connection,
				  schema_config.pet_db,
				  schema_config.inventory_db,
				  schema_config.cart_db);
	return 0;
}

void inter_pet_sql_final(void) {
	petDb.reset();
}

bool inter_pet_remove_all(uint32 charId) {
	return petDb->removeAll(charId);
}

static bool save_pet(s_pet& pet) {
	if (!pet_handler::save(*petDb, pet))
		return false;
	if (charserv_config.save_log)
		ShowInfo("Pet saved %d - %.*s.\n", pet.pet_id, NAME_LENGTH, pet.name);
	return true;
}

int32 mapif_pet_created(int32 fd, uint32 account_id, struct s_pet *p)
{
	WFIFOHEAD(fd, 12);
	WFIFOW(fd, 0) = 0x3880;
	WFIFOL(fd, 2) = account_id;
	if(p!=nullptr){
		WFIFOW(fd, 6) = p->class_;
		WFIFOL(fd, 8) = p->pet_id;
		ShowInfo("int_pet: created pet %d - %.*s\n", p->pet_id, NAME_LENGTH, p->name);
	}else{
		WFIFOW(fd, 6) = 0;
		WFIFOL(fd, 8) = 0;
	}
	WFIFOSET(fd, 12);

	return 0;
}

int32 mapif_pet_info(int32 fd, uint32 account_id, struct s_pet *p){
	WFIFOHEAD(fd, sizeof(struct s_pet) + 9);
	WFIFOW(fd, 0) =0x3881;
	WFIFOW(fd, 2) =sizeof(struct s_pet) + 9;
	WFIFOL(fd, 4) =account_id;
	WFIFOB(fd, 8)=0;
	memcpy(WFIFOP(fd, 9), p, sizeof(struct s_pet));
	WFIFOSET(fd, WFIFOW(fd, 2));

	return 0;
}

int32 mapif_pet_noinfo(int32 fd, uint32 account_id){
	WFIFOHEAD(fd, sizeof(struct s_pet) + 9);
	WFIFOW(fd, 0) =0x3881;
	WFIFOW(fd, 2) =sizeof(struct s_pet) + 9;
	WFIFOL(fd, 4) =account_id;
	WFIFOB(fd, 8)=1;
	memset(WFIFOP(fd, 9), 0, sizeof(struct s_pet));
	WFIFOSET(fd, WFIFOW(fd, 2));

	return 0;
}

int32 mapif_save_pet_ack(int32 fd, uint32 account_id, int32 flag){
	WFIFOHEAD(fd, 7);
	WFIFOW(fd, 0) =0x3882;
	WFIFOL(fd, 2) =account_id;
	WFIFOB(fd, 6) =flag;
	WFIFOSET(fd, 7);

	return 0;
}

int32 mapif_delete_pet_ack(int32 fd, int32 flag){
	WFIFOHEAD(fd, 3);
	WFIFOW(fd, 0) =0x3883;
	WFIFOB(fd, 2) =flag;
	WFIFOSET(fd, 3);

	return 0;
}

int32 mapif_create_pet(int32 fd, uint32 account_id, uint32 char_id, int16 pet_class, int16 pet_lv, t_itemid pet_egg_id, t_itemid pet_equip, int16 intimate, int16 hungry, char rename_flag, char incubate, char *pet_name)
{
	s_pet pet{};
	safestrncpy(pet.name, pet_name, NAME_LENGTH);
	if (incubate != 1) {
		pet.account_id = account_id;
		pet.char_id = char_id;
	}
	pet.class_ = pet_class;
	pet.level = pet_lv;
	pet.egg_id = pet_egg_id;
	pet.equip = pet_equip;
	pet.intimate = intimate;
	pet.hungry = hungry;
	pet.rename_flag = rename_flag;
	pet.incubate = incubate;
	pet.pet_id = -1;

	if (!save_pet(pet))
		return mapif_pet_created(fd, account_id, nullptr);
	if (pet.incubate)
		return mapif_pet_created(fd, account_id, &pet);
	return mapif_load_pet(fd, account_id, char_id, pet.pet_id);
}

int32 mapif_load_pet(int32 fd, uint32 account_id, uint32 char_id, int32 pet_id) {
#ifdef NOISY
	ShowInfo("Loading pet (%d)...\n", pet_id);
#endif
	s_pet pet{};
	if (!petDb->fetch(pet_id, pet))
		return mapif_pet_noinfo(fd, account_id);

	pet_handler::clampStats(pet);
	if (charserv_config.save_log)
		ShowInfo("Pet loaded (%d - %.*s).\n", pet_id, NAME_LENGTH, pet.name);
	if (!pet_handler::prepareForOwner(pet, account_id, char_id))
		return mapif_pet_noinfo(fd, account_id);
	return mapif_pet_info(fd, account_id, &pet);
}

int32 mapif_save_pet(int32 fd, uint32 account_id) {
	const int32 len = RFIFOW(fd, 2);
	if (len != sizeof(s_pet) + 8) {
		ShowError("inter pet: data size error %" PRIuPTR " %d\n", sizeof(s_pet), len - 8);
		return mapif_save_pet_ack(fd, account_id, 1);
	}

	s_pet pet{};
	memcpy(&pet, RFIFOP(fd, 8), sizeof(pet));
	return mapif_save_pet_ack(fd, account_id, pet_handler::acknowledgement(save_pet(pet)));
}

int32 mapif_delete_pet(int32 fd, int32 pet_id) {
	ShowInfo("delete pet request: %d...\n", pet_id);
	return mapif_delete_pet_ack(fd, pet_handler::acknowledgement(petDb->remove(pet_id)));
}

int32 mapif_parse_CreatePet(int32 fd){
	mapif_create_pet(fd, RFIFOL(fd, 2), RFIFOL(fd, 6), RFIFOW(fd, 10), RFIFOW(fd, 12), RFIFOL(fd, 14), RFIFOL(fd, 18), RFIFOW(fd, 22),
		RFIFOW(fd, 24), RFIFOB(fd, 26), RFIFOB(fd, 27), RFIFOCP(fd, 28));
	return 0;
}

int32 mapif_parse_LoadPet(int32 fd){
	mapif_load_pet(fd, RFIFOL(fd, 2), RFIFOL(fd, 6), RFIFOL(fd, 10));
	return 0;
}

int32 mapif_parse_SavePet(int32 fd){
	mapif_save_pet(fd, RFIFOL(fd, 4));
	return 0;
}

int32 mapif_parse_DeletePet(int32 fd){
	mapif_delete_pet(fd, RFIFOL(fd, 2));
	return 0;
}

int32 inter_pet_parse_frommap(int32 fd){
	switch(RFIFOW(fd, 0)){
	case 0x3080: mapif_parse_CreatePet(fd); break;
	case 0x3081: mapif_parse_LoadPet(fd); break;
	case 0x3082: mapif_parse_SavePet(fd); break;
	case 0x3083: mapif_parse_DeletePet(fd); break;
	default:
		return 0;
	}
	return 1;
}
