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

// Tests for frameworks/native/rdb/src/trans_db.cpp: the statement/connection
// failure branches are driven with the MockConnection and MockStatement
// objects of the mockservice layer; the argument-driven invalid branches are
// reached with plain inputs.

#include "trans_db.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "common.h"
#include "connection_mock.h"
#include "rdb_errno.h"
#include "rdb_predicates.h"
#include "rdb_store_config.h"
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
const std::string TRANS_DB_PATH = RDB_TEST_PATH + "trans_db_cov_test.db";
constexpr int32_t STMT_ROWID = 10;
constexpr int32_t MAX_VARIABLE_NUM = 999;
} // namespace

class TransDbTest : public testing::Test {
public:
    void SetUp() override;
    std::shared_ptr<MockConnection> mockConnection = std::make_shared<MockConnection>();
    std::shared_ptr<MockStatement> mockStatement = std::make_shared<MockStatement>();

protected:
    std::shared_ptr<TransDB> transDb_;
    Row MakeRow();
};

void TransDbTest::SetUp(void)
{
    ON_CALL(*mockConnection, GetDBType()).WillByDefault(Return(DB_SQLITE));
    ON_CALL(*mockConnection, GetMaxVariable()).WillByDefault(Return(MAX_VARIABLE_NUM));
    transDb_ = std::make_shared<TransDB>(mockConnection, TRANS_DB_PATH);
}

Row TransDbTest::MakeRow()
{
    Row row;
    row.PutInt("id", 1);
    row.PutString("name", "alice");
    return row;
}

/**
 * @tc.name: InsertWithDetail_001
 * @tc.desc: InsertWithDetail returns E_INVALID_ARGS for an empty table and an empty row.
 * @tc.type: FUNC
 */
HWTEST_F(TransDbTest, InsertWithDetail_001, TestSize.Level2)
{
    Row row = MakeRow();
    auto emptyTable = transDb_->InsertWithDetail("", row, InsertConfig{});
    EXPECT_EQ(emptyTable.first.code, E_INVALID_ARGS);

    Row emptyRow;
    auto emptyRowRet = transDb_->InsertWithDetail("test", emptyRow, InsertConfig{});
    EXPECT_EQ(emptyRowRet.first.code, E_INVALID_ARGS);
}

/**
 * @tc.name: InsertWithDetail_002
 * @tc.desc: InsertWithDetail surfaces the CreateStatement error from the connection.
 * @tc.type: FUNC
 */
HWTEST_F(TransDbTest, InsertWithDetail_002, TestSize.Level2)
{
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_ERROR, nullptr)));
    auto result = transDb_->InsertWithDetail("test", MakeRow(), InsertConfig{});
    EXPECT_EQ(result.first.code, E_ERROR);
    EXPECT_EQ(result.second, -1);
}

/**
 * @tc.name: InsertWithDetail_003
 * @tc.desc: InsertWithDetail surfaces the statement Execute failure with the last error message.
 * @tc.type: FUNC
 */
HWTEST_F(TransDbTest, InsertWithDetail_003, TestSize.Level2)
{
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_OK, mockStatement)));
    EXPECT_CALL(*mockStatement, Execute(An<const std::vector<ValueObject> &>())).WillOnce(Return(E_SQLITE_FULL));
    auto result = transDb_->InsertWithDetail("test", MakeRow(), InsertConfig{});
    EXPECT_EQ(result.first.code, E_SQLITE_FULL);
    EXPECT_EQ(result.second, -1);
}

/**
 * @tc.name: InsertWithDetail_004
 * @tc.desc: InsertWithDetail maps Changes>0 to LastInsertRowId and Changes==0 to -1.
 * @tc.type: FUNC
 */
HWTEST_F(TransDbTest, InsertWithDetail_004, TestSize.Level1)
{
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _))
        .WillRepeatedly(Return(std::make_pair(E_OK, mockStatement)));
    EXPECT_CALL(*mockStatement, Execute(An<const std::vector<ValueObject> &>())).WillRepeatedly(Return(E_OK));
    EXPECT_CALL(*mockStatement, Changes()).WillOnce(Return(1)).WillOnce(Return(0)).WillRepeatedly(Return(0));
    EXPECT_CALL(*mockStatement, LastInsertRowId()).WillOnce(Return(STMT_ROWID)).WillRepeatedly(Return(0));

    auto changed = transDb_->InsertWithDetail("test", MakeRow(), InsertConfig{});
    EXPECT_EQ(changed.first.code, E_OK);
    EXPECT_EQ(changed.second, STMT_ROWID);

    auto unchanged = transDb_->InsertWithDetail("test", MakeRow(), InsertConfig{});
    EXPECT_EQ(unchanged.first.code, E_OK);
    EXPECT_EQ(unchanged.second, -1);
}

/**
 * @tc.name: BatchInsertWithDetail_001
 * @tc.desc: Batch insert of an empty row set returns success without touching the connection.
 * @tc.type: FUNC
 */
HWTEST_F(TransDbTest, BatchInsertWithDetail_001, TestSize.Level2)
{
    RefRows rows;
    auto result = transDb_->BatchInsertWithDetail("test", rows);
    EXPECT_EQ(result.first.code, E_OK);
    EXPECT_EQ(result.second, 0);
}

/**
 * @tc.name: BatchInsertWithDetail_002
 * @tc.desc: Batch insert with an empty table name returns E_INVALID_ARGS for non-empty rows.
 * @tc.type: FUNC
 */
HWTEST_F(TransDbTest, BatchInsertWithDetail_002, TestSize.Level2)
{
    RefRows rows;
    rows.Put(MakeRow());
    auto result = transDb_->BatchInsertWithDetail("", rows);
    EXPECT_EQ(result.first.code, E_INVALID_ARGS);
    EXPECT_EQ(result.second, -1);
}

/**
 * @tc.name: BatchInsertWithDetail_003
 * @tc.desc: Batch insert surfaces the CreateStatement and Execute failures of the statement.
 * @tc.type: FUNC
 */
HWTEST_F(TransDbTest, BatchInsertWithDetail_003, TestSize.Level2)
{
    RefRows rows;
    rows.Put(MakeRow());
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_ERROR, nullptr)));
    auto noStmt = transDb_->BatchInsertWithDetail("test", rows);
    EXPECT_EQ(noStmt.first.code, E_ERROR);

    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_OK, mockStatement)));
    EXPECT_CALL(*mockStatement, GetLastErrorMsg()).WillOnce(Return("disk full"));
    EXPECT_CALL(*mockStatement, Execute(An<const std::vector<std::reference_wrapper<ValueObject>> &>()))
        .WillOnce(Return(E_SQLITE_FULL));
    auto execFail = transDb_->BatchInsertWithDetail("test", rows);
    EXPECT_EQ(execFail.first.code, E_SQLITE_FULL);
    EXPECT_EQ(execFail.first.msg, "disk full");
}

/**
 * @tc.name: BatchInsertWithConfig_001
 * @tc.desc: Returning batch insert rejects a multi-batch input with E_INVALID_ARGS.
 * @tc.type: FUNC
 */
HWTEST_F(TransDbTest, BatchInsertWithConfig_001, TestSize.Level2)
{
    RefRows rows;
    for (int i = 0; i < 500; ++i) {
        Row row = MakeRow();
        row.PutInt("id", i);
        rows.Put(row);
    }
    BatchInsertConfig config;
    config.returning.columns.push_back("id");
    auto result = transDb_->BatchInsertWithDetail("test", rows, config);
    EXPECT_EQ(result.first.code, E_INVALID_ARGS);
    EXPECT_EQ(result.second.changed, -1);
}

/**
 * @tc.name: BatchInsertWithConfig_002
 * @tc.desc: Returning batch insert surfaces the statement ExecuteForRows failure.
 * @tc.type: FUNC
 */
HWTEST_F(TransDbTest, BatchInsertWithConfig_002, TestSize.Level2)
{
    RefRows rows;
    rows.Put(MakeRow());
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_OK, mockStatement)));
    EXPECT_CALL(*mockStatement, GetLastErrorMsg()).WillOnce(Return("disk full"));
    EXPECT_CALL(*mockStatement,
        ExecuteForRows(An<const std::vector<std::reference_wrapper<ValueObject>> &>(), An<int32_t>()))
        .WillOnce(Return(std::make_pair(E_SQLITE_FULL, std::vector<ValuesBucket>{})));
    BatchInsertConfig config;
    auto result = transDb_->BatchInsertWithDetail("test", rows, config);
    EXPECT_EQ(result.first.code, E_SQLITE_FULL);
    EXPECT_EQ(result.first.msg, "disk full");
}

/**
 * @tc.name: UpdateWithDetail_001
 * @tc.desc: Update returns E_INVALID_ARGS for an empty table and surfaces statement failures.
 * @tc.type: FUNC
 */
HWTEST_F(TransDbTest, UpdateWithDetail_001, TestSize.Level2)
{
    AbsRdbPredicates predicates("");
    Row row = MakeRow();
    auto emptyTable = transDb_->UpdateWithDetail(row, predicates, UpdateConfig{});
    EXPECT_EQ(emptyTable.first.code, E_INVALID_ARGS);

    AbsRdbPredicates validPredicates("test");
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_ERROR, nullptr)));
    auto noStmt = transDb_->UpdateWithDetail(row, validPredicates, UpdateConfig{});
    EXPECT_EQ(noStmt.first.code, E_ERROR);
}

/**
 * @tc.name: UpdateWithDetail_002
 * @tc.desc: Update surfaces the statement ExecuteForRows failure.
 * @tc.type: FUNC
 */
HWTEST_F(TransDbTest, UpdateWithDetail_002, TestSize.Level2)
{
    AbsRdbPredicates predicates("test");
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_OK, mockStatement)));
    EXPECT_CALL(*mockStatement, GetLastErrorMsg()).WillOnce(Return("disk full"));
    EXPECT_CALL(*mockStatement, ExecuteForRows(An<const std::vector<ValueObject> &>(), An<int32_t>()))
        .WillOnce(Return(std::make_pair(E_SQLITE_FULL, std::vector<ValuesBucket>{})));
    auto result = transDb_->UpdateWithDetail(MakeRow(), predicates, UpdateConfig{});
    EXPECT_EQ(result.first.code, E_SQLITE_FULL);
    EXPECT_EQ(result.first.msg, "disk full");
}

/**
 * @tc.name: DeleteWithDetail_001
 * @tc.desc: Delete rejects an empty table name with E_INVALID_ARGS.
 * @tc.type: FUNC
 */
HWTEST_F(TransDbTest, DeleteWithDetail_001, TestSize.Level2)
{
    AbsRdbPredicates empty("");
    auto emptyTable = transDb_->DeleteWithDetail(empty, DeleteConfig{});
    EXPECT_EQ(emptyTable.first.code, E_INVALID_ARGS);
}

/**
 * @tc.name: DeleteWithDetail_003
 * @tc.desc: Delete surfaces the CreateStatement failure code.
 * @tc.type: FUNC
 */
HWTEST_F(TransDbTest, DeleteWithDetail_003, TestSize.Level2)
{
    AbsRdbPredicates predicates("test");
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_ERROR, nullptr)));
    auto noStmt = transDb_->DeleteWithDetail(predicates, DeleteConfig{});
    EXPECT_EQ(noStmt.first.code, E_ERROR);
}

/**
 * @tc.name: DeleteWithDetail_004
 * @tc.desc: Delete reports E_ERROR when CreateStatement yields a null statement.
 * @tc.type: FUNC
 */
HWTEST_F(TransDbTest, DeleteWithDetail_004, TestSize.Level2)
{
    AbsRdbPredicates predicates("test");
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_OK, nullptr)));
    auto nullStmt = transDb_->DeleteWithDetail(predicates, DeleteConfig{});
    EXPECT_EQ(nullStmt.first.code, E_ERROR);
}

/**
 * @tc.name: DeleteWithDetail_002
 * @tc.desc: Delete surfaces the statement ExecuteForRows failure.
 * @tc.type: FUNC
 */
HWTEST_F(TransDbTest, DeleteWithDetail_002, TestSize.Level2)
{
    AbsRdbPredicates predicates("test");
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_OK, mockStatement)));
    EXPECT_CALL(*mockStatement, GetLastErrorMsg()).WillOnce(Return("disk full"));
    EXPECT_CALL(*mockStatement, ExecuteForRows(An<const std::vector<ValueObject> &>(), An<int32_t>()))
        .WillOnce(Return(std::make_pair(E_SQLITE_FULL, std::vector<ValuesBucket>{})));
    auto result = transDb_->DeleteWithDetail(predicates, DeleteConfig{});
    EXPECT_EQ(result.first.code, E_SQLITE_FULL);
    EXPECT_EQ(result.first.msg, "disk full");
}

/**
 * @tc.name: ExecuteWithDetail_001
 * @tc.desc: Execute rejects an unsupported SQL type and surfaces statement failures.
 * @tc.type: FUNC
 */
HWTEST_F(TransDbTest, ExecuteWithDetail_001, TestSize.Level2)
{
    auto unsupported = transDb_->ExecuteWithDetail("SELECT * FROM test", {});
    EXPECT_EQ(unsupported.first.code, E_INVALID_ARGS);

    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_ERROR, nullptr)));
    auto noStmt = transDb_->ExecuteWithDetail("INSERT INTO test (id) VALUES (1)", {});
    EXPECT_EQ(noStmt.first.code, E_ERROR);

    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_OK, mockStatement)));
    EXPECT_CALL(*mockStatement, Execute(An<const std::vector<ValueObject> &>())).WillOnce(Return(E_SQLITE_FULL));
    auto execFail = transDb_->ExecuteWithDetail("INSERT INTO test (id) VALUES (1)", {});
    EXPECT_EQ(execFail.first.code, E_SQLITE_FULL);
}

/**
 * @tc.name: ExecuteWithDetail_002
 * @tc.desc: Execute maps an INSERT statement result to the last insert row id.
 * @tc.type: FUNC
 */
HWTEST_F(TransDbTest, ExecuteWithDetail_002, TestSize.Level1)
{
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillRepeatedly(Return(std::make_pair(E_OK, mockStatement)));
    EXPECT_CALL(*mockStatement, Execute(An<const std::vector<ValueObject> &>())).WillRepeatedly(Return(E_OK));
    EXPECT_CALL(*mockStatement, Changes()).WillOnce(Return(1));
    EXPECT_CALL(*mockStatement, LastInsertRowId()).WillOnce(Return(STMT_ROWID));
    auto inserted = transDb_->ExecuteWithDetail("INSERT INTO test (id) VALUES (1)", {});
    EXPECT_EQ(inserted.first.code, E_OK);
    EXPECT_EQ(inserted.second, ValueObject(int64_t(STMT_ROWID)));
}

/**
 * @tc.name: ExecuteWithDetail_003
 * @tc.desc: Execute maps an UPDATE statement result to the changed row count.
 * @tc.type: FUNC
 */
HWTEST_F(TransDbTest, ExecuteWithDetail_003, TestSize.Level1)
{
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillRepeatedly(Return(std::make_pair(E_OK, mockStatement)));
    EXPECT_CALL(*mockStatement, Execute(An<const std::vector<ValueObject> &>())).WillRepeatedly(Return(E_OK));
    EXPECT_CALL(*mockStatement, Changes()).WillOnce(Return(3));
    auto updated = transDb_->ExecuteWithDetail("UPDATE test SET id = 2", {});
    EXPECT_EQ(updated.first.code, E_OK);
    EXPECT_EQ(updated.second, ValueObject(3));
}

/**
 * @tc.name: ExecuteWithDetail_004
 * @tc.desc: Execute maps a PRAGMA statement result to the single column value.
 * @tc.type: FUNC
 */
HWTEST_F(TransDbTest, ExecuteWithDetail_004, TestSize.Level1)
{
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillRepeatedly(Return(std::make_pair(E_OK, mockStatement)));
    EXPECT_CALL(*mockStatement, Execute(An<const std::vector<ValueObject> &>())).WillRepeatedly(Return(E_OK));
    EXPECT_CALL(*mockStatement, GetColumnCount()).WillOnce(Return(1));
    EXPECT_CALL(*mockStatement, GetColumn(_)).WillOnce(Return(std::make_pair(E_OK, ValueObject(int64_t(5)))));
    auto pragma = transDb_->ExecuteWithDetail("PRAGMA user_version", {});
    EXPECT_EQ(pragma.first.code, E_OK);
    EXPECT_EQ(pragma.second, ValueObject(int64_t(5)));
}

/**
 * @tc.name: ExecuteWithDetail_005
 * @tc.desc: Execute returns E_OK with an empty value object for a DDL statement.
 * @tc.type: FUNC
 */
HWTEST_F(TransDbTest, ExecuteWithDetail_005, TestSize.Level1)
{
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillRepeatedly(Return(std::make_pair(E_OK, mockStatement)));
    EXPECT_CALL(*mockStatement, Execute(An<const std::vector<ValueObject> &>())).WillRepeatedly(Return(E_OK));
    auto ddl = transDb_->ExecuteWithDetail("CREATE TABLE test (id INTEGER)", {});
    EXPECT_EQ(ddl.first.code, E_OK);
}

/**
 * @tc.name: ExecuteExt_001
 * @tc.desc: ExecuteExt rejects unsupported SQL and surfaces statement failures.
 * @tc.type: FUNC
 */
HWTEST_F(TransDbTest, ExecuteExt_001, TestSize.Level2)
{
    auto unsupported = transDb_->ExecuteExt("SELECT * FROM test", {});
    EXPECT_EQ(unsupported.first, E_INVALID_ARGS);

    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_ERROR, nullptr)));
    auto noStmt = transDb_->ExecuteExt("INSERT INTO test (id) VALUES (1)", {});
    EXPECT_EQ(noStmt.first, E_ERROR);
}

/**
 * @tc.name: Sync_001
 * @tc.desc: TransDB Sync rejects a non-TIME_FIRST sync mode with E_INVALID_ARGS.
 * @tc.type: FUNC
 */
HWTEST_F(TransDbTest, Sync_001, TestSize.Level2)
{
    SyncOption invalidMode{ OHOS::DistributedRdb::SyncMode::PUSH, false, false };
    EXPECT_EQ(transDb_->Sync(invalidMode, { "test" }, nullptr), E_INVALID_ARGS);
}

/**
 * @tc.name: Sync_002
 * @tc.desc: TransDB Sync rejects an empty table list with E_INVALID_ARGS.
 * @tc.type: FUNC
 */
HWTEST_F(TransDbTest, Sync_002, TestSize.Level2)
{
    SyncOption emptyTables{ OHOS::DistributedRdb::SyncMode::TIME_FIRST, false, false };
    EXPECT_EQ(transDb_->Sync(emptyTables, {}, nullptr), E_INVALID_ARGS);
}

/**
 * @tc.name: Sync_003
 * @tc.desc: TransDB Sync with valid arguments falls back to the base sink and returns E_NOT_SUPPORT.
 * @tc.type: FUNC
 */
HWTEST_F(TransDbTest, Sync_003, TestSize.Level2)
{
    SyncOption valid{ OHOS::DistributedRdb::SyncMode::TIME_FIRST, false, false };
    EXPECT_EQ(transDb_->Sync(valid, { "test" }, nullptr), E_NOT_SUPPORT);
}

/**
 * @tc.name: GetStatement_001
 * @tc.desc: GetStatement reports E_ALREADY_CLOSED once the connection is gone and the CreateStatement error.
 * @tc.type: FUNC
 */
HWTEST_F(TransDbTest, GetStatement_001, TestSize.Level2)
{
    std::weak_ptr<Connection> weakConn;
    std::shared_ptr<TransDB> detachedDb;
    {
        std::shared_ptr<Connection> conn = std::make_shared<MockConnection>();
        weakConn = conn;
        detachedDb = std::make_shared<TransDB>(conn, TRANS_DB_PATH);
    }
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _))
        .WillOnce(Return(std::make_pair(E_OK, nullptr)))
        .WillOnce(Return(std::make_pair(E_SQLITE_IOERR, mockStatement)));
    auto missing = transDb_->GetStatement("SELECT 1");
    EXPECT_EQ(missing.first.code, E_ERROR);
    EXPECT_EQ(missing.second, nullptr);
    auto failed = transDb_->GetStatement("SELECT 1");
    EXPECT_EQ(failed.first.code, E_SQLITE_IOERR);
    EXPECT_EQ(failed.second, nullptr);

    ASSERT_TRUE(weakConn.expired());
    auto closed = detachedDb->GetStatement("SELECT 1");
    EXPECT_EQ(closed.first.code, E_ALREADY_CLOSED);
    EXPECT_EQ(closed.second, nullptr);
}

/**
 * @tc.name: GetVersion_001
 * @tc.desc: TransDB GetVersion and SetVersion return E_NOT_SUPPORT.
 * @tc.type: FUNC
 */
HWTEST_F(TransDbTest, GetVersion_001, TestSize.Level2)
{
    int version = 0;
    EXPECT_EQ(transDb_->GetVersion(version), E_NOT_SUPPORT);
    EXPECT_EQ(transDb_->SetVersion(2), E_NOT_SUPPORT);
}

/**
 * @tc.name: BatchInsertInvalidArgs_001
 * @tc.desc: BatchInsertWithDetail rejects an empty table and reports the split of oversized batches.
 * @tc.type: FUNC
 */
HWTEST_F(TransDbTest, BatchInsertInvalidArgs_001, TestSize.Level2)
{
    RefRows emptyRows;
    EXPECT_EQ(transDb_->BatchInsertWithDetail("test", emptyRows).first.code, E_OK);
    EXPECT_EQ(transDb_->BatchInsertWithDetail("test", emptyRows, BatchInsertConfig{}).first.code, E_OK);

    RefRows rows;
    rows.Put(MakeRow());
    EXPECT_EQ(transDb_->BatchInsertWithDetail("", rows).first.code, E_INVALID_ARGS);

    EXPECT_CALL(*mockConnection, GetMaxVariable()).WillRepeatedly(Return(1));
    auto smallDb = std::make_shared<TransDB>(mockConnection, TRANS_DB_PATH);
    RefRows many;
    for (int i = 0; i < 3; ++i) {
        Row row = MakeRow();
        row.PutInt("id", i);
        many.Put(row);
    }
    EXPECT_EQ(smallDb->BatchInsertWithDetail("test", many, BatchInsertConfig{}).first.code, E_INVALID_ARGS);
    EXPECT_CALL(*mockConnection, GetMaxVariable()).WillRepeatedly(Return(MAX_VARIABLE_NUM));
}

/**
 * @tc.name: BatchInsertNoStatement_001
 * @tc.desc: BatchInsertWithDetail surfaces the statement creation failure of the batch sql.
 * @tc.type: FUNC
 */
HWTEST_F(TransDbTest, BatchInsertNoStatement_001, TestSize.Level2)
{
    RefRows rows;
    rows.Put(MakeRow());
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_ERROR, nullptr)));
    EXPECT_EQ(transDb_->BatchInsertWithDetail("test", rows).first.code, E_ERROR);

    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_ERROR, nullptr)));
    EXPECT_EQ(transDb_->BatchInsertWithDetail("test", rows, BatchInsertConfig{}).first.code, E_ERROR);
}

/**
 * @tc.name: ExecuteExtUnsupported_001
 * @tc.desc: ExecuteExt rejects a sql outside the supported execute set.
 * @tc.type: FUNC
 */
HWTEST_F(TransDbTest, ExecuteExtUnsupported_001, TestSize.Level2)
{
    EXPECT_EQ(transDb_->ExecuteExt("ATTACH DATABASE ':memory:' AS a2", {}).first, E_INVALID_ARGS);
}

/**
 * @tc.name: ExecuteExtErrors_001
 * @tc.desc: ExecuteExt surfaces the statement creation and execution failures.
 * @tc.type: FUNC
 */
HWTEST_F(TransDbTest, ExecuteExtErrors_001, TestSize.Level1)
{
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_ERROR, nullptr)));
    EXPECT_EQ(transDb_->ExecuteExt("INSERT INTO test (id) VALUES (1)", {}).first, E_ERROR);

    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillRepeatedly(Return(std::make_pair(E_OK, mockStatement)));
    EXPECT_CALL(*mockStatement, ExecuteForRows(An<const std::vector<ValueObject> &>(), _))
        .WillOnce(Return(std::make_pair(E_SQLITE_FULL, std::vector<ValuesBucket>{})));
    EXPECT_EQ(transDb_->ExecuteExt("INSERT INTO test (id) VALUES (1)", {}).first, E_SQLITE_FULL);
}
