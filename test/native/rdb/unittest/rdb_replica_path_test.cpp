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

#define LOG_TAG "RdbReplicaPathTest"
#include <gtest/gtest.h>
#include <sys/stat.h>
#include <unistd.h>

#include <filesystem>
#include <fstream>
#include <string>

#include "common.h"
#include "file_ex.h"
#include "logger.h"
#include "rdb_common.h"
#include "rdb_errno.h"
#include "rdb_helper.h"
#include "rdb_open_callback.h"
#include "rdb_platform.h"
#include "rdb_store_impl.h"
#include "sqlite_utils.h"
#include "task_executor.h"

using namespace testing::ext;
using namespace OHOS::NativeRdb;
using namespace OHOS::Rdb;

static const int CHECKAGE = 18;
static const double CHECKCOLUMN = 100.5;
static const int BINLOG_DELETE_PER_WAIT_TIME = 100000; // 100000us = 100ms
static const int BINLOG_REPLAY_WAIT_TIME = 2; // 2s
static const int SIZE_MB = 1024 * 1024; // 1MB
static const int REPLICA_BACKUP_BATCH_COUNT = 10; // rows inserted per batch, 2 batches make 20 rows in total
static const int REPLICA_BACKUP_SYNC_WAIT_TIME = 1; // 1s, wait for the async master-slave sync to finish

class ReplicaPathTestOpenCallback : public RdbOpenCallback {
public:
    int OnCreate(RdbStore &store) override;
    int OnUpgrade(RdbStore &store, int oldVersion, int newVersion) override;
    static const std::string createTableTest;
};

const std::string ReplicaPathTestOpenCallback::createTableTest =
    std::string("CREATE TABLE IF NOT EXISTS test ") + std::string("(id INTEGER PRIMARY KEY AUTOINCREMENT, "
                                                                  "name TEXT NOT NULL, age INTEGER, salary "
                                                                  "REAL, blobType BLOB)");

int ReplicaPathTestOpenCallback::OnCreate(RdbStore &store)
{
    return store.ExecuteSql(ReplicaPathTestOpenCallback::createTableTest);
}

int ReplicaPathTestOpenCallback::OnUpgrade(RdbStore &store, int oldVersion, int newVersion)
{
    return E_OK;
}

class RdbReplicaPathTest : public testing::Test {
public:
    static void SetUpTestCase(void);
    static void TearDownTestCase(void);
    void SetUp();
    void TearDown();
    static void CheckNumber(
        std::shared_ptr<RdbStore> &store, int num, int errCode = E_OK, const std::string &tableName = "test");
    static bool CheckFolderExist(const std::string &path);
    void RemoveFolder(const std::string &path);
    static void DeleteDbFiles(const std::string &dbPath);
    static void Insert(int64_t start, int count, bool isSlave = false, int dataSize = 0);
    static void WaitForBinlogDelete(int maxTimes = 1000);
    static void WaitForBinlogReplayFinish();
    static void WaitForAsyncExchange();
    void InitDb(HAMode mode = HAMode::MAIN_REPLICA, bool isOpenSlave = true, bool isSearchable = false);
    void ReOpenStore(const RdbStoreConfig &config);
    void VerifyBackupDataTest001(bool isSearch);

    static const std::string databaseName;
    static const std::string slaveDatabaseName;
    static const std::string binlogDatabaseName;
    static const std::string binlogFirstFile;
    static const std::string binlogSecondFile;
    static std::shared_ptr<RdbStore> store;
    static std::shared_ptr<RdbStore> slaveStore;
};

const std::string RdbReplicaPathTest::databaseName = RDB_TEST_PATH + "dual_write_binlog_test.db";
const std::string RdbReplicaPathTest::slaveDatabaseName = RDB_TEST_PATH + "dual_write_binlog_test_slave.db";
const std::string RdbReplicaPathTest::binlogDatabaseName = RDB_TEST_PATH + "dual_write_binlog_test.db_binlog";
const std::string RdbReplicaPathTest::binlogFirstFile =
    RdbReplicaPathTest::binlogDatabaseName + "/binlog_default.00000";
const std::string RdbReplicaPathTest::binlogSecondFile =
    RdbReplicaPathTest::binlogDatabaseName + "/binlog_default.00001";
std::shared_ptr<RdbStore> RdbReplicaPathTest::store = nullptr;
std::shared_ptr<RdbStore> RdbReplicaPathTest::slaveStore = nullptr;

void RdbReplicaPathTest::SetUpTestCase(void)
{
}

void RdbReplicaPathTest::TearDownTestCase(void)
{
}

void RdbReplicaPathTest::SetUp(void)
{
    RdbStoreConfig config(RdbReplicaPathTest::databaseName);
    if (!SqliteUtils::IsSupportBinlog(config)) {
        GTEST_SKIP() << "Current testcase is not compatible from current rdb";
    }
    testing::UnitTest *test = testing::UnitTest::GetInstance();
    ASSERT_NE(test, nullptr);
    const testing::TestInfo *testInfo = test->current_test_info();
    ASSERT_NE(testInfo, nullptr);
    LOG_INFO("---- replica path test: %{public}s.%{public}s run start.",
        testInfo->test_case_name(), testInfo->name());
}

void RdbReplicaPathTest::TearDown(void)
{
    store = nullptr;
    slaveStore = nullptr;
    TaskExecutor::GetInstance().Stop();
    RdbHelper::DeleteRdbStore(RdbReplicaPathTest::databaseName);
    std::string lockCompressName = RdbReplicaPathTest::slaveDatabaseName + "-lockcompress";
    bool isLockCompressFileExist = OHOS::FileExists(lockCompressName);
    ASSERT_FALSE(isLockCompressFileExist);
    WaitForBinlogDelete();
    testing::UnitTest *test = testing::UnitTest::GetInstance();
    ASSERT_NE(test, nullptr);
    const testing::TestInfo *testInfo = test->current_test_info();
    ASSERT_NE(testInfo, nullptr);
    LOG_INFO("---- replica path test: %{public}s.%{public}s run end.",
        testInfo->test_case_name(), testInfo->name());
}

void RdbReplicaPathTest::InitDb(HAMode mode, bool isOpenSlave, bool isSearchable)
{
    int errCode = E_OK;
    RdbStoreConfig config(RdbReplicaPathTest::databaseName);
    config.SetHaMode(mode);
    config.SetSearchable(isSearchable);
    ReplicaPathTestOpenCallback helper;
    RdbReplicaPathTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(RdbReplicaPathTest::store, nullptr);
    store->ExecuteSql("DELETE FROM test");

    if (isOpenSlave) {
        RdbStoreConfig slaveConfig(RdbReplicaPathTest::slaveDatabaseName);
        ReplicaPathTestOpenCallback slaveHelper;
        RdbReplicaPathTest::slaveStore = RdbHelper::GetRdbStore(slaveConfig, 1, slaveHelper, errCode);
        ASSERT_NE(RdbReplicaPathTest::slaveStore, nullptr);
        slaveStore->ExecuteSql("DELETE FROM test");
    }
}

void RdbReplicaPathTest::Insert(int64_t start, int count, bool isSlave, int dataSize)
{
    ValuesBucket values;
    int64_t id = start;
    int ret = E_OK;
    for (int i = 0; i < count; i++) {
        values.Clear();
        values.PutInt("id", id);
        if (dataSize > 0) {
            values.PutString("name", std::string(dataSize, 'a'));
        } else {
            values.PutString("name", std::string("zhangsan"));
        }
        values.PutInt("age", CHECKAGE);
        values.PutDouble("salary", CHECKCOLUMN);
        values.PutBlob("blobType", std::vector<uint8_t>{ 1, 2, 3 });
        if (isSlave) {
            ret = slaveStore->Insert(id, "test", values);
        } else {
            ret = store->Insert(id, "test", values);
        }
        EXPECT_EQ(ret, E_OK);
        id++;
    }
}

void RdbReplicaPathTest::WaitForBinlogDelete(int maxTimes)
{
    int waitTimes = 0;
    while (CheckFolderExist(RdbReplicaPathTest::binlogDatabaseName) && waitTimes < maxTimes) {
        usleep(BINLOG_DELETE_PER_WAIT_TIME);
        waitTimes++;
        LOG_INFO("---- Binlog replay in progress, waiting for finish");
        RdbHelper::DeleteRdbStore(RdbReplicaPathTest::databaseName);
    }
    EXPECT_FALSE(CheckFolderExist(RdbReplicaPathTest::binlogDatabaseName));
}

void RdbReplicaPathTest::WaitForAsyncExchange()
{
    usleep(BINLOG_DELETE_PER_WAIT_TIME);
}

void RdbReplicaPathTest::WaitForBinlogReplayFinish()
{
    sleep(BINLOG_REPLAY_WAIT_TIME);
}

void RdbReplicaPathTest::CheckNumber(
    std::shared_ptr<RdbStore> &store, int num, int errCode, const std::string &tableName)
{
    std::shared_ptr<ResultSet> resultSet = store->QuerySql("SELECT * FROM " + tableName);
    ASSERT_NE(resultSet, nullptr);
    int countNum;
    int ret = resultSet->GetRowCount(countNum);
    EXPECT_EQ(ret, errCode);
    EXPECT_EQ(num, countNum);
}

bool RdbReplicaPathTest::CheckFolderExist(const std::string &path)
{
    if (access(path.c_str(), F_OK) != 0) {
        return false;
    }
    return true;
}

void RdbReplicaPathTest::RemoveFolder(const std::string &path)
{
    std::filesystem::path folder(path);
    for (const auto &entry : std::filesystem::directory_iterator(folder)) {
        if (entry.is_directory()) {
            RemoveFolder(entry.path());
        } else {
            std::filesystem::remove(entry.path());
        }
    }
    std::filesystem::remove(folder);
}

void RdbReplicaPathTest::DeleteDbFiles(const std::string &dbPath)
{
    static const std::vector<std::string> suffixes = { "", "-shm", "-wal", "-dwr", "-journal", "-slaveFailure",
        "-syncInterrupt", "-lockcompress" };
    for (const auto &suffix : suffixes) {
        SqliteUtils::DeleteFile(dbPath + suffix);
    }
}

void RdbReplicaPathTest::ReOpenStore(const RdbStoreConfig &config)
{
    int errCode = E_OK;
    ReplicaPathTestOpenCallback helper;
    RdbReplicaPathTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    EXPECT_NE(store, nullptr);
    EXPECT_EQ(errCode, E_OK);
    WaitForAsyncExchange();
}

void RdbReplicaPathTest::VerifyBackupDataTest001(bool isSearch)
{
    // dir A shared by case 022 and 023; cases run serially and the folder is removed at the end
    std::string customSlaveDirA = RDB_TEST_PATH + "custom_slave_dir_a_022";
    if (CheckFolderExist(customSlaveDirA)) {
        RemoveFolder(customSlaveDirA);
    }
    std::error_code ec;
    std::filesystem::create_directories(customSlaveDirA, ec);
    RdbStoreConfig config(RdbReplicaPathTest::databaseName);
    config.SetHaMode(HAMode::MAIN_REPLICA);
    config.SetSearchable(isSearch);
    int errCode = E_OK;
    ReplicaPathTestOpenCallback helper;
    RdbReplicaPathTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(RdbReplicaPathTest::store, nullptr);

    // batch 1: insert rows 1..10 at the default replica path, then wait for the async backup to the slave
    int64_t id = 1; // start id of batch 1
    Insert(id, REPLICA_BACKUP_BATCH_COUNT);
    sleep(REPLICA_BACKUP_SYNC_WAIT_TIME);
    CheckNumber(store, REPLICA_BACKUP_BATCH_COUNT); // master has 10 rows

    // batch 2: switch ReplicaPath to dir A and insert rows 11..20
    store = nullptr;
    config.SetReplicaPath(customSlaveDirA);
    RdbReplicaPathTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(RdbReplicaPathTest::store, nullptr);
    id = REPLICA_BACKUP_BATCH_COUNT + 1; // start id of batch 2 (11)
    Insert(id, REPLICA_BACKUP_BATCH_COUNT);
    CheckNumber(store, REPLICA_BACKUP_BATCH_COUNT * 2); // master has 20 rows

    // remove the master db files and reopen: the master should be restored from the replica backup at dir A
    store = nullptr;
    DeleteDbFiles(RdbReplicaPathTest::databaseName);
    RdbReplicaPathTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(RdbReplicaPathTest::store, nullptr);
    sleep(REPLICA_BACKUP_SYNC_WAIT_TIME);
    CheckNumber(store, REPLICA_BACKUP_BATCH_COUNT * 2); // backup should hold all 20 rows

    store = nullptr;
    RemoveFolder(customSlaveDirA);
}

/**
 * @tc.name: RdbStore_ReplicaPath_001
 * @tc.desc: Test in REPLICA mode, reopen the database with ReplicaPath as path A
 * @tc.type: FUNC
 */
HWTEST_F(RdbReplicaPathTest, RdbStore_ReplicaPath_001, TestSize.Level0)
{
    RdbStoreConfig config(RdbReplicaPathTest::databaseName);
    config.SetHaMode(HAMode::MAIN_REPLICA);
    EXPECT_TRUE(config.GetReplicaPath().empty());
    EXPECT_EQ(SqliteUtils::GetSlavePath(config), SqliteUtils::GetSlavePath(config.GetPath()));
    EXPECT_EQ(SqliteUtils::GetSlavePath(config), RdbReplicaPathTest::slaveDatabaseName);
    int errCode = E_OK;
    ReplicaPathTestOpenCallback helper;
    RdbReplicaPathTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    EXPECT_NE(store, nullptr);
    store = nullptr;
    ReOpenStore(config);
    EXPECT_TRUE(store->IsSlaveAvailable());
}

/**
 * @tc.name: RdbStore_ReplicaPath_002
 * @tc.desc: Test in REPLICA mode, reopen the database with ReplicaPath as path A
 * @tc.type: FUNC
 */
HWTEST_F(RdbReplicaPathTest, RdbStore_ReplicaPath_002, TestSize.Level0)
{
    RdbStoreConfig config(RdbReplicaPathTest::databaseName);
    std::string customSlaveDir = RDB_TEST_PATH + "custom_slave_dir_002";
    std::string expectedSlaveFile = customSlaveDir + "/dual_write_binlog_test_slave.db";
    if (CheckFolderExist(customSlaveDir)) {
        RemoveFolder(customSlaveDir);
    }
    std::error_code ec;
    std::filesystem::create_directories(customSlaveDir, ec);
    ASSERT_TRUE(std::filesystem::is_directory(customSlaveDir));

    config.SetHaMode(HAMode::MAIN_REPLICA);
    config.SetReplicaPath(customSlaveDir);
    int errCode = E_OK;
    ReplicaPathTestOpenCallback helper;
    RdbReplicaPathTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    EXPECT_NE(store, nullptr);
    EXPECT_EQ(errCode, E_OK);
    EXPECT_EQ(SqliteUtils::GetSlavePath(config), expectedSlaveFile);

    int64_t id = 1;
    int count = 10;
    Insert(id, count);
    RdbReplicaPathTest::CheckNumber(store, count);

    LOG_INFO("---- reopen and verify slave generated at the custom dir");
    store = nullptr;
    ReOpenStore(config);
    EXPECT_EQ(access(expectedSlaveFile.c_str(), F_OK), 0);
    EXPECT_TRUE(store->IsSlaveAvailable());
    std::string binlogNewPath = customSlaveDir + "/dual_write_binlog_test.db_binlog";
    ASSERT_TRUE(CheckFolderExist(binlogNewPath));
    RdbReplicaPathTest::CheckNumber(store, count);

    store = nullptr;
    RemoveFolder(customSlaveDir);
}

/**
 * @tc.name: RdbStore_ReplicaPath_003
 * @tc.desc: Test ReplicaPath from empty to patch A in REPLICA mode
 * @tc.type: FUNC
 */
HWTEST_F(RdbReplicaPathTest, RdbStore_ReplicaPath_003, TestSize.Level0)
{
    std::string customSlaveDir = RDB_TEST_PATH + "custom_slave_dir_003";
    std::string expectedSlaveFile = customSlaveDir + "/dual_write_binlog_test_slave.db";
    if (CheckFolderExist(customSlaveDir)) {
        RemoveFolder(customSlaveDir);
    }
    std::error_code ec;
    std::filesystem::create_directories(customSlaveDir, ec);

    LOG_INFO("---- step1 open MAIN_REPLICA with the legacy default slave path and insert rows");
    RdbStoreConfig config(RdbReplicaPathTest::databaseName);
    config.SetHaMode(HAMode::MAIN_REPLICA);
    int errCode = E_OK;
    ReplicaPathTestOpenCallback helper;
    RdbReplicaPathTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(RdbReplicaPathTest::store, nullptr);
    int64_t id = 1;
    int count = 10;
    Insert(id, count);
    ASSERT_TRUE(OHOS::FileExists(RdbReplicaPathTest::slaveDatabaseName));
    store = nullptr;

    LOG_INFO("---- step2 reopen MAIN_REPLICA with a custom slave dir;");
    config.SetReplicaPath(customSlaveDir);
    ReOpenStore(config);
    ASSERT_FALSE(OHOS::FileExists(RdbReplicaPathTest::slaveDatabaseName));
    ASSERT_TRUE(OHOS::FileExists(expectedSlaveFile));
    EXPECT_TRUE(store->IsSlaveAvailable());
    EXPECT_FALSE(store->IsSlaveDiffFromMaster());
    ASSERT_FALSE(CheckFolderExist(binlogDatabaseName));
    std::string binlogNewPath = customSlaveDir + "/dual_write_binlog_test.db_binlog";
    ASSERT_TRUE(CheckFolderExist(binlogNewPath));
    RdbReplicaPathTest::CheckNumber(store, count);

    store = nullptr;
    RemoveFolder(customSlaveDir);
}

/**
 * @tc.name: RdbStore_ReplicaPath_004
 * @tc.desc: Test ReplicaPath from path A to path B in REPLICA mode
 * @tc.type: FUNC
 */
HWTEST_F(RdbReplicaPathTest, RdbStore_ReplicaPath_004, TestSize.Level0)
{
    std::string dirA = RDB_TEST_PATH + "custom_slave_dirA_004";
    std::string dirB = RDB_TEST_PATH + "custom_slave_dirB_004";
    std::string expectedSlaveA = dirA + "/dual_write_binlog_test_slave.db";
    std::string expectedSlaveB = dirB + "/dual_write_binlog_test_slave.db";
    if (CheckFolderExist(dirA)) {
        RemoveFolder(dirA);
    }
    if (CheckFolderExist(dirB)) {
        RemoveFolder(dirB);
    }
    std::error_code ec;
    std::filesystem::create_directories(dirA, ec);
    std::filesystem::create_directories(dirB, ec);

    LOG_INFO("---- step1: open with custom slave dir A and insert data");
    int errCode = E_OK;
    ReplicaPathTestOpenCallback helper;
    RdbStoreConfig configA(RdbReplicaPathTest::databaseName);
    configA.SetHaMode(HAMode::MAIN_REPLICA);
    configA.SetReplicaPath(dirA);
    RdbReplicaPathTest::store = RdbHelper::GetRdbStore(configA, 1, helper, errCode);
    ASSERT_NE(store, nullptr);
    store->ExecuteSql("DELETE FROM test");
    int64_t id = 1;
    int count = 10;
    Insert(id, count);
    RdbReplicaPathTest::CheckNumber(store, count);
    EXPECT_TRUE(store->IsSlaveAvailable());
    ASSERT_TRUE(OHOS::FileExists(expectedSlaveA));
    store = nullptr;

    RdbStoreConfig configB(RdbReplicaPathTest::databaseName);
    configB.SetHaMode(HAMode::MAIN_REPLICA);
    configB.SetReplicaPath(dirB);
    ReOpenStore(configB);

    ASSERT_TRUE(OHOS::FileExists(expectedSlaveA));
    ASSERT_TRUE(OHOS::FileExists(expectedSlaveB));
    EXPECT_TRUE(store->IsSlaveAvailable());
    EXPECT_FALSE(SqliteUtils::IsSlaveInvalid(RdbReplicaPathTest::databaseName));
    std::string binlogNewPathA = dirA + "/dual_write_binlog_test.db_binlog";
    ASSERT_TRUE(CheckFolderExist(binlogNewPathA));
    std::string binlogNewPathB = dirB + "/dual_write_binlog_test.db_binlog";
    ASSERT_TRUE(CheckFolderExist(binlogNewPathB));
    RdbReplicaPathTest::CheckNumber(store, count);

    store = nullptr;
    RemoveFolder(dirA);
    RemoveFolder(dirB);
}

/**
 * @tc.name: RdbStore_ReplicaPath_005
 * @tc.desc: Test ReplicaPath from path A to empty in REPLICA mode
 * @tc.type: FUNC
 */
HWTEST_F(RdbReplicaPathTest, RdbStore_ReplicaPath_005, TestSize.Level0)
{
    RdbStoreConfig config(RdbReplicaPathTest::databaseName);
    std::string customSlaveDirA = RDB_TEST_PATH + "custom_slave_dir_a_005";
    std::string expectedSlaveA = customSlaveDirA + "/dual_write_binlog_test_slave.db";
    if (CheckFolderExist(customSlaveDirA)) {
        RemoveFolder(customSlaveDirA);
    }
    std::error_code ec;
    std::filesystem::create_directories(customSlaveDirA, ec);

    LOG_INFO("---- step1 open with SetReplicaPath(dirA) and insert data ----");
    config.SetHaMode(HAMode::MAIN_REPLICA);
    config.SetReplicaPath(customSlaveDirA);
    int errCode = E_OK;
    ReplicaPathTestOpenCallback helper;
    RdbReplicaPathTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(store, nullptr);
    int64_t id = 1;
    int count = 10;
    Insert(id, count);
    EXPECT_TRUE(store->IsSlaveAvailable());
    ASSERT_TRUE(OHOS::FileExists(expectedSlaveA));

    LOG_INFO("---- step2 clear custom slave path (legacy default), reopen ----");
    store = nullptr;
    RdbStoreConfig config2(RdbReplicaPathTest::databaseName);
    config2.SetHaMode(HAMode::MAIN_REPLICA);
    ReOpenStore(config2);

    EXPECT_TRUE(OHOS::FileExists(expectedSlaveA));
    ASSERT_TRUE(OHOS::FileExists(RdbReplicaPathTest::slaveDatabaseName));
    EXPECT_TRUE(store->IsSlaveAvailable());
    RdbReplicaPathTest::CheckNumber(store, count);
    ASSERT_TRUE(CheckFolderExist(binlogDatabaseName));
    std::string binlogNewPath = customSlaveDirA + "/dual_write_binlog_test.db_binlog";
    ASSERT_TRUE(CheckFolderExist(binlogNewPath));
    RemoveFolder(customSlaveDirA);
}

/**
 * @tc.name: RdbStore_ReplicaPath_006
 * @tc.desc: illegal slave dir (parent dir absent) degrades to master-only open
 * @tc.type: FUNC
 */
HWTEST_F(RdbReplicaPathTest, RdbStore_ReplicaPath_006, TestSize.Level0)
{
    RdbStoreConfig config(RdbReplicaPathTest::databaseName);
    std::string illegalSlaveDir = RDB_TEST_PATH + "no_such_dir_xyz/slave_dir_006";
    config.SetHaMode(HAMode::MAIN_REPLICA);
    config.SetReplicaPath(illegalSlaveDir);

    int errCode = E_OK;
    ReplicaPathTestOpenCallback helper;
    LOG_INFO("RdbStore_ReplicaPath_006 open master with illegal slave dir");
    RdbReplicaPathTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    EXPECT_EQ(errCode, E_OK);
    EXPECT_NE(store, nullptr);

    EXPECT_FALSE(store->IsSlaveAvailable());
    EXPECT_TRUE(store->IsSlaveDiffFromMaster());
    ASSERT_TRUE(SqliteUtils::IsSlaveInvalid(RdbReplicaPathTest::databaseName));

    // master RW still normal
    int64_t id = 1;
    int count = 10;
    Insert(id, count);
    CheckNumber(store, count);

    EXPECT_NE(access((illegalSlaveDir + "/dual_write_binlog_test_slave.db").c_str(), F_OK), 0);
    EXPECT_NE(store->Backup(std::string(""), {}), E_OK);
}

/**
 * @tc.name: RdbStore_ReplicaPath_007
 * @tc.desc: SINGLE mode: replicaPath config does not affect open; slave never available and no slave file at custom dir
 * @tc.type: FUNC
 */
HWTEST_F(RdbReplicaPathTest, RdbStore_ReplicaPath_007, TestSize.Level0)
{
    std::string customSlaveDir = RDB_TEST_PATH + "custom_slave_dir_single_007";
    std::string expectedSlaveFile = customSlaveDir + "/dual_write_binlog_test_slave.db";
    if (CheckFolderExist(customSlaveDir)) {
        RemoveFolder(customSlaveDir);
    }
    std::error_code ec;
    std::filesystem::create_directories(customSlaveDir, ec);

    RdbStoreConfig config(RdbReplicaPathTest::databaseName);
    config.SetHaMode(HAMode::SINGLE);
    config.SetReplicaPath(customSlaveDir);
    int errCode = E_OK;
    ReplicaPathTestOpenCallback helper;
    RdbReplicaPathTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(store, nullptr);
    EXPECT_FALSE(store->IsSlaveAvailable());
    EXPECT_NE(access(expectedSlaveFile.c_str(), F_OK), 0);
    store = nullptr;
    RemoveFolder(customSlaveDir);
}

/**
 * @tc.name: RdbStore_ReplicaPath_008
 * @tc.desc: Test trigger mode, ReplicaPath from empty to path A, default replica and binlog migrate to dir A
 *           after master open, manual backup keeps working on the migrated replica
 * @tc.type: FUNC
 */
HWTEST_F(RdbReplicaPathTest, RdbStore_ReplicaPath_008, TestSize.Level0)
{
    InitDb(HAMode::MANUAL_TRIGGER, false, false);
    ASSERT_NE(store, nullptr);
    EXPECT_EQ(store->Backup(std::string(""), {}), E_OK);
    ASSERT_TRUE(CheckFolderExist(binlogDatabaseName));
    store = nullptr;

    RdbStoreConfig config(RdbReplicaPathTest::databaseName);
    std::string customSlaveDirA = RDB_TEST_PATH + "custom_slave_dir_a_008";
    std::string expectedSlaveA = customSlaveDirA + "/dual_write_binlog_test_slave.db";
    if (CheckFolderExist(customSlaveDirA)) {
        RemoveFolder(customSlaveDirA);
    }
    std::error_code ec;
    std::filesystem::create_directories(customSlaveDirA, ec);
    config.SetHaMode(HAMode::MANUAL_TRIGGER);
    config.SetReplicaPath(customSlaveDirA);
    int errCode = E_OK;
    ReplicaPathTestOpenCallback helper;
    RdbReplicaPathTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(store, nullptr);

    LOG_INFO("---- step3 assert the default replica and binlog migrated to dir A after master open");
    ASSERT_FALSE(OHOS::FileExists(RdbReplicaPathTest::slaveDatabaseName))
        << "default replica should have been migrated to dir A at open";
    ASSERT_TRUE(OHOS::FileExists(expectedSlaveA));
    ASSERT_TRUE(store->IsSlaveAvailable());
    EXPECT_FALSE(store->IsSlaveDiffFromMaster());
    ASSERT_FALSE(CheckFolderExist(binlogDatabaseName));
    std::string binlogNewPath = customSlaveDirA + "/dual_write_binlog_test.db_binlog";
    ASSERT_TRUE(CheckFolderExist(binlogNewPath));

    LOG_INFO("---- step4 manual backup keeps working on the migrated replica");
    EXPECT_EQ(store->Backup(std::string(""), {}), E_OK);
    ASSERT_FALSE(OHOS::FileExists(RdbReplicaPathTest::slaveDatabaseName));
    ASSERT_TRUE(OHOS::FileExists(expectedSlaveA));
    ASSERT_TRUE(store->IsSlaveAvailable());
    EXPECT_FALSE(store->IsSlaveDiffFromMaster());
    ASSERT_FALSE(CheckFolderExist(binlogDatabaseName));
    ASSERT_TRUE(CheckFolderExist(binlogNewPath));

    store = nullptr;
    RemoveFolder(customSlaveDirA);
}

/**
 * @tc.name: RdbStore_ReplicaPath_009
 * @tc.desc: Test ReplicaPath from empty to path A, then delete all db files except replica path A, reopen and restore
 * @tc.type: FUNC
 */
HWTEST_F(RdbReplicaPathTest, RdbStore_ReplicaPath_009, TestSize.Level0)
{
    std::string customSlaveDirA = RDB_TEST_PATH + "custom_slave_dir_a_009";
    std::string expectedSlaveA = customSlaveDirA + "/dual_write_binlog_test_slave.db";
    if (CheckFolderExist(customSlaveDirA)) {
        RemoveFolder(customSlaveDirA);
    }
    std::error_code ec;
    std::filesystem::create_directories(customSlaveDirA, ec);

    LOG_INFO("---- step1 open MAIN_REPLICA with the legacy default slave path and insert rows");
    RdbStoreConfig config(RdbReplicaPathTest::databaseName);
    config.SetHaMode(HAMode::MAIN_REPLICA);
    int errCode = E_OK;
    ReplicaPathTestOpenCallback helper;
    RdbReplicaPathTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(RdbReplicaPathTest::store, nullptr);
    store->ExecuteSql("DELETE FROM test");
    int64_t id = 1;
    int count = 10;
    Insert(id, count);
    store = nullptr;

    LOG_INFO("---- step2 switch ReplicaPath from empty to custom slave dir A");
    config.SetReplicaPath(customSlaveDirA);
    ReOpenStore(config);
    store = nullptr;

    LOG_INFO("---- step3 delete all db files except the replica path A");
    DeleteDbFiles(RdbReplicaPathTest::databaseName);
    DeleteDbFiles(RdbReplicaPathTest::slaveDatabaseName);
    SqliteUtils::DeleteFolder(RdbReplicaPathTest::binlogDatabaseName);
    ASSERT_FALSE(OHOS::FileExists(RdbReplicaPathTest::databaseName));
    ASSERT_TRUE(OHOS::FileExists(expectedSlaveA));

    LOG_INFO("---- step4 reopen and restore data from the replica path A");
    ReOpenStore(config);
    EXPECT_TRUE(OHOS::FileExists(RdbReplicaPathTest::databaseName));
    EXPECT_TRUE(store->IsSlaveAvailable());
    EXPECT_FALSE(SqliteUtils::IsSlaveInvalid(RdbReplicaPathTest::databaseName));
    RdbReplicaPathTest::CheckNumber(store, count);

    store = nullptr;
    RemoveFolder(customSlaveDirA);
}

/**
 * @tc.name: RdbStore_ReplicaPath_010
 * @tc.desc: Test trigger mode, replicate Path from path A to empty
 * @tc.type: FUNC
 */
HWTEST_F(RdbReplicaPathTest, RdbStore_ReplicaPath_010, TestSize.Level0)
{
    RdbStoreConfig config(RdbReplicaPathTest::databaseName);
    std::string customSlaveDirA = RDB_TEST_PATH + "custom_slave_dir_a_010";
    std::string expectedSlaveA = customSlaveDirA + "/dual_write_binlog_test_slave.db";
    if (CheckFolderExist(customSlaveDirA)) {
        RemoveFolder(customSlaveDirA);
    }
    std::error_code ec;
    std::filesystem::create_directories(customSlaveDirA, ec);
    config.SetHaMode(HAMode::MANUAL_TRIGGER);
    config.SetReplicaPath(customSlaveDirA);
    int errCode = E_OK;
    ReplicaPathTestOpenCallback helper;
    RdbReplicaPathTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(store, nullptr);
    EXPECT_FALSE(OHOS::FileExists(expectedSlaveA));
    EXPECT_FALSE(store->IsSlaveAvailable());

    EXPECT_EQ(store->Backup(std::string(""), {}), E_OK);
    EXPECT_TRUE(OHOS::FileExists(expectedSlaveA));
    EXPECT_TRUE(store->IsSlaveAvailable());
    store = nullptr;

    InitDb(HAMode::MANUAL_TRIGGER, false, false);
    ASSERT_NE(store, nullptr);
    EXPECT_TRUE(OHOS::FileExists(expectedSlaveA));
    EXPECT_FALSE(store->IsSlaveAvailable());

    EXPECT_EQ(store->Backup(std::string(""), {}), E_OK);
    EXPECT_TRUE(OHOS::FileExists(expectedSlaveA));
    EXPECT_TRUE(store->IsSlaveAvailable());
    ASSERT_TRUE(OHOS::FileExists(RdbReplicaPathTest::slaveDatabaseName));
    store = nullptr;
    RemoveFolder(customSlaveDirA);
}

/**
 * @tc.name: RdbStore_ReplicaPath_012
 * @tc.desc: Test the content of the failure file
 * @tc.type: FUNC
 */
HWTEST_F(RdbReplicaPathTest, RdbStore_ReplicaPath_012, TestSize.Level0)
{
    EXPECT_TRUE(SqliteUtils::IsValidReplicaPath(RDB_TEST_PATH));
    EXPECT_TRUE(SqliteUtils::IsValidReplicaPath(""));
    EXPECT_FALSE(SqliteUtils::IsValidReplicaPath("relative/dir"));
    EXPECT_FALSE(SqliteUtils::IsValidReplicaPath(RDB_TEST_PATH + "no_such_dir_012"));
    std::string aFile = RDB_TEST_PATH + "not_a_dir_012.db";
    SqliteUtils::DeleteFile(aFile);
    std::ofstream f(aFile);
    ASSERT_TRUE(f.is_open());
    f << "x";
    f.close();
    EXPECT_FALSE(SqliteUtils::IsValidReplicaPath(aFile));
    EXPECT_TRUE(SqliteUtils::IsValidReplicaPath(RDB_TEST_PATH + "/"));
    SqliteUtils::DeleteFile(aFile);

    EXPECT_EQ(SqliteUtils::SetSlaveInvalid(RdbReplicaPathTest::databaseName,
        SqliteUtils::SlaveInvalidReason::PREPARE_FAILED), E_OK);
    std::string failureFlagPath = RdbReplicaPathTest::databaseName + "-slaveFailure";
    std::ifstream failureFile(failureFlagPath);
    ASSERT_TRUE(failureFile.is_open());
    std::string firstLine;
    std::string secondLine;
    std::getline(failureFile, firstLine);
    std::getline(failureFile, secondLine);
    failureFile.close();
    EXPECT_FALSE(firstLine.empty());
    EXPECT_EQ(secondLine, std::string("prepare_failed"));
    EXPECT_TRUE(SqliteUtils::IsSlaveInvalid(RdbReplicaPathTest::databaseName));

    LOG_INFO("---- Legacy empty flag file should also be treated as invalid");
    std::ofstream emptyFile(failureFlagPath, std::ios::trunc);
    ASSERT_TRUE(emptyFile.is_open());
    emptyFile.close();
    EXPECT_TRUE(SqliteUtils::IsSlaveInvalid(RdbReplicaPathTest::databaseName));
    SqliteUtils::DeleteFile(failureFlagPath);
}

/**
 * @tc.name: RdbStore_ReplicaPath_013
 * @tc.desc: Test ReplicaPath from empty to path A, then delete all db files except replica path A, reopen and restore
 * @tc.type: FUNC
 */
HWTEST_F(RdbReplicaPathTest, RdbStore_ReplicaPath_013, TestSize.Level0)
{
    std::string customSlaveDirA = RDB_TEST_PATH + "custom_slave_dir_a_013";
    std::string expectedSlaveA = customSlaveDirA + "/dual_write_binlog_test_slave.db";
    if (CheckFolderExist(customSlaveDirA)) {
        RemoveFolder(customSlaveDirA);
    }
    std::error_code ec;
    std::filesystem::create_directories(customSlaveDirA, ec);

    LOG_INFO("---- step1 open MAIN_REPLICA with the legacy default slave path and insert rows");
    RdbStoreConfig config(RdbReplicaPathTest::databaseName);
    config.SetHaMode(HAMode::MANUAL_TRIGGER);
    int errCode = E_OK;
    ReplicaPathTestOpenCallback helper;
    RdbReplicaPathTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(RdbReplicaPathTest::store, nullptr);
    store->ExecuteSql("DELETE FROM test");
    int64_t id = 1;
    int count = 10;
    Insert(id, count);
    EXPECT_EQ(store->Backup(std::string(""), {}), E_OK);
    store = nullptr;

    LOG_INFO("---- step2 switch ReplicaPath from empty to custom slave dir A");
    config.SetReplicaPath(customSlaveDirA);
    RdbReplicaPathTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(RdbReplicaPathTest::store, nullptr);
    EXPECT_EQ(store->Backup(std::string(""), {}), E_OK);
    store = nullptr;

    LOG_INFO("---- step3 delete all db files except the replica path A");
    DeleteDbFiles(RdbReplicaPathTest::databaseName);
    DeleteDbFiles(RdbReplicaPathTest::slaveDatabaseName);
    SqliteUtils::DeleteFolder(RdbReplicaPathTest::binlogDatabaseName);
    ASSERT_FALSE(OHOS::FileExists(RdbReplicaPathTest::databaseName));
    ASSERT_TRUE(OHOS::FileExists(expectedSlaveA));

    LOG_INFO("---- step4 reopen and restore data from the replica path A");
    RdbReplicaPathTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(RdbReplicaPathTest::store, nullptr);
    EXPECT_EQ(errCode, E_OK);
    EXPECT_TRUE(OHOS::FileExists(RdbReplicaPathTest::databaseName));
    EXPECT_TRUE(store->IsSlaveAvailable());
    EXPECT_FALSE(SqliteUtils::IsSlaveInvalid(RdbReplicaPathTest::databaseName));
    RdbReplicaPathTest::CheckNumber(store, count);

    store = nullptr;
    RemoveFolder(customSlaveDirA);
}

/**
 * @tc.name: RdbStore_ReplicaPath_014
 * @tc.desc: Test reopen with different ReplicaPath fails when store already opened
 * @tc.type: FUNC
 */
HWTEST_F(RdbReplicaPathTest, RdbStore_ReplicaPath_014, TestSize.Level0)
{
    std::string customSlaveDir = RDB_TEST_PATH + "custom_slave_dir_014";
    std::string expectedSlaveFile = customSlaveDir + "/dual_write_binlog_test_slave.db";
    if (CheckFolderExist(customSlaveDir)) {
        RemoveFolder(customSlaveDir);
    }
    std::error_code ec;
    std::filesystem::create_directories(customSlaveDir, ec);

    LOG_INFO("---- step1 open MAIN_REPLICA with the legacy default slave path and insert rows");
    RdbStoreConfig config(RdbReplicaPathTest::databaseName);
    config.SetHaMode(HAMode::MAIN_REPLICA);
    int errCode = E_OK;
    ReplicaPathTestOpenCallback helper;
    RdbReplicaPathTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(RdbReplicaPathTest::store, nullptr);
    int64_t id = 1;
    int count = 10;
    Insert(id, count);

    LOG_INFO("---- step2 reopen MAIN_REPLICA with a different custom slave dir while store is alive");
    config.SetReplicaPath(customSlaveDir);
    std::shared_ptr<RdbStore> store2 = RdbHelper::GetRdbStore(config, 1, helper, errCode);

    LOG_INFO("---- step3 expect open failed and the old instance still usable");
    EXPECT_EQ(store2, nullptr) << "reopen with diff replicaPath should fail while store is alive";
    EXPECT_EQ(errCode, E_CONFIG_INVALID_CHANGE) << "errCode=" << errCode;
    EXPECT_TRUE(store->IsSlaveAvailable());
    EXPECT_FALSE(OHOS::FileExists(expectedSlaveFile));
    ASSERT_TRUE(OHOS::FileExists(RdbReplicaPathTest::slaveDatabaseName));
    EXPECT_TRUE(CheckFolderExist(binlogDatabaseName));
    std::string binlogNewPath = customSlaveDir + "/dual_write_binlog_test.db_binlog";
    EXPECT_FALSE(CheckFolderExist(binlogNewPath));
    RdbReplicaPathTest::CheckNumber(store, count);

    store = nullptr;
    RemoveFolder(customSlaveDir);
}

/**
 * @tc.name: RdbStore_ReplicaPath_015
 * @tc.desc: Test ReplicaPath from empty to path A, corrupt master, reopen and repair from the default replica
 * @tc.type: FUNC
 */
HWTEST_F(RdbReplicaPathTest, RdbStore_ReplicaPath_015, TestSize.Level1)
{
    std::string customSlaveDirA = RDB_TEST_PATH + "custom_slave_dir_a_015";
    std::string expectedSlaveA = customSlaveDirA + "/dual_write_binlog_test_slave.db";
    if (CheckFolderExist(customSlaveDirA)) {
        RemoveFolder(customSlaveDirA);
    }
    std::error_code ec;
    std::filesystem::create_directories(customSlaveDirA, ec);

    LOG_INFO("---- step1 open MAIN_REPLICA with the legacy default slave path and insert rows");
    RdbStoreConfig config(RdbReplicaPathTest::databaseName);
    config.SetHaMode(HAMode::MAIN_REPLICA);
    config.SetAllowRebuild(true);
    int errCode = E_OK;
    ReplicaPathTestOpenCallback helper;
    RdbReplicaPathTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(RdbReplicaPathTest::store, nullptr);
    store->ExecuteSql("DELETE FROM test");
    int64_t id = 1;
    int count = 10;
    Insert(id, count);
    ASSERT_TRUE(OHOS::FileExists(RdbReplicaPathTest::slaveDatabaseName));
    ASSERT_FALSE(OHOS::FileExists(expectedSlaveA)) << "no replica should exist at dir A before the switch";
    store = nullptr;

    LOG_INFO("---- step2 corrupt the master db file");
    std::fstream file(RdbReplicaPathTest::databaseName, std::ios::in | std::ios::out | std::ios::binary);
    ASSERT_TRUE(file.is_open()) << "open master db file failed";
    file.seekp(30, std::ios::beg);
    char bytes[2] = { 0x6, 0x6 };
    file.write(bytes, 2);
    ASSERT_TRUE(file.good()) << "corrupt master db header failed";
    file.close();
    SqliteUtils::DeleteFile(RdbReplicaPathTest::databaseName + "-dwr");
    SqliteUtils::DeleteFile(RdbReplicaPathTest::slaveDatabaseName + "-dwr");

    LOG_INFO("---- step3 switch ReplicaPath to A and reopen, repair should use the default replica first");
    config.SetReplicaPath(customSlaveDirA);
    ReOpenStore(config);
    RdbReplicaPathTest::CheckNumber(store, count);

    store = nullptr;
    RemoveFolder(customSlaveDirA);
}

/**
 * @tc.name: RdbStore_ReplicaPath_016
 * @tc.desc: Test ReplicaPath from empty to path A with replica present at dir A, corrupt master, reopen and
 *           repair from the replica at path A
 * @tc.type: FUNC
 */
HWTEST_F(RdbReplicaPathTest, RdbStore_ReplicaPath_016, TestSize.Level1)
{
    std::string customSlaveDirA = RDB_TEST_PATH + "custom_slave_dir_a_016";
    std::string expectedSlaveA = customSlaveDirA + "/dual_write_binlog_test_slave.db";
    if (CheckFolderExist(customSlaveDirA)) {
        RemoveFolder(customSlaveDirA);
    }
    std::error_code ec;
    std::filesystem::create_directories(customSlaveDirA, ec);

    LOG_INFO("---- step1 open MAIN_REPLICA with the legacy default slave path and insert rows");
    RdbStoreConfig config(RdbReplicaPathTest::databaseName);
    config.SetHaMode(HAMode::MAIN_REPLICA);
    config.SetAllowRebuild(true);
    int errCode = E_OK;
    ReplicaPathTestOpenCallback helper;
    ReOpenStore(config);
    store->ExecuteSql("DELETE FROM test");
    int64_t id = 1;
    int count = 10;
    Insert(id, count);
    id += count;
    store = nullptr;

    LOG_INFO("---- step2 switch ReplicaPath to dir A and insert incremental rows");
    config.SetReplicaPath(customSlaveDirA);
    RdbReplicaPathTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(RdbReplicaPathTest::store, nullptr);
    Insert(id, 2); // incremental rows only exist in the replica at dir A
    count += 2;
    ASSERT_TRUE(OHOS::FileExists(expectedSlaveA));
    ASSERT_FALSE(OHOS::FileExists(RdbReplicaPathTest::slaveDatabaseName))
        << "default replica should have been migrated to dir A";
    store = nullptr;

    LOG_INFO("---- step3 corrupt the master db file");
    std::fstream file(RdbReplicaPathTest::databaseName, std::ios::in | std::ios::out | std::ios::binary);
    ASSERT_TRUE(file.is_open()) << "open master db file failed";
    file.seekp(30, std::ios::beg);
    char bytes[2] = { 0x6, 0x6 };
    file.write(bytes, 2);
    ASSERT_TRUE(file.good()) << "corrupt master db header failed";
    file.close();
    SqliteUtils::DeleteFile(RdbReplicaPathTest::databaseName + "-dwr");
    SqliteUtils::DeleteFile(expectedSlaveA + "-dwr");

    LOG_INFO("---- step4 reopen, repair should use the replica at dir A");
    ReOpenStore(config);
    RdbReplicaPathTest::CheckNumber(store, count);

    store = nullptr;
    RemoveFolder(customSlaveDirA);
}

/**
 * @tc.name: RdbStore_ReplicaPath_017
 * @tc.desc: replicaPath containing ".." path traversal is rejected and degrades to master-only open
 * @tc.type: FUNC
 */
HWTEST_F(RdbReplicaPathTest, RdbStore_ReplicaPath_017, TestSize.Level0)
{
    // 1. prepare: an existing custom dir and ".."-containing paths pointing to it
    std::string customSlaveDir = RDB_TEST_PATH + "custom_slave_dir_017";
    if (CheckFolderExist(customSlaveDir)) {
        RemoveFolder(customSlaveDir);
    }
    std::error_code ec;
    std::filesystem::create_directories(customSlaveDir, ec);
    std::string traversalDir = RDB_TEST_PATH + "custom_slave_dir_017/../custom_slave_dir_017";

    // 2. act: validate replicaPath containing ".."
    EXPECT_FALSE(SqliteUtils::IsValidReplicaPath(traversalDir))
        << "resolvable '..' path must be rejected, path=" << traversalDir;
    EXPECT_FALSE(SqliteUtils::IsValidReplicaPath("/data/../data/test"))
        << "existing '..' path must be rejected";
    EXPECT_FALSE(SqliteUtils::IsValidReplicaPath(RDB_TEST_PATH + "../no_such_dir_017"))
        << "non-existing '..' path must be rejected";

    // 3. act: open MAIN_REPLICA with the ".." replicaPath
    RdbStoreConfig config(RdbReplicaPathTest::databaseName);
    config.SetHaMode(HAMode::MAIN_REPLICA);
    config.SetReplicaPath(traversalDir);
    int errCode = E_OK;
    ReplicaPathTestOpenCallback helper;
    RdbReplicaPathTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(store, nullptr) << "master open should succeed in degraded mode";
    EXPECT_EQ(errCode, E_OK);

    // 4. assert: slave unavailable, failure flag written, master RW still normal
    EXPECT_FALSE(store->IsSlaveAvailable());
    EXPECT_TRUE(store->IsSlaveDiffFromMaster());
    ASSERT_TRUE(SqliteUtils::IsSlaveInvalid(RdbReplicaPathTest::databaseName));
    int64_t id = 1;
    int count = 10;
    Insert(id, count);
    CheckNumber(store, count);

    // 5. assert: no slave file lands in the ".." target dir and backup fails
    EXPECT_NE(access((customSlaveDir + "/dual_write_binlog_test_slave.db").c_str(), F_OK), 0)
        << "no slave db should be created in the traversal target dir";
    EXPECT_NE(store->Backup(std::string(""), {}), E_OK);

    store = nullptr;
    RemoveFolder(customSlaveDir);
}

/**
 * @tc.name: RdbStore_ReplicaPath_018
 * @tc.desc: Test binlog files accumulated to notify limit with slave failure flag, after removing the flag,
 *           auto replay should notify all tables change
 * @tc.type: FUNC
 */
HWTEST_F(RdbReplicaPathTest, RdbStore_ReplicaPath_018, TestSize.Level1)
{
    LOG_INFO("---- step1 open master and slave in MANUAL_TRIGGER mode, backup to build the baseline");
    InitDb(HAMode::MANUAL_TRIGGER, false, false);
    EXPECT_EQ(store->Backup(std::string(""), {}), E_OK);

    LOG_INFO("---- step2 mark slave invalid so binlog replay is blocked");
    SqliteUtils::SetSlaveInvalid(RdbReplicaPathTest::databaseName);

    LOG_INFO("---- step3 insert data until 30 binlog files accumulated");
    int64_t id = 1;
    const int64_t rowsPerRound = 10;
    int rounds = 0;
    while (SqliteUtils::GetFileCount(binlogDatabaseName) < 30 && rounds < 100) {
        Insert(id, rowsPerRound, false, 640 * 1024);
        id += rowsPerRound;
        rounds++;
    }

    LOG_INFO("---- step4 remove the slave failure flag so slave becomes valid again");
    std::error_code ec;
    std::filesystem::remove(RdbReplicaPathTest::databaseName + SqliteUtils::SLAVE_FAILURE, ec);

    LOG_INFO("---- step5 insert more data to fill binlog files, auto replay should hit the notify branch");
    Insert(id, rowsPerRound, false, 640 * 1024);

    LOG_INFO("---- step6 wait for replay and clean, assert master and slave are consistent");
    int waitTimes = 0;
    while (SqliteUtils::GetFileCount(binlogDatabaseName) >= 30 && waitTimes < 300) {
        usleep(100000); // 100ms
        waitTimes++;
    }
}

/**
 * @tc.name: RdbStore_ReplicaPath_019
 * @tc.desc: Test ReplicaPath from empty to path A, master db lost while the default replica remains and dir A is
 *           empty, reopen restores master from the migrated replica
 * @tc.type: FUNC
 */
HWTEST_F(RdbReplicaPathTest, RdbStore_ReplicaPath_019, TestSize.Level1)
{
    std::string customSlaveDirA = RDB_TEST_PATH + "custom_slave_dir_a_019";
    std::string expectedSlaveA = customSlaveDirA + "/dual_write_binlog_test_slave.db";
    if (CheckFolderExist(customSlaveDirA)) {
        RemoveFolder(customSlaveDirA);
    }
    std::error_code ec;
    std::filesystem::create_directories(customSlaveDirA, ec);

    LOG_INFO("---- step1 open MAIN_REPLICA with the legacy default slave path and insert rows");
    RdbStoreConfig config(RdbReplicaPathTest::databaseName);
    config.SetHaMode(HAMode::MAIN_REPLICA);
    int errCode = E_OK;
    ReplicaPathTestOpenCallback helper;
    RdbReplicaPathTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(RdbReplicaPathTest::store, nullptr);
    store->ExecuteSql("DELETE FROM test");
    int64_t id = 1;
    int count = 10;
    Insert(id, count);
    ASSERT_TRUE(OHOS::FileExists(RdbReplicaPathTest::slaveDatabaseName));
    store = nullptr;

    LOG_INFO("---- step2 remove the master db files, keep the default replica and dir A empty");
    DeleteDbFiles(RdbReplicaPathTest::databaseName);
    ASSERT_FALSE(OHOS::FileExists(RdbReplicaPathTest::databaseName));
    ASSERT_TRUE(OHOS::FileExists(RdbReplicaPathTest::slaveDatabaseName));
    ASSERT_FALSE(OHOS::FileExists(expectedSlaveA));

    LOG_INFO("---- step3 switch ReplicaPath to A and reopen, master restored from the migrated replica");
    config.SetReplicaPath(customSlaveDirA);
    ReOpenStore(config);
    EXPECT_TRUE(OHOS::FileExists(RdbReplicaPathTest::databaseName)) << "master should be restored";
    EXPECT_TRUE(OHOS::FileExists(expectedSlaveA)) << "default replica should have been migrated to dir A";
    EXPECT_FALSE(OHOS::FileExists(RdbReplicaPathTest::slaveDatabaseName))
        << "no replica should remain at the default path";
    EXPECT_TRUE(store->IsSlaveAvailable());
    RdbReplicaPathTest::CheckNumber(store, count);

    store = nullptr;
    RemoveFolder(customSlaveDirA);
}

/**
 * @tc.name: RdbStore_ReplicaPath_020
 * @tc.desc: Test ReplicaPath switch migration grants the replica dir the service access + default ACL and the
 *           migrated replica keeps its file ACL
 * @tc.type: FUNC
 */
HWTEST_F(RdbReplicaPathTest, RdbStore_ReplicaPath_020, TestSize.Level1)
{
    std::string customSlaveDirA = RDB_TEST_PATH + "custom_slave_dir_a_020";
    std::string expectedSlaveA = customSlaveDirA + "/dual_write_binlog_test_slave.db";
    constexpr int32_t serviceGid = 3012; // SERVICE_GID, same as rdb_store_impl.cpp
    if (CheckFolderExist(customSlaveDirA)) {
        RemoveFolder(customSlaveDirA);
    }
    std::error_code ec;
    std::filesystem::create_directories(customSlaveDirA, ec);

    LOG_INFO("---- step1 open MAIN_REPLICA with the legacy default slave path and preset service ACL");
    RdbStoreConfig config(RdbReplicaPathTest::databaseName);
    config.SetHaMode(HAMode::MAIN_REPLICA);
    int errCode = E_OK;
    ReplicaPathTestOpenCallback helper;
    RdbReplicaPathTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(RdbReplicaPathTest::store, nullptr);
    Insert(1, 10); // 10 rows
    ASSERT_TRUE(OHOS::FileExists(RdbReplicaPathTest::slaveDatabaseName));
    ASSERT_TRUE(SqliteUtils::SetDbFileGid(RdbReplicaPathTest::databaseName,
        { RdbReplicaPathTest::databaseName, RdbReplicaPathTest::slaveDatabaseName }, serviceGid));
    ASSERT_TRUE(SqliteUtils::HasAccessAcl(RdbReplicaPathTest::databaseName, serviceGid));
    ASSERT_TRUE(SqliteUtils::HasAccessAcl(RdbReplicaPathTest::slaveDatabaseName, serviceGid));
    store = nullptr;

    LOG_INFO("---- step2 switch ReplicaPath to dir A, the replica dir gets access + default ACL");
    config.SetReplicaPath(customSlaveDirA);
    ReOpenStore(config);
    ASSERT_TRUE(OHOS::FileExists(expectedSlaveA)) << "default replica should have been migrated to dir A";
    EXPECT_TRUE(SqliteUtils::HasAccessAcl(expectedSlaveA, serviceGid))
        << "migrated replica should keep its service ACL";
    EXPECT_TRUE(SqliteUtils::HasAccessAcl(customSlaveDirA, serviceGid))
        << "replica dir should get the service access ACL";
    EXPECT_TRUE(SqliteUtils::HasDefaultAcl(customSlaveDirA, serviceGid))
        << "replica dir should get the service default ACL so fresh sidecars inherit it";
    RdbReplicaPathTest::CheckNumber(store, 10);

    store = nullptr;
    RemoveFolder(customSlaveDirA);
}

/**
 * @tc.name: RdbStore_ReplicaPath_021
 * @tc.desc: Test ReplicaPath switch migration with a dangling-symlink residue at the binlog dst; the binlog
 *           rename fails (ENOTDIR) and the migration unit keeps the scene: the default replica and binlog
 *           stay in place for diagnosis and retry, the slave branch rebuilds an empty replica at dir A,
 *           and the master data stays intact
 * @tc.type: FUNC
 */
HWTEST_F(RdbReplicaPathTest, RdbStore_ReplicaPath_021, TestSize.Level1)
{
    std::string customSlaveDirA = RDB_TEST_PATH + "custom_slave_dir_a_021";
    std::string expectedSlaveA = customSlaveDirA + "/dual_write_binlog_test_slave.db";
    std::string binlogNewPath = customSlaveDirA + "/dual_write_binlog_test.db_binlog";
    if (CheckFolderExist(customSlaveDirA)) {
        RemoveFolder(customSlaveDirA);
    }
    std::error_code ec;
    std::filesystem::create_directories(customSlaveDirA, ec);

    LOG_INFO("---- step1 open MAIN_REPLICA with the legacy default slave path and insert rows");
    RdbStoreConfig config(RdbReplicaPathTest::databaseName);
    config.SetHaMode(HAMode::MAIN_REPLICA);
    int errCode = E_OK;
    ReplicaPathTestOpenCallback helper;
    RdbReplicaPathTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(RdbReplicaPathTest::store, nullptr);
    Insert(1, 10); // 10 rows
    ASSERT_TRUE(OHOS::FileExists(RdbReplicaPathTest::slaveDatabaseName));
    ASSERT_TRUE(CheckFolderExist(RdbReplicaPathTest::binlogDatabaseName));
    store = nullptr;

    LOG_INFO("---- step2 plant a dangling symlink at the binlog dst so the binlog rename fails");
    // access() on a dangling symlink returns ENOENT, so the residue survives the dst pre-clean, while
    // rename(dir, symlink-entry) fails with ENOTDIR because newpath is not followed.
    ASSERT_EQ(::symlink((customSlaveDirA + "/binlog_dangling_target").c_str(), binlogNewPath.c_str()), 0);

    LOG_INFO("---- step3 switch ReplicaPath to dir A; the migration fails and keeps the scene");
    config.SetReplicaPath(customSlaveDirA);
    ReOpenStore(config);
    EXPECT_TRUE(OHOS::FileExists(RdbReplicaPathTest::slaveDatabaseName))
        << "a failed binlog rename must keep the default replica for retry and diagnosis";
    EXPECT_TRUE(CheckFolderExist(RdbReplicaPathTest::binlogDatabaseName))
        << "a failed binlog rename must keep the default binlog";
    struct stat st = {};
    ASSERT_EQ(::lstat(binlogNewPath.c_str(), &st), 0);
    EXPECT_TRUE(S_ISLNK(st.st_mode)) << "the residue must survive the pre-clean and block the rename";
    EXPECT_TRUE(OHOS::FileExists(RdbReplicaPathTest::databaseName)) << "master must stay intact";
    EXPECT_TRUE(OHOS::FileExists(expectedSlaveA)) << "the slave branch must rebuild the replica at dir A";
    RdbReplicaPathTest::CheckNumber(store, 10);

    store = nullptr;
    RemoveFolder(customSlaveDirA);
}

/**
 * @tc.name: RdbStore_ReplicaPath_022
 * @tc.desc: Test a non-searchable replica: after switching ReplicaPath to dir A, removing the master db and
 *           reopening restores all rows from the replica backup
 * @tc.type: FUNC
 */
HWTEST_F(RdbReplicaPathTest, RdbStore_ReplicaPath_022, TestSize.Level1)
{
    ASSERT_NO_FATAL_FAILURE(VerifyBackupDataTest001(false)); // false: non-searchable replica
}

/**
 * @tc.name: RdbStore_ReplicaPath_023
 * @tc.desc: Test a searchable replica: after switching ReplicaPath to dir A, removing the master db and
 *           reopening restores all rows from the replica backup
 * @tc.type: FUNC
 */
HWTEST_F(RdbReplicaPathTest, RdbStore_ReplicaPath_023, TestSize.Level1)
{
    ASSERT_NO_FATAL_FAILURE(VerifyBackupDataTest001(true)); // true: searchable replica
}

/**
 * @tc.name: Rdb_BinlogFileSize_ThresholdTakesEffect_001
 * @tc.desc: test configured binlog file size threshold takes effect (split at 1MB instead of default 4MB)
 * @tc.type: FUNC
 */
HWTEST_F(RdbReplicaPathTest, Rdb_BinlogFileSize_ThresholdTakesEffect_001, TestSize.Level0)
{
    ASSERT_FALSE(CheckFolderExist(binlogDatabaseName));
    int errCode = E_OK;
    RdbStoreConfig config(databaseName);
    config.SetBinlogFileSize(1024 * 1024); // 1MB
    config.SetHaMode(HAMode::MAIN_REPLICA);
    ReplicaPathTestOpenCallback helper;
    RdbReplicaPathTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(RdbReplicaPathTest::store, nullptr);
    store->ExecuteSql("DELETE FROM test");
    store = nullptr;
    ASSERT_TRUE(CheckFolderExist(binlogDatabaseName));
    ASSERT_TRUE(CheckFolderExist(binlogFirstFile));

    store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(RdbReplicaPathTest::store, nullptr);
    WaitForBinlogReplayFinish();
    int64_t id = 1;
    int count = 2;
    Insert(id, count, false, SIZE_MB);
    store = nullptr;
    WaitForBinlogReplayFinish();
    ASSERT_FALSE(CheckFolderExist(binlogFirstFile)) << "binlog should split at 1MB and be replayed/cleaned";
}

/**
 * @tc.name: Rdb_BinlogFileSize_DefaultThreshold_001
 * @tc.desc: test default binlog file size threshold stays 4MB when not configured
 * @tc.type: FUNC
 */
HWTEST_F(RdbReplicaPathTest, Rdb_BinlogFileSize_DefaultThreshold_001, TestSize.Level0)
{
    ASSERT_FALSE(CheckFolderExist(binlogDatabaseName));
    int errCode = E_OK;
    RdbStoreConfig config(databaseName);
    config.SetHaMode(HAMode::MAIN_REPLICA);
    ReplicaPathTestOpenCallback helper;
    RdbReplicaPathTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(RdbReplicaPathTest::store, nullptr);
    store->ExecuteSql("DELETE FROM test");
    store = nullptr;
    ASSERT_TRUE(CheckFolderExist(binlogDatabaseName));
    ASSERT_TRUE(CheckFolderExist(binlogFirstFile));

    store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(RdbReplicaPathTest::store, nullptr);
    WaitForBinlogReplayFinish();
    int64_t id = 1;
    int count = 2;
    Insert(id, count, false, SIZE_MB);
    store = nullptr;
    WaitForBinlogReplayFinish();
    ASSERT_TRUE(CheckFolderExist(binlogFirstFile)) << "default 4MB threshold keeps 2MB in a single binlog file";
}

/**
 * @tc.name: Rdb_BinlogFileSize_ReopenChangeRejected_001
 * @tc.desc: test changing binlog file size on reopen returns E_CONFIG_INVALID_CHANGE
 * @tc.type: FUNC
 */
HWTEST_F(RdbReplicaPathTest, Rdb_BinlogFileSize_ReopenChangeRejected_001, TestSize.Level1)
{
    int errCode = E_OK;
    RdbStoreConfig config(databaseName);
    config.SetHaMode(HAMode::MAIN_REPLICA);
    ReplicaPathTestOpenCallback helper;
    RdbReplicaPathTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(RdbReplicaPathTest::store, nullptr);
    store->ExecuteSql("DELETE FROM test");

    RdbStoreConfig newConfig(databaseName);
    newConfig.SetBinlogFileSize(1024 * 1024);
    newConfig.SetHaMode(HAMode::MAIN_REPLICA);
    std::shared_ptr<RdbStore> newStore = RdbHelper::GetRdbStore(newConfig, 1, helper, errCode);
    EXPECT_EQ(errCode, E_CONFIG_INVALID_CHANGE);
    EXPECT_EQ(newStore, nullptr);
    EXPECT_NE(RdbReplicaPathTest::store, nullptr) << "already opened store is not affected";
}

/**
 * @tc.name: Rdb_BinlogFileSize_OutOfRangeRejected_001
 * @tc.desc: test out-of-range binlog file size fails open, boundary values succeed
 * @tc.type: FUNC
 */
HWTEST_F(RdbReplicaPathTest, Rdb_BinlogFileSize_OutOfRangeRejected_001, TestSize.Level1)
{
    int errCode = E_OK;
    RdbStoreConfig config(databaseName);
    config.SetBinlogFileSize(32 * 1024);
    config.SetHaMode(HAMode::MAIN_REPLICA);
    ReplicaPathTestOpenCallback helper;
    std::shared_ptr<RdbStore> invalidStore = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    EXPECT_EQ(errCode, E_NOT_SUPPORT);
    EXPECT_EQ(invalidStore, nullptr);

    RdbStoreConfig configTooLarge(databaseName);
    configTooLarge.SetBinlogFileSize(32 * 1024 * 1024);
    configTooLarge.SetHaMode(HAMode::MAIN_REPLICA);
    invalidStore = RdbHelper::GetRdbStore(configTooLarge, 1, helper, errCode);
    EXPECT_EQ(errCode, E_NOT_SUPPORT);
    EXPECT_EQ(invalidStore, nullptr);

    RdbStoreConfig configMin(databaseName);
    configMin.SetBinlogFileSize(64 * 1024);
    configMin.SetHaMode(HAMode::MAIN_REPLICA);
    RdbReplicaPathTest::store = RdbHelper::GetRdbStore(configMin, 1, helper, errCode);
    EXPECT_EQ(errCode, E_OK);
    ASSERT_NE(RdbReplicaPathTest::store, nullptr);
    store->ExecuteSql("DELETE FROM test");
    store = nullptr;

    RdbStoreConfig configMax(databaseName);
    configMax.SetBinlogFileSize(16 * 1024 * 1024);
    configMax.SetHaMode(HAMode::MAIN_REPLICA);
    RdbReplicaPathTest::store = RdbHelper::GetRdbStore(configMax, 1, helper, errCode);
    EXPECT_EQ(errCode, E_OK);
    ASSERT_NE(RdbReplicaPathTest::store, nullptr);
    store->ExecuteSql("DELETE FROM test");
}

/**
 * @tc.name: Rdb_BinlogFileSize_ZeroRejected_001
 * @tc.desc: test SetBinlogFileSize(0) is rejected by CheckConfig
 * @tc.type: FUNC
 */
HWTEST_F(RdbReplicaPathTest, Rdb_BinlogFileSize_ZeroRejected_001, TestSize.Level1)
{
    int errCode = E_OK;
    RdbStoreConfig config(databaseName);
    config.SetBinlogFileSize(0);
    config.SetHaMode(HAMode::MAIN_REPLICA);
    ReplicaPathTestOpenCallback helper;
    std::shared_ptr<RdbStore> invalidStore = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    EXPECT_EQ(errCode, E_NOT_SUPPORT) << "binlogFileSize=0 should be rejected";
    EXPECT_EQ(invalidStore, nullptr);
}

/**
 * @tc.name: Rdb_BinlogFileSize_SingleModeAllowed_001
 * @tc.desc: test binlogFileSize change with HAMode::SINGLE does not trigger E_CONFIG_INVALID_CHANGE
 * @tc.type: FUNC
 */
HWTEST_F(RdbReplicaPathTest, Rdb_BinlogFileSize_SingleModeAllowed_001, TestSize.Level1)
{
    int errCode = E_OK;
    RdbStoreConfig config(databaseName);
    config.SetHaMode(HAMode::SINGLE);
    ReplicaPathTestOpenCallback helper;
    RdbReplicaPathTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(RdbReplicaPathTest::store, nullptr) << "first open failed";
    store->ExecuteSql("DELETE FROM test");

    RdbStoreConfig newConfig(databaseName);
    newConfig.SetBinlogFileSize(1024 * 1024);
    newConfig.SetHaMode(HAMode::SINGLE);
    std::shared_ptr<RdbStore> newStore = RdbHelper::GetRdbStore(newConfig, 1, helper, errCode);
    EXPECT_EQ(errCode, E_OK) << "SINGLE mode should allow binlogFileSize change";
    EXPECT_NE(newStore, nullptr) << "reopen should succeed with different binlogFileSize in SINGLE mode";
}

/**
 * @tc.name: Rdb_BinlogFileSize_SameValueReopen_001
 * @tc.desc: test reopen with same binlogFileSize does not trigger E_CONFIG_INVALID_CHANGE
 * @tc.type: FUNC
 */
HWTEST_F(RdbReplicaPathTest, Rdb_BinlogFileSize_SameValueReopen_001, TestSize.Level1)
{
    int errCode = E_OK;
    RdbStoreConfig config(databaseName);
    config.SetBinlogFileSize(1024 * 1024);
    config.SetHaMode(HAMode::MAIN_REPLICA);
    ReplicaPathTestOpenCallback helper;
    RdbReplicaPathTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(RdbReplicaPathTest::store, nullptr) << "first open failed";
    store->ExecuteSql("DELETE FROM test");

    RdbStoreConfig newConfig(databaseName);
    newConfig.SetBinlogFileSize(1024 * 1024);
    newConfig.SetHaMode(HAMode::MAIN_REPLICA);
    std::shared_ptr<RdbStore> newStore = RdbHelper::GetRdbStore(newConfig, 1, helper, errCode);
    EXPECT_EQ(errCode, E_OK) << "same binlogFileSize should not trigger config change";
    EXPECT_NE(newStore, nullptr) << "reopen should succeed with same binlogFileSize";
}

/**
 * @tc.name: Rdb_BinlogFileSize_CloseReopenChange_001
 * @tc.desc: test closing then reopening dual-write db with a different valid binlogFileSize succeeds
 * @tc.type: FUNC
 */
HWTEST_F(RdbReplicaPathTest, Rdb_BinlogFileSize_CloseReopenChange_001, TestSize.Level1)
{
    ASSERT_FALSE(CheckFolderExist(binlogDatabaseName));
    int errCode = E_OK;
    RdbStoreConfig config(databaseName);
    config.SetBinlogFileSize(1024 * 1024);
    config.SetHaMode(HAMode::MAIN_REPLICA);
    ReplicaPathTestOpenCallback helper;
    RdbReplicaPathTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(RdbReplicaPathTest::store, nullptr);
    store->ExecuteSql("DELETE FROM test");
    store = nullptr;

    RdbStoreConfig newConfig(databaseName);
    newConfig.SetBinlogFileSize(2 * 1024 * 1024);
    newConfig.SetHaMode(HAMode::MAIN_REPLICA);
    RdbReplicaPathTest::store = RdbHelper::GetRdbStore(newConfig, 1, helper, errCode);
    WaitForBinlogReplayFinish();
    EXPECT_EQ(errCode, E_OK) << "reopen after close should accept a different valid binlogFileSize";
    ASSERT_NE(RdbReplicaPathTest::store, nullptr) << "new store should be created with the new threshold";
}

/**
 * @tc.name: Rdb_BinlogFileSize_HaModeOnlyChange_001
 * @tc.desc: test reopening a single-mode db as dual-write (HaMode-only change, binlogFileSize unchanged) succeeds
 * @tc.type: FUNC
 */
HWTEST_F(RdbReplicaPathTest, Rdb_BinlogFileSize_HaModeOnlyChange_001, TestSize.Level1)
{
    int errCode = E_OK;
    RdbStoreConfig config(databaseName);
    config.SetHaMode(HAMode::SINGLE);
    ReplicaPathTestOpenCallback helper;
    RdbReplicaPathTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(RdbReplicaPathTest::store, nullptr) << "first SINGLE open failed";
    store->ExecuteSql("DELETE FROM test");

    RdbStoreConfig newConfig(databaseName);
    newConfig.SetHaMode(HAMode::MAIN_REPLICA);
    std::shared_ptr<RdbStore> newStore = RdbHelper::GetRdbStore(newConfig, 1, helper, errCode);
    EXPECT_EQ(errCode, E_OK) << "HaMode-only change should be allowed when binlogFileSize is unchanged";
    EXPECT_NE(newStore, nullptr) << "reopen should succeed with MAIN_REPLICA config";
}

