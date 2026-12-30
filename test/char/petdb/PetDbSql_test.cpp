#include <cstring>
#include <iterator>

#include <gtest/gtest.h>

#include <char/PetHandlers.hpp>
#include <char/petdb/PetDbSql.hpp>

#include "mocks/MockSqlHandle.hpp"

using namespace testing;

class PetDbSqlTest : public Test {
protected:
	std::unique_ptr<MockSqlHandle> handle = std::make_unique<NiceMock<MockSqlHandle>>();
	MockSqlHandle& sql = *handle;
	PetDbSql db{std::move(handle), "pets", "bag", "cart_items"};
	s_pet pet{};
};

TEST_F(PetDbSqlTest, CreateEscapesNameAndAssignsGeneratedId) {
	pet.pet_id = -1;
	strcpy(pet.name, "O'Neil");
	pet.class_ = 1001;
	pet.account_id = 42;
	pet.char_id = 43;
	pet.level = 4;
	pet.egg_id = 4000000000u;
	pet.equip = 5;
	pet.intimate = 800;
	pet.hungry = 50;
	pet.rename_flag = 1;
	pet.autofeed = true;
	EXPECT_CALL(sql, escapeString(std::string_view("O'Neil"))).WillOnce(Return("O''Neil"));
	EXPECT_CALL(
		sql,
		MOCKquery(AllOf(
			StartsWith("INSERT INTO `pets`"),
			EndsWith("VALUES ('1001', 'O''Neil', '42', '43', '4', '4000000000', '5', '800', '50', '1', '0', '1')"))))
		.WillOnce(Return(SQL_SUCCESS));
	EXPECT_CALL(sql, lastInsertId()).WillOnce(Return(17));
	ASSERT_TRUE(pet_handler::save(db, pet));
	EXPECT_EQ(pet.pet_id, 17);
}

TEST_F(PetDbSqlTest, UpdateBoundsNameAndClampsStats) {
	pet.pet_id = 17;
	memset(pet.name, 'a', sizeof(pet.name));
	const std::string name(NAME_LENGTH, 'a');
	pet.hungry = 200;
	pet.intimate = -20;
	pet.incubate = 1;
	EXPECT_CALL(sql, escapeString(std::string_view(name))).WillOnce(Return(name));
	EXPECT_CALL(sql,
				MOCKquery(AllOf(StartsWith("UPDATE `pets`"),
								HasSubstr("`name`='" + name + "'"),
								HasSubstr("`intimate`='0',`hungry`='100'"),
								EndsWith("`incubate`='1',`autofeed`='0' WHERE `pet_id`='17'"))))
		.WillOnce(Return(SQL_SUCCESS));
	EXPECT_EQ(pet_handler::acknowledgement(pet_handler::save(db, pet)), 0);
}

TEST_F(PetDbSqlTest, FetchMapsColumns) {
	EXPECT_CALL(sql, MOCKquery(EndsWith("FROM `pets` WHERE `pet_id`='17'"))).WillOnce(Return(SQL_SUCCESS));
	EXPECT_CALL(sql, nextRow()).WillOnce(Return(SQL_SUCCESS));
	std::string fields[] = {
		"1001", std::string(NAME_LENGTH, 'a'), "4000000000", "43", "4", "4000000001", "5", "800", "50", "1", "1", "1"};
	for (size_t i = 0; i < std::size(fields); ++i) {
		EXPECT_CALL(sql, getData(i, _, _)).WillOnce([&](size_t col, char** data, size_t* len) {
			*data = fields[col].data();
			if (len) {
				*len = fields[col].size();
			}
			return SQL_SUCCESS;
		});
	}
	EXPECT_CALL(sql, freeResult());
	ASSERT_TRUE(db.fetch(17, pet));
	EXPECT_EQ(pet.pet_id, 17);
	EXPECT_EQ(pet.class_, 1001);
	EXPECT_EQ(std::string(pet.name, NAME_LENGTH), fields[1]);
	EXPECT_EQ(pet.account_id, 4000000000u);
	EXPECT_EQ(pet.char_id, 43u);
	EXPECT_EQ(pet.level, 4);
	EXPECT_EQ(pet.egg_id, 4000000001u);
	EXPECT_EQ(pet.equip, 5u);
	EXPECT_EQ(pet.intimate, 800);
	EXPECT_EQ(pet.hungry, 50);
	EXPECT_EQ(pet.rename_flag, 1);
	EXPECT_EQ(pet.incubate, 1);
	EXPECT_TRUE(pet.autofeed);
}

TEST_F(PetDbSqlTest, MissingRowAndReadFailuresReleaseResults) {
	EXPECT_CALL(sql, MOCKquery(_)).Times(3).WillRepeatedly(Return(SQL_SUCCESS));
	EXPECT_CALL(sql, nextRow()).WillOnce(Return(SQL_NO_DATA)).WillOnce(Return(SQL_ERROR)).WillOnce(Return(SQL_SUCCESS));
	EXPECT_CALL(sql, getData(0, _, _)).WillOnce(Return(SQL_ERROR));
	EXPECT_CALL(sql, freeResult()).Times(3);
	EXPECT_FALSE(db.fetch(17, pet));
	EXPECT_FALSE(db.fetch(17, pet));
	EXPECT_FALSE(db.fetch(17, pet));
}

TEST_F(PetDbSqlTest, DeleteAcknowledgesSuccess) {
	EXPECT_CALL(sql, MOCKquery(StrEq("DELETE FROM `pets` WHERE `pet_id`='17'"))).WillOnce(Return(SQL_SUCCESS));
	EXPECT_EQ(pet_handler::acknowledgement(db.remove(17)), 0);
}

TEST_F(PetDbSqlTest, QueryFailures) {
	EXPECT_CALL(sql, MOCKquery(_)).Times(4).WillRepeatedly(Return(SQL_ERROR));
	EXPECT_CALL(sql, lastInsertId()).Times(0);
	EXPECT_CALL(sql, nextRow()).Times(0);
	pet.pet_id = -1;
	EXPECT_FALSE(pet_handler::save(db, pet));
	EXPECT_EQ(pet.pet_id, -1);
	pet.pet_id = 17;
	EXPECT_EQ(pet_handler::acknowledgement(pet_handler::save(db, pet)), 1);
	EXPECT_EQ(pet_handler::acknowledgement(db.remove(17)), 1);
	EXPECT_FALSE(db.fetch(17, pet));
}

TEST_F(PetDbSqlTest, RemoveAllAttemptsEveryStorageEvenAfterFailures) {
	for (int failure = -1; failure < 3; ++failure) {
		InSequence sequence;
		EXPECT_CALL(sql, MOCKquery(StrEq("DELETE FROM `pets` WHERE `char_id`='42' AND `incubate` = '0'")))
			.WillOnce(Return(failure == 0 ? SQL_ERROR : SQL_SUCCESS));
		int index = 1;
		for (const std::string storage : {"bag", "cart_items"}) {
			EXPECT_CALL(sql,
						MOCKquery(StrEq("DELETE FROM `pets` USING `pets` JOIN `" + storage +
										"` ON `pet_id` = `card1`|`card2`<<16 WHERE `" + storage +
										"`.char_id = '42' AND card0 = 256")))
				.WillOnce(Return(failure == index ? SQL_ERROR : SQL_SUCCESS));
			++index;
		}
		EXPECT_EQ(db.removeAll(42), failure == -1);
	}
}

TEST(PetHandlersTest, ActivePetsRequireBothIdsAndIncubatingPetsClearOwnership) {
	s_pet pet{};
	pet.account_id = 42;
	pet.char_id = 43;
	EXPECT_TRUE(pet_handler::prepareForOwner(pet, 42, 43));
	EXPECT_FALSE(pet_handler::prepareForOwner(pet, 42, 44));
	EXPECT_FALSE(pet_handler::prepareForOwner(pet, 41, 43));
	pet.incubate = 1;
	EXPECT_TRUE(pet_handler::prepareForOwner(pet, 41, 44));
	EXPECT_EQ(pet.account_id, 0u);
	EXPECT_EQ(pet.char_id, 0u);
}

TEST(PetHandlersTest, ClampsLowHungerAndHighIntimacy) {
	s_pet pet{};
	pet.hungry = -1;
	pet.intimate = 1001;
	pet_handler::clampStats(pet);
	EXPECT_EQ(pet.hungry, 0);
	EXPECT_EQ(pet.intimate, 1000);
}
