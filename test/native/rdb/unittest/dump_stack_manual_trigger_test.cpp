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

#include <sys/stat.h>
#include <unistd.h>

#include <string>

#include "common.h"
#include "rdb_errno.h"
#include "rdb_helper.h"
#include "rdb_open_callback.h"
#include "sqlite_utils.h"

using namespace testing::ext;
using namespace OHOS::NativeRdb;

namespace RdbTest {
class DumpStackManualTriggerTest : public testing::Test {
public:
    static constexpr const char *testDir = "/data/test/dump_stack_manual_trigger_test/";
    static void SetUpTestCase(void){};
    static void TearDownTestCase(void){};
    void SetUp(void)
    {
        mkdir(testDir, S_IRWXU | S_IRWXG | S_IRWXO);
    }
    void TearDown(void) { RdbHelper::ClearCache(); }
};

class DumpStackManualTriggerCallback : public RdbOpenCallback {
public:
    static constexpr const char *createTableTest =
        "CREATE TABLE IF NOT EXISTS test (id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT NOT NULL)";
    int OnCreate(RdbStore &store) override;
    int OnUpgrade(RdbStore &store, int oldVersion, int newVersion) override;
};

int DumpStackManualTriggerCallback::OnCreate(RdbStore &store)
{
    return store.ExecuteSql(DumpStackManualTriggerCallback::createTableTest);
}

int DumpStackManualTriggerCallback::OnUpgrade(RdbStore &store, int oldVersion, int newVersion)
{
    return E_OK;
}
} // namespace RdbTest
using namespace RdbTest;

/**
 * @tc.name: DumpStackManualTrigger_BackupWithFlag_001
 * @tc.desc: MANUAL_TRIGGER + dump-stack flag: the slave db/wal/shm are created by the
 *   manual Backup (they did not exist at open time, so AfterOpen skipped slave tagging);
 *   the backup flow must notify the service to re-tag and keep succeeding.
 * @tc.type: FUNC
 */
HWTEST_F(DumpStackManualTriggerTest, DumpStackManualTrigger_BackupWithFlag_001, TestSize.Level1)
{
    const std::string dbPath = std::string(testDir) + "manual_trigger_on.db";
    RdbStoreConfig config(dbPath);
    config.SetHaMode(HAMode::MANUAL_TRIGGER);
    config.EnableDumpStackOnFileDeletion(true);
    DumpStackManualTriggerCallback helper;
    int errCode = E_ERROR;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(store, nullptr);
    EXPECT_EQ(errCode, E_OK);

    // The slave does not exist at open time; AfterOpen therefore skipped slave tagging.
    const std::string slavePath = SqliteUtils::GetSlavePath(config);
    EXPECT_NE(access(slavePath.c_str(), F_OK), 0) << "slave must not exist before the manual backup";

    // AC-2.5/BR-6: the manual backup creates the slave files and notifies the service to
    // re-tag (idempotent). On non-HMFS hosts the tagging ioctl degrades silently (BR-5) and
    // the flow must still succeed; tag lifecycle is validated on HMFS devices.
    int ret = store->Backup(std::string(""), {});
    EXPECT_EQ(ret, E_OK);
    EXPECT_EQ(access(slavePath.c_str(), F_OK), 0) << "slave db must exist after the manual backup";

    // The store must remain usable after the slave backup and the re-tag notification.
    int64_t id = 0;
    ValuesBucket values;
    values.PutInt("id", 1);
    values.PutString("name", std::string("after_backup"));
    EXPECT_EQ(store->Insert(id, "test", values), E_OK);

    store = nullptr;
    RdbHelper::ClearCache();
    RdbHelper::DeleteRdbStore(dbPath);
    RdbHelper::DeleteRdbStore(slavePath);
}

/**
 * @tc.name: DumpStackManualTrigger_BackupWithoutFlag_002
 * @tc.desc: MANUAL_TRIGGER without the dump-stack flag keeps the legacy backup behavior
 * @tc.type: FUNC
 */
HWTEST_F(DumpStackManualTriggerTest, DumpStackManualTrigger_BackupWithoutFlag_002, TestSize.Level1)
{
    const std::string dbPath = std::string(testDir) + "manual_trigger_off.db";
    RdbStoreConfig config(dbPath);
    config.SetHaMode(HAMode::MANUAL_TRIGGER);
    DumpStackManualTriggerCallback helper;
    int errCode = E_ERROR;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(store, nullptr);
    EXPECT_EQ(errCode, E_OK);

    const std::string slavePath = SqliteUtils::GetSlavePath(config);
    int ret = store->Backup(std::string(""), {});
    EXPECT_EQ(ret, E_OK);
    EXPECT_EQ(access(slavePath.c_str(), F_OK), 0);

    store = nullptr;
    RdbHelper::ClearCache();
    RdbHelper::DeleteRdbStore(dbPath);
    RdbHelper::DeleteRdbStore(slavePath);
}

/**
 * @tc.name: DumpStackManualTrigger_ReopenAndRebackup_003
 * @tc.desc: MANUAL_TRIGGER + dump-stack flag: reopening the store (AfterOpen re-tag window)
 *   and backing up again must stay idempotent and keep succeeding.
 * @tc.type: FUNC
 */
HWTEST_F(DumpStackManualTriggerTest, DumpStackManualTrigger_ReopenAndRebackup_003, TestSize.Level1)
{
    const std::string dbPath = std::string(testDir) + "manual_trigger_reopen.db";
    RdbStoreConfig config(dbPath);
    config.SetHaMode(HAMode::MANUAL_TRIGGER);
    config.EnableDumpStackOnFileDeletion(true);
    DumpStackManualTriggerCallback helper;
    int errCode = E_ERROR;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(store, nullptr);
    EXPECT_EQ(errCode, E_OK);
    EXPECT_EQ(store->Backup(std::string(""), {}), E_OK);

    // Reopen: the slave now exists, so AfterOpen tags it (self-heal) and a further manual
    // backup must still succeed with the re-tag notification (idempotent, BR-6).
    store = nullptr;
    RdbHelper::ClearCache();
    store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(store, nullptr);
    EXPECT_EQ(errCode, E_OK);
    EXPECT_EQ(store->Backup(std::string(""), {}), E_OK);

    int64_t id = 0;
    ValuesBucket values;
    values.PutInt("id", 1);
    values.PutString("name", std::string("after_reopen"));
    EXPECT_EQ(store->Insert(id, "test", values), E_OK);

    store = nullptr;
    RdbHelper::ClearCache();
    RdbHelper::DeleteRdbStore(dbPath);
    RdbHelper::DeleteRdbStore(SqliteUtils::GetSlavePath(config));
}
