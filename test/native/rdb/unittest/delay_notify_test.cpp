/*
 * Copyright (c) 2025 Huawei Device Co., Ltd.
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

#define LOG_TAG "DelayNotifyTest"
#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <future>
#include <thread>
#include <utility>

#include "logger.h"
#include "common.h"
#include "executor_pool.h"
#include "rdb_helper.h"
#include "rdb_store_impl.h"
#include "delay_notify.h"
#include "block_data.h"

using namespace testing::ext;
using namespace OHOS::NativeRdb;
using namespace OHOS::Rdb;
using namespace OHOS::DistributedRdb;
class DelayNotifyTest : public testing::Test {
public:
    static void SetUpTestCase(void);
    static void TearDownTestCase(void);
    void SetUp();
    void TearDown();
};

void DelayNotifyTest::SetUpTestCase(void)
{
}

void DelayNotifyTest::TearDownTestCase(void)
{
}

void DelayNotifyTest::SetUp()
{
}

void DelayNotifyTest::TearDown()
{
}

/**
* @tc.name: StartTimer_Test_001
* @tc.desc: Check the normal process of starting the timer.
* @tc.type: FUNC
*/
HWTEST_F(DelayNotifyTest, StartTimer_Test_001, TestSize.Level1)
{
    auto delayNotifier = std::make_shared<DelayNotify>();
    delayNotifier->SetExecutorPool(std::make_shared<OHOS::ExecutorPool>(5, 0));
    auto block = std::make_shared<OHOS::BlockData<bool>>(1, false);
    delayNotifier->SetTask([block](const RdbChangedData &, const RdbNotifyConfig &){
        block->SetValue(true);
        return 0;
    });
    delayNotifier->isFull_ = true;
    delayNotifier->UpdateNotify(RdbChangedData());
    EXPECT_TRUE(block->GetValue());
}

/**
* @tc.name: StartTimer_Test_002
* @tc.desc: Check if the function ExecuteTask() can avoid crashing when the delayNotify is destructed prematurely
*           in the main process of starting the timer.
* @tc.type: FUNC
*/
HWTEST_F(DelayNotifyTest, StartTimer_Test_002, TestSize.Level1)
{
    auto delayNotifier = std::make_shared<DelayNotify>();
    auto pool = std::make_shared<OHOS::ExecutorPool>(5, 0);
    delayNotifier->SetExecutorPool(pool);
    auto block = std::make_shared<OHOS::BlockData<bool>>(1, false);
    delayNotifier->SetTask([block](const RdbChangedData &, const RdbNotifyConfig &){
        block->SetValue(true);
        return 0;
    });
    delayNotifier->UpdateNotify(RdbChangedData());
    delayNotifier->delaySyncTaskId_ = OHOS::ExecutorPool::INVALID_TASK_ID;
    delayNotifier.reset();
    ASSERT_NO_FATAL_FAILURE(EXPECT_FALSE(block->GetValue()));
}

/**
* @tc.name: UpdateNotify_Test_001
* @tc.desc: Check if the function UpdateNotify() can notify heart beat task while new changed table(s) add.
* @tc.type: FUNC
*/
HWTEST_F(DelayNotifyTest, UpdateNotify_Test_001, TestSize.Level1)
{
    auto delayNotifier = std::make_shared<DelayNotify>();
    delayNotifier->SetExecutorPool(std::make_shared<OHOS::ExecutorPool>(1, 1));
    auto block = std::make_shared<OHOS::BlockData<bool>>(1, false);
    delayNotifier->SetTask([block](const RdbChangedData &, const RdbNotifyConfig &){
        block->SetValue(true);
        return 0;
    });
    delayNotifier->delaySyncTaskId_ = 1;
    delayNotifier->isInitialized_ = true;
    auto changedData = RdbChangedData();
    delayNotifier->UpdateNotify(changedData);
    EXPECT_FALSE(block->GetValue());
    auto rdbChangeProperties = RdbChangeProperties();
    rdbChangeProperties.isTrackedDataChange = true;
    changedData.tableData.insert_or_assign("UpdateNotify_Test_001", rdbChangeProperties);
    delayNotifier->UpdateNotify(changedData);
    EXPECT_FALSE(block->GetValue());
}

/**
* @tc.name: UpdateNotify_P2p_Test_001
* @tc.desc: Check UpdateNotify() processes the table when isP2pSyncDataChange is true.
*           Covers branch② of "if (!isP2pSyncDataChange && !isKnowledgeDataChange)".
* @tc.type: FUNC
*/
HWTEST_F(DelayNotifyTest, UpdateNotify_P2p_Test_001, TestSize.Level1)
{
    auto delayNotifier = std::make_shared<DelayNotify>();
    delayNotifier->SetExecutorPool(std::make_shared<OHOS::ExecutorPool>(1, 1));
    auto block = std::make_shared<OHOS::BlockData<bool>>(1, false);
    delayNotifier->SetTask([block](const RdbChangedData &, const RdbNotifyConfig &){
        block->SetValue(true);
        return 0;
    });
    delayNotifier->delaySyncTaskId_ = 1;
    delayNotifier->isInitialized_ = true;

    auto changedData = RdbChangedData();
    auto rdbChangeProperties = RdbChangeProperties();
    rdbChangeProperties.isP2pSyncDataChange = true;
    changedData.tableData.insert_or_assign("P2p_Table", rdbChangeProperties);
    delayNotifier->UpdateNotify(changedData);
    EXPECT_EQ(delayNotifier->changedData_.tableData.count("P2p_Table"), 1u);
}

/**
* @tc.name: UpdateNotify_Knowledge_Test_001
* @tc.desc: Check UpdateNotify() processes the table when isKnowledgeDataChange is true.
*           Covers branch② of "if (!isP2pSyncDataChange && !isKnowledgeDataChange)".
* @tc.type: FUNC
*/
HWTEST_F(DelayNotifyTest, UpdateNotify_Knowledge_Test_001, TestSize.Level1)
{
    auto delayNotifier = std::make_shared<DelayNotify>();
    delayNotifier->SetExecutorPool(std::make_shared<OHOS::ExecutorPool>(1, 1));
    auto block = std::make_shared<OHOS::BlockData<bool>>(1, false);
    delayNotifier->SetTask([block](const RdbChangedData &, const RdbNotifyConfig &){
        block->SetValue(true);
        return 0;
    });
    delayNotifier->delaySyncTaskId_ = 1;
    delayNotifier->isInitialized_ = true;

    auto changedData = RdbChangedData();
    auto rdbChangeProperties = RdbChangeProperties();
    rdbChangeProperties.isKnowledgeDataChange = true;
    changedData.tableData.insert_or_assign("Knowledge_Table", rdbChangeProperties);
    delayNotifier->UpdateNotify(changedData);
    EXPECT_EQ(delayNotifier->changedData_.tableData.count("Knowledge_Table"), 1u);
}

/**
* @tc.name: UpdateNotify_Both_Test_001
* @tc.desc: Check UpdateNotify() processes the table when both isP2pSyncDataChange and
*           isKnowledgeDataChange are true. Covers branch② of the judgment.
* @tc.type: FUNC
*/
HWTEST_F(DelayNotifyTest, UpdateNotify_Both_Test_001, TestSize.Level1)
{
    auto delayNotifier = std::make_shared<DelayNotify>();
    delayNotifier->SetExecutorPool(std::make_shared<OHOS::ExecutorPool>(1, 1));
    auto block = std::make_shared<OHOS::BlockData<bool>>(1, false);
    delayNotifier->SetTask([block](const RdbChangedData &, const RdbNotifyConfig &){
        block->SetValue(true);
        return 0;
    });
    delayNotifier->delaySyncTaskId_ = 1;
    delayNotifier->isInitialized_ = true;

    auto changedData = RdbChangedData();
    auto rdbChangeProperties = RdbChangeProperties();
    rdbChangeProperties.isP2pSyncDataChange = true;
    rdbChangeProperties.isKnowledgeDataChange = true;
    changedData.tableData.insert_or_assign("Both_Table", rdbChangeProperties);
    delayNotifier->UpdateNotify(changedData);
    EXPECT_EQ(delayNotifier->changedData_.tableData.count("Both_Table"), 1u);
}

/**
* @tc.name: UpdateNotify_Cloud_Test_001
* @tc.desc: Check UpdateNotify() processes the table when isCloudSyncDataChange is true.
*           Covers the new branch of "if (!v.isCloudSyncDataChange)" when isCloudSyncDataChange is true.
* @tc.type: FUNC
*/
HWTEST_F(DelayNotifyTest, UpdateNotify_Cloud_Test_001, TestSize.Level1)
{
    auto delayNotifier = std::make_shared<DelayNotify>();
    delayNotifier->SetExecutorPool(std::make_shared<OHOS::ExecutorPool>(1, 1));
    auto block = std::make_shared<OHOS::BlockData<bool>>(1, false);
    delayNotifier->SetTask([block](const RdbChangedData &, const RdbNotifyConfig &){
        block->SetValue(true);
        return 0;
    });
    delayNotifier->delaySyncTaskId_ = 1;
    delayNotifier->isInitialized_ = true;

    auto changedData = RdbChangedData();
    auto rdbChangeProperties = RdbChangeProperties();
    rdbChangeProperties.isCloudSyncDataChange = true;
    changedData.tableData.insert_or_assign("Cloud_Table", rdbChangeProperties);
    delayNotifier->UpdateNotify(changedData);
    EXPECT_EQ(delayNotifier->changedData_.tableData.count("Cloud_Table"), 1u);
    EXPECT_TRUE(delayNotifier->changedData_.tableData["Cloud_Table"].isCloudSyncDataChange);
}

/**
* @tc.name: UpdateNotify_Cloud_Test_002
* @tc.desc: Check UpdateNotify() merges flags when table already exists.
*           p2p first, cloud second → both flags should be true after merge.
* @tc.type: FUNC
*/
HWTEST_F(DelayNotifyTest, UpdateNotify_Cloud_Test_002, TestSize.Level1)
{
    auto delayNotifier = std::make_shared<DelayNotify>();
    delayNotifier->SetExecutorPool(std::make_shared<OHOS::ExecutorPool>(1, 1));
    auto block = std::make_shared<OHOS::BlockData<bool>>(1, false);
    delayNotifier->SetTask([block](const RdbChangedData &, const RdbNotifyConfig &){
        block->SetValue(true);
        return 0;
    });
    delayNotifier->delaySyncTaskId_ = 1;
    delayNotifier->isInitialized_ = true;

    auto changedData = RdbChangedData();
    auto props1 = RdbChangeProperties();
    props1.isP2pSyncDataChange = true;
    props1.isCloudSyncDataChange = false;
    changedData.tableData.insert_or_assign("Merge_Table", props1);
    delayNotifier->UpdateNotify(changedData);

    auto props2 = RdbChangeProperties();
    props2.isCloudSyncDataChange = true;
    changedData.tableData.insert_or_assign("Merge_Table", props2);
    delayNotifier->UpdateNotify(changedData);

    auto &merged = delayNotifier->changedData_.tableData["Merge_Table"];
    EXPECT_TRUE(merged.isP2pSyncDataChange);
    EXPECT_TRUE(merged.isCloudSyncDataChange);
}

/**
 * @brief 验证暂停和修改通知间隔均等待共享状态锁
 * @tc.name: DelayNotify_PauseAndInterval_WaitForMutex_001
 * @tc.desc: Pause and interval updates wait until the notifier mutex is released
 * @tc.type: FUNC
 */
HWTEST_F(DelayNotifyTest, DelayNotify_PauseAndInterval_WaitForMutex_001, TestSize.Level1)
{
    // Arrange: hold the mutex before either worker accesses the notifier.
    auto delayNotifier = std::make_shared<DelayNotify>();
    delayNotifier->SetExecutorPool(std::make_shared<OHOS::ExecutorPool>(1, 0));
    delayNotifier->SetAutoSyncInterval(60000);
    delayNotifier->UpdateNotify(RdbChangedData(), true);
    ASSERT_NE(OHOS::ExecutorPool::INVALID_TASK_ID, delayNotifier->delaySyncTaskId_) << "Expected a pending timer";
    auto pauseStarted = std::make_shared<OHOS::BlockData<bool>>(5, false);
    auto intervalStarted = std::make_shared<OHOS::BlockData<bool>>(5, false);
    constexpr uint32_t interval = 3000;
    std::packaged_task<void()> pause([delayNotifier, pauseStarted]() {
        pauseStarted->SetValue(true);
        delayNotifier->Pause();
    });
    std::packaged_task<void()> setInterval([delayNotifier, intervalStarted]() {
        intervalStarted->SetValue(true);
        delayNotifier->SetAutoSyncInterval(interval);
    });
    auto pauseResult = pause.get_future();
    auto intervalResult = setInterval.get_future();
    std::unique_lock<std::mutex> lock(delayNotifier->mutex_);

    // Act: both workers must wait for the lock, then finish after its release.
    std::thread pausing(std::move(pause));
    std::thread settingInterval(std::move(setInterval));
    const bool pauseReady = pauseStarted->GetValue();
    const bool intervalReady = intervalStarted->GetValue();
    const auto pauseStatus = pauseResult.wait_for(std::chrono::milliseconds(100));
    const auto intervalStatus = intervalResult.wait_for(std::chrono::milliseconds(100));
    lock.unlock();
    pausing.join();
    settingInterval.join();

    // Assert: both operations serialize with timer state updates.
    EXPECT_TRUE(pauseReady) << "Pause worker did not start";
    EXPECT_TRUE(intervalReady) << "Interval worker did not start";
    EXPECT_EQ(std::future_status::timeout, pauseStatus) << "Pause bypassed the notifier mutex";
    EXPECT_EQ(std::future_status::timeout, intervalStatus) << "Interval update bypassed the notifier mutex";
    EXPECT_EQ(1, delayNotifier->pauseCount_.load()) << "Pause did not update its nesting count";
    EXPECT_EQ(interval, delayNotifier->autoSyncInterval_) << "Interval update was lost";
    EXPECT_EQ(OHOS::ExecutorPool::INVALID_TASK_ID, delayNotifier->delaySyncTaskId_) << "Pause left the timer active";
    EXPECT_TRUE(delayNotifier->isFull_) << "Pause must retain the pending notification";
}

/**
 * @brief 验证持锁执行通知时能移除真实定时任务并恢复默认间隔
 * @tc.name: DelayNotify_ExecuteTask_StopsTimer_001
 * @tc.desc: ExecuteTask removes the timer while holding the notifier mutex and restores its interval
 * @tc.type: FUNC
 */
HWTEST_F(DelayNotifyTest, DelayNotify_ExecuteTask_StopsTimer_001, TestSize.Level1)
{
    // Arrange: schedule a full notification with enough time for explicit execution.
    auto delayNotifier = std::make_shared<DelayNotify>();
    delayNotifier->SetExecutorPool(std::make_shared<OHOS::ExecutorPool>(1, 0));
    delayNotifier->SetAutoSyncInterval(60000);
    auto calls = std::make_shared<std::atomic<uint32_t>>(0);
    delayNotifier->SetTask([calls](const RdbChangedData &, const RdbNotifyConfig &config) {
        EXPECT_TRUE(config.isFull_) << "Full notification was lost";
        EXPECT_EQ(0, config.delay_) << "Explicit execution must deliver without service delay";
        calls->fetch_add(1);
        return 0;
    });
    delayNotifier->UpdateNotify(RdbChangedData(), true);
    ASSERT_NE(OHOS::ExecutorPool::INVALID_TASK_ID, delayNotifier->delaySyncTaskId_)
        << "Notification timer was not scheduled";

    // Act: ExecuteTask already owns mutex_ when it calls StopTimer.
    delayNotifier->ExecuteTask();

    // Assert: pending data is delivered once and timer state is cleared.
    EXPECT_EQ(1u, calls->load()) << "Expected exactly one full notification";
    EXPECT_EQ(OHOS::ExecutorPool::INVALID_TASK_ID, delayNotifier->delaySyncTaskId_) << "Timer was not stopped";
    EXPECT_EQ(DelayNotify::AUTO_SYNC_INTERVAL, delayNotifier->autoSyncInterval_) << "Default interval was not restored";
    EXPECT_FALSE(delayNotifier->isFull_) << "Delivered full notification remained pending";
}

/**
* @tc.name: ExecuteTask_FailureRestore_Test_001
* @tc.desc: Test ExecuteTask failure path triggers MergeChangeData to restore data.
*           task_ returns non-zero → MergeChangeData called → changedData_ retains flags.
* @tc.type: FUNC
*/
HWTEST_F(DelayNotifyTest, ExecuteTask_FailureRestore_Test_001, TestSize.Level1)
{
    auto delayNotifier = std::make_shared<DelayNotify>();
    delayNotifier->SetExecutorPool(std::make_shared<OHOS::ExecutorPool>(1, 1));
    delayNotifier->SetTask([](const RdbChangedData &, const RdbNotifyConfig &) {
        return -1;
    });
    delayNotifier->delaySyncTaskId_ = 1;
    delayNotifier->isInitialized_ = true;

    auto changedData = RdbChangedData();
    auto props = RdbChangeProperties();
    props.isCloudSyncDataChange = true;
    changedData.tableData.insert_or_assign("Cloud_Table", props);
    delayNotifier->UpdateNotify(changedData);

    delayNotifier->ExecuteTask();

    EXPECT_EQ(delayNotifier->changedData_.tableData.count("Cloud_Table"), 1u);
    EXPECT_TRUE(delayNotifier->changedData_.tableData["Cloud_Table"].isCloudSyncDataChange);
}

/**
* @tc.name: ExecuteTask_FailureRestore_Test_002
* @tc.desc: Test ExecuteTask failure path merges concurrent flags via MergeChangeData.
*           task_ returns non-zero, concurrent UpdateNotify merged → both flags retained.
* @tc.type: FUNC
*/
HWTEST_F(DelayNotifyTest, ExecuteTask_FailureRestore_Test_002, TestSize.Level1)
{
    auto delayNotifier = std::make_shared<DelayNotify>();
    delayNotifier->SetExecutorPool(std::make_shared<OHOS::ExecutorPool>(1, 1));
    delayNotifier->SetTask([](const RdbChangedData &, const RdbNotifyConfig &) {
        return -1;
    });
    delayNotifier->delaySyncTaskId_ = 1;
    delayNotifier->isInitialized_ = true;

    auto firstData = RdbChangedData();
    auto props1 = RdbChangeProperties();
    props1.isP2pSyncDataChange = true;
    props1.isCloudSyncDataChange = false;
    firstData.tableData.insert_or_assign("Merge_Table", props1);
    delayNotifier->UpdateNotify(firstData);

    auto secondData = RdbChangedData();
    auto props2 = RdbChangeProperties();
    props2.isCloudSyncDataChange = true;
    secondData.tableData.insert_or_assign("Merge_Table", props2);
    delayNotifier->UpdateNotify(secondData);

    delayNotifier->ExecuteTask();

    auto &merged = delayNotifier->changedData_.tableData["Merge_Table"];
    EXPECT_TRUE(merged.isP2pSyncDataChange);
    EXPECT_TRUE(merged.isCloudSyncDataChange);
}

/**
* @tc.name: UpdateNotify_Cloud_Test_003
* @tc.desc: Check UpdateNotify() skips table when all flags including isCloudSyncDataChange are false.
*           Covers the continue branch when isCloudSyncDataChange is false.
* @tc.type: FUNC
*/
HWTEST_F(DelayNotifyTest, UpdateNotify_Cloud_Test_003, TestSize.Level1)
{
    auto delayNotifier = std::make_shared<DelayNotify>();
    delayNotifier->SetExecutorPool(std::make_shared<OHOS::ExecutorPool>(1, 1));
    auto block = std::make_shared<OHOS::BlockData<bool>>(1, false);
    delayNotifier->SetTask([block](const RdbChangedData &, const RdbNotifyConfig &){
        block->SetValue(true);
        return 0;
    });
    delayNotifier->delaySyncTaskId_ = 1;
    delayNotifier->isInitialized_ = true;

    auto changedData = RdbChangedData();
    auto rdbChangeProperties = RdbChangeProperties();
    rdbChangeProperties.isTrackedDataChange = false;
    rdbChangeProperties.isP2pSyncDataChange = false;
    rdbChangeProperties.isKnowledgeDataChange = false;
    rdbChangeProperties.isCloudSyncDataChange = false;
    changedData.tableData.insert_or_assign("Skip_Table", rdbChangeProperties);
    delayNotifier->UpdateNotify(changedData);
    EXPECT_EQ(delayNotifier->changedData_.tableData.count("Skip_Table"), 0u);
}

/**
* @tc.name: MergeChangeData_Test_001
* @tc.desc: Test MergeChangeData inserts new table when not exists.
* @tc.type: FUNC
*/
HWTEST_F(DelayNotifyTest, MergeChangeData_Test_001, TestSize.Level1)
{
    auto delayNotifier = std::make_shared<DelayNotify>();
    auto changedData = RdbChangedData();
    auto props = RdbChangeProperties();
    props.isCloudSyncDataChange = true;
    changedData.tableData.insert_or_assign("Restore_Table", props);
    delayNotifier->MergeChangeData(changedData);
    EXPECT_EQ(delayNotifier->changedData_.tableData.count("Restore_Table"), 1u);
    EXPECT_TRUE(delayNotifier->changedData_.tableData["Restore_Table"].isCloudSyncDataChange);
}

/**
* @tc.name: MergeChangeData_Test_002
* @tc.desc: Test MergeChangeData merges flags when table already exists.
* @tc.type: FUNC
*/
HWTEST_F(DelayNotifyTest, MergeChangeData_Test_002, TestSize.Level1)
{
    auto delayNotifier = std::make_shared<DelayNotify>();
    auto props1 = RdbChangeProperties();
    props1.isP2pSyncDataChange = true;
    props1.isCloudSyncDataChange = false;
    RdbChangedData firstData;
    firstData.tableData.insert_or_assign("Merge_Table", props1);
    delayNotifier->UpdateNotify(firstData);

    auto props2 = RdbChangeProperties();
    props2.isCloudSyncDataChange = true;
    RdbChangedData secondData;
    secondData.tableData.insert_or_assign("Merge_Table", props2);
    delayNotifier->MergeChangeData(secondData);

    auto &merged = delayNotifier->changedData_.tableData["Merge_Table"];
    EXPECT_TRUE(merged.isP2pSyncDataChange);
    EXPECT_TRUE(merged.isCloudSyncDataChange);
}