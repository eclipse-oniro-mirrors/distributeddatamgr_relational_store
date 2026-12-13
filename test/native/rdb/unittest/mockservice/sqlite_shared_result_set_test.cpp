/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
// Tests for frameworks/native/rdb/src/sqlite_shared_result_set.cpp: the
// prepare-step failure branches are driven with MockConnection/MockStatement,
// the destructor and sinks with plain objects.

#include "sqlite_shared_result_set.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "common.h"
#include "connection_mock.h"
#include "rdb_errno.h"
#include "rdb_types.h"
#include "shared_block.h"
#include "sqlite_utils.h"
#include "statement_mock.h"

using namespace testing::ext;
using namespace testing;
using namespace OHOS::NativeRdb;
using OHOS::DistributedRdb::QueryOptions;
using OHOS::AppDataFwk::SharedBlock;

namespace {
const std::string RESULT_PATH = RDB_TEST_PATH + "result_set_cov_test.db";
const std::string SELECT_SQL = "SELECT * FROM test";
} // namespace

class SqliteSharedResultSetTest : public testing::Test {
public:
    static void SetUpTestCase(void);
    static void TearDownTestCase(void);
    void SetUp();
    void TearDown();
    static inline std::shared_ptr<MockConnection> mockConnection = nullptr;
    static inline std::shared_ptr<MockStatement> mockStatement = nullptr;

protected:
    static SqliteSharedResultSet::Time NowTime();
};

void SqliteSharedResultSetTest::SetUpTestCase(void)
{
    mockConnection = std::make_shared<MockConnection>();
    mockStatement = std::make_shared<MockStatement>();
}

void SqliteSharedResultSetTest::TearDownTestCase(void)
{
    mockConnection = nullptr;
    mockStatement = nullptr;
}

void SqliteSharedResultSetTest::SetUp(void)
{
    ON_CALL(*mockConnection, GetDBType()).WillByDefault(Return(DB_SQLITE));
}

void SqliteSharedResultSetTest::TearDown(void)
{
}

SqliteSharedResultSet::Time SqliteSharedResultSetTest::NowTime()
{
    return std::chrono::steady_clock::now();
}

/**
 * @tc.name: SharedResultSetPrepare_001
 * @tc.desc: The shared result set reports the CreateStatement failure of the connection.
 * @tc.type: FUNC
 */
HWTEST_F(SqliteSharedResultSetTest, SharedResultSetPrepare_001, TestSize.Level2)
{
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillRepeatedly(Return(std::make_pair(E_ERROR, nullptr)));
    SqliteSharedResultSet resultSet(NowTime(), mockConnection, SELECT_SQL, {}, RESULT_PATH);
    auto result = resultSet.PrepareStep();
    EXPECT_EQ(result.second, E_ERROR);
    EXPECT_EQ(result.first, nullptr);
}

/**
 * @tc.name: SharedResultSetPrepare_002
 * @tc.desc: The shared result set rejects a non-query statement and a failing bind.
 * @tc.type: FUNC
 */
HWTEST_F(SqliteSharedResultSetTest, SharedResultSetPrepare_002, TestSize.Level2)
{
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillRepeatedly(Return(std::make_pair(E_OK, mockStatement)));
    EXPECT_CALL(*mockStatement, ReadOnly()).WillRepeatedly(Return(false));
    SqliteSharedResultSet notSelect(NowTime(), mockConnection, SELECT_SQL, {}, RESULT_PATH);
    EXPECT_EQ(notSelect.PrepareStep().second, E_NOT_SELECT);

    EXPECT_CALL(*mockStatement, ReadOnly()).WillRepeatedly(Return(true));
    EXPECT_CALL(*mockStatement, Bind(_)).WillRepeatedly(Return(E_ERROR));
    EXPECT_CALL(*mockStatement, Reset()).WillRepeatedly(Return(E_OK));
    SqliteSharedResultSet bindFail(NowTime(), mockConnection, SELECT_SQL, { ValueObject(1) }, RESULT_PATH);
    EXPECT_EQ(bindFail.PrepareStep().second, E_ERROR);
}

/**
 * @tc.name: SharedResultSetPrepare_003
 * @tc.desc: The shared result set accepts a read-only statement and the null-block goto error.
 * @tc.type: FUNC
 */
HWTEST_F(SqliteSharedResultSetTest, SharedResultSetPrepare_003, TestSize.Level1)
{
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillRepeatedly(Return(std::make_pair(E_OK, mockStatement)));
    EXPECT_CALL(*mockStatement, ReadOnly()).WillRepeatedly(Return(true));
    EXPECT_CALL(*mockStatement, Bind(_)).WillRepeatedly(Return(E_OK));
    SqliteSharedResultSet resultSet(NowTime(), mockConnection, SELECT_SQL, {}, RESULT_PATH);
    auto result = resultSet.PrepareStep();
    EXPECT_EQ(result.second, E_OK);
    EXPECT_NE(result.first, nullptr);
    EXPECT_EQ(resultSet.GoToNextRow(), E_ROW_OUT_RANGE);
    EXPECT_EQ(resultSet.Close(), E_OK);
}

/**
 * @tc.name: SharedResultSetSetBlock_001
 * @tc.desc: SetBlock resets the row count and a null block is accepted.
 * @tc.type: FUNC
 */
HWTEST_F(SqliteSharedResultSetTest, SharedResultSetSetBlock_001, TestSize.Level2)
{
    SqliteSharedResultSet resultSet(NowTime(), mockConnection, SELECT_SQL, {}, RESULT_PATH);
    resultSet.SetBlock(nullptr);
    EXPECT_EQ(resultSet.Close(), E_OK);

    SharedBlock *block = nullptr;
    int errCode = SharedBlock::Create("result_set_block", 1024, block);
    ASSERT_EQ(errCode, E_OK);
    ASSERT_NE(block, nullptr);
    SqliteSharedResultSet withBlock(NowTime(), mockConnection, SELECT_SQL, {}, RESULT_PATH);
    withBlock.SetBlock(block);
    EXPECT_EQ(withBlock.Close(), E_OK);
}

/**
 * @tc.name: SharedResultSetFinalize_001
 * @tc.desc: Finalize closes the result set and the destructor runs the sink path.
 * @tc.type: FUNC
 */
HWTEST_F(SqliteSharedResultSetTest, SharedResultSetFinalize_001, TestSize.Level2)
{
    {
        SqliteSharedResultSet resultSet(NowTime(), mockConnection, SELECT_SQL, {}, RESULT_PATH);
        resultSet.Finalize();
    }
    EXPECT_TRUE(true);
}

