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
// Tests for frameworks/native/rdb/src/rdb_store_decorator.cpp: the
// fault-injection hit branches are driven with the rdb_fault_inject_config.json
// file of the database directory (root builds), following the
// RdbMockInjectTest recipe; the pass-through branches run on a store opened
// without the config file.

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "common.h"
#include "rdb_errno.h"
#include "rdb_helper.h"
#include "rdb_open_callback.h"
#include "rdb_predicates.h"
#include "rdb_store_config.h"
#include "rdb_store_decorator.h"
#include "rdb_types.h"
#include "transaction.h"
#include "values_bucket.h"

using namespace testing::ext;
using namespace OHOS::NativeRdb;
using OHOS::DistributedRdb::QueryOptions;

namespace {
const std::string DECOR_DB = RDB_TEST_PATH + "decorator_cov_test.db";
const std::string DECOR_CONFIG = RDB_TEST_PATH + "rdb_fault_inject_config.json";
const std::string PLAIN_DB = RDB_TEST_PATH + "decorator_cov2_test.db";
const std::string DECOR_BACKUP_DB = RDB_TEST_PATH + "decor_backup.db";
const std::string PLAIN_BACKUP = RDB_TEST_PATH + "decorator_cov2_backup.db";
const std::string FAIL_OPEN_DB = RDB_TEST_PATH + "no_such_dir/decorator_cov2_fail.db";
constexpr const char *CREATE_TABLE_SQL = "CREATE TABLE IF NOT EXISTS test (id INTEGER PRIMARY KEY, name TEXT)";
} // namespace

class RdbStoreDecoratorTest : public testing::Test {
public:
    static void SetUpTestCase(void);
    static void TearDownTestCase(void);
    void SetUp();
    void TearDown();

protected:
    void RemoveConfig();
    void WriteConfig(const std::string &content);
    std::shared_ptr<RdbStore> OpenStoreWithConfig(const std::string &content, int &errCode);
    std::shared_ptr<RdbStore> OpenPlainStore();
};

class DecoratorOpenCallback : public RdbOpenCallback {
public:
    int OnCreate(RdbStore &store) override;
    int OnUpgrade(RdbStore &store, int oldVersion, int newVersion) override;
};

int DecoratorOpenCallback::OnCreate(RdbStore &store)
{
    return store.ExecuteSql(CREATE_TABLE_SQL);
}

int DecoratorOpenCallback::OnUpgrade(RdbStore &store, int oldVersion, int newVersion)
{
    return E_OK;
}

void RdbStoreDecoratorTest::SetUpTestCase(void)
{
}

void RdbStoreDecoratorTest::TearDownTestCase(void)
{
}

void RdbStoreDecoratorTest::SetUp(void)
{
    RemoveConfig();
}

void RdbStoreDecoratorTest::TearDown(void)
{
    RemoveConfig();
    RdbHelper::ClearCache();
    RdbHelper::DeleteRdbStore(DECOR_DB);
    RdbHelper::DeleteRdbStore(PLAIN_DB);
    RdbHelper::DeleteRdbStore(DECOR_BACKUP_DB);
}

void RdbStoreDecoratorTest::RemoveConfig()
{
    if (remove(DECOR_CONFIG.c_str()) != 0 && errno != ENOENT) {
        GTEST_LOG_(WARNING) << "remove config failed, errno: " << errno;
    }
}

void RdbStoreDecoratorTest::WriteConfig(const std::string &content)
{
    std::ofstream fout(DECOR_CONFIG, std::ios::trunc);
    ASSERT_TRUE(fout.is_open());
    fout << content << std::endl;
}

std::shared_ptr<RdbStore> RdbStoreDecoratorTest::OpenStoreWithConfig(const std::string &content, int &errCode)
{
    // Phase 1: clean open so OnCreate builds the table without injection.
    RemoveConfig();
    RdbHelper::ClearCache();
    RdbHelper::DeleteRdbStore(DECOR_DB);
    DecoratorOpenCallback callback;
    RdbStoreConfig config(DECOR_DB);
    errCode = E_ERROR;
    auto store = RdbHelper::GetRdbStore(config, 1, callback, errCode);
    if (store == nullptr) {
        return nullptr;
    }
    // Phase 2: write the config and reopen; the version matches so no open
    // callback runs and the whole budget stays for the assertions.
    WriteConfig(content);
    RdbHelper::ClearCache();
    errCode = E_ERROR;
    return RdbHelper::GetRdbStore(config, 1, callback, errCode);
}

std::shared_ptr<RdbStore> RdbStoreDecoratorTest::OpenPlainStore()
{
    RdbHelper::ClearCache();
    RdbHelper::DeleteRdbStore(PLAIN_DB);
    DecoratorOpenCallback callback;
    int errCode = E_ERROR;
    auto store = RdbHelper::GetRdbStore(RdbStoreConfig(PLAIN_DB), 1, callback, errCode);
    if (store != nullptr) {
        EXPECT_EQ(errCode, E_OK);
    }
    return store;
}

#ifdef RDB_FAULT_INJECTION_ENABLE
/**
 * @tc.name: DecoratorInsert_001
 * @tc.desc: The insert family injection returns E_SQLITE_CORRUPT for insert and both batch inserts.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreDecoratorTest, DecoratorInsert_001, TestSize.Level2)
{
    const std::string content = R"({"databases": {"decorator_cov_test.db": {"operations": {"insert": {}}}}})";
    int errCode = E_ERROR;
    auto store = OpenStoreWithConfig(content, errCode);
    ASSERT_NE(store, nullptr);
    EXPECT_EQ(errCode, E_OK);

    ValuesBucket bucket;
    bucket.PutInt("id", 1);
    int64_t rowId = 0;
    EXPECT_EQ(store->Insert(rowId, "test", bucket), E_SQLITE_CORRUPT);
    EXPECT_EQ(store->BatchInsert(rowId, "test", std::vector<ValuesBucket>{ bucket }), E_SQLITE_CORRUPT);
    ValuesBuckets rows;
    rows.Put(bucket);
    EXPECT_EQ(store->BatchInsertWithDetail("test", rows).first.code, E_SQLITE_CORRUPT);
    EXPECT_EQ(store->BatchInsertWithDetail("test", rows, BatchInsertConfig{}).first.code, E_SQLITE_CORRUPT);
}

/**
 * @tc.name: DecoratorUpdateDelete_001
 * @tc.desc: The update and delete family injections return E_SQLITE_CORRUPT.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreDecoratorTest, DecoratorUpdateDelete_001, TestSize.Level2)
{
    const std::string content =
        R"({"databases": {"decorator_cov_test.db": {"operations": {"update": {}, "delete": {}}}}})";
    int errCode = E_ERROR;
    auto store = OpenStoreWithConfig(content, errCode);
    ASSERT_NE(store, nullptr);

    ValuesBucket bucket;
    bucket.PutInt("id", 1);
    AbsRdbPredicates predicates("test");
    EXPECT_EQ(store->UpdateWithDetail(bucket, predicates, UpdateConfig{}).first.code, E_SQLITE_CORRUPT);
    EXPECT_EQ(store->DeleteWithDetail(predicates, DeleteConfig{}).first.code, E_SQLITE_CORRUPT);
}

/**
 * @tc.name: DecoratorQueryCount_001
 * @tc.desc: The query family injection nulls result sets and corrupts Count.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreDecoratorTest, DecoratorQueryCount_001, TestSize.Level2)
{
    const std::string content = R"({"databases": {"decorator_cov_test.db": {"operations": {"query": {}}}}})";
    int errCode = E_ERROR;
    auto store = OpenStoreWithConfig(content, errCode);
    ASSERT_NE(store, nullptr);

    auto resultSet = store->QuerySql("SELECT * FROM test");
    EXPECT_EQ(resultSet, nullptr);
    int64_t count = 0;
    AbsRdbPredicates predicates("test");
    EXPECT_EQ(store->Count(count, predicates), E_SQLITE_CORRUPT);
}

/**
 * @tc.name: DecoratorTransaction_001
 * @tc.desc: The transaction family injection corrupts every transaction entry point.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreDecoratorTest, DecoratorTransaction_001, TestSize.Level2)
{
    const std::string content = R"({"databases": {"decorator_cov_test.db": {"operations": {"transaction": {}}}}})";
    int errCode = E_ERROR;
    auto store = OpenStoreWithConfig(content, errCode);
    ASSERT_NE(store, nullptr);

    EXPECT_EQ(store->BeginTransaction(), E_SQLITE_CORRUPT);
    EXPECT_EQ(store->BeginTrans().first, E_SQLITE_CORRUPT);
    EXPECT_EQ(store->RollBack(), E_SQLITE_CORRUPT);
    EXPECT_EQ(store->Commit(), E_SQLITE_CORRUPT);
    EXPECT_EQ(store->Commit(1), E_SQLITE_CORRUPT);
    EXPECT_EQ(store->RollBack(1), E_SQLITE_CORRUPT);
    auto created = store->CreateTransaction(Transaction::TransactionType::DEFERRED);
    EXPECT_EQ(created.first, E_SQLITE_CORRUPT);
}

/**
 * @tc.name: DecoratorBackupRestore_001
 * @tc.desc: The per-method injections corrupt Backup, Restore and ForceRestore.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreDecoratorTest, DecoratorBackupRestore_001, TestSize.Level2)
{
    const std::string content = R"({"databases": {"decorator_cov_test.db": {"methods":)"
        R"({"Backup": {}, "Restore": {}, "ForceRestore": {}}}}})";
    int errCode = E_ERROR;
    auto store = OpenStoreWithConfig(content, errCode);
    ASSERT_NE(store, nullptr);

    EXPECT_EQ(store->BackupWithDetail(RDB_TEST_PATH + "decor_backup.db", {}, true).code, E_SQLITE_CORRUPT);
    EXPECT_EQ(store->RestoreWithDetail(RDB_TEST_PATH + "decor_backup.db", {}).code, E_SQLITE_CORRUPT);
    EXPECT_EQ(store->ForceRestore(RDB_TEST_PATH + "decor_backup.db", {}), E_SQLITE_CORRUPT);
}

/**
 * @tc.name: DecoratorResultSetWrap_001
 * @tc.desc: A method-only entry still wraps query result sets through the decorator.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreDecoratorTest, DecoratorResultSetWrap_001, TestSize.Level2)
{
    const std::string content = R"({"databases": {"decorator_cov_test.db": {"methods": {"Backup": {}}}}})";
    int errCode = E_ERROR;
    auto store = OpenStoreWithConfig(content, errCode);
    ASSERT_NE(store, nullptr);

    auto resultSet = store->QuerySql("SELECT * FROM test");
    EXPECT_NE(resultSet, nullptr);
    EXPECT_EQ(resultSet->GoToNextRow(), E_ROW_OUT_RANGE);
    resultSet = nullptr;
}

/**
 * @tc.name: DecoratorExecute_001
 * @tc.desc: The execute family injections corrupt the store execute entries.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreDecoratorTest, DecoratorExecute_001, TestSize.Level2)
{
    const std::string content = R"({"databases": {"decorator_cov_test.db": {"operations": {"executeSql": {}}}}})";
    int errCode = E_ERROR;
    auto store = OpenStoreWithConfig(content, errCode);
    ASSERT_NE(store, nullptr);

    EXPECT_EQ(store->ExecuteSql("INSERT INTO test (id) VALUES (1)"), E_SQLITE_CORRUPT);
    EXPECT_EQ(store->ExecuteWithDetail("INSERT INTO test (id) VALUES (1)").first.code, E_SQLITE_CORRUPT);
    EXPECT_EQ(store->ExecuteExt("INSERT INTO test (id) VALUES (1)").first, E_SQLITE_CORRUPT);
    int64_t outValue = 0;
    EXPECT_EQ(store->ExecuteAndGetLong(outValue, "SELECT COUNT(*) FROM test"), E_SQLITE_CORRUPT);
    std::string outString;
    EXPECT_EQ(store->ExecuteAndGetString(outString, "SELECT name FROM test"), E_SQLITE_CORRUPT);
    EXPECT_EQ(store->ExecuteForLastInsertedRowId(outValue, "INSERT INTO test (id) VALUES (1)"), E_SQLITE_CORRUPT);
    EXPECT_EQ(store->ExecuteForChangedRowCount(outValue, "UPDATE test SET id = 2"), E_SQLITE_CORRUPT);
}
#endif

/**
 * @tc.name: DecoratorPassThroughCrud_001
 * @tc.desc: Without an inject config the decorated insert family passes through to the store.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreDecoratorTest, DecoratorPassThroughCrud_001, TestSize.Level1)
{
    auto store = OpenPlainStore();
    ASSERT_NE(store, nullptr);
    int64_t rowId = 0;
    ValuesBucket first;
    first.PutInt("id", 1);
    first.PutString("name", "alice");
    EXPECT_EQ(store->Insert(rowId, "test", first), E_OK);

    ValuesBucket second;
    second.PutInt("id", 2);
    second.PutString("name", "bob");
    EXPECT_EQ(store->BatchInsert(rowId, "test", std::vector<ValuesBucket>{ second }), E_OK);
    ValuesBuckets rows;
    ValuesBucket third;
    third.PutInt("id", 3);
    third.PutString("name", "carol");
    rows.Put(third);
    EXPECT_EQ(store->BatchInsertWithDetail("test", rows).first.code, E_OK);
    ValuesBuckets fourth;
    ValuesBucket fourthRow;
    fourthRow.PutInt("id", 4);
    fourthRow.PutString("name", "dave");
    fourth.Put(fourthRow);
    auto returned = store->BatchInsertWithDetail("test", fourth, BatchInsertConfig{});
    EXPECT_EQ(returned.first.code, E_OK);

    AbsRdbPredicates predicates("test");
    predicates.EqualTo("id", 1);
    EXPECT_EQ(store->UpdateWithDetail(first, predicates, UpdateConfig{}).first.code, E_OK);
    EXPECT_EQ(store->DeleteWithDetail(predicates, DeleteConfig{}).first.code, E_OK);
    EXPECT_EQ(store->Insert(rowId, "test", first), E_OK);
}

/**
 * @tc.name: DecoratorPassThroughExecute_001
 * @tc.desc: Without an inject config the execute family passes through to the store.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreDecoratorTest, DecoratorPassThroughExecute_001, TestSize.Level1)
{
    auto store = OpenPlainStore();
    ASSERT_NE(store, nullptr);
    EXPECT_EQ(store->ExecuteSql("INSERT INTO test (id, name) VALUES (1, 'alice')"), E_OK);
    auto executed = store->ExecuteWithDetail("INSERT INTO test (id, name) VALUES (2, 'bob')", {});
    EXPECT_EQ(executed.first.code, E_OK);
    int64_t changed = 0;
    EXPECT_EQ(store->ExecuteForChangedRowCount(changed, "UPDATE test SET name = 'carol' WHERE id = 1", {}), E_OK);
    EXPECT_EQ(changed, 1);
}

/**
 * @tc.name: DecoratorPassThroughTransaction_001
 * @tc.desc: Without an inject config the transaction entries pass through to the store.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreDecoratorTest, DecoratorPassThroughTransaction_001, TestSize.Level1)
{
    auto store = OpenPlainStore();
    ASSERT_NE(store, nullptr);
    auto created = store->CreateTransaction(Transaction::TransactionType::DEFERRED);
    ASSERT_EQ(created.first, E_OK);
    ASSERT_NE(created.second, nullptr);
    auto transaction = created.second;
    ValuesBucket bucket;
    bucket.PutInt("id", 3);
    bucket.PutString("name", "dave");
    EXPECT_EQ(transaction->InsertWithDetail("test", bucket).first.code, E_OK);
    EXPECT_EQ(transaction->CommitWithDetail().code, E_OK);
    EXPECT_EQ(transaction->Close(), E_OK);

    ValuesBucket plain;
    plain.PutInt("id", 11);
    plain.PutString("name", "kate");
    EXPECT_EQ(store->BeginTransaction(), E_OK);
    EXPECT_EQ(store->Insert("test", plain).first, E_OK);
    EXPECT_EQ(store->RollBack(), E_OK);
    EXPECT_EQ(store->BeginTransaction(), E_OK);
    EXPECT_EQ(store->Commit(), E_OK);
    EXPECT_EQ(store->Commit(1), E_NOT_SUPPORT);
    EXPECT_EQ(store->RollBack(1), E_NOT_SUPPORT);
    EXPECT_EQ(store->BeginTrans().first, E_NOT_SUPPORT);
}

/**
 * @tc.name: DecoratorPassThroughBackup_001
 * @tc.desc: Without an inject config Backup, Restore and ForceRestore pass through.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreDecoratorTest, DecoratorPassThroughBackup_001, TestSize.Level2)
{
    auto store = OpenPlainStore();
    ASSERT_NE(store, nullptr);
    EXPECT_EQ(store->ExecuteSql("INSERT INTO test (id, name) VALUES (1, 'alice')"), E_OK);
    EXPECT_EQ(store->BackupWithDetail(PLAIN_BACKUP, {}, true).code, E_OK);
    EXPECT_EQ(store->RestoreWithDetail(PLAIN_BACKUP, {}).code, E_OK);
    EXPECT_EQ(store->ForceRestore(PLAIN_BACKUP, {}), E_OK);
    RdbHelper::DeleteRdbStore(PLAIN_BACKUP);
}

/**
 * @tc.name: DecoratorInitReentry_001
 * @tc.desc: Two Init calls with a failing pool re-enter the once-created injector.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreDecoratorTest, DecoratorInitReentry_001, TestSize.Level2)
{
    DecoratorOpenCallback callback;
    RdbStoreDecorator decorator{ RdbStoreConfig(FAIL_OPEN_DB) };
    EXPECT_NE(decorator.Init(1, callback, false, false), E_OK);
    EXPECT_NE(decorator.Init(1, callback, false, false), E_OK);
}


/**
 * @tc.name: DecoratorBeforeInit_001
 * @tc.desc: Before Init there is no injector. Calls must return the underlying store errors.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreDecoratorTest, DecoratorBeforeInit_001, TestSize.Level2)
{
    RdbStoreDecorator decorator{ RdbStoreConfig(PLAIN_DB) };
    RdbStore &store = decorator;
    ValuesBucket row;
    row.PutInt("id", 1);
    ValuesBuckets rows;
    rows.Put(row);
    AbsRdbPredicates predicates("test");
    EXPECT_EQ(store.InsertWithDetail("test", row).first.code, E_ALREADY_CLOSED);
    EXPECT_EQ(store.BatchInsertWithDetail("test", rows).first.code, E_ALREADY_CLOSED);
    EXPECT_EQ(store.BatchInsertWithDetail("test", rows, BatchInsertConfig{}).first.code, E_ALREADY_CLOSED);
    EXPECT_EQ(store.UpdateWithDetail(row, predicates, UpdateConfig{}).first.code, E_ALREADY_CLOSED);
    EXPECT_EQ(store.DeleteWithDetail(predicates, DeleteConfig{}).first.code, E_ALREADY_CLOSED);
    EXPECT_EQ(store.ExecuteSqlWithDetail("DELETE FROM test").code, E_ALREADY_CLOSED);
    EXPECT_EQ(store.ExecuteWithDetail("DELETE FROM test").first.code, E_ALREADY_CLOSED);
    EXPECT_EQ(store.CreateTransaction(Transaction::DEFERRED).first, E_ALREADY_CLOSED);
    EXPECT_EQ(store.BeginTransaction(), E_ALREADY_CLOSED);
    EXPECT_EQ(store.Commit(), E_ALREADY_CLOSED);
    EXPECT_EQ(store.RollBack(), E_ALREADY_CLOSED);
    EXPECT_EQ(store.BeginTrans().first, E_NOT_SUPPORT);
    EXPECT_EQ(store.Commit(1), E_NOT_SUPPORT);
    EXPECT_EQ(store.RollBack(1), E_NOT_SUPPORT);
    EXPECT_EQ(store.BackupWithDetail(PLAIN_BACKUP, {}, true).code, E_ALREADY_CLOSED);
    EXPECT_EQ(store.RestoreWithDetail(PLAIN_BACKUP).code, E_ALREADY_CLOSED);
}
