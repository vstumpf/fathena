#include <deque>

#include <gtest/gtest.h>

#include <char/mercenarydb/MercenaryDbSql.hpp>
#include <common/mmo.hpp>

#include "mocks/MockSqlHandle.hpp"
#include "mocks/MockSqlStatement.hpp"
using namespace testing;

class MercenaryDbSqlTest : public Test {
protected:
	std::unique_ptr<MockSqlHandle> handle = std::make_unique<StrictMock<MockSqlHandle>>();
	MockSqlHandle& sql = *handle;
	MercenaryDbSql db{std::move(handle), "merc", "owners", "skills"};
	s_mercenary m{0, 42, 9, 10, 11, 4000000000u, 5000000000LL, {}};

	InSequence sequence;
	std::deque<std::string> values;

	void query(const char* statement, int status = SQL_SUCCESS) {
		EXPECT_CALL(sql, MOCKquery(StrEq(statement))).WillOnce(Return(status));
	}
	void row(std::initializer_list<std::string> columns) {
		EXPECT_CALL(sql, nextRow()).WillOnce(Return(SQL_SUCCESS));
		size_t index = 0;
		for (const auto& column : columns) {
			auto& value = values.emplace_back(column);
			EXPECT_CALL(sql, getData(index++, _, _)).WillOnce([&value](size_t, char** data, size_t* len) {
				*data = value.data();
				if (len) {
					*len = value.size();
				}
				return SQL_SUCCESS;
			});
		}
	}
	void finish() {
		EXPECT_CALL(sql, nextRow()).WillOnce(Return(SQL_NO_DATA));
		EXPECT_CALL(sql, freeResult());
	}
	void error() {
		EXPECT_CALL(sql, showDebug_(_, _));
	}
	void select(int status = SQL_SUCCESS) {
		query(
			"SELECT `class`, `hp`, `sp`, `kill_counter`, `life_time` FROM `merc` WHERE `mer_id` = '7' AND `char_id` = "
			"'42'",
			status);
	}
	void load(int status = SQL_SUCCESS) {
		select();
		row({"9", "10", "11", "4000000000", "5000000000"});
		EXPECT_CALL(sql, freeResult());
		query("SELECT `skill`,`tick` FROM `skills` WHERE `mer_id`=7", status);
	}
	void insert(int status = SQL_SUCCESS) {
		query(
			"INSERT INTO `merc` (`char_id`,`class`,`hp`,`sp`,`kill_counter`,`life_time`) VALUES "
			"('42','9','10','11','4000000000','5000000000')",
			status);
		if (status == SQL_SUCCESS) {
			EXPECT_CALL(sql, lastInsertId()).WillOnce(Return(7));
		}
	}
	void update(int status = SQL_SUCCESS) {
		m.mercenary_id = 7;
		query(
			"UPDATE `merc` SET `char_id` = '42', `class` = '9', `hp` = '10', `sp` = '11', `kill_counter` = "
			"'4000000000', `life_time` = '5000000000' WHERE `mer_id` = '7'",
			status);
	}
	void clearSkills(int status = SQL_SUCCESS) {
		query("DELETE FROM `skills` WHERE `mer_id` = '7'", status);
	}
	MockSqlStatement& prepare(int status = SQL_SUCCESS) {
		clearSkills();
		auto stmt = std::make_unique<StrictMock<MockSqlStatement>>();
		auto& ref = *stmt;
		EXPECT_CALL(sql, createStatement()).WillOnce(Return(ByMove(std::move(stmt))));
		EXPECT_CALL(ref, MOCKprepare(StrEq("INSERT INTO `skills` (`mer_id`, `skill`, `tick`) VALUES (7, ?, ?)")))
			.WillOnce(Return(status));
		return ref;
	}
	void saveSkill(MockSqlStatement& stmt, uint16 skill, t_tick tick) {
		EXPECT_CALL(stmt, bindParam(0, SQLDT_UINT16, _, 0)).WillOnce([skill](size_t, SqlDataType, void* data, size_t) {
			EXPECT_EQ(*static_cast<uint16*>(data), skill);
			return SQL_SUCCESS;
		});
		EXPECT_CALL(stmt, bindParam(1, SQLDT_LONGLONG, _, 0)).WillOnce([tick](size_t, SqlDataType, void* data, size_t) {
			EXPECT_EQ(*static_cast<t_tick*>(data), tick);
			return SQL_SUCCESS;
		});
		EXPECT_CALL(stmt, execute()).WillOnce(Return(SQL_SUCCESS));
	}
	void selectOwner() {
		query(
			"SELECT `merc_id`, `arch_calls`, `arch_faith`, `spear_calls`, `spear_faith`, `sword_calls`, `sword_faith` "
			"FROM `owners` WHERE `char_id` = '42'");
	}
};

TEST_F(MercenaryDbSqlTest, FetchWithNoSkills) {
	load();
	finish();
	m = {};
	m.scd[0] = {MC_SKILLBASE, 1};
	ASSERT_TRUE(db.fetch(7, 42, m));
	EXPECT_EQ(m.mercenary_id, 7);
	EXPECT_EQ(m.char_id, 42u);
	EXPECT_EQ(m.class_, 9);
	EXPECT_EQ(m.hp, 10);
	EXPECT_EQ(m.sp, 11);
	EXPECT_EQ(m.kill_count, 4000000000u);
	EXPECT_EQ(m.life_time, 5000000000LL);
	EXPECT_EQ(m.scd[0].skill_id, 0);
}

TEST_F(MercenaryDbSqlTest, FiltersInvalidSkills) {
	load();
	row({std::to_string(MC_SKILLBASE - 1)});
	row({std::to_string(MC_SKILLBASE), "6000000000"});
	row({std::to_string(MC_SKILLBASE + MAX_MERCSKILL)});
	row({std::to_string(MC_SKILLBASE + 65536)});
	row({std::to_string(MC_SKILLBASE + MAX_MERCSKILL - 1), "8"});
	finish();
	ASSERT_TRUE(db.fetch(7, 42, m));
	EXPECT_EQ(m.scd[0].skill_id, MC_SKILLBASE);
	EXPECT_EQ(m.scd[0].tick, 6000000000LL);
	EXPECT_EQ(m.scd[1].skill_id, MC_SKILLBASE + MAX_MERCSKILL - 1);
	EXPECT_EQ(m.scd[1].tick, 8);
	EXPECT_EQ(m.scd[2].skill_id, 0);
}

TEST_F(MercenaryDbSqlTest, BoundsSkills) {
	load();
	for (int i = 0; i < MAX_SKILLCOOLDOWN; ++i) {
		row({"8201", std::to_string(i + 1)});
	}
	EXPECT_CALL(sql, nextRow()).WillOnce(Return(SQL_SUCCESS));
	EXPECT_CALL(sql, freeResult());
	ASSERT_TRUE(db.fetch(7, 42, m));
	EXPECT_EQ(m.scd[MAX_SKILLCOOLDOWN - 1].tick, MAX_SKILLCOOLDOWN);
}

TEST_F(MercenaryDbSqlTest, MissingMercenary) {
	select();
	finish();
	EXPECT_FALSE(db.fetch(7, 42, m));
	EXPECT_EQ(m.mercenary_id, 7);
	EXPECT_EQ(m.char_id, 42u);
	EXPECT_EQ(m.hp, 0);
}

TEST_F(MercenaryDbSqlTest, FetchFailure) {
	select(SQL_ERROR);
	error();
	EXPECT_FALSE(db.fetch(7, 42, m));
}

TEST_F(MercenaryDbSqlTest, IncompleteRecord) {
	select();
	row({"1"});
	EXPECT_CALL(sql, getData(1, _, _)).WillOnce(Return(SQL_ERROR));
	error();
	EXPECT_CALL(sql, freeResult());
	EXPECT_FALSE(db.fetch(7, 42, m));
}

TEST_F(MercenaryDbSqlTest, SkillQueryFailure) {
	load(SQL_ERROR);
	error();
	EXPECT_FALSE(db.fetch(7, 42, m));
}

TEST_F(MercenaryDbSqlTest, SkillRowFailure) {
	load();
	EXPECT_CALL(sql, nextRow()).WillOnce(Return(SQL_ERROR));
	error();
	EXPECT_CALL(sql, freeResult());
	EXPECT_FALSE(db.fetch(7, 42, m));
}

TEST_F(MercenaryDbSqlTest, CreateAndReuseStatement) {
	insert();
	auto& stmt = prepare();
	m.scd[0] = {0, 1};
	m.scd[1] = {8201, 0};
	m.scd[2] = {8202, 6000000000LL};
	m.scd[MAX_SKILLCOOLDOWN - 1] = {8203, 33};
	saveSkill(stmt, 8202, 6000000000LL);
	saveSkill(stmt, 8203, 33);
	EXPECT_TRUE(db.create(m));
	EXPECT_EQ(m.mercenary_id, 7);
}

TEST_F(MercenaryDbSqlTest, UpdateClearsSkills) {
	update();
	prepare();
	EXPECT_TRUE(db.update(m));
}

TEST_F(MercenaryDbSqlTest, CreateFailure) {
	insert(SQL_ERROR);
	error();
	EXPECT_FALSE(db.create(m));
	EXPECT_EQ(m.mercenary_id, 0);
}

TEST_F(MercenaryDbSqlTest, UpdateFailure) {
	update(SQL_ERROR);
	error();
	EXPECT_FALSE(db.update(m));
}

TEST_F(MercenaryDbSqlTest, RetainsIdAfterCooldownDeleteFailure) {
	insert();
	clearSkills(SQL_ERROR);
	error();
	EXPECT_FALSE(db.create(m));
	EXPECT_EQ(m.mercenary_id, 7);
}

class StatementFailure : public MercenaryDbSqlTest, public WithParamInterface<int> {};
TEST_P(StatementFailure, StopsAtFailedOperation) {
	update();
	m.scd[0] = {8201, 9};
	int step = GetParam();
	auto& stmt = prepare(step == 0 ? SQL_ERROR : SQL_SUCCESS);
	if (step >= 1) {
		EXPECT_CALL(stmt, bindParam(0, SQLDT_UINT16, _, 0)).WillOnce(Return(step == 1 ? SQL_ERROR : SQL_SUCCESS));
	}
	if (step >= 2) {
		EXPECT_CALL(stmt, bindParam(1, SQLDT_LONGLONG, _, 0)).WillOnce(Return(step == 2 ? SQL_ERROR : SQL_SUCCESS));
	}
	if (step >= 3) {
		EXPECT_CALL(stmt, execute()).WillOnce(Return(SQL_ERROR));
	}
	EXPECT_CALL(stmt, showDebug_(_, _));
	EXPECT_FALSE(db.update(m));
}
INSTANTIATE_TEST_SUITE_P(Cooldowns, StatementFailure, Range(0, 4));

TEST_F(MercenaryDbSqlTest, FetchOwner) {
	selectOwner();
	row({"7", "1", "2", "3", "4", "5", "6"});
	EXPECT_CALL(sql, freeResult());
	MercenaryOwner owner;
	ASSERT_TRUE(db.fetchOwner(42, owner));
	EXPECT_EQ(owner.mercenaryId, 7);
	EXPECT_EQ(owner.archCalls, 1);
	EXPECT_EQ(owner.archFaith, 2);
	EXPECT_EQ(owner.spearCalls, 3);
	EXPECT_EQ(owner.spearFaith, 4);
	EXPECT_EQ(owner.swordCalls, 5);
	EXPECT_EQ(owner.swordFaith, 6);
}

TEST_F(MercenaryDbSqlTest, MissingOwner) {
	selectOwner();
	finish();
	MercenaryOwner owner{7};
	EXPECT_FALSE(db.fetchOwner(42, owner));
	EXPECT_EQ(owner.mercenaryId, 7);
}

TEST_F(MercenaryDbSqlTest, SaveOwner) {
	const char* replace =
		"REPLACE INTO `owners` (`char_id`, `merc_id`, `arch_calls`, `arch_faith`, `spear_calls`, `spear_faith`, "
		"`sword_calls`, `sword_faith`) VALUES ('42', '7', '1', '2', '3', '4', '5', '6')";
	MercenaryOwner owner{7, 1, 2, 3, 4, 5, 6};
	query(replace);
	EXPECT_TRUE(db.saveOwner(42, owner));
	query(replace, SQL_ERROR);
	error();
	EXPECT_FALSE(db.saveOwner(42, owner));
}

TEST_F(MercenaryDbSqlTest, Remove) {
	clearSkills();
	query("DELETE FROM `merc` WHERE `mer_id` = '7'");
	EXPECT_TRUE(db.remove(7));
	clearSkills(SQL_ERROR);
	error();
	EXPECT_FALSE(db.remove(7));
	clearSkills();
	query("DELETE FROM `merc` WHERE `mer_id` = '7'", SQL_ERROR);
	error();
	EXPECT_FALSE(db.remove(7));
}

class CharacterCleanup : public MercenaryDbSqlTest, public WithParamInterface<int> {};
TEST_P(CharacterCleanup, AttemptsEveryQuery) {
	const char* statements[] = {
		"DELETE FROM `skills` WHERE `mer_id` IN (SELECT `mer_id` FROM `merc` WHERE `char_id` = '42' UNION SELECT "
		"`merc_id` FROM `owners` WHERE `char_id` = '42')",
		"DELETE FROM `owners` WHERE `char_id` = '42'",
		"DELETE FROM `merc` WHERE `char_id` = '42'"};
	for (int i = 0; i < 3; ++i) {
		bool failed = GetParam() & (1 << i);
		query(statements[i], failed ? SQL_ERROR : SQL_SUCCESS);
		if (failed) {
			error();
		}
	}
	EXPECT_EQ(db.removeAll(42), GetParam() == 0);
}
INSTANTIATE_TEST_SUITE_P(Deletion, CharacterCleanup, Range(0, 8));
