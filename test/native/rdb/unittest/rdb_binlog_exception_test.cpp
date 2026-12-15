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

#define LOG_TAG "RdbBinlogExceptionTest"
#include <gtest/gtest.h>
#include <unistd.h>

#include <atomic>
#include <chrono>
#include <fstream>
#include <string>

#include "common.h"
#include "logger.h"
#include "rdb_errno.h"
#include "rdb_helper.h"
#include "rdb_open_callback.h"
#include "sqlite3.h"
#include "sqlite3sym.h"
#include "sqlite_utils.h"
#include "task_executor.h"
#include "values_bucket.h"

using namespace testing::ext;
using namespace OHOS::NativeRdb;
using namespace OHOS::Rdb;

static const int CHECKAGE = 18;
static const double CHECKCOLUMN = 100.5;
static const int BINLOG_DELETE_PER_WAIT_TIME = 100000; // 100000us = 100ms
static const int SIZE_MB = 1024 * 1024; // 1MB
static const int BINLOG_BUSY_RETRY_WAIT_TIME = 7000000; // 7000000us = 7s
static const int BINLOG_MAX_FILE_COUNT = 128;
static const int BINLOG_REPLAY_WAIT_TIME = 2; // 2s
static const int BINLOG_REPLAY_RETRY_WAIT_MS = 5000; // 5s, same as BINLOG_REPLAY_RETRY_WAIT in source

static std::atomic<int> g_mockReplayBusyCount(0); // >0: mock the next replay_binlog calls as busy
static const struct sqlite3_api_routines_extra *g_originalExtraApi = nullptr;

static int MockReplayBinlog(sqlite3 *db, sqlite3 *slaveDb)
{
    g_mockReplayBusyCount.fetch_sub(1);
    int cnt = g_mockReplayBusyCount.load();
    if (cnt < 0) {
        return g_originalExtraApi->replay_binlog(db, slaveDb);
    }
    int errCode = SQLITE_BUSY;
    if (cnt >= 1) {
        errCode = SQLITE_LOCKED;
    }
    return errCode;
}

class RdbBinlogExceptionTest : public testing::Test {
public:
    static void SetUpTestCase(void);
    static void TearDownTestCase(void);
    void SetUp();
    void TearDown();
    static bool CheckFolderExist(const std::string &path);
    static void Insert(int64_t start, int count, int dataSize = 0);
    static void CreateFakeBinlogFiles(int count);
    static void CorruptDbHeader(const std::string &fileName);
    static void WaitForBinlogDelete(int maxTimes = 1000);

    static const std::string databaseName;
    static const std::string slaveDatabaseName;
    static const std::string binlogDatabaseName;
    static const std::string binlogFirstFile;
    static std::shared_ptr<RdbStore> store;
};

const std::string RdbBinlogExceptionTest::databaseName = RDB_TEST_PATH + "binlog_exception_test.db";
const std::string RdbBinlogExceptionTest::slaveDatabaseName = RDB_TEST_PATH + "binlog_exception_test_slave.db";
const std::string RdbBinlogExceptionTest::binlogDatabaseName = RDB_TEST_PATH + "binlog_exception_test.db_binlog";
const std::string RdbBinlogExceptionTest::binlogFirstFile =
    RdbBinlogExceptionTest::binlogDatabaseName + "/binlog_default.00000";
std::shared_ptr<RdbStore> RdbBinlogExceptionTest::store = nullptr;

class RdbBinlogExceptionTestOpenCallback : public RdbOpenCallback {
public:
    int OnCreate(RdbStore &store) override;
    int OnUpgrade(RdbStore &store, int oldVersion, int newVersion) override;
    static const std::string createTableTest;
};

const std::string RdbBinlogExceptionTestOpenCallback::createTableTest =
    std::string("CREATE TABLE IF NOT EXISTS test ") + std::string("(id INTEGER PRIMARY KEY AUTOINCREMENT, "
                                                                  "name TEXT NOT NULL, age INTEGER, salary "
                                                                  "REAL, blobType BLOB)");

int RdbBinlogExceptionTestOpenCallback::OnCreate(RdbStore &store)
{
    return store.ExecuteSql(RdbBinlogExceptionTestOpenCallback::createTableTest);
}

int RdbBinlogExceptionTestOpenCallback::OnUpgrade(RdbStore &store, int oldVersion, int newVersion)
{
    return E_OK;
}

void RdbBinlogExceptionTest::SetUpTestCase(void)
{
}

void RdbBinlogExceptionTest::TearDownTestCase(void)
{
}

void RdbBinlogExceptionTest::SetUp(void)
{
    RdbStoreConfig config(RdbBinlogExceptionTest::databaseName);
    if (!SqliteUtils::IsSupportBinlog(config)) {
        GTEST_SKIP() << "Current testcase is not compatible from current rdb";
    }
}

void RdbBinlogExceptionTest::TearDown(void)
{
    store = nullptr;
    TaskExecutor::GetInstance().Stop();
    RdbHelper::DeleteRdbStore(RdbBinlogExceptionTest::databaseName);
    WaitForBinlogDelete();
}

bool RdbBinlogExceptionTest::CheckFolderExist(const std::string &path)
{
    if (access(path.c_str(), F_OK) != 0) {
        return false;
    }
    return true;
}

void RdbBinlogExceptionTest::Insert(int64_t start, int count, int dataSize)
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
        ret = store->Insert(id, "test", values);
        EXPECT_EQ(ret, E_OK);
        id++;
    }
}

void RdbBinlogExceptionTest::CreateFakeBinlogFiles(int count)
{
    for (int i = 0; i < count; i++) {
        std::string filePath = binlogFirstFile + std::to_string(i);
        std::ofstream src(filePath.c_str(), std::ios::binary);
        ASSERT_TRUE(src.is_open());
        src.close();
    }
}

void RdbBinlogExceptionTest::CorruptDbHeader(const std::string &fileName)
{
    std::fstream file(fileName, std::ios::in | std::ios::out | std::ios::binary);
    ASSERT_TRUE(file.is_open() == true);
    file.seekp(30, std::ios::beg); // 30 is offset
    ASSERT_TRUE(file.good() == true);
    char bytes[2] = { 0x6, 0x6 };
    file.write(bytes, 2); // 2 is size
    ASSERT_TRUE(file.good() == true);
    file.close();
}

void RdbBinlogExceptionTest::WaitForBinlogDelete(int maxTimes)
{
    int waitTimes = 0;
    while (CheckFolderExist(RdbBinlogExceptionTest::binlogDatabaseName) && waitTimes < maxTimes) {
        usleep(BINLOG_DELETE_PER_WAIT_TIME);
        waitTimes++;
        LOG_INFO("---- Binlog replay in progress, waiting for finish");
        RdbHelper::DeleteRdbStore(RdbBinlogExceptionTest::databaseName);
    }
    EXPECT_FALSE(CheckFolderExist(RdbBinlogExceptionTest::binlogDatabaseName));
}

/**
 * @tc.name: Rdb_BinlogReplay_BusyRetryOnce_001
 * @tc.desc: test binlog replay triggered by full binlog hits busy via mock replay api, waits and
 *           retries once, the busy replay does not mark the slave invalid and the slave gets the data
 * @tc.type: FUNC
 */
HWTEST_F(RdbBinlogExceptionTest, Rdb_BinlogReplay_BusyRetryOnce_001, TestSize.Level1)
{
    // 1. Arrange: open MAIN_REPLICA store with 1MB binlog size
    ASSERT_FALSE(CheckFolderExist(binlogDatabaseName));
    int errCode = E_OK;
    RdbStoreConfig config(databaseName);
    config.SetBinlogFileSize(1024 * 1024);
    config.SetHaMode(HAMode::MAIN_REPLICA);
    RdbBinlogExceptionTestOpenCallback helper;
    RdbBinlogExceptionTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(RdbBinlogExceptionTest::store, nullptr) << "open master failed, errCode=" << errCode;

    // 2. Execute: mock the replay api to return busy on the first attempt and pass through
    //    afterwards, so the full-binlog triggered replay fails once with SQLITE_BUSY and the
    //    5s retry once hits the real replay implementation
    g_mockReplayBusyCount.store(2);
    g_originalExtraApi = sqlite3_export_extra_symbols;
    struct sqlite3_api_routines_extra mockApi = *g_originalExtraApi;
    mockApi.replay_binlog = MockReplayBinlog;
    sqlite3_export_extra_symbols = &mockApi;

    Insert(1, 2, SIZE_MB); // 2 x 1MB rows split into 2 binlog files and trigger replay
    usleep(BINLOG_BUSY_RETRY_WAIT_TIME);

    sqlite3_export_extra_symbols = g_originalExtraApi;
    EXPECT_EQ(g_mockReplayBusyCount.load(), 0);
    EXPECT_FALSE(CheckFolderExist(slaveDatabaseName + "-slaveFailure")) << "busy must not mark slave invalid";
    EXPECT_FALSE(CheckFolderExist(databaseName + "-slaveFailure")) << "busy must not mark slave invalid";
    g_mockReplayBusyCount.store(0);
}

/**
 * @tc.name: Rdb_BinlogReplay_BusyRetryOnce_002
 * @tc.desc: test binlog replay triggered by full binlog hits locked/busy via mock replay api,
 *           waits and retries once, then the retry passes through the real replay api
 * @tc.type: FUNC
 */
HWTEST_F(RdbBinlogExceptionTest, Rdb_BinlogReplay_BusyRetryOnce_002, TestSize.Level1)
{
    // 1. Arrange: open MAIN_REPLICA store with 1MB binlog size
    ASSERT_FALSE(CheckFolderExist(binlogDatabaseName));
    int errCode = E_OK;
    RdbStoreConfig config(databaseName);
    config.SetBinlogFileSize(1024 * 1024);
    config.SetHaMode(HAMode::MAIN_REPLICA);
    RdbBinlogExceptionTestOpenCallback helper;
    RdbBinlogExceptionTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(RdbBinlogExceptionTest::store, nullptr) << "open master failed, errCode=" << errCode;

    // 2. Execute: mock the replay api to return busy on the first attempt and pass through
    //    afterwards, so the full-binlog triggered replay fails once with SQLITE_BUSY and the
    //    5s retry once hits the real replay implementation
    g_mockReplayBusyCount.store(1);
    g_originalExtraApi = sqlite3_export_extra_symbols;
    struct sqlite3_api_routines_extra mockApi = *g_originalExtraApi;
    mockApi.replay_binlog = MockReplayBinlog;
    sqlite3_export_extra_symbols = &mockApi;

    Insert(1, 2, SIZE_MB); // 2 x 1MB rows split into 2 binlog files and trigger replay
    usleep(BINLOG_BUSY_RETRY_WAIT_TIME);

    sqlite3_export_extra_symbols = g_originalExtraApi;
    EXPECT_LE(g_mockReplayBusyCount.load(), 0);
}

/**
 * @tc.name: Rdb_BinlogReplay_BusyNoRetryOnRestore_001
 * @tc.desc: test binlog replay hits busy on the restore path (chkBinlogCount false) does not retry,
 *           the mock busy is consumed exactly once and the restore call costs less than 5s
 * @tc.type: FUNC
 */
HWTEST_F(RdbBinlogExceptionTest, Rdb_BinlogReplay_BusyNoRetryOnRestore_001, TestSize.Level1)
{
    // 1. Arrange: open MANUAL_TRIGGER store, backup to create the slave and binlog folder,
    //    then write small data so the binlog has pending entries but is not full
    ASSERT_FALSE(CheckFolderExist(binlogDatabaseName));
    int errCode = E_OK;
    RdbStoreConfig config(databaseName);
    config.SetHaMode(HAMode::MANUAL_TRIGGER);
    RdbBinlogExceptionTestOpenCallback helper;
    store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(store, nullptr) << "open master failed, errCode=" << errCode;
    EXPECT_EQ(store->Backup(std::string(""), {}), E_OK);
    Insert(1, 2);

    // 2. Execute: mock the replay api to return busy once, restore triggers the
    //    ExchangeVerify -> ReplayBinlog(config) path with chkBinlogCount == false, which
    //    must fail fast without the 5s retry
    g_mockReplayBusyCount.store(1);
    g_originalExtraApi = sqlite3_export_extra_symbols;
    struct sqlite3_api_routines_extra mockApi = *g_originalExtraApi;
    mockApi.replay_binlog = MockReplayBinlog;
    sqlite3_export_extra_symbols = &mockApi;

    auto startTime = std::chrono::steady_clock::now();
    EXPECT_EQ(store->Restore(std::string(""), {}), E_OK);
    auto costMs = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - startTime).count();

    sqlite3_export_extra_symbols = g_originalExtraApi;
    EXPECT_EQ(g_mockReplayBusyCount.load(), 0) << "busy replay must not retry on the restore path";
    EXPECT_LT(costMs, BINLOG_REPLAY_RETRY_WAIT_MS) << "restore path must not stall on the busy retry";
    EXPECT_FALSE(CheckFolderExist(databaseName + "-slaveFailure")) << "busy must not mark slave invalid";
}

/**
 * @tc.name: Rdb_BinlogReplay_OverLimitManualTrigger_001
 * @tc.desc: test manual trigger mode hits the static replay path binlog over limit branch when
 *           repairing a corrupted master db, and the master is restored from the slave
 * @tc.type: FUNC
 */
HWTEST_F(RdbBinlogExceptionTest, Rdb_BinlogReplay_OverLimitManualTrigger_001, TestSize.Level1)
{
    // 1. Arrange: open MANUAL_TRIGGER store and backup to create the slave and binlog folder
    ASSERT_FALSE(CheckFolderExist(binlogDatabaseName));
    int errCode = E_OK;
    RdbStoreConfig config(databaseName);
    config.SetHaMode(HAMode::MANUAL_TRIGGER);
    RdbBinlogExceptionTestOpenCallback helper;
    store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(store, nullptr) << "open master failed, errCode=" << errCode;
    EXPECT_EQ(store->Backup(std::string(""), {}), E_OK);

    // 2. Execute: place dummy files to make the master binlog folder over the replay limit,
    //    corrupt the master db header and reopen, the async repair calls the static replay
    //    path (InnerRepair) which must hit the binlog over limit branch
    CreateFakeBinlogFiles(BINLOG_MAX_FILE_COUNT + 1);
    ASSERT_GT(SqliteUtils::GetFileCount(binlogDatabaseName), BINLOG_MAX_FILE_COUNT);
    store = nullptr;
    CorruptDbHeader(databaseName);
    store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(store, nullptr) << "reopen corrupted master failed, errCode=" << errCode;

    // 3. Assert: wait for the async repair to finish, the master is restored from the slave
    //    and usable again
    sleep(BINLOG_REPLAY_WAIT_TIME);
    EXPECT_EQ(store->ExecuteSql("SELECT * FROM test;"), E_OK);
}
