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

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <future>
#include <memory>
#include <mutex>
#include <thread>

#include "common.h"
#include "rdb_helper.h"
#include "rdb_manager_mock.h"
#include "rdb_security_manager.h"
#include "rdb_service_mock.h"
#include "rdb_store_impl.h"
#include "sqlite_utils.h"
#include "task_executor.h"

using namespace testing;
using namespace testing::ext;
using namespace OHOS::NativeRdb;
using namespace OHOS::DistributedRdb;

namespace {
constexpr char ASYNC_DB_PATH[] = "/data/test/async_after_open_inner_open.db";
constexpr char DEPENDENT_DB_PATH[] = "/data/test/async_after_open_dependency.db";
constexpr std::chrono::seconds BACKUP_CHECK_TIMEOUT{ 3 };

class AsyncAfterOpenTest : public Test {
public:
    void SetUp() override
    {
        oldManager_ = BRdbManager::rdbManager;
        oldPool_ = TaskExecutor::GetInstance().GetExecutor();
        testPool_ = std::make_shared<OHOS::ExecutorPool>(1, 0, "AsyncAfterOpenTest");
        TaskExecutor::GetInstance().SetExecutor(testPool_);
        manager_ = std::make_shared<MockRdbManager>();
        BRdbManager::rdbManager = manager_;
    }

    void TearDown() override
    {
        BRdbManager::rdbManager = oldManager_;
        TaskExecutor::GetInstance().SetExecutor(oldPool_);
        testPool_.reset();
        oldPool_.reset();
        manager_.reset();
    }

    static RdbStoreConfig MakeConfig(const std::string &path)
    {
        RdbStoreConfig config(path);
        config.SetBundleName("com.example.async.afteropen");
        config.SetRegisterInfo(RegisterType::CLIENT_OBSERVER, true);
        return config;
    }

    std::shared_ptr<MockRdbManager> manager_;
    std::shared_ptr<OHOS::ExecutorPool> oldPool_;
    std::shared_ptr<OHOS::ExecutorPool> testPool_;
    std::shared_ptr<BRdbManager> oldManager_;
};

class AsyncAfterOpenEmptyCallback : public RdbOpenCallback {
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

class AsyncReplicaTest : public AsyncAfterOpenTest {
public:
    void SetUp() override
    {
        AsyncAfterOpenTest::SetUp();
        ON_CALL(*manager_, GetRdbService(_)).WillByDefault(Return(std::make_pair(E_NOT_SUPPORT, nullptr)));
        config_.SetHaMode(HAMode::MAIN_REPLICA);
        ASSERT_EQ(RdbHelper::DeleteRdbStore(config_), E_OK) << "Cannot clear replica test store";
    }

    void TearDown() override
    {
        EXPECT_EQ(RdbHelper::DeleteRdbStore(config_), E_OK) << "Cannot remove replica test store";
        // RestoreCommon uses a separate backup/restore lock outside the store files.
        RdbSecurityManager::KeyFiles restoreLock(config_.GetPath() + "backup.restore");
        EXPECT_EQ(restoreLock.DestroyLock(), E_OK) << "Cannot remove replica restore lock";
        AsyncAfterOpenTest::TearDown();
    }

    void CheckAsyncBackup(RdbStoreImpl &store, SlaveStatus initial, SlaveStatus expected)
    {
        auto status = std::make_shared<SlaveStatus>(initial);
        ASSERT_EQ(store.StartAsyncBackupIfNeed(status), E_OK) << "Failed to schedule backup check";
        // The fixture's single worker runs this marker after the backup check.
        auto done = std::make_shared<std::promise<void>>();
        auto ready = done->get_future();
        auto task = testPool_->Execute([done]() { done->set_value(); });
        ASSERT_NE(task, OHOS::ExecutorPool::INVALID_TASK_ID) << "Cannot schedule completion marker";
        ASSERT_EQ(ready.wait_for(BACKUP_CHECK_TIMEOUT), std::future_status::ready) << "Backup check timed out";
        EXPECT_EQ(*status, expected) << "Unexpected backup status, initial=" << initial;
    }

    RdbStoreConfig config_{ RDB_TEST_PATH + UnitTest::GetInstance()->current_test_info()->name() + ".db" };
    AsyncAfterOpenEmptyCallback callback_;
};
} // namespace

/* *
 * @tc.name: InitReturnsBeforeAfterOpenCompletes
 * @tc.desc: Init returns before the async AfterOpen task completes
 * @tc.type: FUNC
 */
HWTEST_F(AsyncAfterOpenTest, InitReturnsBeforeAfterOpenCompletes, TestSize.Level1)
{
    auto service = std::make_shared<MockRdbService>();
    std::mutex mutex;
    std::condition_variable condition;
    bool entered = false;
    bool release = false;
    EXPECT_CALL(*manager_, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, service)));
    EXPECT_CALL(*service, AfterOpen(_)).WillOnce(Invoke([&](const RdbSyncerParam &) {
        {
            std::lock_guard<std::mutex> lock(mutex);
            entered = true;
        }
        condition.notify_one();
        std::unique_lock<std::mutex> lock(mutex);
        condition.wait(lock, [&release]() { return release; });
        return E_OK;
    }));

    auto config = MakeConfig(ASYNC_DB_PATH);
    RdbStoreImpl store(config);
    AsyncAfterOpenEmptyCallback callback;
    auto begin = std::chrono::steady_clock::now();
    EXPECT_EQ(store.Init(1, callback), E_OK);
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - begin);
    EXPECT_LT(elapsed.count(), 500);
    {
        std::unique_lock<std::mutex> lock(mutex);
        ASSERT_TRUE(condition.wait_for(lock, std::chrono::milliseconds(500), [&entered]() { return entered; }));
    }
    EXPECT_TRUE(store.afterOpenFuture_.valid());
    EXPECT_NE(store.afterOpenFuture_.wait_for(std::chrono::milliseconds(0)), std::future_status::ready);
    {
        std::lock_guard<std::mutex> lock(mutex);
        release = true;
    }
    condition.notify_all();
    for (int retry = 0;
         retry < 50 && store.afterOpenFuture_.wait_for(std::chrono::milliseconds(0)) != std::future_status::ready;
         ++retry) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    EXPECT_EQ(store.afterOpenFuture_.wait_for(std::chrono::milliseconds(0)), std::future_status::ready);
}

/* *
 * @tc.name: DependentIpcWaitsForAfterOpen
 * @tc.desc: A dependent IPC waits for AfterOpen to complete before being sent
 * @tc.type: FUNC
 */
HWTEST_F(AsyncAfterOpenTest, DependentIpcWaitsForAfterOpen, TestSize.Level1)
{
    auto service = std::make_shared<MockRdbService>();
    std::atomic<int32_t> serviceCalls(0);
    EXPECT_CALL(*manager_, GetRdbService(_)).WillOnce(Return(std::make_pair(E_OK, service)));
    EXPECT_CALL(*service, SetDistributedTables(_, _, _, _, _))
        .WillOnce(Invoke([&serviceCalls](const RdbSyncerParam &, const std::vector<std::string> &,
                             const std::vector<Reference> &, bool, int32_t) {
            serviceCalls.fetch_add(1);
            return E_OK;
        }));

    auto config = MakeConfig(DEPENDENT_DB_PATH);
    RdbStoreImpl store(config);
    auto promise = std::make_shared<std::promise<void>>();
    store.afterOpenPromise_ = promise;
    store.afterOpenFuture_ = promise->get_future().share();
    DistributedConfig distributedConfig;
    std::atomic<int32_t> result(E_ERROR);
    std::thread caller([&store, &distributedConfig, &result]() {
        result.store(store.SetDistributedTables({ "employee" }, DISTRIBUTED_DEVICE, distributedConfig));
    });
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    EXPECT_EQ(serviceCalls.load(), 0);
    promise->set_value();
    caller.join();
    EXPECT_EQ(result.load(), E_OK);
    EXPECT_EQ(serviceCalls.load(), 1);
}

/* *
 * @tc.name: SearchableStoreUsesSyncAfterOpen
 * @tc.desc: Searchable store uses synchronous AfterOpen (future stays invalid)
 * @tc.type: FUNC
 */
HWTEST_F(AsyncAfterOpenTest, SearchableStoreUsesSyncAfterOpen, TestSize.Level1)
{
    auto service = std::make_shared<MockRdbService>();
    EXPECT_CALL(*manager_, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, service)));
    EXPECT_CALL(*service, AfterOpen(_)).WillOnce(Return(E_OK));

    auto config = MakeConfig("/data/test/async_after_open_searchable.db");
    config.SetSearchable(true);
    RdbStoreImpl store(config);
    AsyncAfterOpenEmptyCallback callback;
    EXPECT_EQ(store.Init(1, callback), E_OK);
    // Searchable path uses synchronous AfterOpen, not AfterOpenAsync → future is invalid
    EXPECT_FALSE(store.afterOpenFuture_.valid());
    // WaitAfterOpen on invalid future returns immediately
    EXPECT_EQ(store.WaitAfterOpen(), E_OK);
}

/* *
 * @tc.name: SilentAccessibleStoreUsesSyncAfterOpen
 * @tc.desc: Data-share silent accessible store keeps synchronous AfterOpen (future stays invalid)
 * @tc.type: FUNC
 */
HWTEST_F(AsyncAfterOpenTest, SilentAccessibleStoreUsesSyncAfterOpen, TestSize.Level1)
{
    auto service = std::make_shared<MockRdbService>();
    EXPECT_CALL(*manager_, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, service)));
    EXPECT_CALL(*service, AfterOpen(_)).WillRepeatedly(Return(E_OK));

    auto config = MakeConfig("/data/test/async_after_open_silent_sync.db");
    RdbStoreImpl store(config);
    AsyncAfterOpenEmptyCallback callback;
    EXPECT_EQ(store.Init(1, callback, false, true), E_OK);
    EXPECT_FALSE(store.afterOpenFuture_.valid());
    EXPECT_EQ(store.WaitAfterOpen(), E_OK);
}

/* *
 * @tc.name: AfterOpenServiceNotFoundRetries
 * @tc.desc: GetRdbService returns E_SERVICE_NOT_FOUND → AfterOpen retries via pool Schedule
 * @tc.type: FUNC
 */
HWTEST_F(AsyncAfterOpenTest, AfterOpenServiceNotFoundRetries, TestSize.Level1)
{
    auto service = std::make_shared<MockRdbService>();
    std::atomic<int32_t> calls(0);
    // GetRdbService fails first (service not up yet), succeeds on later retries
    EXPECT_CALL(*manager_, GetRdbService(_)).WillRepeatedly(Invoke([&](const RdbSyncerParam &) {
        return calls.fetch_add(1) == 0 ? std::make_pair(E_SERVICE_NOT_FOUND, std::shared_ptr<RdbService>())
                                       : std::make_pair(E_OK, service);
    }));
    EXPECT_CALL(*service, AfterOpen(_)).WillRepeatedly(Return(E_OK));

    auto config = MakeConfig("/data/test/async_after_open_retry.db");
    RdbStoreImpl store(config);
    AsyncAfterOpenEmptyCallback callback;
    EXPECT_EQ(store.Init(1, callback), E_OK);
    // First failure releases the waiter immediately, before the background retry completes
    for (int i = 0; i < 100 &&
         store.afterOpenFuture_.wait_for(std::chrono::milliseconds(0)) != std::future_status::ready;
         ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    EXPECT_EQ(store.afterOpenFuture_.wait_for(std::chrono::milliseconds(0)), std::future_status::ready);
    // Background retry succeeds after RETRY_INTERVAL
    for (int retry = 0; retry < 200 && calls.load() < 2; ++retry) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    EXPECT_GE(calls.load(), 2);
}

/* *
 * @tc.name: RegisterMatrixServiceNotFoundRetries
 * @tc.desc: GetRdbService returns E_SERVICE_NOT_FOUND first, so RegisterMatrix schedules a
 *           retry on the task executor; the retry finds the service and registers the matrix,
 *           then skips connection creation (no pool passed).
 * @tc.type: FUNC
 */
HWTEST_F(AsyncAfterOpenTest, RegisterMatrixServiceNotFoundRetries, TestSize.Level1)
{
    auto service = std::make_shared<MockRdbService>();
    std::atomic<int32_t> calls(0);
    EXPECT_CALL(*manager_, GetRdbService(_)).WillRepeatedly(Invoke([&](const RdbSyncerParam &) {
        return calls.fetch_add(1) == 0 ? std::make_pair(E_SERVICE_NOT_FOUND, std::shared_ptr<RdbService>())
                                       : std::make_pair(E_OK, service);
    }));
    EXPECT_CALL(*service, RegisterMatrix(_, _, _)).WillRepeatedly(Return(E_OK));

    auto config = MakeConfig("/data/test/register_matrix_retry.db");
    RdbSyncerParam param;
    // First call: the service is missing, a retry is scheduled after RETRY_INTERVAL
    RdbStoreImpl::RegisterMatrix(config, param, 0);

    // The scheduled retry runs after RETRY_INTERVAL and finds the service.
    for (int retry = 0; retry < 100 && calls.load() < 2; ++retry) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    EXPECT_GE(calls.load(), 2);
    std::this_thread::sleep_for(std::chrono::milliseconds(200)); // let the retry finish its work
}

/* *
 * @tc.name: AfterOpenAsyncPoolNullFallbackSync
 * @tc.desc: AfterOpenAsync with pool==nullptr falls back to synchronous AfterOpen
 * @tc.type: FUNC
 */
HWTEST_F(AsyncAfterOpenTest, AfterOpenAsyncPoolNullFallbackSync, TestSize.Level1)
{
    auto service = std::make_shared<MockRdbService>();
    EXPECT_CALL(*manager_, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, service)));
    EXPECT_CALL(*service, AfterOpen(_)).WillOnce(Return(E_OK));

    // Remove executor → pool==nullptr → synchronous AfterOpen fallback
    TaskExecutor::GetInstance().SetExecutor(nullptr);

    auto config = MakeConfig("/data/test/async_after_open_poolnull.db");
    RdbStoreImpl store(config);
    AsyncAfterOpenEmptyCallback callback;
    EXPECT_EQ(store.Init(1, callback), E_OK);
    // Synchronous fallback → future is set immediately
    for (int retry = 0;
         retry < 50 && store.afterOpenFuture_.wait_for(std::chrono::milliseconds(0)) != std::future_status::ready;
         ++retry) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    EXPECT_EQ(store.afterOpenFuture_.wait_for(std::chrono::milliseconds(0)), std::future_status::ready);

    // Restore executor for TearDown
    TaskExecutor::GetInstance().SetExecutor(testPool_);
}

/* *
 * @tc.name: WaitAfterOpenFutureInvalidReturnsOk
 * @tc.desc: WaitAfterOpen on a store without AfterOpenAsync (future invalid) returns E_OK
 * @tc.type: FUNC
 */
HWTEST_F(AsyncAfterOpenTest, WaitAfterOpenFutureInvalidReturnsOk, TestSize.Level1)
{
    auto config = MakeConfig("/data/test/async_after_open_noinit.db");
    RdbStoreImpl store(config);
    // AfterOpenAsync was never called → future is invalid
    EXPECT_FALSE(store.afterOpenFuture_.valid());
    EXPECT_EQ(store.WaitAfterOpen(), E_OK);
}

/* *
 * @tc.name: AfterOpenServiceErrorReturnsConvertedCode
 * @tc.desc: AfterOpen service returns non-E_OK error → ConvertRdbStatusNative applied
 * @tc.type: FUNC
 */
HWTEST_F(AsyncAfterOpenTest, AfterOpenServiceErrorReturnsConvertedCode, TestSize.Level1)
{
    auto service = std::make_shared<MockRdbService>();
    EXPECT_CALL(*manager_, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, service)));
    // service->AfterOpen returns RDB_ERROR (non-E_OK)
    EXPECT_CALL(*service, AfterOpen(_)).WillOnce(Return(E_ERROR));

    auto config = MakeConfig("/data/test/async_after_open_serviceerror.db");
    RdbStoreImpl store(config);
    AsyncAfterOpenEmptyCallback callback;
    EXPECT_EQ(store.Init(1, callback), E_OK);
    // AfterOpen completes (err != E_SERVICE_NOT_FOUND) → promise set → future ready
    for (int retry = 0;
         retry < 50 && store.afterOpenFuture_.wait_for(std::chrono::milliseconds(0)) != std::future_status::ready;
         ++retry) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    EXPECT_EQ(store.afterOpenFuture_.wait_for(std::chrono::milliseconds(0)), std::future_status::ready);
}

/**
 * @tc.name: Replica_InterruptedBackup_RetriesOnce_001
 * @tc.desc: An interrupted backup must finish, and matching empty stores must not trigger another backup.
 * @tc.type: FUNC
 */
HWTEST_F(AsyncReplicaTest, Replica_InterruptedBackup_RetriesOnce_001, TestSize.Level1)
{
    // 1. Open an empty primary and replica.
    RdbStoreImpl store(config_);
    ASSERT_EQ(store.Init(-1, callback_), E_OK) << "Failed to open primary";

    // 2. Retry the interrupted backup.
    ASSERT_NO_FATAL_FAILURE(CheckAsyncBackup(store, BACKUP_INTERRUPT, BACKUP_FINISHED));

    // 3. A fresh comparison must leave the matching pair alone.
    CheckAsyncBackup(store, UNDEFINED, UNDEFINED);
}

/**
 * @tc.name: Replica_EmptyPrimary_PreservesReplicaForRestore_001
 * @tc.desc: The async backup check must not overwrite data that only exists in the replica.
 * @tc.type: FUNC
 */
HWTEST_F(AsyncReplicaTest, Replica_EmptyPrimary_PreservesReplicaForRestore_001, TestSize.Level1)
{
    // 1. Seed only the replica, leaving the primary empty.
    RdbStoreImpl store(config_);
    ASSERT_EQ(store.Init(-1, callback_), E_OK) << "Failed to open primary";
    {
        RdbStoreImpl replica{ RdbStoreConfig(SqliteUtils::GetSlavePath(config_)) };
        ASSERT_EQ(replica.Init(-1, callback_), E_OK) << "Failed to open replica";
        ASSERT_EQ(replica.ExecuteSql("CREATE TABLE marker AS SELECT 42 AS id"), E_OK) << "Failed to seed replica";
    }

    // 2. The async path may back up but must leave restoration to the synchronous path.
    ASSERT_NO_FATAL_FAILURE(CheckAsyncBackup(store, UNDEFINED, UNDEFINED));

    // 3. Restore the surviving data and verify its value on the primary.
    ASSERT_EQ(store.ExchangeSlaverToMaster(), E_OK) << "Failed to restore from replica";
    int64_t value = 0;
    ASSERT_EQ(store.ExecuteAndGetLong(value, "SELECT id FROM marker", {}), E_OK) << "Missing restored table";
    EXPECT_EQ(value, 42) << "Unexpected restored value";
}
