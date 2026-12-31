#include <char/elementaldb/ElementalDbFactory.hpp>
#include <common/mmo.hpp>

#include "CharacterDbFixture.hpp"
class ElementalDbContract : public CharacterDbFixture {
protected:
	std::unique_ptr<ElementalDb> db;
	void SetUp() override {
		CharacterDbFixture::SetUp();
		cloneTable("test_ele", "elemental");
		db = makeElementalDb(GetParam(), std::move(sql), connection, "test_ele");
		ASSERT_TRUE(db);
	}
};
TEST_P(ElementalDbContract, RoundTrip) {
	s_elemental e{}, out{};
	e.char_id = 1;
	e.class_ = 2;
	e.mode = 3;
	e.hp = 4;
	e.sp = 5;
	e.max_hp = 6;
	e.max_sp = 7;
	e.atk = 8;
	e.atk2 = 9;
	e.matk = 10;
	e.amotion = 11;
	e.def = 12;
	e.mdef = 13;
	e.flee = 14;
	e.hit = 15;
	e.life_time = 16;
	e.life_time = 5000000000LL;
	ASSERT_TRUE(db->create(e));
	ASSERT_GT(e.elemental_id, 0);
	EXPECT_EQ("5000000000", scalar("SELECT life_time FROM test_ele"));
	ASSERT_TRUE(db->fetch(e.elemental_id, e.char_id, out));
	EXPECT_EQ(e.char_id, out.char_id);
	EXPECT_EQ(e.class_, out.class_);
	EXPECT_EQ(e.mode, out.mode);
	EXPECT_EQ(e.hp, out.hp);
	EXPECT_EQ(e.sp, out.sp);
	EXPECT_EQ(e.max_hp, out.max_hp);
	EXPECT_EQ(e.max_sp, out.max_sp);
	EXPECT_EQ(e.atk, out.atk);
	EXPECT_EQ(e.atk2, out.atk2);
	EXPECT_EQ(e.matk, out.matk);
	EXPECT_EQ(e.amotion, out.amotion);
	EXPECT_EQ(e.def, out.def);
	EXPECT_EQ(e.mdef, out.mdef);
	EXPECT_EQ(e.flee, out.flee);
	EXPECT_EQ(e.hit, out.hit);
	EXPECT_EQ(e.life_time, out.life_time);
	EXPECT_EQ(e.elemental_id, out.elemental_id);
	EXPECT_FALSE(db->fetch(e.elemental_id, 2, out));
	e.atk = 99;
	ASSERT_TRUE(db->update(e));
	EXPECT_EQ("99", scalar("SELECT atk1 FROM test_ele"));
	ASSERT_TRUE(db->remove(e.elemental_id));
	EXPECT_FALSE(db->fetch(e.elemental_id, 1, out));
}
TEST_P(ElementalDbContract, Errors) {
	s_elemental e{};
	if (connection) {
		ASSERT_TRUE(db->create(e));
		disconnectBackend();
		EXPECT_FALSE(db->create(e));
		EXPECT_TRUE(db->fetch(e.elemental_id, 0, e));
		EXPECT_EQ("1", scalar("SELECT COUNT(*) FROM test_ele"));
	}
	execute("DROP TABLE test_ele");
	EXPECT_FALSE(db->create(e));
	EXPECT_FALSE(db->update(e));
	EXPECT_FALSE(db->fetch(1, 1, e));
	EXPECT_FALSE(db->remove(1));
}
INSTANTIATE_TEST_SUITE_P(Backends, ElementalDbContract, databaseBackends());
