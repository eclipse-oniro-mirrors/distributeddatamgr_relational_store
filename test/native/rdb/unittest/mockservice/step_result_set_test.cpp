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
// Tests for frameworks/native/rdb/src/step_result_set.cpp: the prepare
// failures and the destructor are driven with MockConnection/MockStatement.

#include "step_result_set.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "common.h"
#include "connection_mock.h"
#include "rdb_errno.h"
#include "rdb_types.h"
#include "statement_mock.h"

using namespace testing::ext;
using namespace testing;
using namespace OHOS::NativeRdb;
using OHOS::DistributedRdb::QueryOptions;

namespace {
const std::string RESULT_PATH = RDB_TEST_PATH + "result_set_cov_test.db";
const std::string SELECT_SQL = "SELECT * FROM test";
} // namespace

class StepResultSetTest : public testing::Test {
public:
    void SetUp() override;
    std::shared_ptr<MockConnection> mockConnection = std::make_shared<MockConnection>();
    std::shared_ptr<MockStatement> mockStatement = std::make_shared<MockStatement>();

protected:
    static StepResultSet::Time NowTime();
    static QueryOptions StepOptions();
};

void StepResultSetTest::SetUp(void)
{
    ON_CALL(*mockConnection, GetDBType()).WillByDefault(Return(DB_SQLITE));
}

StepResultSet::Time StepResultSetTest::NowTime()
{
    return std::chrono::steady_clock::now();
}

QueryOptions StepResultSetTest::StepOptions()
{
    return QueryOptions{};
}

/**
 * @tc.name: StepResultSetPrepare_001
 * @tc.desc: The step result set reports the CreateStatement failure of the connection.
 * @tc.type: FUNC
 */
HWTEST_F(StepResultSetTest, StepResultSetPrepare_001, TestSize.Level2)
{
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_SQLITE_ERROR, nullptr)));
    EXPECT_CALL(*mockConnection, GetLastErrorMsg()).WillOnce(Return("no such table: test"));
    StepResultSet resultSet(NowTime(), mockConnection, SELECT_SQL, {}, StepOptions());
    EXPECT_EQ(resultSet.GetWholeColumnNames().first, E_SQLITE_ERROR);
    EXPECT_EQ(resultSet.GetLastErrorMsg(), "no such table: test");
}

/**
 * @tc.name: StepResultSetPrepare_002
 * @tc.desc: The step result set rejects a non-query statement.
 * @tc.type: FUNC
 */
HWTEST_F(StepResultSetTest, StepResultSetPrepare_002, TestSize.Level2)
{
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillRepeatedly(Return(std::make_pair(E_OK, mockStatement)));
    EXPECT_CALL(*mockStatement, ReadOnly()).WillRepeatedly(Return(false));
    StepResultSet notSelect(NowTime(), mockConnection, SELECT_SQL, {}, StepOptions());
    EXPECT_EQ(notSelect.GoToNextRow(), E_ALREADY_CLOSED);
}

/**
 * @tc.name: StepResultSetPrepare_003
 * @tc.desc: The step result set steps a query statement and closes cleanly.
 * @tc.type: FUNC
 */
HWTEST_F(StepResultSetTest, StepResultSetPrepare_003, TestSize.Level2)
{
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillRepeatedly(Return(std::make_pair(E_OK, mockStatement)));
    EXPECT_CALL(*mockStatement, ReadOnly()).WillRepeatedly(Return(true));
    EXPECT_CALL(*mockStatement, Bind(_)).WillRepeatedly(Return(E_OK));
    StepResultSet resultSet(NowTime(), mockConnection, SELECT_SQL, {}, StepOptions());
    EXPECT_CALL(*mockStatement, Step()).WillOnce(Return(E_OK));
    EXPECT_EQ(resultSet.GoToNextRow(), E_OK);
    EXPECT_EQ(resultSet.Close(), E_OK);
}
