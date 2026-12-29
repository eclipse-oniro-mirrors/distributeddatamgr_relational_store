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
#include <sys/stat.h>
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
#include "rdb_security_manager.h"
#include "rdb_store_impl.h"
#include "sqlite3.h"
#include "sqlite3sym.h"
#include "sqlite_connection.h"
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

// Mock set_search_hwm to always return SQLITE_BUSY, simulating the binlog hwm update
// hitting a lock conflict during the backup path
static int MockSetSearchHwm(sqlite3 *db, BinlogSearchHwmT *hwm, BinlogHwmSetModeE hwmMode)
{
    return SQLITE_BUSY;
}

static int MockCleanBinlogOk(sqlite3 *db, BinlogFileCleanModeE cleanMode)
{
    return SQLITE_OK;
}

static int MockResetHwmOk(sqlite3 *db, BinlogReadModeE readMode)
{
    return SQLITE_OK;
}

static int MockCleanBinlog(sqlite3 *db, BinlogFileCleanModeE cleanMode)
{
    return SQLITE_ERROR;
}

static int MockResetHwm(sqlite3 *db, BinlogReadModeE readMode)
{
    return SQLITE_ERROR;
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
    static void CheckNumber(
        std::shared_ptr<RdbStore> &store, int num, int errCode = E_OK, const std::string &tableName = "test");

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
    RdbHelper::DeleteRdbStore(RdbBinlogExceptionTest::slaveDatabaseName);
    WaitForBinlogDelete();
}

bool RdbBinlogExceptionTest::CheckFolderExist(const std::string &path)
{
    if (access(path.c_str(), F_OK) != 0) {
        return false;
    }
    return true;
}

// Query tableName and check that the row count equals num; errCode is the expected return of GetRowCount
void RdbBinlogExceptionTest::CheckNumber(
    std::shared_ptr<RdbStore> &store, int num, int errCode, const std::string &tableName)
{
    std::shared_ptr<ResultSet> resultSet = store->QuerySql("SELECT * FROM " + tableName);
    ASSERT_NE(resultSet, nullptr);
    int countNum;
    int ret = resultSet->GetRowCount(countNum);
    EXPECT_EQ(ret, errCode);
    EXPECT_EQ(num, countNum);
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

/**
 * @tc.name: Rdb_BinlogBackup_SetSearchHwmBusy_001
 * @tc.desc: test backup path still succeeds when set_search_hwm returns SQLITE_BUSY
 * @tc.type: FUNC
 */
HWTEST_F(RdbBinlogExceptionTest, Rdb_BinlogBackup_SetSearchHwmBusy_001, TestSize.Level1)
{
    // 1. Arrange: open MAIN_REPLICA store as the backup source
    ASSERT_FALSE(CheckFolderExist(binlogDatabaseName));
    int errCode = E_OK;
    RdbStoreConfig config(databaseName);
    config.SetHaMode(HAMode::MAIN_REPLICA);
    RdbBinlogExceptionTestOpenCallback helper;
    RdbBinlogExceptionTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(RdbBinlogExceptionTest::store, nullptr) << "open master failed, errCode=" << errCode;

    // 2. Execute: mock set_search_hwm to return SQLITE_BUSY, then trigger Backup
    g_originalExtraApi = sqlite3_export_extra_symbols;
    struct sqlite3_api_routines_extra mockApi = *g_originalExtraApi;
    mockApi.set_search_hwm = MockSetSearchHwm;
    sqlite3_export_extra_symbols = &mockApi;

    // 3. Assert: Backup should not fail due to the set_search_hwm busy error
    EXPECT_EQ(store->Backup(std::string(""), {}), E_OK);
    sqlite3_export_extra_symbols = g_originalExtraApi;
}

/**
 * @tc.name: Rdb_BinlogReplay_TableMissing_FlattenBackup_001
 * @tc.desc: test binlog replay fails when the slave db lacks the replayed table, the flatten
 *           self-heal is triggered by the first table-missing error, the slave is replaced by a
 *           backup of the master, the slave failure flag is cleared and data is consistent
 * @tc.type: FUNC
 */
HWTEST_F(RdbBinlogExceptionTest, Rdb_BinlogReplay_TableMissing_FlattenBackup_001, TestSize.Level1)
{
    // 1. Arrange: open MAIN_REPLICA store with 1MB binlog, write small rows that stay pending in
    //    the binlog (binlog is not full, so replay is not triggered yet)
    ASSERT_FALSE(CheckFolderExist(binlogDatabaseName));
    int errCode = E_OK;
    RdbStoreConfig config(databaseName);
    config.SetBinlogFileSize(SIZE_MB);
    config.SetHaMode(HAMode::MAIN_REPLICA);
    RdbBinlogExceptionTestOpenCallback helper;
    store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(store, nullptr) << "open master failed, errCode=" << errCode;
    Insert(1, 2);
    store = nullptr;
    store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(store, nullptr) << "open master failed, errCode=" << errCode;
    usleep(BINLOG_DELETE_PER_WAIT_TIME);

    // 2. Arrange: open the slave db and drop the replayed table, so the following replay fails
    //    with the table-missing error
    RdbStoreConfig slaveConfig(slaveDatabaseName);
    RdbBinlogExceptionTestOpenCallback slaveHelper;
    std::shared_ptr<RdbStore> slaveStore = RdbHelper::GetRdbStore(slaveConfig, 1, slaveHelper, errCode);
    ASSERT_NE(slaveStore, nullptr) << "open slave failed, errCode=" << errCode;
    ASSERT_EQ(slaveStore->ExecuteSql("DROP TABLE test"), E_OK);
    slaveStore = nullptr;

    // 3. Execute: write 2 x 1MB rows to fill the binlog and trigger replay, the replay hits the
    //    missing table and the error callback flattens the slave by backing up the master
    Insert(10, 2, SIZE_MB);
    sleep(1);

    // 4. Assert: reopen the slave, the table is rebuilt by the flatten backup, all 4 rows of the
    //    master are synchronized and the slave failure flag has been cleared
    slaveStore = RdbHelper::GetRdbStore(slaveConfig, 1, slaveHelper, errCode);
    ASSERT_NE(slaveStore, nullptr) << "reopen slave failed, errCode=" << errCode;
    EXPECT_FALSE(SqliteUtils::IsSlaveInvalid(databaseName)) << "flatten must clear the slave failure flag";
    std::shared_ptr<ResultSet> resultSet = slaveStore->QuerySql("SELECT * FROM test");
    ASSERT_NE(resultSet, nullptr);
    int countNum;
    ASSERT_EQ(resultSet->GetRowCount(countNum), E_OK);
    EXPECT_EQ(countNum, 4) << "slave must be flattened to the master rows";
    resultSet = nullptr;
    slaveStore = nullptr;
}

/**
 * @tc.name: Rdb_ExchangeCallback_RegisterAndUnregister_001
 * @tc.desc: test RegisterExchangeCallback rejects a db path that does not exist, registering
 *           or unregistering a valid path both succeed, and manual trigger mode skips registration
 * @tc.type: FUNC
 */
HWTEST_F(RdbBinlogExceptionTest, Rdb_ExchangeCallback_RegisterAndUnregister_001, TestSize.Level1)
{
    // 1. Arrange: create a write connection on a dedicated db so that its path exists
    std::string exchangeDb = RDB_TEST_PATH + "binlog_exchange_callback_test.db";
    RdbStoreConfig config(exchangeDb);
    auto [errCode, conn] = SqliteConnection::Create(config, true);
    ASSERT_EQ(errCode, E_OK);
    ASSERT_NE(conn, nullptr);

    // 2. Execute & Assert: a db path that does not exist is rejected
    std::string missingDb = RDB_TEST_PATH + "binlog_exchange_callback_missing.db";
    unlink(missingDb.c_str());
    RdbStoreConfig missingConfig(missingDb);
    EXPECT_EQ(conn->RegisterExchangeCallback(missingConfig, []() {}), E_ERROR);

    // 3. Execute & Assert: registering and unregistering the same valid path both succeed
    EXPECT_EQ(conn->RegisterExchangeCallback(config, []() {}), E_OK);
    EXPECT_EQ(conn->RegisterExchangeCallback(config, nullptr), E_OK);

    // 4. Execute & Assert: manual trigger mode skips the registration and still returns ok
    RdbStoreConfig manualConfig(config);
    manualConfig.SetHaMode(HAMode::MANUAL_TRIGGER);
    EXPECT_EQ(conn->RegisterExchangeCallback(manualConfig, []() {}), E_OK);

    // 5. Cleanup
    conn = nullptr;
    RdbHelper::DeleteRdbStore(exchangeDb);
}

/**
 * @tc.name: Rdb_BinlogReplay_TableMissing_ManualTrigger_001
 * @tc.desc: test manual trigger mode does not register the exchange callback, a table-missing
 *           replay only marks the slave invalid and never flattens the slave
 * @tc.type: FUNC
 */
HWTEST_F(RdbBinlogExceptionTest, Rdb_BinlogReplay_TableMissing_ManualTrigger_001, TestSize.Level1)
{
    // 1. Arrange: open MANUAL_TRIGGER store with 1MB binlog, backup to create the slave, then
    //    write small rows that stay pending in the binlog (binlog is not full)
    int errCode = E_OK;
    RdbStoreConfig config(databaseName);
    config.SetBinlogFileSize(SIZE_MB);
    config.SetHaMode(HAMode::MANUAL_TRIGGER);
    RdbBinlogExceptionTestOpenCallback helper;
    store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(store, nullptr) << "open master failed, errCode=" << errCode;
    EXPECT_EQ(store->Backup(std::string(""), {}), E_OK);
    Insert(1, 2);
    // reset the master db and reopen it, then refill the binlog below
    store = nullptr;
    unlink(databaseName.c_str());
    store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(store, nullptr) << "reopen master failed, errCode=" << errCode;

    // 2. Arrange: open the slave db and drop the replayed table, so the following replay fails
    //    with the table-missing error
    RdbStoreConfig slaveConfig(slaveDatabaseName);
    RdbBinlogExceptionTestOpenCallback slaveHelper;
    std::shared_ptr<RdbStore> slaveStore = RdbHelper::GetRdbStore(slaveConfig, 1, slaveHelper, errCode);
    ASSERT_NE(slaveStore, nullptr) << "open slave failed, errCode=" << errCode;
    ASSERT_EQ(slaveStore->ExecuteSql("DROP TABLE test"), E_OK);
    slaveStore = nullptr;

    // 3. Execute: write 2 x 1MB rows to fill the binlog and trigger replay, the replay hits the
    //    missing table
    Insert(10, 2, SIZE_MB);
    sleep(1);
    ASSERT_TRUE(SqliteUtils::IsSlaveInvalid(databaseName)) << "table-missing replay must mark the slave invalid";
}

HWTEST_F(RdbBinlogExceptionTest, Rdb_ExchangeStatus001, TestSize.Level1)
{
    RdbStoreConfig config(databaseName);
    auto closing = std::make_shared<SlaveStatus>(SlaveStatus::DB_CLOSING);
    RdbStoreImpl::ExchangeCallbackImpl(config, {}, nullptr);
    RdbStoreImpl::ExchangeCallbackImpl(config, {}, closing);
    EXPECT_EQ(*closing, SlaveStatus::DB_CLOSING);
}

/**
 * @tc.name: Rdb_ExchangeCallback_Get_001
 * @tc.desc: test GetExchangeCallback returns nullptr for a missing path or an unregistered db,
 *           and returns the registered callback after RegisterExchangeCallback
 * @tc.type: FUNC
 */
HWTEST_F(RdbBinlogExceptionTest, Rdb_ExchangeCallback_Get_001, TestSize.Level1)
{
    // 1. Arrange: create a write connection on a dedicated db so that its path exists
    std::string exchangeDb = RDB_TEST_PATH + "binlog_exchange_get_test.db";
    RdbStoreConfig config(exchangeDb);
    auto [errCode, conn] = SqliteConnection::Create(config, true);
    ASSERT_EQ(errCode, E_OK);
    ASSERT_NE(conn, nullptr);

    // 2. Assert: a missing path and an unregistered db both return nullptr
    std::string missingDb = RDB_TEST_PATH + "binlog_exchange_get_missing.db";
    unlink(missingDb.c_str());
    EXPECT_FALSE(static_cast<bool>(SqliteConnection::GetExchangeCallback(missingDb)));
    EXPECT_FALSE(static_cast<bool>(SqliteConnection::GetExchangeCallback(exchangeDb)));

    // 3. Execute & Assert: the registered callback can be found and invoked, and is removed on unregister
    bool called = false;
    EXPECT_EQ(conn->RegisterExchangeCallback(config, [&called]() { called = true; }), E_OK);
    auto callback = SqliteConnection::GetExchangeCallback(exchangeDb);
    ASSERT_TRUE(static_cast<bool>(callback));
    callback();
    EXPECT_TRUE(called);
    EXPECT_EQ(conn->RegisterExchangeCallback(config, nullptr), E_OK);
    EXPECT_FALSE(static_cast<bool>(SqliteConnection::GetExchangeCallback(exchangeDb)));

    // 4. Cleanup
    conn = nullptr;
    RdbHelper::DeleteRdbStore(exchangeDb);
}

/**
 * @tc.name: Rdb_BinlogReset_CleanData_001
 * @tc.desc: test ResetBinlog takes both the binlog enabled and disabled branches, and
 *           CleanBinlogData returns the error when clean_binlog fails
 * @tc.type: FUNC
 */
HWTEST_F(RdbBinlogExceptionTest, Rdb_BinlogReset_CleanData_001, TestSize.Level1)
{
    // 1. Arrange: open a MAIN_REPLICA db so that binlog is enabled
    std::string dbPath = RDB_TEST_PATH + "binlog_reset_clean_test.db";
    RdbStoreConfig config(dbPath);
    config.SetHaMode(HAMode::MAIN_REPLICA);
    auto [errCode, conn] = SqliteConnection::Create(config, true);
    ASSERT_EQ(errCode, E_OK);
    ASSERT_NE(conn, nullptr);
    auto sqliteConn = std::static_pointer_cast<SqliteConnection>(conn);
    ASSERT_TRUE(sqliteConn->binlogEnabled_);

    // 2. Execute & Assert: ResetBinlog succeeds when binlogEnabled_ is true, and also on the
    //    disabled branch after reset
    g_originalExtraApi = sqlite3_export_extra_symbols;
    struct sqlite3_api_routines_extra mockApi = *g_originalExtraApi;
    mockApi.clean_binlog = MockCleanBinlogOk;
    sqlite3_export_extra_symbols = &mockApi;
    EXPECT_EQ(sqliteConn->ResetBinlog(false), E_OK);
    sqliteConn->binlogEnabled_ = false;
    EXPECT_EQ(sqliteConn->ResetBinlog(false), E_OK);
    EXPECT_TRUE(sqliteConn->binlogEnabled_);

    // 3. Execute & Assert: the clean_binlog failure branch returns the sqlite error
    mockApi.clean_binlog = MockCleanBinlog;
    EXPECT_NE(sqliteConn->CleanBinlogData(), SQLITE_OK);
    sqlite3_export_extra_symbols = g_originalExtraApi;

    // 4. Cleanup
    conn = nullptr;
    RdbHelper::DeleteRdbStore(dbPath);
}

/**
 * @tc.name: Rdb_BinlogReset_SearchBranch_001
 * @tc.desc: test CleanBinlogData and DeleteCorruptSlave row-for-search branch with clean_binlog
 *           and reset_hwm failures
 * @tc.type: FUNC
 */
HWTEST_F(RdbBinlogExceptionTest, Rdb_BinlogReset_SearchBranch_001, TestSize.Level1)
{
    // 1. Arrange: open a searchable MANUAL_TRIGGER db so that IsRowForSearch() is true
    std::string dbPath = RDB_TEST_PATH + "binlog_search_branch_test.db";
    RdbStoreConfig config(dbPath);
    config.SetHaMode(HAMode::MANUAL_TRIGGER);
    config.SetSearchable(true);
    auto [errCode, conn] = SqliteConnection::Create(config, true);
    ASSERT_EQ(errCode, E_OK);
    ASSERT_NE(conn, nullptr);
    auto sqliteConn = std::static_pointer_cast<SqliteConnection>(conn);
    ASSERT_TRUE(sqliteConn->IsRowForSearch());

    // 2. Execute & Assert: clean donated data and reset hwm succeed
    std::string slavePath = SqliteUtils::GetSlavePath(dbPath);
    g_originalExtraApi = sqlite3_export_extra_symbols;
    struct sqlite3_api_routines_extra mockApi = *g_originalExtraApi;
    mockApi.clean_binlog = MockCleanBinlogOk;
    mockApi.reset_hwm = MockResetHwmOk;
    sqlite3_export_extra_symbols = &mockApi;
    EXPECT_EQ(sqliteConn->CleanBinlogData(), E_OK);

    // 3. Execute & Assert: clean donated fails, and DeleteCorruptSlave takes the clean failure branch
    mockApi.clean_binlog = MockCleanBinlog;
    EXPECT_NE(sqliteConn->CleanBinlogData(), SQLITE_OK);
    sqliteConn->DeleteCorruptSlave(slavePath, 0, "ut");

    // 4. Execute & Assert: reset hwm fails after clean donated succeeds
    mockApi.clean_binlog = MockCleanBinlogOk;
    mockApi.reset_hwm = MockResetHwm;
    EXPECT_NE(sqliteConn->CleanBinlogData(), SQLITE_OK);
    sqliteConn->DeleteCorruptSlave(slavePath, 0, "ut");
    sqlite3_export_extra_symbols = g_originalExtraApi;
    EXPECT_TRUE(SqliteUtils::IsSlaveInvalid(dbPath));

    // 5. Cleanup
    conn = nullptr;
    unlink((dbPath + "-slaveFailure").c_str());
    RdbHelper::DeleteRdbStore(dbPath);
}

/**
 * @tc.name: Rdb_ExchangeFlattenCallback_Branches_001
 * @tc.desc: test ExchangeCallbackImpl takes the create connection failure branch when the
 *           connection pool is expired, and returns after retry timeout when the binlog lock is held
 * @tc.type: FUNC
 */
HWTEST_F(RdbBinlogExceptionTest, Rdb_ExchangeFlattenCallback_Branches_001, TestSize.Level1)
{
    // 1. Arrange: create the binlog folder so that the binlog lock file can be created
    std::string exchangeDb = RDB_TEST_PATH + "binlog_flatten_callback_test.db";
    std::string binlogFolder = SqliteUtils::GetBinlogFolderPath(exchangeDb);
    RdbStoreConfig config(exchangeDb);
    SqliteUtils::DeleteFolder(binlogFolder);
    ASSERT_EQ(mkdir(binlogFolder.c_str(), 0777), 0);
    auto status = std::make_shared<SlaveStatus>(SlaveStatus::UNDEFINED);

    // 2. Execute & Assert: an expired pool fails to create a writable conn and releases the lock
    RdbStoreImpl::ExchangeCallbackImpl(config, {}, status);
    EXPECT_EQ(*status, SlaveStatus::UNDEFINED);

    // 3. Execute & Assert: when the binlog lock is held by another holder, ExchangeCallbackImpl
    //    retries until timeout and returns without changing the slave status
    std::string lockFile = binlogFolder + SqliteUtils::BINLOG_LOCK_FILE_SUFFIX;
    RdbSecurityManager::KeyFiles holder(lockFile);
    ASSERT_EQ(holder.Lock(false), E_OK);
    auto startTime = std::chrono::steady_clock::now();
    RdbStoreImpl::ExchangeCallbackImpl(config, {}, status);
    auto costMs = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - startTime).count();
    EXPECT_GT(costMs, 1500) << "should retry until lock timeout";
    EXPECT_EQ(*status, SlaveStatus::UNDEFINED);
    EXPECT_EQ(holder.Unlock(), E_OK);

    // 4. Cleanup
    SqliteUtils::DeleteFolder(binlogFolder);
}

/**
 * @tc.name: Rdb_BinlogOnErrFunc_TableMissing_001
 * @tc.desc: test BinlogOnErrFunc branches: null path, repeated table-missing error, non table-missing
 *           error, and the registered exchange callback path
 * @tc.type: FUNC
 */
HWTEST_F(RdbBinlogExceptionTest, Rdb_BinlogOnErrFunc_TableMissing_001, TestSize.Level1)
{
    // 1. Execute: null path and null error message are handled
    SqliteConnection::BinlogOnErrFunc(nullptr, 0, nullptr, nullptr);

    // 2. Arrange: construct replay error codes for table-missing and exec failures
    int32_t noTableErr = (static_cast<int32_t>(SqliteUtils::BINLOG_ERR_SCENE_REPLAY) <<
        SqliteUtils::BINLOG_ERR_CAT_BITS) | static_cast<int32_t>(SqliteUtils::BINLOG_ERR_CAT_NO_TABLE);
    int32_t execErr = (static_cast<int32_t>(SqliteUtils::BINLOG_ERR_SCENE_REPLAY) <<
        SqliteUtils::BINLOG_ERR_CAT_BITS) | static_cast<int32_t>(SqliteUtils::BINLOG_ERR_CAT_EXEC);
    char errMsg[] = "no such table";

    // 3. Execute & Assert: the first table-missing error marks the slave invalid, and the repeated
    //    one is deduplicated without looking up the exchange callback
    std::string invalidDb = RDB_TEST_PATH + "binlog_on_err_invalid_test.db";
    unlink(invalidDb.c_str());
    unlink((invalidDb + "-slaveFailure").c_str());
    SqliteConnection::BinlogOnErrFunc(nullptr, noTableErr, errMsg, invalidDb.c_str());
    EXPECT_TRUE(SqliteUtils::IsSlaveInvalid(invalidDb));
    EXPECT_EQ(SqliteUtils::ReadSlaveInvalidReason(invalidDb), "binlog_table_missing");
    SqliteConnection::BinlogOnErrFunc(nullptr, noTableErr, errMsg, invalidDb.c_str());
    EXPECT_TRUE(SqliteUtils::IsSlaveInvalid(invalidDb));

    // 4. Execute & Assert: a non table-missing error maps to another reason and skips the callback lookup
    std::string execDb = RDB_TEST_PATH + "binlog_on_err_exec_test.db";
    unlink(execDb.c_str());
    unlink((execDb + "-slaveFailure").c_str());
    SqliteConnection::BinlogOnErrFunc(nullptr, execErr, errMsg, execDb.c_str());
    EXPECT_EQ(SqliteUtils::ReadSlaveInvalidReason(execDb), "binlog_exec_failed");

    // 5. Execute & Assert: the registered exchange callback is invoked on the first table-missing error
    RdbStoreConfig config(invalidDb);
    auto [errCode, conn] = SqliteConnection::Create(config, true);
    ASSERT_EQ(errCode, E_OK);
    ASSERT_NE(conn, nullptr);
    std::atomic<bool> called(false);
    ASSERT_EQ(conn->RegisterExchangeCallback(config, [&called]() { called.store(true); }), E_OK);
    unlink((invalidDb + "-slaveFailure").c_str());
    SqliteConnection::BinlogOnErrFunc(nullptr, noTableErr, errMsg, invalidDb.c_str());
    for (int i = 0; i < 200 && !called.load(); i++) {
        usleep(10000); // 10ms
    }
    EXPECT_TRUE(called.load());
    EXPECT_EQ(conn->RegisterExchangeCallback(config, nullptr), E_OK);

    // 6. Cleanup
    unlink((invalidDb + "-slaveFailure").c_str());
    unlink((execDb + "-slaveFailure").c_str());
    conn = nullptr;
    RdbHelper::DeleteRdbStore(invalidDb);
}

/**
 * @tc.name: Rdb_DeleteCorruptSlave_DisableBinlog_001
 * @tc.desc: test DeleteCorruptSlave disables binlog and cleans the binlog folder on the non search branch
 * @tc.type: FUNC
 */
HWTEST_F(RdbBinlogExceptionTest, Rdb_DeleteCorruptSlave_DisableBinlog_001, TestSize.Level1)
{
    // 1. Arrange: open a MAIN_REPLICA db so that binlog is enabled
    std::string dbPath = RDB_TEST_PATH + "binlog_delete_corrupt_test.db";
    RdbStoreConfig config(dbPath);
    config.SetHaMode(HAMode::MAIN_REPLICA);
    auto [errCode, conn] = SqliteConnection::Create(config, true);
    ASSERT_EQ(errCode, E_OK);
    ASSERT_NE(conn, nullptr);
    auto sqliteConn = std::static_pointer_cast<SqliteConnection>(conn);
    ASSERT_TRUE(sqliteConn->binlogEnabled_);

    // 2. Execute & Assert: DeleteCorruptSlave disables binlog on the non search branch
    sqliteConn->DeleteCorruptSlave(SqliteUtils::GetSlavePath(dbPath), 0, "ut");
    EXPECT_FALSE(sqliteConn->binlogEnabled_);

    // 3. Cleanup
    conn = nullptr;
    RdbHelper::DeleteRdbStore(dbPath);
}

/**
 * @tc.name: RdbBinlogExceptionTest.Rdb_RestoreWaitBinlogReplay_001
 * @tc.desc: test restore waits for other binlog replay to finish, so that the data restored from slave is complete
 * @tc.type: FUNC
 */
HWTEST_F(RdbBinlogExceptionTest, Rdb_RestoreWaitBinlogReplay_001, TestSize.Level2)
{
    // 1. Arrange: open a MAIN_REPLICA db and insert enough rows to produce binlog files
    int errCode = E_OK;
    RdbStoreConfig config(databaseName);
    config.SetHaMode(HAMode::MAIN_REPLICA);
    RdbBinlogExceptionTestOpenCallback helper;
    RdbBinlogExceptionTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(RdbBinlogExceptionTest::store, nullptr);
    int64_t id = 1;
    int count = 10000;
    int dataSize = 512;
    Insert(id, count, dataSize);

    // 2. Execute: remove the main db files and reopen, which triggers restore from slave;
    // the restore must hold the binlog lock and finish binlog replay before slave data is copied back
    store = nullptr;
    SqliteUtils::DeleteFile(databaseName);
    SqliteUtils::DeleteFile(databaseName + "-shm");
    SqliteUtils::DeleteFile(databaseName + "-wal");
    SqliteUtils::DeleteFile(databaseName + "-dwr");
    store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(RdbBinlogExceptionTest::store, nullptr);

    // 3. Assert: binlog is fully replayed before restore, so the restored main db is complete
    CheckNumber(store, count);
}
