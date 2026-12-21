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
// Tests for the Transaction base class of frameworks/native/rdb/src/
// transaction.cpp: the creator registration and the plain sinks are driven
// with a minimal derived object.

#include "transaction.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "common.h"
#include "rdb_errno.h"
#include "rdb_predicates.h"
#include "rdb_types.h"
#include "values_bucket.h"

using namespace testing::ext;
using namespace testing;
using namespace OHOS::NativeRdb;
using namespace OHOS::DistributedRdb;
using Row = ValuesBucket;
using RefRows = ValuesBuckets;

namespace {
const std::string TRANS_PATH = RDB_TEST_PATH + "transaction_cov_test.db";
} // namespace

namespace {
class PlainTransaction : public Transaction {
public:
    using Transaction::BatchInsert;
    int32_t Close() override;
    std::pair<int32_t, int64_t> BatchInsert(const std::string &table, const Rows &rows) override;
};

int32_t PlainTransaction::Close()
{
    return E_OK;
}

std::pair<int32_t, int64_t> PlainTransaction::BatchInsert(const std::string &table, const Rows &rows)
{
    return { E_OK, static_cast<int64_t>(rows.size()) };
}
} // namespace

class TransactionTest : public testing::Test {};

/**
 * @tc.name: TransactionCreate_001
 * @tc.desc: Transaction::Create reports E_ERROR when no creator is registered.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionTest, TransactionCreate_001, TestSize.Level2)
{
    auto creator = Transaction::creator_;
    Transaction::RegisterCreator(nullptr);
    auto result = Transaction::Create(Transaction::TransactionType::DEFERRED, nullptr, TRANS_PATH, false);
    EXPECT_EQ(result.first, E_ERROR);
    EXPECT_EQ(result.second, nullptr);
    Transaction::RegisterCreator(creator);
}

/**
 * @tc.name: BaseTransactionSinks_001
 * @tc.desc: The plain Transaction sinks return E_NOT_SUPPORT and null result sets.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionTest, BaseTransactionSinks_001, TestSize.Level2)
{
    PlainTransaction transaction;
    RefRows rows;
    Row row;
    EXPECT_EQ(transaction.BatchInsertWithDetail("test", rows).first.code, E_NOT_SUPPORT);
    EXPECT_EQ(transaction.BatchInsertWithDetail("test", rows, BatchInsertConfig{}).first.code, E_NOT_SUPPORT);
    EXPECT_EQ(transaction.InsertWithDetail("test", row, InsertConfig{}).first.code, E_NOT_SUPPORT);
    EXPECT_EQ(transaction.Commit(), E_NOT_SUPPORT);
    EXPECT_EQ(transaction.Rollback(), E_NOT_SUPPORT);
    EXPECT_EQ(transaction.QueryByStep("SELECT 1", {}, QueryOptions{}, QueryConfig{}), nullptr);
    AbsRdbPredicates predicates("test");
    EXPECT_EQ(transaction.QueryByStep(predicates, {}, QueryOptions{}, QueryConfig{}), nullptr);
    EXPECT_EQ(transaction.ExecuteExt("SELECT 1", {}, ExecuteConfig{}).first, E_NOT_SUPPORT);

    EXPECT_EQ(transaction.BatchInsert("test", rows).first, E_NOT_SUPPORT);
    EXPECT_EQ(transaction.BatchInsert("test", rows, BatchInsertConfig{}).first, E_NOT_SUPPORT);
    EXPECT_EQ(transaction.ExecuteExt("SELECT 1", {}).first, E_NOT_SUPPORT);
    EXPECT_EQ(transaction.QueryByStep("SELECT 1", {}, false), nullptr);
}

