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
#include "mock_shared_result_set.h"
#include "rdb_errno.h"
#include "rdb_types.h"
#include "shared_block.h"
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
    void SetUp() override;
    std::shared_ptr<MockConnection> mockConnection = std::make_shared<MockConnection>();
    std::shared_ptr<MockStatement> mockStatement = std::make_shared<MockStatement>();

protected:
    static SqliteSharedResultSet::Time NowTime();
};

void SqliteSharedResultSetTest::SetUp(void)
{
    ON_CALL(*mockConnection, GetDBType()).WillByDefault(Return(DB_SQLITE));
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
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_SQLITE_ERROR, nullptr)));
    EXPECT_CALL(*mockConnection, GetLastErrorMsg()).WillOnce(Return("no such table: test"));
    SqliteSharedResultSet resultSet(NowTime(), mockConnection, SELECT_SQL, {}, RESULT_PATH);

    // Repeated cursor moves must propagate the original failure without preparing again.
    EXPECT_EQ(resultSet.GoToRow(0), E_SQLITE_ERROR) << "First move lost the prepare error";
    EXPECT_EQ(resultSet.GoToRow(1), E_SQLITE_ERROR) << "Retry lost the prepare error";
    EXPECT_EQ(resultSet.lastErr_, E_SQLITE_ERROR) << "Stored error changed after cursor movement";
    EXPECT_EQ(resultSet.GetLastErrorMsg(), "no such table: test");
}

/**
 * @tc.name: Shared_GoToRow_CountErrorAllowsRetry_001
 * @tc.desc: A transient row count failure must reach the caller without poisoning the next cursor move.
 * @tc.type: FUNC
 */
HWTEST_F(SqliteSharedResultSetTest, Shared_GoToRow_CountErrorAllowsRetry_001, TestSize.Level3)
{
    // 1. Simulate a failing count request followed by a successful count of zero.
    MockSharedResultSet result;
    EXPECT_CALL(result, GetRowCount(_))
        .WillOnce(Return(E_DATABASE_BUSY))
        .WillOnce(DoAll(SetArgReferee<0>(0), Return(E_OK)));

    // 2. Retry the same move after the transient failure.
    EXPECT_EQ(result.GoToRow(0), E_DATABASE_BUSY) << "Count error must reach the caller";
    EXPECT_EQ(result.GoToRow(0), E_ROW_OUT_RANGE) << "Retry must use the updated row count";

    // 3. Neither attempt may position the cursor on a row.
    int position = 0;
    ASSERT_EQ(result.GetRowIndex(position), E_OK) << "Cannot read cursor position";
    EXPECT_EQ(position, -1) << "Invalid move advanced the cursor";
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
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _))
        .Times(2).WillRepeatedly(Return(std::make_pair(E_ERROR, nullptr)));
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
