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
// Tests for frameworks/native/rdb/src/transaction_impl_decorator.cpp: the
// fault-injection hit branches of the decorated transaction are driven with
// the rdb_fault_inject_config.json file of the database directory; the
// pass-through branches run on a store opened without the config file.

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
#include "transaction_impl_decorator.h"
#include "values_bucket.h"

using namespace testing::ext;
using namespace OHOS::NativeRdb;
using OHOS::DistributedRdb::QueryOptions;

namespace {
const std::string DECOR_DB = RDB_TEST_PATH + "decorator_cov_test.db";
const std::string DECOR_CONFIG = RDB_TEST_PATH + "rdb_fault_inject_config.json";
const std::string PLAIN_DB = RDB_TEST_PATH + "decorator_cov2_test.db";
const std::string PLAIN_BACKUP = RDB_TEST_PATH + "decorator_cov2_backup.db";
const std::string FAIL_OPEN_DB = RDB_TEST_PATH + "no_such_dir/decorator_cov2_fail.db";
constexpr const char *CREATE_TABLE_SQL = "CREATE TABLE IF NOT EXISTS test (id INTEGER PRIMARY KEY, name TEXT)";
} // namespace

class TransactionImplDecoratorTest : public testing::Test {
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

class TransDecoratorOpenCallback : public RdbOpenCallback {
public:
    int OnCreate(RdbStore &store) override;
    int OnUpgrade(RdbStore &store, int oldVersion, int newVersion) override;
};

int TransDecoratorOpenCallback::OnCreate(RdbStore &store)
{
    return store.ExecuteSql(CREATE_TABLE_SQL);
}

int TransDecoratorOpenCallback::OnUpgrade(RdbStore &store, int oldVersion, int newVersion)
{
    return E_OK;
}

void TransactionImplDecoratorTest::SetUpTestCase(void)
{
}

void TransactionImplDecoratorTest::TearDownTestCase(void)
{
}

void TransactionImplDecoratorTest::SetUp(void)
{
    RemoveConfig();
}

void TransactionImplDecoratorTest::TearDown(void)
{
    RemoveConfig();
    RdbHelper::ClearCache();
    RdbHelper::DeleteRdbStore(DECOR_DB);
    RdbHelper::DeleteRdbStore(PLAIN_DB);
}

void TransactionImplDecoratorTest::RemoveConfig()
{
    if (remove(DECOR_CONFIG.c_str()) != 0 && errno != ENOENT) {
        GTEST_LOG_(WARNING) << "remove config failed, errno: " << errno;
    }
}

void TransactionImplDecoratorTest::WriteConfig(const std::string &content)
{
    std::ofstream fout(DECOR_CONFIG, std::ios::trunc);
    ASSERT_TRUE(fout.is_open());
    fout << content << std::endl;
}

std::shared_ptr<RdbStore> TransactionImplDecoratorTest::OpenStoreWithConfig(const std::string &content, int &errCode)
{
    // Phase 1: clean open so OnCreate builds the table without injection.
    RemoveConfig();
    RdbHelper::ClearCache();
    RdbHelper::DeleteRdbStore(DECOR_DB);
    TransDecoratorOpenCallback callback;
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

std::shared_ptr<RdbStore> TransactionImplDecoratorTest::OpenPlainStore()
{
    RdbHelper::ClearCache();
    RdbHelper::DeleteRdbStore(PLAIN_DB);
    TransDecoratorOpenCallback callback;
    int errCode = E_ERROR;
    auto store = RdbHelper::GetRdbStore(RdbStoreConfig(PLAIN_DB), 1, callback, errCode);
    if (store != nullptr) {
        EXPECT_EQ(errCode, E_OK);
    }
    return store;
}

#ifdef RDB_FAULT_INJECTION_ENABLE
/**
 * @tc.name: TransDecoratorCrud_001
 * @tc.desc: Transaction CRUD injections corrupt insert, update, delete and execute calls.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionImplDecoratorTest, TransDecoratorCrud_001, TestSize.Level2)
{
    const std::string content = R"({"databases": {"decorator_cov_test.db": {"operations": )"
        R"({"insert": {}, "update": {}, "delete": {}, "executeSql": {}}}}})";
    int errCode = E_ERROR;
    auto store = OpenStoreWithConfig(content, errCode);
    ASSERT_NE(store, nullptr);

    ValuesBucket probeBucket;
    probeBucket.PutInt("id", 1);
    int64_t probeRowId = 0;
    EXPECT_EQ(store->Insert(probeRowId, "test", probeBucket), E_SQLITE_CORRUPT);

    auto created = store->CreateTransaction(Transaction::TransactionType::DEFERRED);
    ASSERT_EQ(created.first, E_OK);
    ASSERT_NE(created.second, nullptr);
    auto transaction = created.second;
    ValuesBucket bucket;
    bucket.PutInt("id", 1);
    AbsRdbPredicates predicates("test");
    ValuesBuckets rows;
    rows.Put(bucket);
    std::vector<ValuesBucket> plainRows = { bucket };

    EXPECT_EQ(transaction->InsertWithDetail("test", bucket).first.code, E_SQLITE_CORRUPT);
    EXPECT_EQ(transaction->BatchInsert("test", plainRows).first, E_SQLITE_CORRUPT);
    EXPECT_EQ(transaction->BatchInsertWithDetail("test", rows).first.code, E_SQLITE_CORRUPT);
    EXPECT_EQ(transaction->BatchInsertWithDetail("test", rows, BatchInsertConfig{}).first.code, E_SQLITE_CORRUPT);
    EXPECT_EQ(transaction->UpdateWithDetail(bucket, predicates).first.code, E_SQLITE_CORRUPT);
    EXPECT_EQ(transaction->DeleteWithDetail(predicates).first.code, E_SQLITE_CORRUPT);
    EXPECT_EQ(transaction->ExecuteWithDetail("INSERT INTO test (id) VALUES (1)").first.code, E_SQLITE_CORRUPT);
    EXPECT_EQ(transaction->ExecuteExt("INSERT INTO test (id) VALUES (1)").first, E_SQLITE_CORRUPT);
    EXPECT_EQ(transaction->Close(), E_OK);
}

/**
 * @tc.name: TransDecoratorCommit_001
 * @tc.desc: The per-method Commit injection corrupts the transaction commit and rollback.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionImplDecoratorTest, TransDecoratorCommit_001, TestSize.Level2)
{
    const std::string content = R"({"databases": {"decorator_cov_test.db": )"
        R"({"methods": {"Commit": {}, "Rollback": {}, "Close": {}}}}})";
    int errCode = E_ERROR;
    auto store = OpenStoreWithConfig(content, errCode);
    ASSERT_NE(store, nullptr);

    auto created = store->CreateTransaction(Transaction::TransactionType::DEFERRED);
    ASSERT_EQ(created.first, E_OK);
    ASSERT_NE(created.second, nullptr);
    auto transaction = created.second;

    EXPECT_EQ(transaction->Commit(), E_SQLITE_CORRUPT);
    EXPECT_EQ(transaction->Rollback(), E_SQLITE_CORRUPT);
    EXPECT_EQ(transaction->Close(), E_SQLITE_CORRUPT);
}

/**
 * @tc.name: TransDecoratorQuery_001
 * @tc.desc: The query injection nulls the step-query results of the store and transaction paths.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionImplDecoratorTest, TransDecoratorQuery_001, TestSize.Level2)
{
    const std::string content = R"({"databases": {"decorator_cov_test.db": {"operations": {"query": {}}}}})";
    int errCode = E_ERROR;
    auto store = OpenStoreWithConfig(content, errCode);
    ASSERT_NE(store, nullptr);

    auto bySql = store->QueryByStep("SELECT * FROM test");
    EXPECT_EQ(bySql, nullptr);
    AbsRdbPredicates predicates("test");
    auto byPredicates = store->QueryByStep(predicates);
    EXPECT_EQ(byPredicates, nullptr);

    auto created = store->CreateTransaction(Transaction::TransactionType::DEFERRED);
    ASSERT_EQ(created.first, E_OK);
    ASSERT_NE(created.second, nullptr);
    auto transBySql = created.second->QueryByStep("SELECT * FROM test", {}, QueryOptions{}, QueryConfig{});
    EXPECT_EQ(transBySql, nullptr);
    auto transByPredicates = created.second->QueryByStep(predicates, {}, QueryOptions{}, QueryConfig{});
    EXPECT_EQ(transByPredicates, nullptr);
    EXPECT_EQ(created.second->Close(), E_OK);
}
#endif

/**
 * @tc.name: TransDecoratorPassThrough_001
 * @tc.desc: Without an inject config the decorated transaction CRUD passes through.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionImplDecoratorTest, TransDecoratorPassThrough_001, TestSize.Level1)
{
    auto store = OpenPlainStore();
    ASSERT_NE(store, nullptr);
    auto created = store->CreateTransaction(Transaction::TransactionType::DEFERRED);
    ASSERT_EQ(created.first, E_OK);
    ASSERT_NE(created.second, nullptr);
    auto transaction = created.second;
    ValuesBucket bucket;
    bucket.PutInt("id", 5);
    bucket.PutString("name", "erin");
    AbsRdbPredicates predicates("test");
    predicates.EqualTo("id", 5);
    ValuesBucket six;
    six.PutInt("id", 6);
    six.PutString("name", "frank");
    ValuesBuckets rowSeven;
    ValuesBucket seven;
    seven.PutInt("id", 7);
    seven.PutString("name", "grace");
    rowSeven.Put(seven);
    ValuesBuckets rowEight;
    ValuesBucket eight;
    eight.PutInt("id", 8);
    eight.PutString("name", "henry");
    rowEight.Put(eight);

    EXPECT_EQ(transaction->InsertWithDetail("test", bucket).first.code, E_OK);
    EXPECT_EQ(transaction->BatchInsert("test", std::vector<ValuesBucket>{ six }).first, E_OK);
    EXPECT_EQ(transaction->BatchInsertWithDetail("test", rowSeven).first.code, E_OK);
    EXPECT_EQ(transaction->BatchInsertWithDetail("test", rowEight, BatchInsertConfig{}).first.code, E_OK);
    EXPECT_EQ(transaction->UpdateWithDetail(bucket, predicates).first.code, E_OK);
    EXPECT_EQ(transaction->DeleteWithDetail(predicates).first.code, E_OK);
    EXPECT_EQ(transaction->ExecuteWithDetail("INSERT INTO test (id, name) VALUES (9, 'iris')").first.code, E_OK);
    auto extended = transaction->ExecuteExt("INSERT INTO test (id, name) VALUES (10, 'jack')");
    EXPECT_EQ(extended.first, E_OK);
    EXPECT_EQ(transaction->RollbackWithDetail().code, E_OK);
    EXPECT_EQ(transaction->Close(), E_OK);
}

/**
 * @tc.name: TransDecoratorPassThroughQuery_001
 * @tc.desc: Without an inject config the step-query of the transaction passes through.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionImplDecoratorTest, TransDecoratorPassThroughQuery_001, TestSize.Level1)
{
    auto store = OpenPlainStore();
    ASSERT_NE(store, nullptr);
    EXPECT_EQ(store->ExecuteSql("INSERT INTO test (id, name) VALUES (1, 'alice')"), E_OK);
    auto created = store->CreateTransaction(Transaction::TransactionType::DEFERRED);
    ASSERT_EQ(created.first, E_OK);
    ASSERT_NE(created.second, nullptr);
    auto resultSet = created.second->QueryByStep("SELECT * FROM test", {}, QueryOptions{}, QueryConfig{});
    ASSERT_NE(resultSet, nullptr);
    EXPECT_EQ(resultSet->GoToNextRow(), E_OK);
    resultSet = nullptr;
    EXPECT_EQ(created.second->Close(), E_OK);

    auto byPredicates = store->QueryByStep(AbsRdbPredicates("test"));
    ASSERT_NE(byPredicates, nullptr);
    byPredicates = nullptr;
}


/**
 * @tc.name: TransDecoratorNoInjector_001
 * @tc.desc: Without an injector the closed transaction reports E_ALREADY_CLOSED on every detail overload.
 * @tc.type: FUNC
 */
HWTEST_F(TransactionImplDecoratorTest, TransDecoratorNoInjector_001, TestSize.Level2)
{
    TransactionImplDecorator decorator(nullptr, PLAIN_DB, false, nullptr);
    Transaction &transaction = decorator;
    ValuesBucket row;
    row.PutInt("id", 1);
    ValuesBuckets rows;
    rows.Put(row);
    AbsRdbPredicates predicates("test");
    EXPECT_EQ(transaction.InsertWithDetail("test", row).first.code, E_ALREADY_CLOSED);
    EXPECT_EQ(transaction.BatchInsertWithDetail("test", rows).first.code, E_ALREADY_CLOSED);
    EXPECT_EQ(transaction.BatchInsertWithDetail("test", rows, BatchInsertConfig{}).first.code, E_ALREADY_CLOSED);
    EXPECT_EQ(transaction.UpdateWithDetail(row, predicates).first.code, E_ALREADY_CLOSED);
    EXPECT_EQ(transaction.DeleteWithDetail(predicates).first.code, E_ALREADY_CLOSED);
    EXPECT_EQ(transaction.ExecuteWithDetail("DELETE FROM test").first.code, E_ALREADY_CLOSED);
    EXPECT_EQ(transaction.ExecuteExt("DELETE FROM test").first, E_ALREADY_CLOSED);
    EXPECT_EQ(transaction.CommitWithDetail().code, E_ALREADY_CLOSED);
    EXPECT_EQ(transaction.RollbackWithDetail().code, E_ALREADY_CLOSED);
}
