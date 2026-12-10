/*
 * Copyright (c) 2022 Huawei Device Co., Ltd.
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

#include <cstdlib>
#include <string>

#include "abs_rdb_predicates.h"
#include "common.h"
#include "rdb_errno.h"
#include "rdb_helper.h"
#include "rdb_predicates.h"
#include "rdb_open_callback.h"

using namespace testing::ext;
using namespace OHOS::NativeRdb;

static const std::string DATABASE_NAME = RDB_TEST_PATH + "transaction_test.db";
static const char CREATE_TABLE_SQL[] =
    "CREATE TABLE IF NOT EXISTS test "
    "(id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT NOT NULL, age INTEGER, salary REAL, blobType BLOB)";
static const char CREATE_TABLE1_SQL[] =
    "CREATE TABLE IF NOT EXISTS test1 "
    "(id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT NOT NULL, age INTEGER, salary REAL, blobType BLOB)";

class TransactionTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;

    static inline std::shared_ptr<RdbStore> store_;

    class TransactionTestOpenCallback : public RdbOpenCallback {
    public:
        int OnCreate(RdbStore &store) override;
        int OnUpgrade(RdbStore &store, int oldVersion, int newVersion) override;
    };
};

int TransactionTest::TransactionTestOpenCallback::OnCreate(RdbStore &store)
{
    auto [ret, value] = store.Execute(CREATE_TABLE_SQL);
    return ret;
}

int TransactionTest::TransactionTestOpenCallback::OnUpgrade(RdbStore &store, int oldVersion, int newVersion)
{
    return E_OK;
}

void TransactionTest::SetUpTestCase()
{
    int errCode = E_OK;
    RdbHelper::DeleteRdbStore(DATABASE_NAME);
    RdbStoreConfig config(DATABASE_NAME);
    TransactionTestOpenCallback helper;
    TransactionTest::store_ = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(TransactionTest::store_, nullptr);
    ASSERT_EQ(errCode, E_OK);
}

void TransactionTest::TearDownTestCase()
{
    store_ = nullptr;
    RdbHelper::DeleteRdbStore(DATABASE_NAME);
}

void TransactionTest::SetUp()
{
    ASSERT_NE(store_, nullptr);
    store_->Execute("DELETE FROM test");
}

void TransactionTest::TearDown()
{
}

/**
 * @tc.name: RdbStore_Transaction_049
 * @tc.desc: Crash Occurs When Test Commit Fails
 *           This test case constructs a transaction commit failure scenario.
 *           A special command is used to operate the database file.
 *           To avoid affecting other test cases, this test case uses an independent database file.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionTest, RdbStore_Transaction_049, TestSize.Level1)
{
    const std::string dbPath = RDB_TEST_PATH + "transaction049_test.db";
    RdbHelper::DeleteRdbStore(dbPath);
    RdbStoreConfig config(dbPath);
    config.SetHaMode(HAMode::MAIN_REPLICA); // Dual-write must be enabled.
    config.SetReadOnly(false);
    TransactionTestOpenCallback helper;
    int errCode = E_OK;
    const int version = 1;
    std::shared_ptr<RdbStore> storePtr = RdbHelper::GetRdbStore(config, version, helper, errCode);
    EXPECT_NE(storePtr, nullptr);
    EXPECT_EQ(errCode, E_OK);

    storePtr->Execute("DROP TABLE IF EXISTS test1");
    auto res = storePtr->Execute("CREATE TABLE test1 (id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT NOT NULL)");
    ASSERT_EQ(res.first, E_OK);

    auto [ret, transaction] = storePtr->CreateTransaction(Transaction::IMMEDIATE);
    ASSERT_EQ(ret, E_OK);
    ASSERT_NE(transaction, nullptr);

    const int idValue = 1;
    Transaction::Row row;
    row.Put("id", idValue);
    row.Put("name", "Jim");
    auto result = transaction->Insert("test1", row);
    ASSERT_EQ(result.first, E_OK);
    const int count = 1;
    ASSERT_EQ(result.second, count);

    // Constructing a Commit Failure Scenario
    std::string walFile = dbPath + "-wal";

    // Disabling wal File Operations
    std::string chattrAddiCmd = "chattr +i " + walFile;
    system(chattrAddiCmd.c_str());

    ret = transaction->Commit();
    EXPECT_NE(ret, E_OK);

    // Enable the wal file operation.
    std::string chattrSubiCmd = "chattr -i " + walFile;
    system(chattrSubiCmd.c_str());

    RdbHelper::DeleteRdbStore(dbPath);
}

/**
 * @tc.name: RdbStore_Transaction_050
 * @tc.desc: abnormal testcase of trigger delete with returning in trans.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionTest, RdbStore_Transaction_050, TestSize.Level1)
{
    std::shared_ptr<RdbStore> &store = TransactionTest::store_;

    auto [res, transaction] = store->CreateTransaction(Transaction::EXCLUSIVE);
    ASSERT_EQ(res, E_OK);
    ASSERT_NE(transaction, nullptr);

    auto [code, result1] = transaction->Execute("CREATE TRIGGER before_update BEFORE UPDATE ON test"
                                                " BEGIN DELETE FROM test WHERE name = 'wang'; END");
    EXPECT_EQ(code, E_OK);

    ValuesBuckets rows;
    ValuesBucket row;
    row.Put("id", 200);
    row.Put("name", "wang");
    rows.Put(std::move(row));
    row.Put("id", 201);
    row.Put("name", "zhang");
    rows.Put(std::move(row));

    auto [status, result] = transaction->BatchInsert("test", rows, { "name" }, ConflictResolution::ON_CONFLICT_IGNORE);
    EXPECT_EQ(status, E_OK);
    EXPECT_EQ(result.changed, 2);
    ASSERT_NE(result.results, nullptr);

    auto predicates = AbsRdbPredicates("test");
    predicates.EqualTo("name", "zhang");
    ValuesBucket values;
    values.PutString("name", "liu");

    std::tie(status, result) = transaction->Update(values, predicates, { "name" });

    EXPECT_EQ(status, E_OK);
    EXPECT_EQ(result.changed, 1);
    int rowCount = -1;
    ASSERT_EQ(result.results->GetRowCount(rowCount), E_OK);
    ASSERT_EQ(rowCount, 1);
    int columnIndex = -1;
    ASSERT_EQ(result.results->GetColumnIndex("name", columnIndex), E_OK);
    std::string value;
    ASSERT_EQ(result.results->GetString(columnIndex, value), E_OK);
    EXPECT_EQ(value, "liu");

    // Check the trigger effect
    auto resultSet = transaction->QueryByStep("SELECT * FROM test");

    rowCount = -1;
    resultSet->GetRowCount(rowCount);
    ASSERT_EQ(rowCount, 1);

    transaction->Execute("DROP TRIGGER IF EXISTS before_update");

    int ret = transaction->Rollback();
    EXPECT_EQ(ret, E_OK);
}

/**
 * @tc.name: RdbStore_Transaction_051
 * @tc.desc: abnormal testcase of trigger update with returning in trans.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionTest, RdbStore_Transaction_051, TestSize.Level1)
{
    std::shared_ptr<RdbStore> &store = TransactionTest::store_;

    auto [res, transaction] = store->CreateTransaction(Transaction::EXCLUSIVE);
    ASSERT_EQ(res, E_OK);
    ASSERT_NE(transaction, nullptr);

    auto [code, result1] = transaction->Execute("CREATE TRIGGER before_delete BEFORE DELETE ON test"
                                                " BEGIN UPDATE test SET name = 'li' WHERE name = 'zhao'; END");
    EXPECT_EQ(code, E_OK);

    ValuesBuckets rows;
    ValuesBucket row;
    row.Put("id", 201);
    row.Put("name", "zhang");
    rows.Put(std::move(row));
    row.Put("id", 202);
    row.Put("name", "zhao");
    rows.Put(std::move(row));

    auto [status, result] = transaction->BatchInsert("test", rows, { "name" }, ConflictResolution::ON_CONFLICT_IGNORE);
    EXPECT_EQ(status, E_OK);
    EXPECT_EQ(result.changed, 2);
    ASSERT_NE(result.results, nullptr);

    AbsRdbPredicates predicates("test");
    predicates.EqualTo("name", "zhang");
    std::tie(status, result) = transaction->Delete(predicates, { "name" });

    EXPECT_EQ(status, E_OK);
    EXPECT_EQ(result.changed, 1);
    int rowCount = -1;
    ASSERT_EQ(result.results->GetRowCount(rowCount), E_OK);
    ASSERT_EQ(rowCount, 1);
    std::string value;
    ASSERT_EQ(result.results->GetString(0, value), E_OK);
    EXPECT_EQ(value, "zhang");

    // Check the trigger effect
    AbsRdbPredicates predicates1("test");
    predicates1.EqualTo("id", 202);
    auto [queryResult, queryStatus] = transaction->QueryByStep("select name from test where id = 202");

    rowCount = -1;
    queryResult->GetRowCount(rowCount);
    ASSERT_EQ(rowCount, 1);
    ASSERT_EQ(queryResult->GoToNextRow(), E_OK);

    value.clear();
    EXPECT_EQ(E_OK, queryResult->GetString(0, value));
    EXPECT_EQ(value, "li");

    transaction->Execute("DROP TRIGGER IF EXISTS before_update");

    int ret = transaction->Rollback();
    EXPECT_EQ(ret, E_OK);
}

/**
 * @tc.name: RdbStore_Transaction_052
 * @tc.desc: abnormal testcase of virtual table with returning in transaction.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionTest, RdbStore_Transaction_052, TestSize.Level1)
{
    std::shared_ptr<RdbStore> &store = TransactionTest::store_;
    auto [createTableStatus, createTableresult] =
        store->Execute("CREATE VIRTUAL TABLE IF NOT EXISTS articles USING fts5(title, content);");

    auto [res, transaction] = store->CreateTransaction(Transaction::EXCLUSIVE);
    ASSERT_EQ(res, E_OK);
    ASSERT_NE(transaction, nullptr);

    ValuesBuckets rows;
    ValuesBucket row;
    row.Put("title", "fts5");
    row.Put("content", "test virtual tables");
    rows.Put(std::move(row));
    auto [status, result] =
        transaction->BatchInsert("articles", rows, { "title" }, ConflictResolution::ON_CONFLICT_IGNORE);
    EXPECT_EQ(status, E_OK);
    EXPECT_EQ(result.changed, 1);
    ASSERT_NE(result.results, nullptr);
    int rowCount = -1;
    ASSERT_EQ(result.results->GetRowCount(rowCount), E_OK);
    EXPECT_EQ(rowCount, 1);
    RowEntity rowEntity;
    EXPECT_EQ(result.results->GetRow(rowEntity), E_OK);
    EXPECT_EQ(std::string(rowEntity.Get("title")), "fts5");

    AbsRdbPredicates predicates("test");
    predicates.EqualTo("title", "fts5");
    ValuesBucket values;
    values.PutString("title", "fts5 updated");

    std::tie(status, result) = transaction->Update(values, predicates, { "title" });
    // UPDATE RETURNING is not available on virtual tables
    EXPECT_EQ(status, E_SQLITE_ERROR);
    EXPECT_EQ(result.changed, -1);
    EXPECT_EQ(result.results, nullptr);

    std::tie(status, result) = store_->Delete(predicates, { "title" });
    // DELETE RETURNING is not available on virtual tables
    EXPECT_EQ(status, E_SQLITE_ERROR);
    EXPECT_EQ(result.changed, -1);

    transaction->Execute("Drop TABLE articles");
    EXPECT_EQ(transaction->Rollback(), E_OK);
}

/**
 * @tc.name: RdbStore_Transaction_053
 * @tc.desc: abnormal testcase of drop the table before closing the resultSet after querying the data.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionTest, RdbStore_Transaction_053, TestSize.Level1)
{
    std::shared_ptr<RdbStore> &store = TransactionTest::store_;

    ValuesBucket row;
    row.Put("name", "Jim");
    auto res = store->Insert("test", row);
    ASSERT_EQ(res.first, E_OK);
    res = store->Insert("test", row);
    ASSERT_EQ(res.first, E_OK);

    auto [ret, transaction] = store->CreateTransaction(Transaction::DEFERRED);
    ASSERT_EQ(ret, E_OK);
    ASSERT_NE(transaction, nullptr);

    auto resultSet = transaction->QueryByStep("SELECT * FROM test");
    int rowCount = 0;
    ret = resultSet->GetRowCount(rowCount);
    ASSERT_EQ(ret, E_OK);
    for (int i = 0; i < rowCount; i++) {
        ret = resultSet->GoToNextRow();
        ASSERT_EQ(ret, E_OK);
    }

    auto [rs, obj] = transaction->Execute("DROP TABLE test");
    ASSERT_EQ(rs, E_SQLITE_LOCKED);

    rs = resultSet->Close();
    ASSERT_EQ(rs, E_OK);
    rs = transaction->Rollback();
    ASSERT_EQ(rs, E_OK);
}

/**
 * @tc.name: RdbStore_Transaction_054
 * @tc.desc: abnormal testcase of drop the table before closing the resultSet after querying the data.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionTest, RdbStore_Transaction_054, TestSize.Level1)
{
    std::shared_ptr<RdbStore> &store = TransactionTest::store_;

    ValuesBucket row;
    row.Put("name", "Jim");
    auto res = store->Insert("test", row);
    ASSERT_EQ(res.first, E_OK);
    res = store->Insert("test", row);
    ASSERT_EQ(res.first, E_OK);

    auto [ret, transaction] = store->CreateTransaction(Transaction::DEFERRED);
    ASSERT_EQ(ret, E_OK);
    ASSERT_NE(transaction, nullptr);

    auto resultSet = transaction->QueryByStep("SELECT * FROM test");
    int rowCount = 0;
    ret = resultSet->GetRowCount(rowCount);
    ASSERT_EQ(ret, E_OK);
    for (int i = 0; i < rowCount - 1; i++) {
        ret = resultSet->GoToNextRow();
        ASSERT_EQ(ret, E_OK);
    }

    auto [rs, obj] = transaction->Execute("DROP TABLE test");
    ASSERT_EQ(rs, E_SQLITE_LOCKED);

    rs = resultSet->Close();
    ASSERT_EQ(rs, E_OK);
    rs = transaction->Rollback();
    ASSERT_EQ(rs, E_OK);
}

/**
 * @tc.name: RdbStore_Transaction_055
 * @tc.desc: normal testcase of drop the table after querying the data and closing the resultSet.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionTest, RdbStore_Transaction_055, TestSize.Level1)
{
    std::shared_ptr<RdbStore> &store = TransactionTest::store_;

    auto [rt, object] = store->Execute(CREATE_TABLE1_SQL);
    ASSERT_EQ(rt, E_OK);

    ValuesBucket row;
    row.Put("name", "Jim");
    auto res = store->Insert("test1", row);
    ASSERT_EQ(res.first, E_OK);
    res = store->Insert("test1", row);
    ASSERT_EQ(res.first, E_OK);

    auto [ret, transaction] = store->CreateTransaction(Transaction::DEFERRED);
    ASSERT_EQ(ret, E_OK);
    ASSERT_NE(transaction, nullptr);

    auto resultSet = transaction->QueryByStep("SELECT * FROM test1");
    int rowCount = 0;
    ret = resultSet->GetRowCount(rowCount);
    ASSERT_EQ(ret, E_OK);
    for (int i = 0; i < rowCount; i++) {
        ret = resultSet->GoToNextRow();
        ASSERT_EQ(ret, E_OK);
    }

    ret = resultSet->Close();
    ASSERT_EQ(ret, E_OK);

    auto [rs, obj] = transaction->Execute("DROP TABLE test1");
    ASSERT_EQ(rs, E_OK);

    rs = transaction->Commit();
    ASSERT_EQ(rs, E_OK);
}

/**
 * @tc.name: RdbStore_Transaction_056
 * @tc.desc: abnormal testcase of drop the index before closing the resultSet after querying the data.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionTest, RdbStore_Transaction_056, TestSize.Level1)
{
    std::shared_ptr<RdbStore> &store = TransactionTest::store_;

    auto [rt, object] = store->Execute("CREATE INDEX test_index ON test(age)");
    ASSERT_EQ(rt, E_OK);

    ValuesBucket row;
    row.Put("name", "Jim");
    auto res = store->Insert("test", row);
    ASSERT_EQ(res.first, E_OK);
    res = store->Insert("test", row);
    ASSERT_EQ(res.first, E_OK);

    auto [ret, transaction] = store->CreateTransaction(Transaction::DEFERRED);
    ASSERT_EQ(ret, E_OK);
    ASSERT_NE(transaction, nullptr);

    auto resultSet = transaction->QueryByStep("SELECT * FROM test");
    int rowCount = 0;
    ret = resultSet->GetRowCount(rowCount);
    ASSERT_EQ(ret, E_OK);
    for (int i = 0; i < rowCount; i++) {
        ret = resultSet->GoToNextRow();
        ASSERT_EQ(ret, E_OK);
    }

    auto [rs, obj] = transaction->Execute("DROP INDEX test_index");
    ASSERT_EQ(rs, E_SQLITE_LOCKED);

    rs = resultSet->Close();
    ASSERT_EQ(rs, E_OK);
    rs = transaction->Rollback();
    ASSERT_EQ(rs, E_OK);

    std::tie(rt, object) = store->Execute("DROP INDEX test_index");
    ASSERT_EQ(rt, E_OK);
}

/**
 * @tc.name: RdbStore_Transaction_057
 * @tc.desc: abnormal testcase of drop the index before closing the resultSet after querying the data.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionTest, RdbStore_Transaction_057, TestSize.Level1)
{
    std::shared_ptr<RdbStore> &store = TransactionTest::store_;

    auto [rt, object] = store->Execute("CREATE INDEX test_index ON test(age)");
    ASSERT_EQ(rt, E_OK);

    ValuesBucket row;
    row.Put("name", "Jim");
    auto res = store->Insert("test", row);
    ASSERT_EQ(res.first, E_OK);
    res = store->Insert("test", row);
    ASSERT_EQ(res.first, E_OK);

    auto [ret, transaction] = store->CreateTransaction(Transaction::DEFERRED);
    ASSERT_EQ(ret, E_OK);
    ASSERT_NE(transaction, nullptr);

    auto resultSet = transaction->QueryByStep("SELECT * FROM test");
    int rowCount = 0;
    ret = resultSet->GetRowCount(rowCount);
    ASSERT_EQ(ret, E_OK);
    for (int i = 0; i < rowCount - 1; i++) {
        ret = resultSet->GoToNextRow();
        ASSERT_EQ(ret, E_OK);
    }

    auto [rs, obj] = transaction->Execute("DROP INDEX test_index");
    ASSERT_EQ(rs, E_SQLITE_LOCKED);

    rs = resultSet->Close();
    ASSERT_EQ(rs, E_OK);
    rs = transaction->Rollback();
    ASSERT_EQ(rs, E_OK);

    std::tie(rt, object) = store->Execute("DROP INDEX test_index");
    ASSERT_EQ(rt, E_OK);
}

/**
 * @tc.name: RdbStore_Transaction_058
 * @tc.desc: normal testcase of drop the index after querying the data and closing the resultSet.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionTest, RdbStore_Transaction_058, TestSize.Level1)
{
    std::shared_ptr<RdbStore> &store = TransactionTest::store_;

    auto [rt, object] = store->Execute("CREATE INDEX test_index ON test(age)");
    ASSERT_EQ(rt, E_OK);

    ValuesBucket row;
    row.Put("name", "Jim");
    auto res = store->Insert("test", row);
    ASSERT_EQ(res.first, E_OK);
    res = store->Insert("test", row);
    ASSERT_EQ(res.first, E_OK);

    auto [ret, transaction] = store->CreateTransaction(Transaction::DEFERRED);
    ASSERT_EQ(ret, E_OK);
    ASSERT_NE(transaction, nullptr);

    auto resultSet = transaction->QueryByStep("SELECT * FROM test");
    int rowCount = 0;
    ret = resultSet->GetRowCount(rowCount);
    ASSERT_EQ(ret, E_OK);
    for (int i = 0; i < rowCount; i++) {
        ret = resultSet->GoToNextRow();
        ASSERT_EQ(ret, E_OK);
    }

    ret = resultSet->Close();
    ASSERT_EQ(ret, E_OK);

    auto [rs, obj] = transaction->Execute("DROP INDEX test_index");
    ASSERT_EQ(rs, E_OK);

    rs = transaction->Commit();
    ASSERT_EQ(rs, E_OK);
}

/**
 * @tc.name: RdbStore_Transaction_059
 * @tc.desc: normal testcase of drop the table after querying the data and closing the resultSet.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionTest, RdbStore_Transaction_059, TestSize.Level1)
{
    std::shared_ptr<RdbStore> &store = TransactionTest::store_;

    auto [rt, object] = store->Execute(CREATE_TABLE1_SQL);
    ASSERT_EQ(rt, E_OK);

    auto [res, transaction] = store->CreateTransaction(Transaction::DEFERRED);
    ASSERT_EQ(res, E_OK);
    ASSERT_NE(transaction, nullptr);

    auto resultSet = transaction->QueryByStep("SELECT * FROM test1");
    int rowCount = 0;
    auto ret = resultSet->GetRowCount(rowCount);
    ASSERT_EQ(ret, E_OK);
    for (int i = 0; i < rowCount; i++) {
        ret = resultSet->GoToNextRow();
        ASSERT_EQ(ret, E_OK);
    }

    auto [rs, obj] = transaction->Execute("DROP TABLE test1");
    ASSERT_EQ(rs, E_OK);

    rs = resultSet->Close();
    ASSERT_EQ(rs, E_OK);

    rs = transaction->Commit();
    ASSERT_EQ(rs, E_OK);
}

/**
 * @tc.name: RdbStore_Transaction_060
 * @tc.desc: normal testcase of drop the index after querying the data and closing the resultSet.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionTest, RdbStore_Transaction_060, TestSize.Level1)
{
    std::shared_ptr<RdbStore> &store = TransactionTest::store_;

    auto [rt, object] = store->Execute("CREATE INDEX test_index ON test(age)");
    ASSERT_EQ(rt, E_OK);

    auto [res, transaction] = store->CreateTransaction(Transaction::DEFERRED);
    ASSERT_EQ(res, E_OK);
    ASSERT_NE(transaction, nullptr);

    auto resultSet = transaction->QueryByStep("SELECT * FROM test");
    int rowCount = 0;
    auto ret = resultSet->GetRowCount(rowCount);
    ASSERT_EQ(ret, E_OK);
    for (int i = 0; i < rowCount; i++) {
        ret = resultSet->GoToNextRow();
        ASSERT_EQ(ret, E_OK);
    }

    auto [rs, obj] = transaction->Execute("DROP INDEX test_index");
    ASSERT_EQ(rs, E_OK);

    rs = resultSet->Close();
    ASSERT_EQ(rs, E_OK);

    rs = transaction->Commit();
    ASSERT_EQ(rs, E_OK);
}

/**
 * @tc.name: RdbStore_Transaction_061
 * @tc.desc: abnormal testcase of drop the table before closing the resultSet after querying the data.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionTest, RdbStore_Transaction_061, TestSize.Level1)
{
    std::shared_ptr<RdbStore> &store = TransactionTest::store_;

    auto [rt, object] = store->Execute(CREATE_TABLE1_SQL);
    ASSERT_EQ(rt, E_OK);

    ValuesBucket row;
    row.Put("name", "Jim");
    auto res = store->Insert("test", row);
    ASSERT_EQ(res.first, E_OK);
    res = store->Insert("test", row);
    ASSERT_EQ(res.first, E_OK);

    auto [ret, transaction] = store->CreateTransaction(Transaction::DEFERRED);
    ASSERT_EQ(ret, E_OK);
    ASSERT_NE(transaction, nullptr);

    auto resultSet = transaction->QueryByStep("SELECT * FROM test");
    int rowCount = 0;
    ret = resultSet->GetRowCount(rowCount);
    ASSERT_EQ(ret, E_OK);
    for (int i = 0; i < rowCount; i++) {
        ret = resultSet->GoToNextRow();
        ASSERT_EQ(ret, E_OK);
    }

    auto [rs, obj] = transaction->Execute("DROP TABLE test1");
    ASSERT_EQ(rs, E_SQLITE_LOCKED);

    rs = resultSet->Close();
    ASSERT_EQ(rs, E_OK);
    rs = transaction->Rollback();
    ASSERT_EQ(rs, E_OK);
}

/**
 * @tc.name: RdbStore_Transaction_062
 * @tc.desc: abnormal testcase of drop the table before closing the resultSet after querying the data.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionTest, RdbStore_Transaction_062, TestSize.Level1)
{
    std::shared_ptr<RdbStore> &store = TransactionTest::store_;

    ValuesBucket row;
    row.Put("name", "Jim");
    auto res = store->Insert("test", row);
    ASSERT_EQ(res.first, E_OK);
    res = store->Insert("test", row);
    ASSERT_EQ(res.first, E_OK);

    auto [ret, transaction] = store->CreateTransaction(Transaction::DEFERRED);
    ASSERT_EQ(ret, E_OK);
    ASSERT_NE(transaction, nullptr);

    auto resultSet = transaction->QueryByStep("SELECT * FROM test");

    auto [rs, obj] = transaction->Execute("DROP TABLE test");
    ASSERT_EQ(rs, E_OK);

    rs = resultSet->Close();
    ASSERT_EQ(rs, E_OK);
    rs = transaction->Rollback();
    ASSERT_EQ(rs, E_OK);
}

/**
 * @tc.name: RdbStore_Transaction_063
 * @tc.desc: normal testcase of drop the table before closing the resultSet after querying the data.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionTest, RdbStore_Transaction_063, TestSize.Level1)
{
    std::shared_ptr<RdbStore> &store = TransactionTest::store_;

    ValuesBucket row;
    row.Put("name", "Jim");
    auto res = store->Insert("test", row);
    ASSERT_EQ(res.first, E_OK);
    res = store->Insert("test", row);
    ASSERT_EQ(res.first, E_OK);

    auto [ret, transaction] = store->CreateTransaction(Transaction::DEFERRED);
    ASSERT_EQ(ret, E_OK);
    ASSERT_NE(transaction, nullptr);

    auto resultSet = transaction->QueryByStep("SELECT * FROM test");
    int rowCount = 0;
    ret = resultSet->GetRowCount(rowCount);
    ASSERT_EQ(ret, E_OK);
    for (int i = 0; i < rowCount; i++) {
        ret = resultSet->GoToNextRow();
        ASSERT_EQ(ret, E_OK);
    }

    ret = resultSet->GoToNextRow();
    ASSERT_NE(ret, E_OK);

    auto [rs, obj] = transaction->Execute("DROP TABLE test");
    ASSERT_EQ(rs, E_OK);

    rs = resultSet->Close();
    ASSERT_EQ(rs, E_OK);
    rs = transaction->Rollback();
    ASSERT_EQ(rs, E_OK);
}


/**
 * @tc.name: T_ErrMsg_001
 * @tc.desc: Verify Transaction Execute reports the exact sqlite syntax error message
 *           on the RdbErr out-param.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionTest, T_ErrMsg_001, TestSize.Level1)
{
    std::shared_ptr<RdbStore> &store = TransactionTest::store_;
    auto [ret, transaction] = store->CreateTransaction(Transaction::DEFERRED);
    ASSERT_EQ(ret, E_OK);
    ASSERT_NE(transaction, nullptr);

    // "CREAATE" is a misspelled keyword -- prepare fails with a syntax error
    auto [err, value] = transaction->ExecuteWithDetail("CREAATE TABLE t_errmsg_test(id int)");
    auto execRet = err.code;
    EXPECT_EQ(execRet, E_SQLITE_ERROR);
    EXPECT_EQ(err.msg, "near \"CREAATE\": syntax error");

    transaction->Rollback();
}

/**
 * @tc.name: T_ErrMsg_002
 * @tc.desc: Verify the RdbErr BatchInsert overload of Transaction reports the
 *           sqlite error context when the destination table does not exist.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionTest, T_ErrMsg_002, TestSize.Level1)
{
    std::shared_ptr<RdbStore> &store = TransactionTest::store_;
    auto [ret, transaction] = store->CreateTransaction(Transaction::DEFERRED);
    ASSERT_EQ(ret, E_OK);
    ASSERT_NE(transaction, nullptr);

    ValuesBuckets rows;
    ValuesBucket row;
    row.Put("name", "Jim");
    rows.Put(std::move(row));

    auto [err, changed] = transaction->BatchInsertWithDetail("nonexistent_table", rows);
    auto status = err.code;
    EXPECT_NE(status, E_OK) << "inserting into a nonexistent table must fail";
    EXPECT_EQ(changed, -1) << "a failed batch insert reports no changed rows";
    EXPECT_EQ(err.code, status) << "the RdbErr code must match the returned status";
    EXPECT_NE(err.msg, "") << "the sqlite error context must be reported";

    transaction->Rollback();
}

/**
 * @tc.name: T_ErrMsg_003
 * @tc.desc: Verify the RdbErr BatchInsert overload of Transaction succeeds with
 *           zero changed rows for an empty ValuesBuckets input.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionTest, T_ErrMsg_003, TestSize.Level1)
{
    std::shared_ptr<RdbStore> &store = TransactionTest::store_;
    auto [ret, transaction] = store->CreateTransaction(Transaction::DEFERRED);
    ASSERT_EQ(ret, E_OK);
    ASSERT_NE(transaction, nullptr);

    ValuesBuckets rows;
    auto [err, changed] = transaction->BatchInsertWithDetail("test", rows);
    auto status = err.code;
    EXPECT_EQ(status, E_OK) << "an empty batch insert must succeed";
    EXPECT_EQ(changed, 0) << "an empty batch insert changes no rows";
    EXPECT_EQ(err.code, E_OK);
    EXPECT_EQ(err.msg, "") << "a successful call leaves the RdbErr message empty";

    transaction->Rollback();
}


class BareTransaction : public Transaction {
public:
    int32_t Close() override
    {
        return E_OK;
    }
    std::pair<int32_t, int64_t> BatchInsert(const std::string &table, const Rows &rows) override
    {
        return { E_OK, 0 };
    }
};

/**
 * @tc.name: CovBranch_RollbackNoTransaction_001
 * @tc.desc: Rollback without a begun transaction takes the empty-stack branch.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionTest, CovBranch_RollbackNoTransaction_001, TestSize.Level1)
{
    const std::string dbPath = RDB_TEST_PATH + "branchcov_rollback.db";
    RdbHelper::DeleteRdbStore(dbPath);
    RdbStoreConfig config(dbPath);
    TransactionTest::TransactionTestOpenCallback callback;
    int errCode = E_OK;
    auto store = RdbHelper::GetRdbStore(config, 1, callback, errCode);
    ASSERT_NE(store, nullptr);
    EXPECT_NE(store->RollBackWithDetail().code, E_OK);
    RdbHelper::DeleteRdbStore(dbPath);
}

/**
 * @tc.name: CovBranch_TxnBadSql_001
 * @tc.desc: A transaction Execute with a syntax error takes the statement failure
 *           branch of the transaction-scoped store.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionTest, CovBranch_TxnBadSql_001, TestSize.Level1)
{
    const std::string dbPath = RDB_TEST_PATH + "branchcov_txnbad.db";
    RdbHelper::DeleteRdbStore(dbPath);
    RdbStoreConfig config(dbPath);
    TransactionTest::TransactionTestOpenCallback callback;
    int errCode = E_OK;
    auto store = RdbHelper::GetRdbStore(config, 1, callback, errCode);
    ASSERT_NE(store, nullptr);
    auto [txnErr, transaction] = store->CreateTransactionWithDetail(Transaction::IMMEDIATE);
    EXPECT_EQ(txnErr.code, E_OK);
    ASSERT_NE(transaction, nullptr);
    auto [err, value] = transaction->ExecuteWithDetail("SELEC bad syntax");
    EXPECT_NE(err.code, E_OK);
    EXPECT_FALSE(err.msg.empty());
    EXPECT_EQ(transaction->CommitWithDetail().code, E_OK);
    RdbHelper::DeleteRdbStore(dbPath);
}

/**
 * @tc.name: CovBranch_TxnClosedStore_001
 * @tc.desc: Transaction CRUD after the owning store is closed returns
 *           E_ALREADY_CLOSED from the expired-connection branches.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionTest, CovBranch_TxnClosedStore_001, TestSize.Level1)
{
    const std::string dbPath = RDB_TEST_PATH + "branchcov_txnclosed.db";
    RdbHelper::DeleteRdbStore(dbPath);
    RdbStoreConfig config(dbPath);
    TransactionTest::TransactionTestOpenCallback callback;
    int errCode = E_OK;
    auto store = RdbHelper::GetRdbStore(config, 1, callback, errCode);
    ASSERT_NE(store, nullptr);
    auto [txnErr, transaction] = store->CreateTransactionWithDetail(Transaction::IMMEDIATE);
    EXPECT_EQ(txnErr.code, E_OK);
    ASSERT_NE(transaction, nullptr);
    store = nullptr;
    ValuesBucket row;
    row.PutInt("id", 1);
    row.PutString("name", "a");
    EXPECT_EQ(transaction->InsertWithDetail("test", row).first.code, E_ALREADY_CLOSED);
    EXPECT_EQ(transaction->UpdateWithDetail(row, RdbPredicates("test")).first.code, E_ALREADY_CLOSED);
    EXPECT_EQ(transaction->ExecuteWithDetail("SELECT 1").first.code, E_ALREADY_CLOSED);
    RdbHelper::DeleteRdbStore(dbPath);
}

/**
 * @tc.name: CovBranch_TxnInsertConflict_001
 * @tc.desc: A transaction insert that violates the primary key fails the statement
 *           and skips the audit-append branch.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionTest, CovBranch_TxnInsertConflict_001, TestSize.Level1)
{
    const std::string dbPath = RDB_TEST_PATH + "branchcov_txnconflict.db";
    RdbHelper::DeleteRdbStore(dbPath);
    RdbStoreConfig config(dbPath);
    TransactionTest::TransactionTestOpenCallback callback;
    int errCode = E_OK;
    auto store = RdbHelper::GetRdbStore(config, 1, callback, errCode);
    ASSERT_NE(store, nullptr);
    ValuesBucket seed;
    seed.PutInt("id", 1);
    seed.PutString("name", "a");
    auto [txnErr, transaction] = store->CreateTransactionWithDetail(Transaction::IMMEDIATE);
    EXPECT_EQ(txnErr.code, E_OK);
    ASSERT_NE(transaction, nullptr);
    EXPECT_EQ(transaction->InsertWithDetail("test", seed).first.code, E_OK);
    seed.PutString("name", "b");
    auto [err, rowId] = transaction->InsertWithDetail("test", seed);
    EXPECT_NE(err.code, E_OK);
    EXPECT_FALSE(err.msg.empty());
    EXPECT_EQ(transaction->RollbackWithDetail().code, E_OK);
    RdbHelper::DeleteRdbStore(dbPath);
}

/**
 * @tc.name: CovBranch_TxnCrudBadTable_001
 * @tc.desc: Transaction insert, update and execute against a nonexistent table
 *           take the statement failure branches.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionTest, CovBranch_TxnCrudBadTable_001, TestSize.Level1)
{
    const std::string dbPath = RDB_TEST_PATH + "branchcov_txnbadtbl.db";
    RdbHelper::DeleteRdbStore(dbPath);
    RdbStoreConfig config(dbPath);
    TransactionTest::TransactionTestOpenCallback callback;
    int errCode = E_OK;
    auto store = RdbHelper::GetRdbStore(config, 1, callback, errCode);
    ASSERT_NE(store, nullptr);
    auto [txnErr, transaction] = store->CreateTransactionWithDetail(Transaction::IMMEDIATE);
    EXPECT_EQ(txnErr.code, E_OK);
    ASSERT_NE(transaction, nullptr);
    ValuesBucket row;
    row.PutInt("id", 1);
    row.PutString("name", "a");
    auto [insErr, rowId] = transaction->InsertWithDetail("no_such_table", row);
    EXPECT_NE(insErr.code, E_OK);
    auto [updErr, changed] = transaction->UpdateWithDetail(row, RdbPredicates("no_such_table"));
    EXPECT_NE(updErr.code, E_OK);
    auto [execErr, value] = transaction->ExecuteWithDetail("SELECT FROM");
    EXPECT_NE(execErr.code, E_OK);
    EXPECT_EQ(transaction->RollbackWithDetail().code, E_OK);
    RdbHelper::DeleteRdbStore(dbPath);
}

/**
 * @tc.name: CovBranch_TxnInsertIgnoreConflict_001
 * @tc.desc: A transaction insert with ON_CONFLICT_IGNORE on a duplicate key
 *           succeeds with row id zero.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionTest, CovBranch_TxnInsertIgnoreConflict_001, TestSize.Level1)
{
    const std::string dbPath = RDB_TEST_PATH + "branchcov_txnignore.db";
    RdbHelper::DeleteRdbStore(dbPath);
    RdbStoreConfig config(dbPath);
    TransactionTest::TransactionTestOpenCallback callback;
    int errCode = E_OK;
    auto store = RdbHelper::GetRdbStore(config, 1, callback, errCode);
    ASSERT_NE(store, nullptr);
    ValuesBucket seed;
    seed.PutInt("id", 1);
    seed.PutString("name", "a");
    auto [txnErr, transaction] = store->CreateTransactionWithDetail(Transaction::IMMEDIATE);
    EXPECT_EQ(txnErr.code, E_OK);
    ASSERT_NE(transaction, nullptr);
    EXPECT_EQ(transaction->InsertWithDetail("test", seed, {}).first.code, E_OK);
    InsertConfig insertConfig;
    insertConfig.resolution = ConflictResolution::ON_CONFLICT_IGNORE;
    seed.PutString("name", "b");
    auto [err, rowId] = transaction->InsertWithDetail("test", seed, insertConfig);
    EXPECT_EQ(err.code, E_OK);
    EXPECT_LE(rowId, 0);
    EXPECT_EQ(transaction->RollbackWithDetail().code, E_OK);
    RdbHelper::DeleteRdbStore(dbPath);
}

/**
 * @tc.name: CovBranch_RollbackInTransaction_001
 * @tc.desc: Rollback while the transaction stack is non-empty takes the
 *           stack-aware branch.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionTest, CovBranch_RollbackInTransaction_001, TestSize.Level1)
{
    const std::string dbPath = RDB_TEST_PATH + "branchcov_rbtxn.db";
    RdbHelper::DeleteRdbStore(dbPath);
    RdbStoreConfig config(dbPath);
    TransactionTest::TransactionTestOpenCallback callback;
    int errCode = E_OK;
    auto store = RdbHelper::GetRdbStore(config, 1, callback, errCode);
    ASSERT_NE(store, nullptr);
    EXPECT_EQ(store->BeginTransactionWithDetail().code, E_OK);
    ValuesBucket row;
    row.PutInt("id", 1);
    row.PutString("name", "a");
    EXPECT_EQ(store->InsertWithDetail("test", row, {}).first.code, E_OK);
    EXPECT_EQ(store->RollBackWithDetail().code, E_OK);
    RdbHelper::DeleteRdbStore(dbPath);
}

/**
 * @tc.name: CovBranch_BareTransactionDefaults_001
 * @tc.desc: Cover the Transaction base-class bridges and WithDetail defaults:
 *           an unoverridden transaction reports E_NOT_SUPPORT.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionTest, CovBranch_BareTransactionDefaults_001, TestSize.Level1)
{
    BareTransaction transaction;
    ValuesBucket row;
    row.PutInt("id", 1);
    row.PutString("name", "a");
    EXPECT_NE(transaction.Commit(), E_OK);
    EXPECT_NE(transaction.Rollback(), E_OK);
    EXPECT_NE(transaction.Insert("test", row).first, E_OK);
    EXPECT_NE(transaction.Update(row, RdbPredicates("test")).first, E_OK);
    EXPECT_NE(transaction.Delete(RdbPredicates("test")).first, E_OK);
    EXPECT_NE(transaction.Execute("SELECT 1", RdbStore::Values()).first, E_OK);
    EXPECT_NE(transaction.ExecuteExt("SELECT 1", {}).first, E_OK);
    EXPECT_EQ(nullptr, transaction.QueryByStep("SELECT 1", RdbStore::Values()).get());
    EXPECT_EQ(E_OK, transaction.Close());
}

/**
 * @tc.name: CovBranch_TxnBatchInsertNoChange_001
 * @tc.desc: A transaction batch insert whose rows are all ignored (ON CONFLICT
 *           IGNORE duplicates) succeeds with zero changed rows.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionTest, CovBranch_TxnBatchInsertNoChange_001, TestSize.Level1)
{
    const std::string dbPath = RDB_TEST_PATH + "branchcov_txnbatch.db";
    RdbHelper::DeleteRdbStore(dbPath);
    RdbStoreConfig config(dbPath);
    TransactionTest::TransactionTestOpenCallback callback;
    int errCode = E_OK;
    auto store = RdbHelper::GetRdbStore(config, 1, callback, errCode);
    ASSERT_NE(store, nullptr);
    ValuesBucket seed;
    seed.PutInt("id", 1);
    seed.PutString("name", "a");
    auto [insErr, insRowId] = store->Insert("test", seed);
    EXPECT_EQ(insErr, E_OK);
    auto [txnErr, transaction] = store->CreateTransactionWithDetail(Transaction::IMMEDIATE);
    EXPECT_EQ(txnErr.code, E_OK);
    ASSERT_NE(transaction, nullptr);
    std::vector<ValuesBucket> rowList;
    for (const char *name : { "dup", "dup2" }) {
        ValuesBucket bucket;
        bucket.PutInt("id", 1);
        bucket.PutString("name", name);
        rowList.push_back(bucket);
    }
    ValuesBuckets rows(rowList);
    BatchInsertConfig batchConfig;
    batchConfig.resolution = ConflictResolution::ON_CONFLICT_IGNORE;
    auto [err, results] = transaction->BatchInsertWithDetail("test", rows, batchConfig);
    EXPECT_EQ(err.code, E_OK);
    EXPECT_EQ(results.changed, 0);
    EXPECT_EQ(transaction->CommitWithDetail().code, E_OK);
    RdbHelper::DeleteRdbStore(dbPath);
}


/**
 * @tc.name: RdbStore_Transaction_QueryMissingTable_059
 * @tc.desc: Query a missing table inside a transaction (safe step result set):
 *           the query returns timely, the original prepare error code and the
 *           sqlite detail stay readable, and the transaction can still roll back.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionTest, RdbStore_Transaction_QueryMissingTable_059, TestSize.Level1)
{
    ASSERT_NE(store_, nullptr);
    auto [ret, transaction] = store_->CreateTransaction(Transaction::IMMEDIATE);
    ASSERT_EQ(ret, E_OK);
    ASSERT_NE(transaction, nullptr);

    auto resultSet = transaction->QueryByStep("SELECT * FROM trans_missing_table");
    ASSERT_NE(resultSet, nullptr);
    auto [errCode, colNames] = resultSet->GetWholeColumnNames();
    EXPECT_EQ(errCode, E_SQLITE_ERROR) << "the original prepare error code is carried out";
    EXPECT_TRUE(colNames.empty()) << "no columns on a failed prepare";
    std::string errMsg = resultSet->GetLastErrorMsg();
    EXPECT_NE(errMsg.find("no such table"), std::string::npos) << "the missing-table detail stays readable";
    EXPECT_NE(resultSet->GoToNextRow(), E_OK) << "iteration reports the failure instead of hanging";
    EXPECT_EQ(resultSet->Close(), E_OK);

    int rollbackRet = transaction->Rollback();
    EXPECT_EQ(rollbackRet, E_OK) << "the transaction is still usable after the failed query";
}
