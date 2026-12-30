#include <gtest/gtest.h>

#include <char/elementaldb/ElementalDbSql.hpp>
#include <common/SqlHandle.hpp>
#include <common/mmo.hpp>

#include "mocks/MockSqlHandle.hpp"

using namespace testing;

class ElementalDbSqlTest : public Test {
protected:
	std::unique_ptr<MockSqlHandle> handle = std::make_unique<NiceMock<MockSqlHandle>>();
	MockSqlHandle& sql = *handle;
	ElementalDbSql db{std::move(handle), "custom_ele"};
	s_elemental ele{};
};

TEST_F(ElementalDbSqlTest, CreateAssignsGeneratedId) {
	ele.char_id = 42;
	EXPECT_CALL(sql, MOCKquery(AllOf(StartsWith("INSERT INTO `custom_ele`"), HasSubstr("VALUES ('42',"))))
		.WillOnce(Return(SQL_SUCCESS));
	EXPECT_CALL(sql, lastInsertId()).WillOnce(Return(17));
	ASSERT_TRUE(db.create(ele));
	EXPECT_EQ(ele.elemental_id, 17);
}

TEST_F(ElementalDbSqlTest, UpdateExisting) {
	ele.elemental_id = 17;
	ele.life_time = 5000000000LL;
	EXPECT_CALL(sql,
				MOCKquery(AllOf(StartsWith("UPDATE `custom_ele`"),
								EndsWith("`life_time` = '5000000000' WHERE `ele_id` = '17'"))))
		.WillOnce(Return(SQL_SUCCESS));
	EXPECT_TRUE(db.update(ele));
}

TEST_F(ElementalDbSqlTest, FetchMapsColumns) {
	EXPECT_CALL(sql, MOCKquery(EndsWith("FROM `custom_ele` WHERE `ele_id` = '17' AND `char_id` = '42'")))
		.WillOnce(Return(SQL_SUCCESS));
	EXPECT_CALL(sql, nextRow()).WillOnce(Return(SQL_SUCCESS));
	std::string values[] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "5000000000"};
	for (size_t i = 0; i < 15; ++i) {
		EXPECT_CALL(sql, getData(i, _, _)).WillOnce(DoAll(SetArgPointee<1>(values[i].data()), Return(SQL_SUCCESS)));
	}
	EXPECT_CALL(sql, freeResult());
	ASSERT_TRUE(db.fetch(17, 42, ele));
	EXPECT_EQ(ele.elemental_id, 17);
	EXPECT_EQ(ele.char_id, 42u);
	EXPECT_EQ(ele.class_, 1);
	EXPECT_EQ(ele.mode, 2);
	EXPECT_EQ(ele.hp, 3);
	EXPECT_EQ(ele.sp, 4);
	EXPECT_EQ(ele.max_hp, 5);
	EXPECT_EQ(ele.max_sp, 6);
	EXPECT_EQ(ele.atk, 7);
	EXPECT_EQ(ele.atk2, 8);
	EXPECT_EQ(ele.matk, 9);
	EXPECT_EQ(ele.amotion, 10);
	EXPECT_EQ(ele.def, 11);
	EXPECT_EQ(ele.mdef, 12);
	EXPECT_EQ(ele.flee, 13);
	EXPECT_EQ(ele.hit, 14);
	EXPECT_EQ(ele.life_time, 5000000000LL);
}

TEST_F(ElementalDbSqlTest, MissingOrDifferentOwner) {
	ele.hp = 100;
	EXPECT_CALL(sql, MOCKquery(EndsWith("WHERE `ele_id` = '17' AND `char_id` = '43'"))).WillOnce(Return(SQL_SUCCESS));
	EXPECT_CALL(sql, nextRow()).WillOnce(Return(SQL_NO_DATA));
	EXPECT_CALL(sql, freeResult());
	EXPECT_FALSE(db.fetch(17, 43, ele));
	EXPECT_EQ(ele.elemental_id, 17);
	EXPECT_EQ(ele.char_id, 43u);
	EXPECT_EQ(ele.hp, 0);
}

TEST_F(ElementalDbSqlTest, RemoveById) {
	EXPECT_CALL(sql, MOCKquery(StrEq("DELETE FROM `custom_ele` WHERE `ele_id` = '17'"))).WillOnce(Return(SQL_SUCCESS));
	EXPECT_TRUE(db.remove(17));
}

TEST_F(ElementalDbSqlTest, QueryFailures) {
	EXPECT_CALL(sql, MOCKquery(_)).Times(4).WillRepeatedly(Return(SQL_ERROR));
	EXPECT_CALL(sql, lastInsertId()).Times(0);
	EXPECT_CALL(sql, nextRow()).Times(0);
	EXPECT_FALSE(db.create(ele));
	EXPECT_EQ(ele.elemental_id, 0);
	ele.elemental_id = 17;
	EXPECT_FALSE(db.update(ele));
	EXPECT_FALSE(db.fetch(17, 42, ele));
	EXPECT_FALSE(db.remove(17));
}

TEST(SqlHandleTest, BorrowedHandleLeavesConnectionAlive) {
	std::unique_ptr<Sql, decltype(&Sql_Free)> raw(Sql_Malloc(), Sql_Free);
	{
		SqlHandle borrowed(*raw);
		EXPECT_EQ(borrowed.getError(), 0u);
	}
	EXPECT_EQ(Sql_GetError(raw.get()), 0u);
	SqlHandle owned;
	EXPECT_EQ(owned.getError(), 0u);
}
