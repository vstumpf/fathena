#include <algorithm>

#include <char/petdb/PetDbFactory.hpp>
#include <common/mmo.hpp>

#include "CharacterDbFixture.hpp"
class PetDbContract : public CharacterDbFixture {
protected:
	std::unique_ptr<PetDb> db;
	void SetUp() override {
		CharacterDbFixture::SetUp();
		cloneTable("test_pets", "pet");
		cloneTable("test_bag", "inventory");
		cloneTable("test_cart", "cart_inventory");
		db = makePetDb(GetParam(), std::move(sql), connection, "test_pets", "test_bag", "test_cart");
		ASSERT_TRUE(db);
	}
	void seed() {
		execute(
			"INSERT INTO test_pets(pet_id,char_id,incubate) VALUES(1,7,0),(2,8,0),(65539,0,1),(4,0,1),(5,7,1),(6,0,1)");
		execute("INSERT INTO test_bag(char_id,card0,card1,card2) VALUES(7,256,3,1),(7,0,5,0),(8,256,6,0)");
		execute("INSERT INTO test_cart(char_id,card0,card1) VALUES(7,256,4)");
	}
};
TEST_P(PetDbContract, RoundTrip) {
	s_pet p{123, 456, 0, 1001, 42, 9001, 9002, 800, 85, "O'Brien \xc3\xa9", 1, 0, true}, out{};
	ASSERT_TRUE(db->create(p));
	ASSERT_GT(p.pet_id, 0);
	EXPECT_EQ(p.name, scalar("SELECT name FROM test_pets"));
	ASSERT_TRUE(db->fetch(p.pet_id, out));
	EXPECT_EQ(out.pet_id, p.pet_id);
	EXPECT_EQ(out.class_, p.class_);
	EXPECT_STREQ(out.name, p.name);
	EXPECT_EQ(out.account_id, p.account_id);
	EXPECT_EQ(out.char_id, p.char_id);
	EXPECT_EQ(out.level, p.level);
	EXPECT_EQ(out.egg_id, p.egg_id);
	EXPECT_EQ(out.equip, p.equip);
	EXPECT_EQ(out.intimate, p.intimate);
	EXPECT_EQ(out.hungry, p.hungry);
	EXPECT_EQ(out.rename_flag, p.rename_flag);
	EXPECT_EQ(out.incubate, 0);
	EXPECT_TRUE(out.autofeed);
	std::fill_n(p.name, NAME_LENGTH, 'a');
	p.incubate = 1;
	p.autofeed = false;
	p.equip = 0;
	ASSERT_TRUE(db->update(p));
	ASSERT_TRUE(db->fetch(p.pet_id, out));
	EXPECT_EQ(std::string(out.name, NAME_LENGTH), std::string(NAME_LENGTH, 'a'));
	EXPECT_EQ(out.incubate, 1);
	EXPECT_FALSE(out.autofeed);
	EXPECT_EQ(out.equip, 0);
	ASSERT_TRUE(db->remove(p.pet_id));
	EXPECT_FALSE(db->fetch(p.pet_id, out));
}
TEST_P(PetDbContract, Cleanup) {
	seed();
	ASSERT_TRUE(db->removeAll(7));
	EXPECT_EQ("2,5,6", scalar("SELECT GROUP_CONCAT(pet_id ORDER BY pet_id) FROM test_pets"));
}
TEST_P(PetDbContract, ContinueOnFailure) {
	seed();
	execute("DROP TABLE test_bag");
	EXPECT_FALSE(db->removeAll(7));
	EXPECT_EQ("2,5,6,65539", scalar("SELECT GROUP_CONCAT(pet_id ORDER BY pet_id) FROM test_pets"));
}
INSTANTIATE_TEST_SUITE_P(Backends, PetDbContract, databaseBackends());
