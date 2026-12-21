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

#include <gtest/gtest.h>

#include <memory>
#include <string>

#include "common.h"
#include "rdb_errno.h"
#include "rdb_helper.h"
#include "rdb_open_callback.h"
#include "rdb_store.h"
#include "rdb_types.h"
#include "transaction.h"

using namespace testing::ext;
using namespace OHOS::NativeRdb;

namespace {
// These inputs pass the SQL length check but SQLite prepares no executable statement.
// Keep ";;;" separate because it is rejected before preparation.
const std::string EMPTY_STATEMENT_SQL[] = { ";;;;", "-- x", "/* x */" };

class EmptyStatementOpenCallback : public RdbOpenCallback {
public:
    int OnCreate(RdbStore &store) override
    {
        return E_OK;
    }

    int OnUpgrade(RdbStore &store, int oldVersion, int newVersion) override
    {
        return E_OK;
    }
};

class RdbEmptyStatementQueryTest : public testing::Test {
public:
    void SetUp() override;
    void TearDown() override;

protected:
    std::string dbPath_;
    std::shared_ptr<RdbStore> store_;
};

// A result set built for SQL without a statement must reject navigation and counting with
// E_INVALID_ARGS, exactly like the ";;;" baseline.
void ExpectEmptyStatementRejected(const std::shared_ptr<ResultSet> &resultSet, const std::string &sql)
{
    ASSERT_NE(resultSet, nullptr) << "Missing result set, sql=" << sql;
    EXPECT_EQ(resultSet->GoToFirstRow(), E_INVALID_ARGS) << "GoToFirstRow, sql=" << sql;
    int count = 0;
    EXPECT_EQ(resultSet->GetRowCount(count), E_INVALID_ARGS) << "GetRowCount, sql=" << sql;
    EXPECT_EQ(resultSet->Close(), E_OK) << "Close, sql=" << sql;
}

int CheckStoreUsable(RdbStore &store)
{
    auto valid = store.QueryByStep("SELECT 1");
    if (valid == nullptr) {
        return E_ERROR;
    }
    const int errCode = valid->GoToFirstRow();
    EXPECT_EQ(valid->Close(), E_OK) << "Close valid result failed";
    return errCode;
}

void RdbEmptyStatementQueryTest::SetUp()
{
    const auto *info = testing::UnitTest::GetInstance()->current_test_info();
    dbPath_ = RDB_TEST_PATH + info->name() + ".db";
    RdbHelper::DeleteRdbStore(dbPath_);
    RdbStoreConfig config(dbPath_);
    EmptyStatementOpenCallback helper;
    int errCode = E_ERROR;
    store_ = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_EQ(errCode, E_OK) << "Open failed: " << dbPath_;
    ASSERT_NE(store_, nullptr) << "Missing store: " << dbPath_;
}

void RdbEmptyStatementQueryTest::TearDown()
{
    store_ = nullptr;
    EXPECT_EQ(RdbHelper::DeleteRdbStore(dbPath_), E_OK) << "Cleanup failed: " << dbPath_;
}
} // namespace

/**
 * @tc.name: Rdb_QueryByStep_EmptyStatement_RejectsPreCount_001
 * @tc.desc: Verify that pre-counting SQL without an executable statement returns E_INVALID_ARGS.
 * @tc.type: FUNC
 */
HWTEST_F(RdbEmptyStatementQueryTest, Rdb_QueryByStep_EmptyStatement_RejectsPreCount_001, TestSize.Level3)
{
    ExpectEmptyStatementRejected(store_->QueryByStep(";;;"), ";;;");
    for (const auto &sql : EMPTY_STATEMENT_SQL) {
        ExpectEmptyStatementRejected(store_->QueryByStep(sql), sql);
    }
    EXPECT_EQ(CheckStoreUsable(*store_), E_OK) << "Store unusable after SQL without a statement";
}

/**
 * @tc.name: Rdb_QuerySql_EmptyStatement_RejectsPreCount_002
 * @tc.desc: Verify that a shared result set reports E_INVALID_ARGS when pre-counting empty SQL statements.
 * @tc.type: FUNC
 */
HWTEST_F(RdbEmptyStatementQueryTest, Rdb_QuerySql_EmptyStatement_RejectsPreCount_002, TestSize.Level3)
{
    for (const auto &sql : EMPTY_STATEMENT_SQL) {
        ExpectEmptyStatementRejected(store_->QuerySql(sql), sql);
    }
    EXPECT_EQ(CheckStoreUsable(*store_), E_OK) << "Store unusable after SQL without a statement";
}

/**
 * @tc.name: Rdb_Transaction_EmptyStatement_RemainsUsable_003
 * @tc.desc: Verify that the same transaction can still execute a query and roll back after a failed pre-count.
 * @tc.type: FUNC
 */
HWTEST_F(RdbEmptyStatementQueryTest, Rdb_Transaction_EmptyStatement_RemainsUsable_003, TestSize.Level3)
{
    auto [errCode, transaction] = store_->CreateTransaction(Transaction::DEFERRED);
    ASSERT_EQ(errCode, E_OK) << "CreateTransaction failed";
    ASSERT_NE(transaction, nullptr) << "Missing transaction";

    for (const auto &sql : EMPTY_STATEMENT_SQL) {
        ExpectEmptyStatementRejected(transaction->QueryByStep(sql), sql);
    }

    auto valid = transaction->QueryByStep("SELECT 1");
    ASSERT_NE(valid, nullptr) << "Missing result after empty SQL";
    EXPECT_EQ(valid->GoToFirstRow(), E_OK) << "Transaction unusable after empty SQL";
    EXPECT_EQ(valid->Close(), E_OK) << "Close valid result failed";
    EXPECT_EQ(transaction->Rollback(), E_OK) << "Rollback failed after empty SQL";
}

/**
 * @tc.name: Rdb_QueryByStep_NoPreCount_PreservesStepError_004
 * @tc.desc: Verify that querySqlWithoutRowCount preserves E_SQLITE_MISUSE on the first step
 *           and when counting rows lazily for SQL without an executable statement.
 * @tc.type: FUNC
 */
HWTEST_F(RdbEmptyStatementQueryTest, Rdb_QueryByStep_NoPreCount_PreservesStepError_004, TestSize.Level3)
{
    const OHOS::DistributedRdb::QueryOptions options{ .preCount = false, .isGotoNextRowReturnLastError = true };
    for (const auto &sql : EMPTY_STATEMENT_SQL) {
        auto result = store_->QueryByStep(sql, {}, options);
        ASSERT_NE(result, nullptr) << "Expected a result set before stepping, sql=" << sql;
        // Rejecting the SQL in Prepare would change the error seen by LiteResultSet.goToNextRow().
        EXPECT_EQ(result->GoToNextRow(), E_SQLITE_MISUSE) << "Unexpected first step error, sql=" << sql;
        EXPECT_EQ(result->Close(), E_OK) << "Close failed, sql=" << sql;

        // Count on a fresh result set exercises lazy iteration independently of the failed step.
        auto lazy = store_->QueryByStep(sql, {}, options);
        ASSERT_NE(lazy, nullptr) << "Missing result for lazy count, sql=" << sql;
        int count = 0;
        EXPECT_EQ(lazy->GetRowCount(count), E_SQLITE_MISUSE) << "Unexpected lazy count error, sql=" << sql;
        EXPECT_EQ(lazy->Close(), E_OK) << "Close after lazy count failed, sql=" << sql;
    }
    EXPECT_EQ(CheckStoreUsable(*store_), E_OK) << "Store unusable after SQL without a statement";
}

/**
 * @tc.name: Rdb_ExecuteSql_EmptyStatement_PreservesMisuse_005
 * @tc.desc: Verify that ExecuteSql preserves E_SQLITE_MISUSE for SQL without an executable statement.
 * @tc.type: FUNC
 */
HWTEST_F(RdbEmptyStatementQueryTest, Rdb_ExecuteSql_EmptyStatement_PreservesMisuse_005, TestSize.Level3)
{
    for (const auto &sql : EMPTY_STATEMENT_SQL) {
        EXPECT_EQ(store_->ExecuteSql(sql), E_SQLITE_MISUSE) << "Unexpected execution error, sql=" << sql;
    }
}

/**
 * @tc.name: Rdb_QueryByStep_EmptyStatement_PreservesBindError_006
 * @tc.desc: Verify that an extra bind argument still causes E_INVALID_BIND_ARGS_COUNT before pre-counting.
 * @tc.type: FUNC
 */
HWTEST_F(RdbEmptyStatementQueryTest, Rdb_QueryByStep_EmptyStatement_PreservesBindError_006, TestSize.Level3)
{
    const RdbStore::Values args{ ValueObject(1) };
    for (const auto &sql : EMPTY_STATEMENT_SQL) {
        auto result = store_->QueryByStep(sql, args);
        ASSERT_NE(result, nullptr) << "Missing result for invalid binding, sql=" << sql;
        EXPECT_EQ(result->GoToFirstRow(), E_INVALID_BIND_ARGS_COUNT) << "Binding error masked, sql=" << sql;
        EXPECT_EQ(result->Close(), E_OK) << "Close failed, sql=" << sql;
    }
}
