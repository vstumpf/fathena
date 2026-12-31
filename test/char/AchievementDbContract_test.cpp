#include <char/achievementdb/AchievementDbFactory.hpp>
#include <common/mmo.hpp>

#include "CharacterDbFixture.hpp"
class AchievementDbContract : public CharacterDbFixture {
protected:
	std::unique_ptr<AchievementDb> db;
	void SetUp() override {
		CharacterDbFixture::SetUp();
		cloneTable("test_ach", "achievement");
		db = makeAchievementDb(GetParam(), std::move(sql), connection, "test_ach");
		ASSERT_TRUE(db);
	}
};
TEST_P(AchievementDbContract, ProgressAndRewards) {
	std::vector<achievement> log;
	ASSERT_TRUE(db->fetch(1, log));
	EXPECT_TRUE(log.empty());
	achievement e{};
	e.achievement_id = 42;
	e.score = 7;
	for (int i = 0; i < MAX_ACHIEVEMENT_OBJECTIVES; ++i) {
		e.count[i] = i + 1;
	}
	ASSERT_TRUE(db->create(1, e));
	EXPECT_FALSE(db->create(1, e));
	EXPECT_EQ("NULL", scalar("SELECT completed FROM test_ach"));
	ASSERT_TRUE(db->fetch(1, log));
	ASSERT_EQ(log.size(), 1);
	EXPECT_EQ(log[0].achievement_id, 42);
	EXPECT_EQ(log[0].completed, 0);
	EXPECT_EQ(log[0].rewarded, 0);
	EXPECT_EQ(log[0].score, 0);
	for (int i = 0; i < MAX_ACHIEVEMENT_OBJECTIVES; ++i) {
		EXPECT_EQ(log[0].count[i], i + 1);
	}
	constexpr time_t reward = 1700000100;
	EXPECT_FALSE(db->claimReward(1, 42, reward));
	EXPECT_FALSE(db->claimReward(1, 9, reward));
	e.completed = 1700000000;
	for (auto& count : e.count) {
		count += 100;
	}
	ASSERT_TRUE(db->update(1, e));
	ASSERT_TRUE(db->create(2, e));
	EXPECT_FALSE(db->claimReward(1, 42, 0));
	EXPECT_TRUE(db->claimReward(1, 42, reward));
	EXPECT_FALSE(db->claimReward(1, 42, reward + 1));
	ASSERT_TRUE(db->fetch(1, log));
	ASSERT_EQ(log.size(), 1);
	EXPECT_EQ(log[0].completed, e.completed);
	EXPECT_EQ(log[0].rewarded, reward);
	for (int i = 0; i < MAX_ACHIEVEMENT_OBJECTIVES; ++i) {
		EXPECT_EQ(log[0].count[i], e.count[i]);
	}
	EXPECT_EQ("NULL", scalar("SELECT rewarded FROM test_ach WHERE char_id=2"));
	e.achievement_id = 43;
	e.rewarded = reward;
	ASSERT_TRUE(db->create(1, e));
	ASSERT_TRUE(db->fetch(1, log));
	EXPECT_EQ(log.size(), 2);
	ASSERT_TRUE(db->remove(1, 42));
	EXPECT_EQ("43", scalar("SELECT id FROM test_ach WHERE char_id=1"));
	ASSERT_TRUE(db->removeAll(1));
	EXPECT_EQ("2", scalar("SELECT char_id FROM test_ach"));
	execute("DROP TABLE test_ach");
	EXPECT_FALSE(db->fetch(1, log));
	EXPECT_TRUE(log.empty());
	EXPECT_FALSE(db->update(1, e));
	EXPECT_FALSE(db->claimReward(1, 42, reward));
}
INSTANTIATE_TEST_SUITE_P(Backends, AchievementDbContract, databaseBackends());
