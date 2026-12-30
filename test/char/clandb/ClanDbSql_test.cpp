#include <deque>

#include <gtest/gtest.h>

#include <char/clandb/ClanDbSql.hpp>
#include <common/mmo.hpp>

#include "mocks/MockSqlHandle.hpp"

using namespace testing;

class ClanDbSqlTest : public Test {
protected:
	std::unique_ptr<MockSqlHandle> handle = std::make_unique<StrictMock<MockSqlHandle>>();
	MockSqlHandle& sql = *handle;
	ClanDbSql db{std::move(handle), "groups", "relations", "players"};
	clan entry{};
	std::vector<int32> ids{99};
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
	void clanQuery(int status = SQL_SUCCESS) {
		query("SELECT `name`, `master`, `mapname`, `max_member` FROM `groups` WHERE `clan_id`='7'", status);
	}
	void allianceQuery(int status = SQL_SUCCESS) {
		EXPECT_CALL(sql, freeResult());
		query("SELECT `opposition`,`alliance_id`,`name` FROM `relations` WHERE `clan_id`='7'", status);
	}
	void loadClan(int allianceStatus = SQL_SUCCESS) {
		clanQuery();
		row({"Red", "Leader", "prontera", "42"});
		allianceQuery(allianceStatus);
	}
};

TEST_F(ClanDbSqlTest, EmptyIds) {
	query("SELECT `clan_id` FROM `groups`");
	finish();
	ASSERT_TRUE(db.fetchIds(ids));
	EXPECT_TRUE(ids.empty());
}

TEST_F(ClanDbSqlTest, MultipleIds) {
	query("SELECT `clan_id` FROM `groups`");
	row({"3"});
	row({"7"});
	finish();
	ASSERT_TRUE(db.fetchIds(ids));
	EXPECT_THAT(ids, ElementsAre(3, 7));
}

TEST_F(ClanDbSqlTest, IdQueryFailure) {
	query("SELECT `clan_id` FROM `groups`", SQL_ERROR);
	error();
	EXPECT_FALSE(db.fetchIds(ids));
}

TEST_F(ClanDbSqlTest, IncompleteIds) {
	query("SELECT `clan_id` FROM `groups`");
	row({"3"});
	EXPECT_CALL(sql, nextRow()).WillOnce(Return(SQL_ERROR));
	error();
	EXPECT_CALL(sql, freeResult());
	EXPECT_FALSE(db.fetchIds(ids));
	EXPECT_THAT(ids, ElementsAre(99));
}

TEST_F(ClanDbSqlTest, MapsClanAndAlliances) {
	loadClan();
	row({"0", "5", "Green"});
	row({"1", "9", "Blue"});
	finish();
	entry.connect_member = 2;
	ASSERT_TRUE(db.fetch(7, entry));
	EXPECT_EQ(entry.id, 7);
	EXPECT_STREQ(entry.name, "Red");
	EXPECT_STREQ(entry.master, "Leader");
	EXPECT_STREQ(entry.map, "prontera");
	EXPECT_EQ(entry.max_member, 42);
	EXPECT_EQ(entry.connect_member, 0);
	EXPECT_EQ(entry.alliance[0].opposition, 0);
	EXPECT_EQ(entry.alliance[0].clan_id, 5);
	EXPECT_STREQ(entry.alliance[0].name, "Green");
	EXPECT_EQ(entry.alliance[1].opposition, 1);
	EXPECT_EQ(entry.alliance[1].clan_id, 9);
	EXPECT_STREQ(entry.alliance[1].name, "Blue");
}

TEST_F(ClanDbSqlTest, EmptyAlliances) {
	loadClan();
	finish();
	entry.alliance[0].clan_id = 42;
	ASSERT_TRUE(db.fetch(7, entry));
	EXPECT_EQ(entry.alliance[0].clan_id, 0);
}

TEST_F(ClanDbSqlTest, BoundsFixedWidthFields) {
	const std::string name(NAME_LENGTH, 'N'), master(NAME_LENGTH, 'M'), map(MAP_NAME_LENGTH_EXT, 'P');
	clanQuery();
	row({name, master, map, "12"});
	allianceQuery();
	row({"1", "2", name + "excess"});
	finish();
	ASSERT_TRUE(db.fetch(7, entry));
	EXPECT_EQ(std::string(entry.name, sizeof(entry.name)), name);
	EXPECT_EQ(std::string(entry.master, sizeof(entry.master)), master);
	EXPECT_EQ(std::string(entry.map, sizeof(entry.map)), map);
	EXPECT_EQ(std::string(entry.alliance[0].name, NAME_LENGTH), name);
	EXPECT_EQ(entry.alliance[1].opposition, 0);
}

class AllianceLimitTest : public ClanDbSqlTest, public WithParamInterface<int> {};
TEST_P(AllianceLimitTest, StopsAtCapacity) {
	loadClan();
	for (int i = 0; i < MAX_CLANALLIANCE; ++i) {
		row({"0", std::to_string(i + 1), "Ally"});
	}
	int consumed = MAX_CLANALLIANCE;
	EXPECT_CALL(sql, nextRow()).Times(AtMost(1)).WillOnce([&]() {
		return consumed++ < GetParam() ? SQL_SUCCESS : SQL_NO_DATA;
	});
	EXPECT_CALL(sql, freeResult());
	ASSERT_TRUE(db.fetch(7, entry));
	EXPECT_EQ(consumed, MAX_CLANALLIANCE);
	EXPECT_EQ(entry.alliance[MAX_CLANALLIANCE - 1].clan_id, MAX_CLANALLIANCE);
}
INSTANTIATE_TEST_SUITE_P(FullAndExcess, AllianceLimitTest, Values(MAX_CLANALLIANCE, MAX_CLANALLIANCE + 1));

TEST_F(ClanDbSqlTest, MissingClan) {
	clanQuery();
	finish();
	EXPECT_FALSE(db.fetch(7, entry));
}

TEST_F(ClanDbSqlTest, ClanQueryFailure) {
	clanQuery(SQL_ERROR);
	error();
	EXPECT_FALSE(db.fetch(7, entry));
}

TEST_F(ClanDbSqlTest, IncompleteClan) {
	clanQuery();
	row({"Red"});
	EXPECT_CALL(sql, getData(1, _, _)).WillOnce(Return(SQL_ERROR));
	error();
	EXPECT_CALL(sql, freeResult());
	EXPECT_FALSE(db.fetch(7, entry));
	EXPECT_EQ(entry.id, 0);
}

TEST_F(ClanDbSqlTest, AllianceQueryFailure) {
	loadClan(SQL_ERROR);
	error();
	entry.id = 42;
	EXPECT_FALSE(db.fetch(7, entry));
	EXPECT_EQ(entry.id, 42);
}

TEST_F(ClanDbSqlTest, IncompleteAlliance) {
	loadClan();
	row({"1", "9"});
	EXPECT_CALL(sql, getData(2, _, _)).WillOnce(Return(SQL_ERROR));
	error();
	EXPECT_CALL(sql, freeResult());
	EXPECT_FALSE(db.fetch(7, entry));
	EXPECT_EQ(entry.id, 0);
}

TEST_F(ClanDbSqlTest, RemoveMember) {
	const char* statement = "UPDATE `players` SET `clan_id` = '0' WHERE `char_id` = '4000000000'";
	query(statement);
	EXPECT_TRUE(db.removeMember(4000000000u));
	query(statement, SQL_ERROR);
	error();
	EXPECT_FALSE(db.removeMember(4000000000u));
}

TEST_F(ClanDbSqlTest, RemoveInactiveMembers) {
	const char* statement =
		"UPDATE `players` SET `clan_id`='0' WHERE `online`='0' AND `clan_id`<>'0' AND `last_login` IS NOT NULL AND "
		"`last_login` <= NOW() - INTERVAL 23 DAY";
	query(statement);
	EXPECT_TRUE(db.removeInactiveMembers(23));
	query(statement, SQL_ERROR);
	error();
	EXPECT_FALSE(db.removeInactiveMembers(23));
}
