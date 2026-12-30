#include <gmock/gmock.h>

#include <char/AchievementReconciliation.hpp>
#include <char/achievementdb/AchievementDbSql.hpp>

#include "mocks/MockSqlHandle.hpp"
#include "mocks/MockSqlStatement.hpp"

using namespace testing;

namespace {
constexpr uint32 owner = 4000000000u;
constexpr achievement first{10, {1, 2, 3, 4, 5, 6, 7, 8, 9, 10}, 3000000000u, 0, 100};
constexpr achievement second{20, {}, 55, 88, 0};

class AchievementDbSqlTest : public Test {
protected:
	std::unique_ptr<MockSqlHandle> handle = std::make_unique<StrictMock<MockSqlHandle>>();
	MockSqlHandle& sql = *handle;
	AchievementDbSql db{std::move(handle), "custom_achievement"};
	std::vector<achievement> results{first};

	MockSqlStatement& statement() {
		auto stmt = std::make_unique<NiceMock<MockSqlStatement>>();
		auto& ref = *stmt;
		EXPECT_CALL(sql, createStatement()).WillOnce(Return(ByMove(std::move(stmt))));
		return ref;
	}

	void expectRows(std::vector<achievement> rows, int end = SQL_NO_DATA) {
		auto& stmt = statement();
		EXPECT_CALL(stmt,
					prepareStr(StrEq(
						"SELECT `id`, COALESCE(UNIX_TIMESTAMP(`completed`),0), COALESCE(UNIX_TIMESTAMP(`rewarded`),0), "
						"`count1`, `count2`, `count3`, `count4`, `count5`, `count6`, `count7`, `count8`, `count9`, "
						"`count10` FROM `custom_achievement` WHERE `char_id`=?")));
		EXPECT_CALL(stmt, bindParam(0, SQLDT_UINT32, _, 0)).WillOnce([](auto, auto, void* ptr, auto) {
			EXPECT_EQ(owner, *static_cast<uint32*>(ptr));
			return SQL_SUCCESS;
		});
		EXPECT_CALL(stmt, execute());
		for (size_t i = 0; i < std::size(columns); ++i) {
			EXPECT_CALL(stmt, bindColumn(i, i == 1 || i == 2 ? SQLDT_UINT64 : SQLDT_INT32, _, 0))
				.WillOnce(DoAll(SaveArg<2>(&columns[i]), Return(SQL_SUCCESS)));
		}
		for (auto row : rows) {
			EXPECT_CALL(stmt, nextRow()).InSequence(sequence).WillOnce([this, row] {
				*static_cast<int32*>(columns[0]) = row.achievement_id;
				*static_cast<uint64*>(columns[1]) = row.completed;
				*static_cast<uint64*>(columns[2]) = row.rewarded;
				for (int i = 0; i < MAX_ACHIEVEMENT_OBJECTIVES; ++i) {
					*static_cast<int32*>(columns[3 + i]) = row.count[i];
				}
				return SQL_SUCCESS;
			});
		}
		EXPECT_CALL(stmt, nextRow()).InSequence(sequence).WillOnce(Return(end));
	}
	void* columns[3 + MAX_ACHIEVEMENT_OBJECTIVES]{};
	Sequence sequence;
};

TEST_F(AchievementDbSqlTest, Empty) {
	expectRows({});
	EXPECT_TRUE(db.fetch(owner, results));
	EXPECT_TRUE(results.empty());
}

TEST_F(AchievementDbSqlTest, Single) {
	expectRows({first});
	ASSERT_TRUE(db.fetch(owner, results));
	ASSERT_EQ(results.size(), 1u);
	EXPECT_EQ(results.front().achievement_id, 10);
}

TEST_F(AchievementDbSqlTest, MapsAllFields) {
	std::vector<achievement> rows{first, {16, {0, 7, 9}, 0, 0, 0}, second};
	expectRows(rows);
	ASSERT_TRUE(db.fetch(owner, results));
	ASSERT_EQ(results.size(), rows.size());
	for (size_t i = 0; i < rows.size(); ++i) {
		EXPECT_EQ(results[i].achievement_id, rows[i].achievement_id);
		EXPECT_EQ(results[i].completed, rows[i].completed);
		EXPECT_EQ(results[i].rewarded, rows[i].rewarded);
		EXPECT_EQ(results[i].score, 0);
		EXPECT_THAT(results[i].count, ElementsAreArray(rows[i].count));
	}
}

TEST_F(AchievementDbSqlTest, DiscardsPartialResults) {
	expectRows({first}, SQL_ERROR);
	EXPECT_FALSE(db.fetch(owner, results));
	EXPECT_TRUE(results.empty());
}

TEST_F(AchievementDbSqlTest, StatementFailures) {
	for (int stage = 0; stage < 4; ++stage) {
		auto& stmt = statement();
		switch (stage) {
			case 0:
				EXPECT_CALL(stmt, prepareStr(_)).WillOnce(Return(SQL_ERROR));
				break;
			case 1:
				EXPECT_CALL(stmt, bindParam).WillOnce(Return(SQL_ERROR));
				break;
			case 2:
				EXPECT_CALL(stmt, execute()).WillOnce(Return(SQL_ERROR));
				break;
			case 3:
				EXPECT_CALL(stmt, bindColumn).WillOnce(Return(SQL_ERROR));
				break;
		}
		EXPECT_CALL(stmt, nextRow()).Times(0);
		EXPECT_FALSE(db.fetch(owner, results));
		EXPECT_TRUE(results.empty());
	}
}

TEST_F(AchievementDbSqlTest, Create) {
	EXPECT_CALL(
		sql,
		queryStr(StrEq("INSERT INTO `custom_achievement` (`char_id`, `id`, `completed`, `rewarded`, `count1`, "
					   "`count2`, `count3`, `count4`, `count5`, `count6`, `count7`, `count8`, `count9`, `count10`) "
					   "VALUES (4000000000, 10, FROM_UNIXTIME(3000000000), NULL, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10)")));
	EXPECT_TRUE(db.create(owner, first));
}

TEST_F(AchievementDbSqlTest, Update) {
	auto entry = first;
	entry.completed = 0;
	entry.rewarded = 88;
	EXPECT_CALL(sql,
				queryStr(StrEq("UPDATE `custom_achievement` SET `completed`=NULL, `rewarded`=FROM_UNIXTIME(88), "
							   "`count1`=1, `count2`=2, `count3`=3, `count4`=4, `count5`=5, `count6`=6, `count7`=7, "
							   "`count8`=8, `count9`=9, `count10`=10 WHERE `char_id`=4000000000 AND `id`=10")));
	EXPECT_TRUE(db.update(owner, entry));
}

TEST_F(AchievementDbSqlTest, Remove) {
	EXPECT_CALL(sql, queryStr(StrEq("DELETE FROM `custom_achievement` WHERE `char_id`=4000000000 AND `id`=10")));
	EXPECT_TRUE(db.remove(owner, 10));
}

TEST_F(AchievementDbSqlTest, RemoveAll) {
	EXPECT_CALL(sql, queryStr(StrEq("DELETE FROM `custom_achievement` WHERE `char_id`=4000000000")));
	EXPECT_TRUE(db.removeAll(owner));
}

TEST_F(AchievementDbSqlTest, RewardRequiresCompletedAndUnclaimedRow) {
	EXPECT_CALL(sql,
				queryStr(StrEq("UPDATE `custom_achievement` SET `rewarded`=FROM_UNIXTIME(99) WHERE "
							   "`char_id`=4000000000 AND `id`=10 AND `completed` IS NOT NULL AND `rewarded` IS NULL")))
		.Times(2);
	EXPECT_CALL(sql, numRowsAffected()).WillOnce(Return(1)).WillOnce(Return(0));
	EXPECT_TRUE(db.claimReward(owner, 10, 99));
	EXPECT_FALSE(db.claimReward(owner, 10, 99));
}

TEST_F(AchievementDbSqlTest, WriteFailures) {
	EXPECT_CALL(sql, queryStr(_)).Times(5).WillRepeatedly(Return(SQL_ERROR));
#ifndef SQL_REMOVE_SHOWDEBUG
	EXPECT_CALL(sql, showDebug_).Times(5);
#endif
	EXPECT_FALSE(db.create(owner, first));
	EXPECT_FALSE(db.update(owner, first));
	EXPECT_FALSE(db.remove(owner, 10));
	EXPECT_FALSE(db.removeAll(owner));
	EXPECT_FALSE(db.claimReward(owner, 10, 99));
}

class MockAchievementDb : public AchievementDb {
public:
	MOCK_METHOD(bool, fetch, (uint32, std::vector<achievement>&), (override));
	MOCK_METHOD(bool, create, (uint32, const achievement&), (override));
	MOCK_METHOD(bool, update, (uint32, const achievement&), (override));
	MOCK_METHOD(bool, remove, (uint32, int32), (override));
	MOCK_METHOD(bool, claimReward, (uint32, int32, time_t), (override));
	MOCK_METHOD(bool, removeAll, (uint32), (override));
};

class ReconciliationTest : public Test {
protected:
	StrictMock<MockAchievementDb> db;
	void existing(std::vector<achievement> rows) {
		EXPECT_CALL(db, fetch(owner, _)).WillOnce(DoAll(SetArgReferee<1>(rows), Return(true)));
	}
};

TEST(AchievementSnapshot, RequiresHeaderAndWholeEntries) {
	EXPECT_FALSE(validAchievementSnapshotLength(7));
	EXPECT_FALSE(validAchievementSnapshotLength(9));
	EXPECT_FALSE(validAchievementSnapshotLength(8 + sizeof(achievement) - 1));
	EXPECT_TRUE(validAchievementSnapshotLength(8));
	EXPECT_TRUE(validAchievementSnapshotLength(8 + 2 * sizeof(achievement)));
}

TEST_F(ReconciliationTest, UnchangedAndScoreOnly) {
	existing({first, second});
	auto changed = first;
	changed.score++;
	EXPECT_TRUE(reconcileAchievements(db, owner, {second, changed}));
}

TEST_F(ReconciliationTest, CreatesProgressAndTimestampsAndRemovesOmitted) {
	existing({{30}});
	auto progress = first;
	progress.completed = 0;
	EXPECT_CALL(db, create(owner, Field(&achievement::achievement_id, 10))).WillOnce(Return(true));
	EXPECT_CALL(db, create(owner, Field(&achievement::achievement_id, 20))).WillOnce(Return(true));
	EXPECT_CALL(db, remove(owner, 30)).WillOnce(Return(true));
	EXPECT_TRUE(reconcileAchievements(db, owner, {progress, second, {0, {1}}, {40}}));
}

TEST_F(ReconciliationTest, UpdatesCounterOrTimestampChanges) {
	auto changed = first;
	changed.count[MAX_ACHIEVEMENT_OBJECTIVES - 1]++;
	auto completed = first;
	completed.completed++;
	auto rewarded = first;
	rewarded.rewarded = 99;
	for (const auto& entry : {changed, completed, rewarded}) {
		existing({first});
		EXPECT_CALL(db, update(owner, Field(&achievement::achievement_id, 10))).WillOnce(Return(true));
		EXPECT_TRUE(reconcileAchievements(db, owner, {entry}));
	}
}

TEST_F(ReconciliationTest, EmptySnapshot) {
	existing({first, second});
	EXPECT_CALL(db, remove(owner, 10)).WillOnce(Return(true));
	EXPECT_CALL(db, remove(owner, 20)).WillOnce(Return(true));
	EXPECT_TRUE(reconcileAchievements(db, owner, {}));
}

TEST_F(ReconciliationTest, FetchFailurePreventsWrites) {
	EXPECT_CALL(db, fetch(owner, _)).WillOnce(Return(false));
	EXPECT_FALSE(reconcileAchievements(db, owner, {first}));
}

TEST_F(ReconciliationTest, CreateFailureStopsBeforeRemoval) {
	existing({first});
	EXPECT_CALL(db, create(owner, _)).WillOnce(Return(false));
	EXPECT_FALSE(reconcileAchievements(db, owner, {second}));
}

TEST_F(ReconciliationTest, UpdateFailureStopsBeforeRemoval) {
	existing({first, second});
	auto changed = first;
	changed.rewarded = 100;
	EXPECT_CALL(db, update(owner, _)).WillOnce(Return(false));
	EXPECT_FALSE(reconcileAchievements(db, owner, {changed}));
}

TEST_F(ReconciliationTest, DeleteFailureStopsImmediately) {
	existing({first, second});
	EXPECT_CALL(db, remove(owner, 10)).WillOnce(Return(false));
	EXPECT_FALSE(reconcileAchievements(db, owner, {}));
}
} // namespace
