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
// Tests for frameworks/native/rdb/src/transaction_impl.cpp: the create,
// commit, rollback and CRUD failure paths are driven through MockConnection
// and MockStatement.

#include "transaction_impl.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "common.h"
#include "connection_mock.h"
#include "rdb_errno.h"
#include "rdb_predicates.h"
#include "rdb_types.h"
#include "statement_mock.h"
#include "values_bucket.h"

using namespace testing::ext;
using namespace testing;
using namespace OHOS::NativeRdb;
using namespace OHOS::DistributedRdb;
using Row = ValuesBucket;
using RefRows = ValuesBuckets;

namespace {
const std::string TRANS_PATH = RDB_TEST_PATH + "transaction_cov_test.db";
constexpr int32_t MAX_VARIABLE_NUM = 999;
} // namespace

class TransactionImplTest : public testing::Test {
public:
    void SetUp() override;
    std::shared_ptr<MockConnection> mockConnection = std::make_shared<MockConnection>();
    std::shared_ptr<MockStatement> mockStatement = std::make_shared<MockStatement>();
};

void TransactionImplTest::SetUp(void)
{
    ON_CALL(*mockConnection, GetDBType()).WillByDefault(Return(DB_SQLITE));
    ON_CALL(*mockConnection, GetMaxVariable()).WillByDefault(Return(MAX_VARIABLE_NUM));
}

/**
 * @tc.name: TransactionCreate_002
 * @tc.desc: TransactionImpl::Create rejects an invalid type and surfaces statement failures.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionImplTest, TransactionCreate_002, TestSize.Level2)
{
    int32_t invalidType = static_cast<int32_t>(Transaction::TransactionType::TRANS_BUTT);
    auto invalid = TransactionImpl::Create(invalidType, mockConnection, TRANS_PATH, false);
    EXPECT_EQ(invalid.first, E_INVALID_ARGS);
    EXPECT_EQ(invalid.second, nullptr);

    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_ERROR, nullptr)));
    auto noStmt = TransactionImpl::Create(Transaction::TransactionType::DEFERRED, mockConnection, TRANS_PATH, false);
    EXPECT_EQ(noStmt.first, E_ERROR);

    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_OK, mockStatement)));
    EXPECT_CALL(*mockStatement, Execute(An<const std::vector<ValueObject> &>())).WillOnce(Return(E_SQLITE_FULL));
    auto execFail = TransactionImpl::Create(
        Transaction::TransactionType::IMMEDIATE, mockConnection, TRANS_PATH, false);
    EXPECT_EQ(execFail.first, E_SQLITE_FULL);
}

/**
 * @tc.name: TransactionCreate_003
 * @tc.desc: TransactionImpl::Create succeeds when the BEGIN statement executes.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionImplTest, TransactionCreate_003, TestSize.Level1)
{
    InSequence seq;
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_OK, mockStatement)));
    EXPECT_CALL(*mockStatement, Execute(An<const std::vector<ValueObject> &>())).WillOnce(Return(E_OK));
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_OK, mockStatement)));
    EXPECT_CALL(*mockStatement, Execute(An<const std::vector<ValueObject> &>())).WillOnce(Return(E_OK));
    auto created = TransactionImpl::Create(
        Transaction::TransactionType::EXCLUSIVE, mockConnection, TRANS_PATH, false);
    EXPECT_EQ(created.first, E_OK);
    ASSERT_NE(created.second, nullptr);
    EXPECT_EQ(created.second->Commit(), E_OK);
}

/**
 * @tc.name: CommitWithDetail_001
 * @tc.desc: Commit reports E_ALREADY_CLOSED when the connection is already gone.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionImplTest, CommitWithDetail_001, TestSize.Level2)
{
    TransactionImpl transaction(nullptr, TRANS_PATH, false);
    EXPECT_EQ(transaction.CommitWithDetail().code, E_ALREADY_CLOSED);
    EXPECT_EQ(transaction.RollbackWithDetail().code, E_ALREADY_CLOSED);
}

/**
 * @tc.name: CommitWithDetail_002
 * @tc.desc: Commit surfaces CreateStatement and Execute failures.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionImplTest, CommitWithDetail_002, TestSize.Level2)
{
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_ERROR, nullptr)));
    auto transaction = std::make_shared<TransactionImpl>(mockConnection, TRANS_PATH, false);
    auto noStmt = transaction->CommitWithDetail();
    EXPECT_EQ(noStmt.code, E_ERROR);

    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_OK, mockStatement)));
    EXPECT_CALL(*mockStatement, Execute(An<const std::vector<ValueObject> &>())).WillOnce(Return(E_SQLITE_FULL));
    auto execTransaction = std::make_shared<TransactionImpl>(mockConnection, TRANS_PATH, false);
    auto execFail = execTransaction->CommitWithDetail();
    EXPECT_EQ(execFail.code, E_SQLITE_FULL);
}

/**
 * @tc.name: RollbackWithDetail_001
 * @tc.desc: Rollback surfaces CreateStatement and Execute failures and succeeds afterwards.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionImplTest, RollbackWithDetail_001, TestSize.Level2)
{
    {
        EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_ERROR, nullptr)));
        auto transaction = std::make_shared<TransactionImpl>(mockConnection, TRANS_PATH, false);
        EXPECT_EQ(transaction->RollbackWithDetail().code, E_ERROR);
    }
    {
        EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_OK, mockStatement)));
        EXPECT_CALL(*mockStatement, Execute(An<const std::vector<ValueObject> &>())).WillOnce(Return(E_SQLITE_FULL));
        auto transaction = std::make_shared<TransactionImpl>(mockConnection, TRANS_PATH, false);
        EXPECT_EQ(transaction->RollbackWithDetail().code, E_SQLITE_FULL);
    }
    {
        EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_OK, mockStatement)));
        EXPECT_CALL(*mockStatement, Execute(An<const std::vector<ValueObject> &>())).WillOnce(Return(E_OK));
        auto transaction = std::make_shared<TransactionImpl>(mockConnection, TRANS_PATH, false);
        EXPECT_EQ(transaction->RollbackWithDetail().code, E_OK);
    }
}

/**
 * @tc.name: CrudAfterClose_001
 * @tc.desc: CRUD on a closed transaction returns E_ALREADY_CLOSED.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionImplTest, CrudAfterClose_001, TestSize.Level2)
{
    auto transaction = std::make_shared<TransactionImpl>(mockConnection, TRANS_PATH, false);
    ASSERT_EQ(transaction->Close(), E_OK);

    Row row;
    row.PutInt("id", 1);
    AbsRdbPredicates predicates("test");
    RefRows rows;
    EXPECT_EQ(transaction->InsertWithDetail("test", row, InsertConfig{}).first.code, E_ALREADY_CLOSED);
    EXPECT_EQ(transaction->BatchInsertWithDetail("test", rows).first.code, E_ALREADY_CLOSED);
    EXPECT_EQ(transaction->BatchInsertWithDetail("test", rows, BatchInsertConfig{}).first.code, E_ALREADY_CLOSED);
    EXPECT_EQ(transaction->UpdateWithDetail(row, predicates, UpdateConfig{}).first.code, E_ALREADY_CLOSED);
    EXPECT_EQ(transaction->DeleteWithDetail(predicates, DeleteConfig{}).first.code, E_ALREADY_CLOSED);
    EXPECT_EQ(transaction->ExecuteWithDetail("SELECT 1", {}, ExecuteConfig{}).first.code, E_ALREADY_CLOSED);
    EXPECT_EQ(transaction->ExecuteExt("SELECT 1", {}, ExecuteConfig{}).first, E_ALREADY_CLOSED);
}

/**
 * @tc.name: CrudSuccess_001
 * @tc.desc: Insert through a live transaction maps to the TransDB result and reports interrupts.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionImplTest, CrudSuccess_001, TestSize.Level1)
{
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillRepeatedly(Return(std::make_pair(E_OK, mockStatement)));
    EXPECT_CALL(*mockStatement, Execute(An<const std::vector<ValueObject> &>()))
        .WillOnce(Return(E_OK))
        .WillOnce(Return(E_OK))
        .WillOnce(Return(E_SQLITE_INTERRUPT));
    EXPECT_CALL(*mockStatement, Changes()).WillOnce(Return(1));
    EXPECT_CALL(*mockStatement, LastInsertRowId()).WillOnce(Return(1));

    Row row;
    row.PutInt("id", 1);
    InsertConfig config;
    config.timeoutMs = 100;
    auto created = TransactionImpl::Create(
        Transaction::TransactionType::DEFERRED, mockConnection, TRANS_PATH, false);
    ASSERT_EQ(created.first, E_OK);
    auto inserted = created.second->InsertWithDetail("test", row, config);
    EXPECT_EQ(inserted.first.code, E_OK);
    EXPECT_EQ(inserted.second, 1);

    auto interrupted = created.second->InsertWithDetail("test", row, config);
    EXPECT_EQ(interrupted.first.code, E_SQLITE_INTERRUPT);
    EXPECT_EQ(created.second->Commit(), E_ALREADY_CLOSED);
}

/**
 * @tc.name: BatchInsertWithDetail_001
 * @tc.desc: Batch insert on a live transaction audits the changed rows and surfaces failures.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionImplTest, BatchInsertWithDetail_001, TestSize.Level2)
{
    RefRows rows;
    Row row;
    row.PutInt("id", 1);
    rows.Put(row);
    {
        InSequence seq;
        EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_OK, mockStatement)));
        EXPECT_CALL(*mockStatement, Execute(An<const std::vector<ValueObject> &>())).WillOnce(Return(E_OK));
        auto created = TransactionImpl::Create(
            Transaction::TransactionType::DEFERRED, mockConnection, TRANS_PATH, false);
        ASSERT_EQ(created.first, E_OK);

        EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_OK, mockStatement)));
        EXPECT_CALL(*mockStatement, Execute(An<const std::vector<std::reference_wrapper<ValueObject>> &>()))
            .WillOnce(Return(E_OK));
        auto result = created.second->BatchInsertWithDetail("test", rows);
        EXPECT_EQ(result.first.code, E_OK);
        EXPECT_EQ(result.second, 1);

        EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_OK, mockStatement)));
        EXPECT_CALL(*mockStatement, Execute(An<const std::vector<std::reference_wrapper<ValueObject>> &>()))
            .WillOnce(Return(E_SQLITE_FULL));
        auto failed = created.second->BatchInsertWithDetail("test", rows);
        EXPECT_EQ(failed.first.code, E_SQLITE_FULL);

        EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_OK, mockStatement)));
        EXPECT_CALL(*mockStatement, Execute(An<const std::vector<ValueObject> &>())).WillOnce(Return(E_OK));
    }
}

/**
 * @tc.name: UpdateDeleteWithDetail_001
 * @tc.desc: Update and delete on a live transaction surface the TransDB statement failures.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionImplTest, UpdateDeleteWithDetail_001, TestSize.Level2)
{
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillRepeatedly(Return(std::make_pair(E_ERROR, nullptr)));
    {
        InSequence seq;
        EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_OK, mockStatement)));
        EXPECT_CALL(*mockStatement, Execute(An<const std::vector<ValueObject> &>())).WillOnce(Return(E_OK));
    }
    Row row;
    row.PutInt("id", 1);
    AbsRdbPredicates predicates("test");
    auto created = TransactionImpl::Create(
        Transaction::TransactionType::DEFERRED, mockConnection, TRANS_PATH, false);
    ASSERT_EQ(created.first, E_OK);
    auto updated = created.second->UpdateWithDetail(row, predicates, UpdateConfig{});
    EXPECT_EQ(updated.first.code, E_ERROR);
    auto deleted = created.second->DeleteWithDetail(predicates, DeleteConfig{});
    EXPECT_EQ(deleted.first.code, E_ERROR);
    auto executed = created.second->ExecuteWithDetail("INSERT INTO test (id) VALUES (1)", {}, ExecuteConfig{});
    EXPECT_EQ(executed.first.code, E_ERROR);
}


/**
 * @tc.name: BatchInsertNoStatement_001
 * @tc.desc: Batch insert on a live transaction reports the batch statement creation failure.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionImplTest, BatchInsertNoStatement_001, TestSize.Level2)
{
    InSequence seq;
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_OK, mockStatement)));
    EXPECT_CALL(*mockStatement, Execute(An<const std::vector<ValueObject> &>())).WillOnce(Return(E_OK));
    auto created = TransactionImpl::Create(
        Transaction::TransactionType::DEFERRED, mockConnection, TRANS_PATH, false);
    ASSERT_EQ(created.first, E_OK);

    RefRows rows;
    Row row;
    row.PutInt("id", 1);
    rows.Put(row);
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_ERROR, nullptr)));
    auto failed = created.second->BatchInsertWithDetail("test", rows);
    EXPECT_EQ(failed.first.code, E_ERROR);

    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_OK, mockStatement)));
    EXPECT_CALL(*mockStatement, Execute(An<const std::vector<ValueObject> &>())).WillOnce(Return(E_OK));
}

/**
 * @tc.name: InterruptedWriteClosesTransaction_001
 * @tc.desc: Each interrupted write must close its transaction before the next operation.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionImplTest, InterruptedWriteClosesTransaction_001, TestSize.Level2)
{
    Row row;
    row.PutInt("id", 1);
    RefRows rows;
    rows.Put(row);
    AbsRdbPredicates predicates("test");
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillRepeatedly(Return(std::make_pair(E_OK, mockStatement)));
    const auto interrupted = std::make_pair(E_SQLITE_INTERRUPT, std::vector<ValuesBucket>{});
    EXPECT_CALL(*mockStatement, ExecuteForRows(An<const std::vector<std::reference_wrapper<ValueObject>> &>(), _))
        .WillOnce(Return(interrupted));
    EXPECT_CALL(*mockStatement, ExecuteForRows(An<const std::vector<ValueObject> &>(), _))
        .Times(2).WillRepeatedly(Return(interrupted));
    EXPECT_CALL(*mockStatement, GetLastErrorMsg()).Times(4).WillRepeatedly(Return("interrupted"));
    EXPECT_CALL(*mockStatement, Execute(An<const std::vector<ValueObject> &>()))
        .Times(3).WillRepeatedly(Return(E_OK));

    auto checkInterrupted = [this](auto write) {
        auto [code, transaction] = TransactionImpl::Create(Transaction::DEFERRED, mockConnection, TRANS_PATH, false);
        ASSERT_EQ(code, E_OK);
        ASSERT_NE(transaction, nullptr);
        auto err = write(*transaction);
        EXPECT_EQ(err.code, E_SQLITE_INTERRUPT);
        EXPECT_EQ(err.msg, "interrupted");
        EXPECT_EQ(transaction->Commit(), E_ALREADY_CLOSED);
    };
    checkInterrupted([&rows](Transaction &tx) {
        return tx.BatchInsertWithDetail("test", rows, BatchInsertConfig{}).first;
    });
    checkInterrupted([&row, &predicates](Transaction &tx) { return tx.UpdateWithDetail(row, predicates).first; });
    checkInterrupted([&predicates](Transaction &tx) { return tx.DeleteWithDetail(predicates).first; });
    EXPECT_CALL(*mockStatement, Execute(Matcher<const std::vector<ValueObject> &>(IsEmpty())))
        .WillOnce(Return(E_OK)).WillOnce(Return(E_SQLITE_INTERRUPT));
    checkInterrupted([](Transaction &tx) { return tx.ExecuteWithDetail("DELETE FROM test").first; });
}
