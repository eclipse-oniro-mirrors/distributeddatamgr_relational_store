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

// Tests for the RdbStore base-class default implementations in
// frameworks/native/rdb/src/rdb_store.cpp: each case drives one sink group
// (E_NOT_SUPPORT / neutral values) on a directly constructed base object.

#include "rdb_store.h"

#include <gtest/gtest.h>

#include "common.h"
#include "rdb_common.h"
#include "rdb_errno.h"
#include "rdb_predicates.h"
#include "rdb_store_config.h"
#include "rdb_types.h"
#include "transaction.h"
#include "values_bucket.h"

using namespace testing::ext;
using namespace OHOS::NativeRdb;
using namespace OHOS::DistributedRdb;

namespace {
const std::string STORE_DB = RDB_TEST_PATH + "rdb_store_cov_test.db";
} // namespace

class RdbStoreTest : public testing::Test {
public:
    static void SetUpTestCase(void);
    static void TearDownTestCase(void);
    void SetUp();
    void TearDown();
};

void RdbStoreTest::SetUpTestCase(void)
{
}

void RdbStoreTest::TearDownTestCase(void)
{
}

void RdbStoreTest::SetUp(void)
{
}

void RdbStoreTest::TearDown(void)
{
}

/**
 * @tc.name: BatchInsertWithDetail_001
 * @tc.desc: Cover both RdbStore base BatchInsertWithDetail sinks returning E_NOT_SUPPORT.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreTest, BatchInsertWithDetail_001, TestSize.Level2)
{
    RdbStore store;
    ValuesBuckets rows;
    ValuesBuckets buckets;
    auto detail = store.BatchInsertWithDetail("test", rows);
    EXPECT_EQ(detail.first.code, E_NOT_SUPPORT);
    auto withCfg = store.BatchInsertWithDetail("test", rows, BatchInsertConfig{});
    EXPECT_EQ(withCfg.first.code, E_NOT_SUPPORT);
    auto bucketDetail = store.BatchInsertWithDetail("test", buckets);
    EXPECT_EQ(bucketDetail.first.code, E_NOT_SUPPORT);
}

/**
 * @tc.name: RemoteQuery_001
 * @tc.desc: Cover the base RemoteQuery and QuerySharingResource sinks.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreTest, RemoteQuery_001, TestSize.Level2)
{
    RdbStore store;
    AbsRdbPredicates predicates("test");
    int errCode = E_OK;
    auto result = store.RemoteQuery("", predicates, {}, errCode);
    EXPECT_EQ(result, nullptr);
    auto shared = store.QuerySharingResource(predicates, {});
    EXPECT_EQ(shared.first, E_NOT_SUPPORT);
    EXPECT_EQ(shared.second, nullptr);
}

/**
 * @tc.name: ExecuteExt_001
 * @tc.desc: Cover the base ExecuteExt and ExecuteWithDetail sinks.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreTest, ExecuteExt_001, TestSize.Level2)
{
    RdbStore store;
    auto ext = store.ExecuteExt("SELECT * FROM test", {});
    EXPECT_EQ(ext.first, E_NOT_SUPPORT);
    auto detail = store.ExecuteWithDetail("SELECT * FROM test", {});
    EXPECT_EQ(detail.first.code, E_NOT_SUPPORT);
}

/**
 * @tc.name: TransactionSinks_001
 * @tc.desc: Cover the base transaction sinks: BeginTrans/RollBack/Commit with and without trxId.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreTest, TransactionSinks_001, TestSize.Level2)
{
    RdbStore store;
    auto begin = store.BeginTransWithDetail();
    EXPECT_EQ(begin.first.code, E_NOT_SUPPORT);
    EXPECT_EQ(store.BeginTransactionWithDetail().code, E_NOT_SUPPORT);
    EXPECT_EQ(store.RollBackWithDetail().code, E_NOT_SUPPORT);
    EXPECT_EQ(store.RollBackWithDetail(1).code, E_NOT_SUPPORT);
    EXPECT_EQ(store.CommitWithDetail().code, E_NOT_SUPPORT);
    EXPECT_EQ(store.CommitWithDetail(1).code, E_NOT_SUPPORT);
    auto created = store.CreateTransactionWithDetail(Transaction::TransactionType::DEFERRED);
    EXPECT_EQ(created.first.code, E_NOT_SUPPORT);
    EXPECT_EQ(created.second, nullptr);
}

/**
 * @tc.name: StateSinks_001
 * @tc.desc: Cover the base state getters: IsInTransaction/GetPath/IsHoldingConnection/IsOpen and friends.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreTest, StateSinks_001, TestSize.Level2)
{
    RdbStore store;
    EXPECT_TRUE(store.IsInTransaction());
    EXPECT_EQ(store.GetPath(), "");
    EXPECT_TRUE(store.IsHoldingConnection());
    EXPECT_TRUE(store.IsOpen());
    EXPECT_FALSE(store.IsReadOnly());
    EXPECT_FALSE(store.IsMemoryRdb());
}

/**
 * @tc.name: RetainDeviceDataWithDetail_001
 * @tc.desc: Cover the base RetainDeviceDataWithDetail and Rekey-family sinks.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreTest, RetainDeviceDataWithDetail_001, TestSize.Level2)
{
    RdbStore store;
    std::map<std::string, std::vector<std::string>> retainDevices;
    EXPECT_EQ(store.RetainDeviceDataWithDetail(retainDevices).code, E_NOT_SUPPORT);
    RdbStoreConfig::CryptoParam cryptoParam;
    EXPECT_EQ(store.Rekey(cryptoParam), E_NOT_SUPPORT);
    EXPECT_EQ(store.RekeyEx(cryptoParam), E_NOT_SUPPORT);
    EXPECT_EQ(store.Release(), E_NOT_SUPPORT);
}

/**
 * @tc.name: SyncSinks_001
 * @tc.desc: Cover the base sync-family sinks: Sync/StopCloudSync and update-distributed-info.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreTest, SyncSinks_001, TestSize.Level2)
{
    RdbStore store;
    SyncOption option{ TIME_FIRST, true, false };
    AbsRdbPredicates predicates("test");
    EXPECT_EQ(store.Sync(option, predicates, static_cast<AsyncBrief>(nullptr)), E_NOT_SUPPORT);
    EXPECT_EQ(store.Sync(option, predicates, static_cast<AsyncDetail>(nullptr)), E_NOT_SUPPORT);
    EXPECT_EQ(store.SyncEx(option, predicates, nullptr), 0);
    EXPECT_EQ(store.StopCloudSync(), E_NOT_SUPPORT);
    DistributedInfo distributedInfo;
    auto updated = store.UpdateDistributedInfoWithDetail(distributedInfo, predicates);
    EXPECT_EQ(updated.first.code, E_NOT_SUPPORT);
}

/**
 * @tc.name: SubscribeSinks_001
 * @tc.desc: Cover the base observer sinks: Subscribe/UnSubscribe/SubscribeObserver and callbacks.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreTest, SubscribeSinks_001, TestSize.Level2)
{
    RdbStore store;
    SubscribeOption option{ SubscribeMode::REMOTE, "" };
    std::shared_ptr<RdbStoreObserver> observer = nullptr;
    EXPECT_EQ(store.Subscribe(option, observer), E_NOT_SUPPORT);
    EXPECT_EQ(store.UnSubscribe(option, observer), E_NOT_SUPPORT);
    EXPECT_EQ(store.SubscribeObserver(option, observer), E_NOT_SUPPORT);
    EXPECT_EQ(store.UnsubscribeObserver(option, observer), E_NOT_SUPPORT);
    EXPECT_EQ(store.RegisterAutoSyncCallback(nullptr), E_NOT_SUPPORT);
    EXPECT_EQ(store.UnregisterAutoSyncCallback(nullptr), E_NOT_SUPPORT);
}

/**
 * @tc.name: Notify_001
 * @tc.desc: Cover the base Notify/ObtainDistributedTableName and slave-state sinks.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreTest, Notify_001, TestSize.Level2)
{
    RdbStore store;
    EXPECT_EQ(store.Notify("test"), E_NOT_SUPPORT);
    int errCode = E_OK;
    EXPECT_FALSE(store.ObtainDistributedTableName("device", "table", errCode).empty());
    EXPECT_EQ(errCode, E_NOT_SUPPORT);
    EXPECT_FALSE(store.IsSlaveDiffFromMaster());
    EXPECT_FALSE(store.IsSlaveAvailable());
    EXPECT_EQ(store.UnlockCloudContainerWithDetail().code, E_OK);
    EXPECT_EQ(store.GetDbType(), DB_SQLITE);
}

/**
 * @tc.name: BackupSinks_001
 * @tc.desc: Cover the base backup sinks: InterruptBackup/GetBackupStatus/GetRebuilt/GetModifyTime.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreTest, BackupSinks_001, TestSize.Level2)
{
    RdbStore store;
    EXPECT_EQ(store.InterruptBackup(), E_OK);
    EXPECT_EQ(store.GetBackupStatus(), SlaveStatus::UNDEFINED);
    std::vector<RdbStore::PRIKey> keys;
    store.GetModifyTime("test", "id", keys);
    RebuiltType rebuilt = RebuiltType::NONE;
    EXPECT_EQ(store.GetRebuilt(rebuilt), E_NOT_SUPPORT);
    EXPECT_EQ(rebuilt, RebuiltType::NONE);
}

/**
 * @tc.name: AttachWithDetail_001
 * @tc.desc: Cover the base AttachWithDetail/ModifyLockStatusWithDetail/SetSearchable sinks.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreTest, AttachWithDetail_001, TestSize.Level2)
{
    RdbStore store;
    RdbStoreConfig config(STORE_DB);
    auto attached = store.AttachWithDetail(config, "attach", 0);
    EXPECT_EQ(attached.first.code, E_NOT_SUPPORT);
    AbsRdbPredicates predicates("test");
    EXPECT_EQ(store.ModifyLockStatusWithDetail(predicates, true).code, E_NOT_SUPPORT);
    EXPECT_EQ(store.SetSearchable(true), E_NOT_SUPPORT);
    EXPECT_EQ(store.RequestFullDataDonation({ "test" }), E_NOT_SUPPORT);
}

/**
 * @tc.name: LogAndSchemaSinks_001
 * @tc.desc: Cover the base log/schema/tokenizer/setting sinks.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreTest, LogAndSchemaSinks_001, TestSize.Level2)
{
    RdbStore store;
    EXPECT_FALSE(store.GetLogTableName("test").empty());
    EXPECT_EQ(store.CleanDirtyLog("test", 0), E_NOT_SUPPORT);
    RdbKnowledgeSchema schema;
    EXPECT_EQ(store.InitKnowledgeSchema(schema), E_NOT_SUPPORT);
    EXPECT_EQ(store.ConfigLocale("en_US"), E_NOT_SUPPORT);
    EXPECT_EQ(store.SetTokenizer(Tokenizer::NONE_TOKENIZER), E_NOT_SUPPORT);
    EXPECT_EQ(store.RegisterAlgo("algo", nullptr), E_NOT_SUPPORT);
}

/**
 * @tc.name: DataPolicySinks_001
 * @tc.desc: Cover the base data-policy sinks: ArchiveSyncedData/DeleteSyncedData and screen state.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreTest, DataPolicySinks_001, TestSize.Level2)
{
    RdbStore store;
    EXPECT_EQ(store.ArchiveSyncedData("test", 0), E_NOT_SUPPORT);
    std::vector<std::vector<RdbStore::PRIKey>> keys;
    EXPECT_EQ(store.DeleteSyncedData("test", keys), E_NOT_SUPPORT);
    EXPECT_EQ(store.SetScreenState(ScreenLockState::SCREEN_LOCKED), E_NOT_SUPPORT);
    EXPECT_EQ(store.SetDeviceHealthyState(DeviceHealthyState::DEVICE_ROOT), E_NOT_SUPPORT);
    EXPECT_EQ(store.AddPolicy("policy"), E_NOT_SUPPORT);
    EXPECT_EQ(store.RemovePolicy("policy"), E_NOT_SUPPORT);
}
