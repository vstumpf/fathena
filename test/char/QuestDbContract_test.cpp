#include <char/questdb/QuestDbFactory.hpp>
#include <common/mmo.hpp>

#include "CharacterDbFixture.hpp"
class QuestDbContract : public CharacterDbFixture {
protected:
	std::unique_ptr<QuestDb> db;
	void SetUp() override {
		CharacterDbFixture::SetUp();
		cloneTable("test_quests", "quest");
		db = makeQuestDb(GetParam(), std::move(sql), connection, "test_quests");
		ASSERT_TRUE(db);
	}
};
TEST_P(QuestDbContract, Logs) {
	std::vector<quest> log;
	ASSERT_TRUE(db->fetch(1, log));
	EXPECT_TRUE(log.empty());
	quest e{7, 4000000000u, {11, 12, 13}, Q_INACTIVE};
	ASSERT_TRUE(db->create(1, e));
	EXPECT_FALSE(db->create(1, e));
	ASSERT_TRUE(db->create(2, e));
	for (auto state : {Q_INACTIVE, Q_ACTIVE, Q_COMPLETE}) {
		e.state = state;
		e.time = 0;
		++e.count[0];
		ASSERT_TRUE(db->update(1, e));
		ASSERT_TRUE(db->fetch(1, log));
		ASSERT_EQ(log.size(), 1);
		EXPECT_EQ(log[0].quest_id, 7);
		EXPECT_EQ(log[0].state, state);
		EXPECT_EQ(log[0].time, 4000000000u);
		for (int i = 0; i < 3; ++i) {
			EXPECT_EQ(log[0].count[i], e.count[i]);
		}
	}
	e.quest_id = 8;
	ASSERT_TRUE(db->create(1, e));
	ASSERT_TRUE(db->fetch(1, log));
	ASSERT_EQ(log.size(), 2);
	ASSERT_TRUE(db->remove(1, 7));
	ASSERT_TRUE(db->fetch(1, log));
	ASSERT_EQ(log.size(), 1);
	EXPECT_EQ(log[0].quest_id, 8);
	ASSERT_TRUE(db->removeAll(1));
	EXPECT_EQ("2", scalar("SELECT char_id FROM test_quests"));
	execute("DROP TABLE test_quests");
	EXPECT_FALSE(db->fetch(1, log));
	EXPECT_TRUE(log.empty());
}
INSTANTIATE_TEST_SUITE_P(Backends, QuestDbContract, databaseBackends());
