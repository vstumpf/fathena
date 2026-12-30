#include <gmock/gmock.h>

#include <char/QuestReconciliation.hpp>
#include <char/questdb/QuestDbSql.hpp>

#include "mocks/MockSqlHandle.hpp"
#include "mocks/MockSqlStatement.hpp"

using namespace testing;

namespace {
constexpr uint32 owner = 4000000000u;
constexpr quest first{10, 3000000000u, {1, 2, 3}, Q_ACTIVE};
constexpr quest second{20, 55, {4, 5, 6}, Q_COMPLETE};

class QuestDbSqlTest : public Test {
protected:
	std::unique_ptr<MockSqlHandle> handle = std::make_unique<StrictMock<MockSqlHandle>>();
	MockSqlHandle& sql = *handle;
	QuestDbSql db{std::move(handle), "custom_quest"};
	std::vector<quest> results{first};

	MockSqlStatement& statement() {
		auto stmt = std::make_unique<NiceMock<MockSqlStatement>>();
		auto& ref = *stmt;
		EXPECT_CALL(sql, createStatement()).WillOnce(Return(ByMove(std::move(stmt))));
		return ref;
	}

	void expectRows(std::vector<quest> rows, int end = SQL_NO_DATA) {
		auto& stmt = statement();
		EXPECT_CALL(stmt,
					MOCKprepare(StrEq("SELECT `quest_id`, `state`, `time`, `count1`, `count2`, `count3` FROM "
									  "`custom_quest` WHERE `char_id`=?")));
		EXPECT_CALL(stmt, bindParam(0, SQLDT_UINT32, _, 0)).WillOnce([](auto, auto, void* ptr, auto) {
			EXPECT_EQ(owner, *static_cast<uint32*>(ptr));
			return SQL_SUCCESS;
		});
		EXPECT_CALL(stmt, execute());
		const SqlDataType types[] = {SQLDT_INT32, SQLDT_UINT8, SQLDT_UINT32, SQLDT_INT32, SQLDT_INT32, SQLDT_INT32};
		for (size_t i = 0; i < 6; ++i) {
			EXPECT_CALL(stmt, bindColumn(i, types[i], _, 0))
				.WillOnce(DoAll(SaveArg<2>(&columns[i]), Return(SQL_SUCCESS)));
		}
		for (auto row : rows) {
			EXPECT_CALL(stmt, nextRow()).InSequence(sequence).WillOnce([this, row] {
				*static_cast<int32*>(columns[0]) = row.quest_id;
				*static_cast<e_quest_state*>(columns[1]) = row.state;
				*static_cast<uint32*>(columns[2]) = row.time;
				for (int i = 0; i < 3; ++i) {
					*static_cast<int32*>(columns[3 + i]) = row.count[i];
				}
				return SQL_SUCCESS;
			});
		}
		EXPECT_CALL(stmt, nextRow()).InSequence(sequence).WillOnce(Return(end));
	}
	void* columns[6]{};
	Sequence sequence;
};

TEST_F(QuestDbSqlTest, Empty) {
	expectRows({});
	EXPECT_TRUE(db.fetch(owner, results));
	EXPECT_TRUE(results.empty());
}

TEST_F(QuestDbSqlTest, Single) {
	expectRows({first});
	ASSERT_TRUE(db.fetch(owner, results));
	ASSERT_EQ(results.size(), 1u);
	EXPECT_EQ(results.front().quest_id, 10);
}

TEST_F(QuestDbSqlTest, MapsAllFields) {
	std::vector<quest> rows{first, {16, 88, {0, 7, 9}, Q_INACTIVE}, second};
	expectRows(rows);
	ASSERT_TRUE(db.fetch(owner, results));
	ASSERT_EQ(results.size(), rows.size());
	for (size_t i = 0; i < rows.size(); ++i) {
		EXPECT_EQ(results[i].quest_id, rows[i].quest_id);
		EXPECT_EQ(results[i].time, rows[i].time);
		EXPECT_EQ(results[i].state, rows[i].state);
		EXPECT_THAT(results[i].count, ElementsAreArray(rows[i].count));
	}
}

TEST_F(QuestDbSqlTest, DiscardsPartialResults) {
	expectRows({first}, SQL_ERROR);
	EXPECT_FALSE(db.fetch(owner, results));
	EXPECT_TRUE(results.empty());
}

TEST_F(QuestDbSqlTest, StatementFailures) {
	for (int stage = 0; stage < 4; ++stage) {
		auto& stmt = statement();
		switch (stage) {
			case 0:
				EXPECT_CALL(stmt, MOCKprepare(_)).WillOnce(Return(SQL_ERROR));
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

TEST_F(QuestDbSqlTest, Create) {
	EXPECT_CALL(sql,
				MOCKquery(StrEq("INSERT INTO `custom_quest`(`quest_id`, `char_id`, `state`, `time`, `count1`, "
								"`count2`, `count3`) VALUES ('10', '4000000000', '1', '3000000000', '1', '2', '3')")));
	EXPECT_TRUE(db.create(owner, first));
}

TEST_F(QuestDbSqlTest, UpdatePreservesExpiration) {
	EXPECT_CALL(sql,
				MOCKquery(StrEq("UPDATE `custom_quest` SET `state`='1', `count1`='1', `count2`='2', `count3`='3' WHERE "
								"`quest_id` = '10' AND `char_id` = '4000000000'")));
	EXPECT_TRUE(db.update(owner, first));
}

TEST_F(QuestDbSqlTest, Remove) {
	EXPECT_CALL(sql,
				MOCKquery(StrEq("DELETE FROM `custom_quest` WHERE `quest_id` = '10' AND `char_id` = '4000000000'")));
	EXPECT_TRUE(db.remove(owner, 10));
}

TEST_F(QuestDbSqlTest, RemoveAll) {
	EXPECT_CALL(sql, MOCKquery(StrEq("DELETE FROM `custom_quest` WHERE `char_id` = '4000000000'")));
	EXPECT_TRUE(db.removeAll(owner));
}

TEST_F(QuestDbSqlTest, WriteFailures) {
	EXPECT_CALL(sql, MOCKquery(_)).Times(4).WillRepeatedly(Return(SQL_ERROR));
#ifndef SQL_REMOVE_SHOWDEBUG
	EXPECT_CALL(sql, showDebug_).Times(4);
#endif
	EXPECT_FALSE(db.create(owner, first));
	EXPECT_FALSE(db.update(owner, first));
	EXPECT_FALSE(db.remove(owner, 10));
	EXPECT_FALSE(db.removeAll(owner));
}

class MockQuestDb : public QuestDb {
public:
	MOCK_METHOD(bool, fetch, (uint32, std::vector<quest>&), (override));
	MOCK_METHOD(bool, create, (uint32, const quest&), (override));
	MOCK_METHOD(bool, update, (uint32, const quest&), (override));
	MOCK_METHOD(bool, remove, (uint32, int32), (override));
	MOCK_METHOD(bool, removeAll, (uint32), (override));
};

class ReconciliationTest : public Test {
protected:
	StrictMock<MockQuestDb> db;
	void existing(std::vector<quest> rows) {
		EXPECT_CALL(db, fetch(owner, _)).WillOnce(DoAll(SetArgReferee<1>(rows), Return(true)));
	}
};

TEST_F(ReconciliationTest, UnchangedAndExpirationOnly) {
	existing({first, second});
	auto changed = second;
	changed.time++;
	EXPECT_TRUE(reconcileQuests(db, owner, {changed, first}));
}

TEST_F(ReconciliationTest, MixedChanges) {
	existing({first, second});
	quest added{30, 99, {0, 0, 0}, Q_ACTIVE};
	EXPECT_CALL(db, create(owner, Field(&quest::quest_id, 30))).WillOnce(Return(true));
	EXPECT_CALL(db, remove(owner, 10)).WillOnce(Return(true));
	EXPECT_TRUE(reconcileQuests(db, owner, {second, added}));
}

TEST_F(ReconciliationTest, StateAndCounterChanges) {
	existing({first, second});
	auto state = first;
	state.state = Q_INACTIVE;
	auto counter = second;
	counter.count[2]++;
	EXPECT_CALL(db, update(owner, Field(&quest::state, Q_INACTIVE))).WillOnce(Return(true));
	EXPECT_CALL(db, update(owner, Field(&quest::count, ElementsAre(4, 5, 7)))).WillOnce(Return(true));
	EXPECT_TRUE(reconcileQuests(db, owner, {state, counter}));
}

TEST_F(ReconciliationTest, EmptyLogs) {
	existing({});
	EXPECT_TRUE(reconcileQuests(db, owner, {}));
	existing({first});
	EXPECT_CALL(db, remove(owner, 10)).WillOnce(Return(true));
	EXPECT_TRUE(reconcileQuests(db, owner, {}));
}

TEST_F(ReconciliationTest, FetchFailureStopsWrites) {
	EXPECT_CALL(db, fetch(owner, _)).WillOnce(Return(false));
	EXPECT_FALSE(reconcileQuests(db, owner, {first}));
}

TEST_F(ReconciliationTest, ContinuesAfterWriteFailure) {
	existing({first});
	EXPECT_CALL(db, create(owner, _)).WillOnce(Return(false));
	EXPECT_CALL(db, remove(owner, 10)).WillOnce(Return(true));
	EXPECT_FALSE(reconcileQuests(db, owner, {second}));
}
} // namespace
