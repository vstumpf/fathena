#include <char/mercenarydb/MercenaryDbFactory.hpp>
#include <common/mmo.hpp>

#include "CharacterDbFixture.hpp"
class MercenaryDbContract : public CharacterDbFixture {
protected:
	std::unique_ptr<MercenaryDb> db;
	void SetUp() override {
		CharacterDbFixture::SetUp();
		cloneTable("test_merc", "mercenary");
		cloneTable("test_owner", "mercenary_owner");
		cloneTable("test_cd", "skillcooldown_mercenary");
		db = makeMercenaryDb(GetParam(), std::move(sql), connection, "test_merc", "test_owner", "test_cd");
		ASSERT_TRUE(db);
	}
};
TEST_P(MercenaryDbContract, RoundTrip) {
	s_mercenary m{}, out{};
	m.char_id = 7;
	m.class_ = 601;
	m.hp = 55;
	m.sp = 44;
	m.kill_count = 2147483647;
	m.life_time = 6000000000LL;
	ASSERT_TRUE(db->create(m));
	ASSERT_GT(m.mercenary_id, 0);
	EXPECT_FALSE(db->fetch(m.mercenary_id, 8, out));
	ASSERT_TRUE(db->fetch(m.mercenary_id, 7, out));
	EXPECT_EQ(out.mercenary_id, m.mercenary_id);
	EXPECT_EQ(out.char_id, 7);
	EXPECT_EQ(out.class_, 601);
	EXPECT_EQ(out.hp, 55);
	EXPECT_EQ(out.sp, 44);
	EXPECT_EQ(out.life_time, m.life_time);
	EXPECT_EQ(out.kill_count, m.kill_count);
	EXPECT_EQ(out.scd[0].skill_id, 0);
	// The shipped column is signed. Exercise the full domain on an unsigned clone.
	execute("ALTER TABLE test_merc MODIFY kill_counter INT UNSIGNED NOT NULL");
	m.kill_count = 4000000000u;
	m.scd[0] = {MC_SKILLBASE, 5000000000LL};
	m.scd[1] = {0, 42};
	m.scd[2] = {MC_SKILLBASE + 1, 0};
	m.scd[3] = {MC_SKILLBASE + 2, 43};
	ASSERT_TRUE(db->update(m));
	EXPECT_EQ("2", scalar("SELECT COUNT(*) FROM test_cd"));
	ASSERT_TRUE(db->fetch(m.mercenary_id, 7, out));
	EXPECT_EQ(out.kill_count, m.kill_count);
	auto index = out.scd[0].skill_id == MC_SKILLBASE ? 0 : 1;
	EXPECT_EQ(out.scd[index].tick, 5000000000LL);
	if (connection) {
		disconnectBackend();
		EXPECT_FALSE(db->update(m));
	}
	m.scd[0] = {};
	m.scd[3].tick = 77;
	ASSERT_TRUE(db->update(m));
	EXPECT_EQ("77", scalar("SELECT tick FROM test_cd"));
	ASSERT_TRUE(db->remove(m.mercenary_id));
	EXPECT_EQ("0", scalar("SELECT COUNT(*) FROM test_cd"));
	EXPECT_FALSE(db->fetch(m.mercenary_id, 7, out));
}
TEST_P(MercenaryDbContract, Capacity) {
	s_mercenary m{};
	ASSERT_TRUE(db->create(m));
	auto prefix = "INSERT INTO test_cd VALUES(" + std::to_string(m.mercenary_id) + ",";
	for (int i = -1; i <= MAX_SKILLCOOLDOWN; ++i) {
		execute(prefix + std::to_string(MC_SKILLBASE + i) + ",1)");
	}
	ASSERT_TRUE(db->fetch(m.mercenary_id, 0, m));
	for (auto cd : m.scd) {
		EXPECT_GE(cd.skill_id, MC_SKILLBASE);
		EXPECT_LT(cd.skill_id, MC_SKILLBASE + MAX_MERCSKILL);
		EXPECT_EQ(cd.tick, 1);
	}
}
TEST_P(MercenaryDbContract, OwnerAndCleanup) {
	MercenaryOwner o{9, 1, 2, 3, 4, 5, 6}, loaded{};
	EXPECT_FALSE(db->fetchOwner(1, loaded));
	ASSERT_TRUE(db->saveOwner(1, o));
	ASSERT_TRUE(db->fetchOwner(1, loaded));
	EXPECT_EQ(loaded.mercenaryId, 9);
	EXPECT_EQ(loaded.archCalls, 1);
	EXPECT_EQ(loaded.archFaith, 2);
	EXPECT_EQ(loaded.spearCalls, 3);
	EXPECT_EQ(loaded.spearFaith, 4);
	EXPECT_EQ(loaded.swordCalls, 5);
	EXPECT_EQ(loaded.swordFaith, 6);
	o.mercenaryId = 10;
	ASSERT_TRUE(db->saveOwner(1, o));
	EXPECT_EQ("10", scalar("SELECT merc_id FROM test_owner"));
	ASSERT_TRUE(db->saveOwner(2, {11}));
	execute("INSERT INTO test_merc(mer_id,char_id,kill_counter) VALUES (8,1,0),(11,2,0)");
	execute("INSERT INTO test_cd VALUES (8,8201,1),(10,8201,1),(11,8201,1)");
	ASSERT_TRUE(db->removeAll(1));
	EXPECT_EQ("11", scalar("SELECT mer_id FROM test_cd"));
	EXPECT_EQ("11", scalar("SELECT merc_id FROM test_owner"));
	EXPECT_EQ("11", scalar("SELECT mer_id FROM test_merc"));
	execute("DROP TABLE test_cd");
	s_mercenary m{};
	EXPECT_FALSE(db->fetch(11, 2, m));
	EXPECT_FALSE(db->remove(11));
	EXPECT_FALSE(db->removeAll(2));
	EXPECT_EQ("0", scalar("SELECT COUNT(*) FROM test_owner"));
	EXPECT_EQ("0", scalar("SELECT COUNT(*) FROM test_merc"));
	EXPECT_FALSE(db->create(m));
	EXPECT_GT(m.mercenary_id, 0);
	EXPECT_FALSE(db->update(m));
}
INSTANTIATE_TEST_SUITE_P(Backends, MercenaryDbContract, databaseBackends());
