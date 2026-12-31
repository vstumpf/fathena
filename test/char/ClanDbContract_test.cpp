#include <char/clandb/ClanDbFactory.hpp>
#include <common/mmo.hpp>

#include "CharacterDbFixture.hpp"
class ClanDbContract : public CharacterDbFixture {
protected:
	std::unique_ptr<ClanDb> db;
	void SetUp() override {
		CharacterDbFixture::SetUp();
		cloneTable("test_clans", "clan");
		cloneTable("test_allies", "clan_alliance");
		cloneTable("test_members", "`char`");
		db = makeClanDb(GetParam(), std::move(sql), connection, "test_clans", "test_allies", "test_members");
		ASSERT_TRUE(db);
	}
};
TEST_P(ClanDbContract, ClanAndAlliances) {
	std::vector<int32> ids;
	clan c{};
	ASSERT_TRUE(db->fetchIds(ids));
	EXPECT_TRUE(ids.empty());
	EXPECT_FALSE(db->fetch(1, c));
	execute(
		"INSERT INTO test_clans "
		"VALUES(1,repeat('N',24),repeat('M',24),repeat('X',24),500),(2,'Other','Leader','prt',50)");
	ASSERT_TRUE(db->fetchIds(ids));
	ASSERT_EQ(ids.size(), 2);
	EXPECT_EQ(ids[0] + ids[1], 3);
	ASSERT_TRUE(db->fetch(1, c));
	EXPECT_EQ(c.id, 1);
	EXPECT_EQ(c.max_member, 500);
	EXPECT_EQ(std::string(c.name, sizeof c.name), std::string(sizeof c.name, 'N'));
	EXPECT_EQ(std::string(c.master, sizeof c.master), std::string(sizeof c.master, 'M'));
	EXPECT_EQ(std::string(c.map, sizeof c.map), std::string(sizeof c.map, 'X'));
	EXPECT_EQ(c.alliance[0].clan_id, 0);
	execute("INSERT INTO test_allies VALUES(1,0,2,'Friend'),(1,1,3,'Enemy')");
	ASSERT_TRUE(db->fetch(1, c));
	for (int i = 0; i < 2; ++i) {
		auto& a = c.alliance[i];
		EXPECT_EQ(a.clan_id, 2 + a.opposition);
		EXPECT_STREQ(a.name, a.opposition ? "Enemy" : "Friend");
	}
	for (int i = 4; i < MAX_CLANALLIANCE + 5; ++i) {
		execute("INSERT INTO test_allies VALUES(1,0," + std::to_string(i) + ",'Extra')");
	}
	ASSERT_TRUE(db->fetch(1, c));
	for (auto& a : c.alliance) {
		EXPECT_GT(a.clan_id, 0);
	}
	execute("DROP TABLE test_allies");
	EXPECT_FALSE(db->fetch(2, c));
	EXPECT_EQ(c.id, 1);
}
TEST_P(ClanDbContract, Membership) {
	execute(
		"INSERT INTO test_members (char_id,name,sex,clan_id,online,last_login) VALUES "
		"(1,'a','M',1,0,'2001-01-01'),(2,'b','M',1,1,'2001-01-01'),(3,'c','M',1,0,NOW()),(4,'d','M',1,0,NULL)");
	ASSERT_TRUE(db->removeInactiveMembers(30));
	EXPECT_EQ("2,3,4", scalar("SELECT GROUP_CONCAT(char_id ORDER BY char_id) FROM test_members WHERE clan_id=1"));
	ASSERT_TRUE(db->removeMember(3));
	EXPECT_EQ("2,4", scalar("SELECT GROUP_CONCAT(char_id ORDER BY char_id) FROM test_members WHERE clan_id=1"));
}
INSTANTIATE_TEST_SUITE_P(Backends, ClanDbContract, databaseBackends());
