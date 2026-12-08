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

#include "common.h"
#include "rdb_helper.h"
#include "rdb_store.h"
#include "rdb_predicates.h"
#include "rdb_store_config.h"
#include "rdb_store_impl.h"
#include "transaction.h"

using namespace OHOS;
using namespace OHOS::NativeRdb;
using namespace testing::ext;

namespace {
class BranchCovTest : public testing::Test {
public:
};

class BranchCovCallback : public RdbOpenCallback {
public:
    int OnCreate(RdbStore &store) override
    {
        return store.ExecuteSql("CREATE TABLE IF NOT EXISTS test (id INTEGER PRIMARY KEY, name TEXT)");
    }
    int OnUpgrade(RdbStore &store, int oldVersion, int newVersion) override
    {
        return E_OK;
    }
};

class BareStore : public RdbStore {
public:
    ~BareStore() override = default;
};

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
} // namespace

/**
 * @tc.name: CovBranch_BareStoreBaseBridges_001
 * @tc.desc: Cover the RdbStore base-class bridges and WithDetail defaults: an
 *           unoverridden store must route every int API through the base
 *           bridge into the E_NOT_SUPPORT WithDetail default.
 * @tc.type: FUNC
 */
HWTEST_F(BranchCovTest, CovBranch_BareStoreBaseBridges_001, TestSize.Level1)
{
    BareStore store;
    int64_t rowId = 0;
    int64_t count = 0;
    int changed = 0;
    int64_t changedRows = 0;
    std::string outStr;
    int version = 0;
    EXPECT_NE(store.Insert(rowId, "test", ValuesBucket()), E_OK);
    EXPECT_NE(store.BatchInsert("test", ValuesBuckets()).first, E_OK);
    EXPECT_NE(store.Update(changed, ValuesBucket(), RdbPredicates("test")), E_OK);
    EXPECT_NE(store.Delete(changed, RdbPredicates("test")), E_OK);
    EXPECT_NE(store.Execute("SELECT 1", RdbStore::Values()).first, E_OK);
    EXPECT_NE(store.ExecuteSql("SELECT 1", {}), E_OK);
    EXPECT_NE(store.ExecuteAndGetLong(count, "SELECT 1", {}), E_OK);
    EXPECT_NE(store.ExecuteAndGetString(outStr, "SELECT 1", {}), E_OK);
    EXPECT_NE(store.ExecuteForLastInsertedRowId(rowId, "SELECT 1", {}), E_OK);
    EXPECT_NE(store.ExecuteForChangedRowCount(changedRows, "SELECT 1", {}), E_OK);
    EXPECT_NE(store.Count(count, RdbPredicates("test")), E_OK);
    EXPECT_NE(store.Backup("backup.db", {}), E_OK);
    EXPECT_NE(store.Restore("backup.db", {}), E_OK);
    EXPECT_NE(store.ForceRestore("backup.db", {}), E_OK);
    EXPECT_NE(store.BeginTransaction(), E_OK);
    EXPECT_NE(store.Commit(), E_OK);
    EXPECT_NE(store.RollBack(), E_OK);
    EXPECT_NE(store.GetVersion(version), E_OK);
    EXPECT_NE(store.SetVersion(version), E_OK);
    EXPECT_NE(store.SetDistributedTables({ "test" }), E_OK);
    (void)store.Attach("alias", RDB_TEST_PATH + "attach.db", {});
    EXPECT_NE(store.Detach("alias").first, E_OK);
    EXPECT_NE(store.Rekey({}), E_OK);
    EXPECT_NE(store.RekeyEx({}), E_OK);
    EXPECT_NE(store.CleanDirtyData("test", 0), E_OK);
    EXPECT_NE(store.CleanDeviceDirtyData("test", 0), E_OK);
    RdbStore::SyncOption option{ DistributedRdb::SyncMode::TIME_FIRST, false, false };
    EXPECT_NE(store.Sync(option, RdbPredicates("test"), [](const DistributedRdb::Briefs &) {}), E_OK);
    EXPECT_NE(store.SyncEx(option, RdbPredicates("test"), nullptr), E_OK);
    EXPECT_EQ(nullptr, store.QuerySql("SELECT 1", RdbStore::Values()).get());
    EXPECT_EQ(nullptr, store.Query(RdbPredicates("test")).get());
    EXPECT_EQ(nullptr, store.QueryByStep("SELECT 1", RdbStore::Values()).get());
    auto [txnErr, transaction] = store.CreateTransactionWithDetail(Transaction::IMMEDIATE);
    EXPECT_EQ(txnErr.code, E_NOT_SUPPORT);
    EXPECT_EQ(nullptr, transaction.get());
}

/**
 * @tc.name: CovBranch_BareTransactionDefaults_001
 * @tc.desc: Cover the Transaction base-class bridges and WithDetail defaults:
 *           an unoverridden transaction reports E_NOT_SUPPORT.
 * @tc.type: FUNC
 */
HWTEST_F(BranchCovTest, CovBranch_BareTransactionDefaults_001, TestSize.Level1)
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
 * @tc.name: CovBranch_RekeyOnUninitializedStore_001
 * @tc.desc: Rekey on a store whose pool was never created returns E_ALREADY_CLOSED.
 * @tc.type: FUNC
 */
HWTEST_F(BranchCovTest, CovBranch_RekeyOnUninitializedStore_001, TestSize.Level1)
{
    const std::string dbPath = RDB_TEST_PATH + "branchcov_rekey.db";
    RdbHelper::DeleteRdbStore(dbPath);
    RdbStoreConfig::CryptoParam cfgParam;
    cfgParam.encryptAlgo = EncryptAlgo::AES_256_CBC;
    cfgParam.iterNum = 500;
    cfgParam.hmacAlgo = HmacAlgo::SHA512;
    cfgParam.kdfAlgo = KdfAlgo::KDF_SHA512;
    cfgParam.cryptoPageSize = 2048;
    RdbStoreConfig config(dbPath);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetCryptoParam(cfgParam);
    config.SetEncryptKey(std::vector<uint8_t>(32, 1));
    RdbStoreImpl store(config);
    RdbStoreConfig::CryptoParam rekeyParam = cfgParam;
    auto err = store.RekeyWithDetail(rekeyParam);
    EXPECT_EQ(err.code, E_ALREADY_CLOSED);
    auto errEx = store.RekeyExWithDetail(rekeyParam);
    EXPECT_EQ(errEx.code, E_ALREADY_CLOSED);
}

/**
 * @tc.name: CovBranch_CleanDirtyDataErrorPath_001
 * @tc.desc: CleanDirtyData maps a failing statement (no such table) to E_ERROR.
 * @tc.type: FUNC
 */
HWTEST_F(BranchCovTest, CovBranch_CleanDirtyDataErrorPath_001, TestSize.Level1)
{
    const std::string dbPath = RDB_TEST_PATH + "branchcov_clean.db";
    RdbHelper::DeleteRdbStore(dbPath);
    RdbStoreConfig config(dbPath);
    BranchCovCallback callback;
    int errCode = E_OK;
    auto store = RdbHelper::GetRdbStore(config, 1, callback, errCode);
    ASSERT_NE(store, nullptr);
    auto err = store->CleanDirtyDataWithDetail("no_such_table", 0);
    EXPECT_NE(err.code, E_OK);
    RdbHelper::DeleteRdbStore(dbPath);
}

/**
 * @tc.name: CovBranch_ExecuteAndGetLongSuccess_001
 * @tc.desc: ExecuteAndGetLong succeeds on a scalar query.
 * @tc.type: FUNC
 */
HWTEST_F(BranchCovTest, CovBranch_ExecuteAndGetLongSuccess_001, TestSize.Level1)
{
    const std::string dbPath = RDB_TEST_PATH + "branchcov_getlong.db";
    RdbHelper::DeleteRdbStore(dbPath);
    RdbStoreConfig config(dbPath);
    BranchCovCallback callback;
    int errCode = E_OK;
    auto store = RdbHelper::GetRdbStore(config, 1, callback, errCode);
    ASSERT_NE(store, nullptr);
    int64_t count = 0;
    EXPECT_EQ(store->ExecuteAndGetLong(count, "SELECT COUNT(*) FROM test", {}), E_OK);
    EXPECT_EQ(count, 0);
    RdbHelper::DeleteRdbStore(dbPath);
}

/**
 * @tc.name: CovBranch_TxnBatchInsertNoChange_001
 * @tc.desc: A transaction batch insert whose rows are all ignored (ON CONFLICT
 *           IGNORE duplicates) succeeds with zero changed rows.
 * @tc.type: FUNC
 */
HWTEST_F(BranchCovTest, CovBranch_TxnBatchInsertNoChange_001, TestSize.Level1)
{
    const std::string dbPath = RDB_TEST_PATH + "branchcov_txnbatch.db";
    RdbHelper::DeleteRdbStore(dbPath);
    RdbStoreConfig config(dbPath);
    BranchCovCallback callback;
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
