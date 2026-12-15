/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#define LOG_TAG "RdbStoreRestoreBusyTest"
#include <gtest/gtest.h>
#include <sqlite3sym.h>
#include <unistd.h>

#include <cstdio>

#include <string>
#include <sys/stat.h>

#include "common.h"
#include "file_ex.h"
#include "logger.h"
#include "rdb_common.h"
#include "rdb_errno.h"
#include "rdb_helper.h"
#include "rdb_open_callback.h"
#ifndef CROSS_PLATFORM
#include "relational/relational_store_sqlite_ext.h"
#endif

using namespace testing::ext;
using namespace OHOS::NativeRdb;
using namespace OHOS::Rdb;

class RdbStoreRestoreBusyTest : public testing::Test {
public:
    static void SetUpTestCase(void);
    static void TearDownTestCase(void);
    void SetUp();
    void TearDown();
    void Insert(int64_t start, int count);
    void CheckNumber(std::shared_ptr<RdbStore> &store, int num);
    void TryInterruptBackup();
    void OpenStoreAndBackup();

    static std::shared_ptr<RdbStore> store;
    static std::shared_ptr<RdbStore> slaveStore;
    static const std::string databaseName;
    static const std::string slaveDatabaseName;
    static const struct sqlite3_api_routines_extra *originalExtraApi;
    static struct sqlite3_api_routines_extra mockExtraApi;
#ifndef CROSS_PLATFORM
    static const struct sqlite3_api_routines_relational *originalKvApi;
    static struct sqlite3_api_routines_relational mockKvApi;
#endif

    enum SlaveStatus : uint32_t {
        UNDEFINED,
        BACKING_UP,
        BACKUP_INTERRUPT,
        BACKUP_FINISHED,
        DB_CLOSING,
    };

    class Callback : public RdbOpenCallback {
    public:
        int OnCreate(RdbStore &store) override;
        int OnUpgrade(RdbStore &store, int oldVersion, int newVersion) override;

    protected:
        const std::string CREATE_TABLE_TEST = "CREATE TABLE IF NOT EXISTS test (id INTEGER PRIMARY KEY AUTOINCREMENT, "
                                              "name TEXT NOT NULL, age INTEGER, salary REAL, blobType BLOB)";
    };
};

const std::string RdbStoreRestoreBusyTest::databaseName = RDB_TEST_PATH + "restore_busy_test.db";
const std::string RdbStoreRestoreBusyTest::slaveDatabaseName = RDB_TEST_PATH + "restore_busy_test_slave.db";
std::shared_ptr<RdbStore> RdbStoreRestoreBusyTest::store = nullptr;
std::shared_ptr<RdbStore> RdbStoreRestoreBusyTest::slaveStore = nullptr;
const struct sqlite3_api_routines_extra *RdbStoreRestoreBusyTest::originalExtraApi = sqlite3_export_extra_symbols;
struct sqlite3_api_routines_extra RdbStoreRestoreBusyTest::mockExtraApi = *sqlite3_export_extra_symbols;
#ifndef CROSS_PLATFORM
const struct sqlite3_api_routines_relational *RdbStoreRestoreBusyTest::originalKvApi =
    sqlite3_export_relational_symbols;
struct sqlite3_api_routines_relational RdbStoreRestoreBusyTest::mockKvApi = *sqlite3_export_relational_symbols;
#endif

int RdbStoreRestoreBusyTest::Callback::OnCreate(RdbStore &store)
{
    return store.ExecuteSql(CREATE_TABLE_TEST);
}

int RdbStoreRestoreBusyTest::Callback::OnUpgrade(RdbStore &store, int oldVersion, int newVersion)
{
    return E_OK;
}

static int MockNotSupportBinlog(const char *notUsed)
{
    return SQLITE_ERROR;
}

#ifndef CROSS_PLATFORM
static int MockNotSupportBinlogWithParam(const char *name)
{
    return SQLITE_ERROR;
}
#endif

void RdbStoreRestoreBusyTest::SetUpTestCase(void)
{
}

void RdbStoreRestoreBusyTest::TearDownTestCase(void)
{
}

void RdbStoreRestoreBusyTest::SetUp(void)
{
    mockExtraApi.is_support_binlog = MockNotSupportBinlog;
    sqlite3_export_extra_symbols = &mockExtraApi;
#ifndef CROSS_PLATFORM
    mockKvApi.is_support_binlog = MockNotSupportBinlogWithParam;
    sqlite3_export_relational_symbols = &mockKvApi;
#endif
    store = nullptr;
    slaveStore = nullptr;
    RdbHelper::DeleteRdbStore(RdbStoreRestoreBusyTest::databaseName);
}

void RdbStoreRestoreBusyTest::TearDown(void)
{
    sqlite3_export_extra_symbols = originalExtraApi;
#ifndef CROSS_PLATFORM
    sqlite3_export_relational_symbols = originalKvApi;
#endif
    store = nullptr;
    slaveStore = nullptr;
    int errocode = RdbHelper::DeleteRdbStore(RdbStoreRestoreBusyTest::databaseName);
    EXPECT_EQ(E_OK, errocode);
    std::string lockCompressName = RdbStoreRestoreBusyTest::slaveDatabaseName + "-lockcompress";
    bool isLockCompressFileExist = OHOS::FileExists(lockCompressName);
    ASSERT_FALSE(isLockCompressFileExist);
}

void RdbStoreRestoreBusyTest::Insert(int64_t start, int count)
{
    ValuesBucket values;
    int64_t id = start;
    int ret = E_OK;
    for (int i = 0; i < count; i++) {
        values.Clear();
        values.PutInt("id", id);
        values.PutString("name", std::string("zhangsan"));
        values.PutInt("age", 18);          // 18 is data
        values.PutDouble("salary", 100.5); // 100.5 is data
        values.PutBlob("blobType", std::vector<uint8_t>{ 1, 2, 3 });
        ret = store->Insert(id, "test", values);
        EXPECT_EQ(ret, E_OK);
        id++;
    }
}

void RdbStoreRestoreBusyTest::CheckNumber(std::shared_ptr<RdbStore> &store, int num)
{
    std::shared_ptr<ResultSet> resultSet = store->QuerySql("SELECT * FROM test");
    ASSERT_NE(resultSet, nullptr);
    int countNum;
    int ret = resultSet->GetRowCount(countNum);
    EXPECT_EQ(ret, E_OK);
    EXPECT_EQ(num, countNum);
}

void RdbStoreRestoreBusyTest::TryInterruptBackup()
{
    int err = store->InterruptBackup();
    int tryTimes = 0;
    while (err != E_OK && (++tryTimes <= 1000)) { // 1000 is try time
        usleep(10000);                            // 10000 delay
        err = store->InterruptBackup();
    }
    EXPECT_EQ(err, E_OK);
    LOG_INFO("----------interrupt backup---------");
}

namespace {
constexpr int64_t INSERT_START_ID = 10; // 10 is the first row id
constexpr int INSERT_COUNT = 100; // 100 is the inserted row count
constexpr useconds_t BUSY_WINDOW_WAIT_US = 1000000; // 1 s: >= 0.9 s past verify, >= 1.5 s before the reopen
constexpr useconds_t REOPEN_HEAL_RESTORE_AFTER_US = 1850000; // 1.85 s: restores the db file at ~2.85 s
                                                                 // after BACKING_UP, centered in the ~0.5 s interval
                                                                 // between the first round's failed reopen pair end
                                                                 // (~2.65 s = 2 s busy timeout + 0.5 s retry interval
                                                                 // + pair duration) and the second round's reopen
                                                                 // (~3.1 s); no public state marks either boundary, so
                                                                 // the margins rest on the deterministic product
                                                                 // timings (2 s busy handler, 0.5 s retry interval)
                                                                 // and a late restore still heals the last round (the
                                                                 // failure bound is a > 0.7 s scheduler skew)

// Replacing the main db file with a same-named directory keeps the reopen-failure injection scoped to the
// test's own files: every open of the busy retry fails with E_SQLITE_CANTOPEN (a directory cannot be
// opened as a database) while each already-open connection (the external lock holder, the in-flight backup
// stepping) keeps working on its fds of the renamed file, so no process-wide or directory-wide state is
// touched.
const std::string g_mainDb = RdbStoreRestoreBusyTest::databaseName;
const std::string g_mainDbHidden = RdbStoreRestoreBusyTest::databaseName + ".reopen_hidden";

// Waits for the started restore to reach its busy window with a bounded margin (the verify phase is done
// well within 0.1 s after BACKING_UP, the pool reopen cannot start before ~2.5 s = 2 s busy timeout +
// 0.5 s interval, and no public state marks either boundary), then swaps the main db file with a directory
// so the busy retry's reopens fail. Returns false with the file untouched on failure.
bool HideMainDbForReopen()
{
    int64_t tryTimes = 0;
    while (RdbStoreRestoreBusyTest::store->GetBackupStatus() != RdbStoreRestoreBusyTest::BACKING_UP &&
           (++tryTimes <= 1000)) { // 1000 is try time
        usleep(10000);             // 10000 delay
    }
    if (RdbStoreRestoreBusyTest::store->GetBackupStatus() != RdbStoreRestoreBusyTest::BACKING_UP) {
        return false;
    }
    usleep(BUSY_WINDOW_WAIT_US);
    if (std::rename(g_mainDb.c_str(), g_mainDbHidden.c_str()) != 0) {
        return false;
    }
    if (mkdir(g_mainDb.c_str(), 0750) != 0) { // 0750 is a plain dir mode, open() fails with EISDIR anyway
        std::rename(g_mainDbHidden.c_str(), g_mainDb.c_str());
        return false;
    }
    return true;
}

// Removes the directory and moves the db file back so later reopens work again.
bool RestoreMainDbFromReopen()
{
    if (rmdir(g_mainDb.c_str()) != 0) {
        return false;
    }
    return std::rename(g_mainDbHidden.c_str(), g_mainDb.c_str()) == 0;
}
} // namespace

void RdbStoreRestoreBusyTest::OpenStoreAndBackup()
{
    int errCode = E_OK;
    RdbStoreConfig config(RdbStoreRestoreBusyTest::databaseName);
    config.SetHaMode(HAMode::MANUAL_TRIGGER);
    RdbStoreRestoreBusyTest::Callback helper;
    store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_EQ(errCode, E_OK);
    ASSERT_NE(store, nullptr);
    Insert(INSERT_START_ID, INSERT_COUNT);
    ASSERT_EQ(store->Backup(std::string(""), {}), E_OK);
}

/**
 * @tc.name: ManualTrigger_RestoreBusyRetry_001
 * @tc.desc: open MANUAL_TRIGGER db, write, backup once to create the slave, hold wal write lock of the main db
 *          (restore destination) by another connection, restore returns E_SQLITE_BUSY after reopening and
 *          retrying 3 times at intervals, release lock, store usable, restore success, check count
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreRestoreBusyTest, ManualTrigger_RestoreBusyRetry_001, TestSize.Level1)
{
    // Arrange: open MANUAL_TRIGGER db, insert data and create the slave by one successful backup
    int errCode = E_OK;
    RdbStoreConfig config(RdbStoreRestoreBusyTest::databaseName);
    config.SetHaMode(HAMode::MANUAL_TRIGGER);
    RdbStoreRestoreBusyTest::Callback helper;
    store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_EQ(errCode, E_OK);
    ASSERT_NE(store, nullptr);
    Insert(10, 100);
    ASSERT_EQ(store->Backup(std::string(""), {}), E_OK);
    LOG_INFO("ManualTrigger_RestoreBusyRetry_001 first backup finish");

    // Arrange: hold the wal write lock of the main db (restore destination) by an external connection
    sqlite3 *externalDb = nullptr;
    ASSERT_EQ(sqlite3_open_v2(databaseName.c_str(), &externalDb, SQLITE_OPEN_READWRITE, nullptr), SQLITE_OK)
        << "open external connection failed";
    ASSERT_EQ(sqlite3_exec(externalDb, "BEGIN IMMEDIATE", nullptr, nullptr, nullptr), SQLITE_OK)
        << "begin immediate failed";
    ASSERT_EQ(sqlite3_exec(externalDb, "INSERT INTO test(name) VALUES('busy')", nullptr, nullptr, nullptr),
        SQLITE_OK) << "hold write lock failed";

    // Act: restore destination is persistently busy, must fail with E_SQLITE_BUSY instead of hanging
    int restoreCode = E_OK;
    std::thread thread([&restoreCode]() {
        LOG_INFO("ManualTrigger_RestoreBusyRetry_001 restore begin");
        restoreCode = store->Restore(std::string(""), {});
        LOG_INFO("ManualTrigger_RestoreBusyRetry_001 restore end, code:%{public}d", restoreCode);
    });
    thread.join();

    // Assert: restore terminated with busy error instead of hanging
    EXPECT_EQ(restoreCode, E_SQLITE_BUSY) << "restore should fail with busy, actual:" << restoreCode;

    // Assert: release lock, connections reopened by busy retry keep the store usable
    ASSERT_EQ(sqlite3_exec(externalDb, "ROLLBACK", nullptr, nullptr, nullptr), SQLITE_OK);
    ASSERT_EQ(sqlite3_close_v2(externalDb), SQLITE_OK);
    Insert(2000, 1);
    RdbStoreRestoreBusyTest::CheckNumber(store, 101);

    // Assert: clear the backup status, rebuild the slave and restore success, main is recovered from slave
    EXPECT_EQ(store->InterruptBackup(), E_OK);
    EXPECT_EQ(store->Backup(std::string(""), {}), E_OK) << "backup should success after lock released";
    EXPECT_EQ(store->Restore(std::string(""), {}), E_OK) << "restore should success after lock released";
    EXPECT_EQ(store->GetBackupStatus(), SlaveStatus::BACKUP_FINISHED);

    RdbStoreConfig slaveConfig(RdbStoreRestoreBusyTest::slaveDatabaseName);
    RdbStoreRestoreBusyTest::Callback slaveHelper;
    RdbStoreRestoreBusyTest::slaveStore = RdbHelper::GetRdbStore(slaveConfig, 1, slaveHelper, errCode);
    ASSERT_NE(RdbStoreRestoreBusyTest::slaveStore, nullptr);
    RdbStoreRestoreBusyTest::CheckNumber(store, 101);
    RdbStoreRestoreBusyTest::CheckNumber(slaveStore, 101);
}

/**
 * @tc.name: ManualTrigger_RestoreBusyCloseAllConnsRetry_001
 * @tc.desc: open MANUAL_TRIGGER db, write, backup once to create the slave, dirty the pool by query and
 *           transaction, hold wal write lock of the main db (restore destination) by another connection,
 *           restore retries on busy with all main db pool connections closed and rebuilt, returns
 *           E_SQLITE_BUSY without hanging, release lock, rebuilt pool stays usable for crud, transaction,
 *           backup and restore, check count
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreRestoreBusyTest, ManualTrigger_RestoreBusyCloseAllConnsRetry_001, TestSize.Level1)
{
    // Arrange: open MANUAL_TRIGGER db, insert data, create the slave, dirty the pool with read and trans conns
    int errCode = E_OK;
    RdbStoreConfig config(RdbStoreRestoreBusyTest::databaseName);
    config.SetHaMode(HAMode::MANUAL_TRIGGER);
    RdbStoreRestoreBusyTest::Callback helper;
    store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_EQ(errCode, E_OK);
    ASSERT_NE(store, nullptr);
    Insert(10, 100);
    ASSERT_EQ(store->Backup(std::string(""), {}), E_OK);
    RdbStoreRestoreBusyTest::CheckNumber(store, 100);
    ASSERT_EQ(store->BeginTransaction(), E_OK);
    ASSERT_EQ(store->Commit(), E_OK);

    // Arrange: hold the wal write lock of the main db (restore destination) by an external connection
    sqlite3 *externalDb = nullptr;
    ASSERT_EQ(sqlite3_open_v2(databaseName.c_str(), &externalDb, SQLITE_OPEN_READWRITE, nullptr), SQLITE_OK)
        << "open external connection failed";
    ASSERT_EQ(sqlite3_exec(externalDb, "BEGIN IMMEDIATE", nullptr, nullptr, nullptr), SQLITE_OK)
        << "begin immediate failed";
    ASSERT_EQ(sqlite3_exec(externalDb, "INSERT INTO test(name) VALUES('busy')", nullptr, nullptr, nullptr),
        SQLITE_OK) << "hold write lock failed";

    // Act: restore destination is persistently busy, retry closes all main db connections, must fail with
    // E_SQLITE_BUSY instead of hanging
    int restoreCode = E_OK;
    std::thread thread([&restoreCode]() {
        LOG_INFO("ManualTrigger_RestoreBusyCloseAllConnsRetry_001 restore begin");
        restoreCode = store->Restore(std::string(""), {});
        LOG_INFO("ManualTrigger_RestoreBusyCloseAllConnsRetry_001 restore end, code:%{public}d", restoreCode);
    });
    thread.join();

    // Assert: restore terminated with busy error after full retry chain instead of hanging
    EXPECT_EQ(restoreCode, E_SQLITE_BUSY) << "restore should fail with busy, actual:" << restoreCode;

    // Assert: release lock, connections rebuilt by the busy retry keep the store usable
    ASSERT_EQ(sqlite3_exec(externalDb, "ROLLBACK", nullptr, nullptr, nullptr), SQLITE_OK);
    ASSERT_EQ(sqlite3_close_v2(externalDb), SQLITE_OK);
    Insert(2000, 1);
    RdbStoreRestoreBusyTest::CheckNumber(store, 101);
    EXPECT_EQ(store->BeginTransaction(), E_OK);
    EXPECT_EQ(store->Commit(), E_OK);

    // Assert: rebuild the slave and restore success, main is recovered from slave
    EXPECT_EQ(store->InterruptBackup(), E_OK);
    EXPECT_EQ(store->Backup(std::string(""), {}), E_OK) << "backup should success after lock released";
    EXPECT_EQ(store->Restore(std::string(""), {}), E_OK) << "restore should success after lock released";

    RdbStoreConfig slaveConfig(RdbStoreRestoreBusyTest::slaveDatabaseName);
    RdbStoreRestoreBusyTest::Callback slaveHelper;
    RdbStoreRestoreBusyTest::slaveStore = RdbHelper::GetRdbStore(slaveConfig, 1, slaveHelper, errCode);
    ASSERT_NE(RdbStoreRestoreBusyTest::slaveStore, nullptr);
    RdbStoreRestoreBusyTest::CheckNumber(store, 101);
    RdbStoreRestoreBusyTest::CheckNumber(slaveStore, 101);
}

/**
 * @tc.name: ManualTrigger_RestoreBusyTransientLock_001
 * @tc.desc: open MANUAL_TRIGGER db, write, backup, commit one extra row into the main db through an
 *           external connection (a store insert dual-writes into the slave) so main and slave differ,
 *           hold wal write lock of the main db (restore destination) by another connection, start
 *           restore, keep the lock past the 2 s busy window so the first attempt certainly returns
 *           busy, release the lock inside the still-running retry chain, the same restore returns
 *           E_OK, the extra row is wiped and main and slave stay consistent, check count
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreRestoreBusyTest, ManualTrigger_RestoreBusyTransientLock_001, TestSize.Level1)
{
    // Arrange: open MANUAL_TRIGGER db, 100 rows in main and slave
    int errCode = E_OK;
    RdbStoreConfig config(RdbStoreRestoreBusyTest::databaseName);
    config.SetHaMode(HAMode::MANUAL_TRIGGER);
    RdbStoreRestoreBusyTest::Callback helper;
    store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_EQ(errCode, E_OK);
    ASSERT_NE(store, nullptr);
    Insert(10, 100);
    ASSERT_EQ(store->Backup(std::string(""), {}), E_OK);

    // Arrange: commit one extra row only into the main db through the external connection that then
    // holds the lock: a store insert dual-writes into the slave once the slave exists, and only a
    // main-only difference proves the copy when a successful restore wipes the row
    sqlite3 *externalDb = nullptr;
    ASSERT_EQ(sqlite3_open_v2(databaseName.c_str(), &externalDb, SQLITE_OPEN_READWRITE, nullptr), SQLITE_OK)
        << "open external connection failed";
    ASSERT_EQ(sqlite3_exec(externalDb, "INSERT INTO test(name) VALUES('diff')", nullptr, nullptr, nullptr),
        SQLITE_OK) << "commit difference row failed";

    // Arrange: hold the wal write lock of the main db (restore destination) by the external connection
    ASSERT_EQ(sqlite3_exec(externalDb, "BEGIN IMMEDIATE", nullptr, nullptr, nullptr), SQLITE_OK)
        << "begin immediate failed";
    ASSERT_EQ(sqlite3_exec(externalDb, "INSERT INTO test(name) VALUES('busy')", nullptr, nullptr, nullptr),
        SQLITE_OK) << "hold write lock failed";

    // Act: restore against the held lock; no public state marks the retry boundary, so wait past the
    // 2 s busy-timeout bound of the first attempt (>= 2 s margin, the retry chain keeps accepting the
    // release until ~9.5 s), then clear the lock inside the still-running retry chain
    int restoreCode = E_ERROR;
    std::thread thread([&restoreCode]() {
        LOG_INFO("ManualTrigger_RestoreBusyTransientLock_001 restore begin");
        restoreCode = store->Restore(std::string(""), {});
        LOG_INFO("ManualTrigger_RestoreBusyTransientLock_001 restore end, code:%{public}d", restoreCode);
    });
    int64_t tryTimes = 0;
    while (store->GetBackupStatus() != SlaveStatus::BACKING_UP && (++tryTimes <= 1000)) { // 1000 is try time
        usleep(10000);                                                                    // 10000 delay
    }
    bool isBackingUp = store->GetBackupStatus() == SlaveStatus::BACKING_UP;
    usleep(4000000); // 4 s: clears the 2 s busy-timeout bound of the first attempt with >= 2 s margin
    int rollbackErr = sqlite3_exec(externalDb, "ROLLBACK", nullptr, nullptr, nullptr);
    int closeErr = sqlite3_close_v2(externalDb);
    // release the external lock and join on every path before any fatal assertion, so a failed check can
    // never destruct a joinable thread and terminate the whole test process
    thread.join();

    // Assert: the same restore healed through the retry chain and the slave-to-main copy really happened
    ASSERT_TRUE(isBackingUp) << "restore should be in progress";
    ASSERT_EQ(rollbackErr, SQLITE_OK);
    ASSERT_EQ(closeErr, SQLITE_OK);
    EXPECT_EQ(restoreCode, E_OK) << "restore should heal after the transient lock cleared";
    EXPECT_EQ(store->GetBackupStatus(), SlaveStatus::BACKUP_FINISHED);
    RdbStoreRestoreBusyTest::CheckNumber(store, 100);

    RdbStoreConfig slaveConfig(RdbStoreRestoreBusyTest::slaveDatabaseName);
    RdbStoreRestoreBusyTest::Callback slaveHelper;
    RdbStoreRestoreBusyTest::slaveStore = RdbHelper::GetRdbStore(slaveConfig, 1, slaveHelper, errCode);
    ASSERT_NE(RdbStoreRestoreBusyTest::slaveStore, nullptr);
    RdbStoreRestoreBusyTest::CheckNumber(slaveStore, 100);
}

/**
 * @tc.name: ManualTrigger_RestoreBusyReopenFailRetry_001
 * @tc.desc: open MANUAL_TRIGGER db, write, backup, hold wal write lock of the main db (restore destination)
 *           by another connection, start restore, while the first attempt is inside its busy window swap
 *           the main db file with a same-named directory so every round's reopen pair fails with
 *           E_SQLITE_CANTOPEN, the rounds before the last enter the next round and the last round returns
 *           the reopen error instead of hanging or returning busy, then the db file and the lock are
 *           restored and the same db is reopened: insert, backup and restore all success, check count
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreRestoreBusyTest, ManualTrigger_RestoreBusyReopenFailRetry_001, TestSize.Level1)
{
    // Arrange: open MANUAL_TRIGGER db, insert data and create the slave by one successful backup
    int errCode = E_OK;
    RdbStoreConfig config(RdbStoreRestoreBusyTest::databaseName);
    config.SetHaMode(HAMode::MANUAL_TRIGGER);
    RdbStoreRestoreBusyTest::Callback helper;
    store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_EQ(errCode, E_OK);
    ASSERT_NE(store, nullptr);
    Insert(10, 100);
    ASSERT_EQ(store->Backup(std::string(""), {}), E_OK);

    // Arrange: hold the wal write lock of the main db (restore destination) by an external connection
    sqlite3 *externalDb = nullptr;
    ASSERT_EQ(sqlite3_open_v2(databaseName.c_str(), &externalDb, SQLITE_OPEN_READWRITE, nullptr), SQLITE_OK)
        << "open external connection failed";
    ASSERT_EQ(sqlite3_exec(externalDb, "BEGIN IMMEDIATE", nullptr, nullptr, nullptr), SQLITE_OK)
        << "begin immediate failed";
    ASSERT_EQ(sqlite3_exec(externalDb, "INSERT INTO test(name) VALUES('busy')", nullptr, nullptr, nullptr),
        SQLITE_OK) << "hold write lock failed";

    // Act: restore in thread; the first attempt is busy, every round's reopen pair fails on the swapped
    // main db file, the rounds before the last enter the next round, the last returns the error
    int restoreCode = E_OK;
    std::thread thread([&restoreCode]() {
        LOG_INFO("ManualTrigger_RestoreBusyReopenFailRetry_001 restore begin");
        restoreCode = store->Restore(std::string(""), {});
        LOG_INFO("ManualTrigger_RestoreBusyReopenFailRetry_001 restore end, code:%{public}d", restoreCode);
    });
    bool dbHidden = HideMainDbForReopen();
    thread.join();
    bool dbRestored = !dbHidden || RestoreMainDbFromReopen();

    // Assert: every round's reopen pair failed, the last round returned the reopen error instead of
    // hanging or busy
    ASSERT_TRUE(dbHidden) << "main db swap injection is required for this case";
    ASSERT_TRUE(dbRestored) << "the main db file must be restored before reopening the store";
    EXPECT_EQ(restoreCode, E_SQLITE_CANTOPEN) << "restore should fail with the reopen error, actual:"
                                              << restoreCode;

    // Assert: release lock, reopen the same db, write ability is fully restored
    ASSERT_EQ(sqlite3_exec(externalDb, "ROLLBACK", nullptr, nullptr, nullptr), SQLITE_OK);
    ASSERT_EQ(sqlite3_close_v2(externalDb), SQLITE_OK);
    store = nullptr;
    store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_EQ(errCode, E_OK);
    ASSERT_NE(store, nullptr);
    Insert(2000, 1);
    RdbStoreRestoreBusyTest::CheckNumber(store, 101);

    // Assert: backup and restore success on the reopened store, main is recovered from slave
    EXPECT_EQ(store->Backup(std::string(""), {}), E_OK) << "backup should success after reopen";
    EXPECT_EQ(store->Restore(std::string(""), {}), E_OK) << "restore should success after reopen";
    EXPECT_EQ(store->GetBackupStatus(), SlaveStatus::BACKUP_FINISHED);

    RdbStoreConfig slaveConfig(RdbStoreRestoreBusyTest::slaveDatabaseName);
    RdbStoreRestoreBusyTest::Callback slaveHelper;
    RdbStoreRestoreBusyTest::slaveStore = RdbHelper::GetRdbStore(slaveConfig, 1, slaveHelper, errCode);
    ASSERT_NE(RdbStoreRestoreBusyTest::slaveStore, nullptr);
    RdbStoreRestoreBusyTest::CheckNumber(store, 101);
    RdbStoreRestoreBusyTest::CheckNumber(slaveStore, 101);
}

/**
 * @tc.name: ManualTrigger_RestoreBusyReopenFailHeal_001
 * @tc.desc: open MANUAL_TRIGGER db, write, backup, hold wal write lock of the main db (restore destination)
 *           by another connection, start restore, swap the main db file with a same-named directory so
 *           the first round's reopen pair fails, restore the db file inside the following round interval
 *           so the later rounds reopen the pool successfully, the same restore still ends with
 *           E_SQLITE_BUSY under the held lock, then the lock is released and insert works on the same
 *           store without reopening it, the failed reopen round no longer cripples the write pool, backup
 *           and restore success, check count
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreRestoreBusyTest, ManualTrigger_RestoreBusyReopenFailHeal_001, TestSize.Level1)
{
    // Arrange: open MANUAL_TRIGGER db, insert data and create the slave by one successful backup
    OpenStoreAndBackup();

    // Arrange: hold the wal write lock of the main db (restore destination) by an external connection
    sqlite3 *externalDb = nullptr;
    ASSERT_EQ(sqlite3_open_v2(databaseName.c_str(), &externalDb, SQLITE_OPEN_READWRITE, nullptr), SQLITE_OK)
        << "open external connection failed";
    ASSERT_EQ(sqlite3_exec(externalDb, "BEGIN IMMEDIATE", nullptr, nullptr, nullptr), SQLITE_OK)
        << "begin immediate failed";
    ASSERT_EQ(sqlite3_exec(externalDb, "INSERT INTO test(name) VALUES('busy')", nullptr, nullptr, nullptr),
        SQLITE_OK) << "hold write lock failed";

    // Act: restore in thread; the first round's reopen pair fails on the swapped main db file and enters
    // the next round, the db file is restored inside the round interval, the later rounds reopen the pool
    // and the chain ends with busy under the still-held lock
    int restoreCode = E_OK;
    std::thread thread([&restoreCode]() {
        LOG_INFO("ManualTrigger_RestoreBusyReopenFailHeal_001 restore begin");
        restoreCode = store->Restore(std::string(""), {});
        LOG_INFO("ManualTrigger_RestoreBusyReopenFailHeal_001 restore end, code:%{public}d", restoreCode);
    });
    bool dbHidden = HideMainDbForReopen();
    bool dbRestored = !dbHidden;
    if (dbHidden) {
        usleep(REOPEN_HEAL_RESTORE_AFTER_US);
        dbRestored = RestoreMainDbFromReopen();
    }
    thread.join();
    if (dbHidden && !dbRestored) {
        RestoreMainDbFromReopen(); // best effort: never leave the db swapped for the store operations below
    }

    // Assert: the healed reopen rounds kept the retry running to the busy end instead of the reopen error
    ASSERT_TRUE(dbHidden) << "main db swap injection is required for this case";
    ASSERT_TRUE(dbRestored) << "main db swap restore is required for this case";
    EXPECT_EQ(restoreCode, E_SQLITE_BUSY) << "restore should end busy after healed reopen rounds, actual:"
                                          << restoreCode;

    // Assert: release lock, the same store keeps write ability without being reopened
    ASSERT_EQ(sqlite3_exec(externalDb, "ROLLBACK", nullptr, nullptr, nullptr), SQLITE_OK);
    ASSERT_EQ(sqlite3_close_v2(externalDb), SQLITE_OK);
    Insert(2000, 1);
    RdbStoreRestoreBusyTest::CheckNumber(store, 101);

    // Assert: rebuild the slave and restore success on the same store, main is recovered from slave
    EXPECT_EQ(store->InterruptBackup(), E_OK);
    EXPECT_EQ(store->Backup(std::string(""), {}), E_OK) << "backup should success on the same store";
    EXPECT_EQ(store->Restore(std::string(""), {}), E_OK) << "restore should success on the same store";
    EXPECT_EQ(store->GetBackupStatus(), SlaveStatus::BACKUP_FINISHED);

    RdbStoreConfig slaveConfig(RdbStoreRestoreBusyTest::slaveDatabaseName);
    RdbStoreRestoreBusyTest::Callback slaveHelper;
    int errCode = E_OK;
    RdbStoreRestoreBusyTest::slaveStore = RdbHelper::GetRdbStore(slaveConfig, 1, slaveHelper, errCode);
    ASSERT_NE(RdbStoreRestoreBusyTest::slaveStore, nullptr);
    RdbStoreRestoreBusyTest::CheckNumber(store, 101);
    RdbStoreRestoreBusyTest::CheckNumber(slaveStore, 101);
}

/**
 * @tc.name: ManualTrigger_BackupInterruptWhileBusy_001
 * @tc.desc: open MANUAL_TRIGGER db, write, backup once to create the slave, hold wal write lock of the
 *          slave, backup in thread, interrupt while the slave is locked, the interrupt may land before
 *          the first backup step (cancelled before stepping) or inside its busy window (busy error),
 *          backup ends with the phase-dependent code without hang or crash, release lock, store
 *          usable, backup success, check count
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreRestoreBusyTest, ManualTrigger_BackupInterruptWhileBusy_001, TestSize.Level1)
{
    // Arrange: open MANUAL_TRIGGER db, insert data and create the slave by one successful backup
    int errCode = E_OK;
    RdbStoreConfig config(RdbStoreRestoreBusyTest::databaseName);
    config.SetHaMode(HAMode::MANUAL_TRIGGER);
    RdbStoreRestoreBusyTest::Callback helper;
    store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_EQ(errCode, E_OK);
    ASSERT_NE(store, nullptr);
    Insert(10, 100);
    ASSERT_EQ(store->Backup(std::string(""), {}), E_OK);
    LOG_INFO("ManualTrigger_BackupInterruptWhileBusy_001 first backup finish");

    // Arrange: hold the wal write lock of the slave db (backup destination) by an external connection
    sqlite3 *externalDb = nullptr;
    ASSERT_EQ(sqlite3_open_v2(slaveDatabaseName.c_str(), &externalDb, SQLITE_OPEN_READWRITE, nullptr), SQLITE_OK)
        << "open external connection failed";
    ASSERT_EQ(sqlite3_exec(externalDb, "BEGIN IMMEDIATE", nullptr, nullptr, nullptr), SQLITE_OK)
        << "begin immediate failed";
    ASSERT_EQ(sqlite3_exec(externalDb, "INSERT INTO test(name) VALUES('busy')", nullptr, nullptr, nullptr),
        SQLITE_OK) << "hold write lock failed";

    // Act: backup in thread, interrupt while the slave is externally locked; BACKING_UP is set before
    // ExchangeVerify, so the interrupt may land before the first backup step (E_CANCEL) or inside its
    // ~2 s busy window (E_SQLITE_BUSY); both are phase-dependent legal outcomes, the lock stays held
    // until join so the backup cannot succeed in one shot
    int backupCode = E_OK;
    std::thread thread([&backupCode]() {
        LOG_INFO("ManualTrigger_BackupInterruptWhileBusy_001 backup begin");
        backupCode = store->Backup(std::string(""), {});
        LOG_INFO("ManualTrigger_BackupInterruptWhileBusy_001 backup end, code:%{public}d", backupCode);
    });
    LOG_INFO("ManualTrigger_BackupInterruptWhileBusy_001 begin interrupt");
    TryInterruptBackup();
    LOG_INFO("ManualTrigger_BackupInterruptWhileBusy_001 interrupt end");
    thread.join();

    // Assert: backup ended promptly with the phase-dependent code, without hang or crash
    EXPECT_TRUE(backupCode == E_SQLITE_BUSY || backupCode == E_CANCEL)
        << "backup should end with busy or cancel, actual:" << backupCode;
    EXPECT_EQ(store->GetBackupStatus(), SlaveStatus::BACKUP_INTERRUPT);

    // Assert: release lock after the busy failure, store keeps usable and backup success
    ASSERT_EQ(sqlite3_exec(externalDb, "ROLLBACK", nullptr, nullptr, nullptr), SQLITE_OK);
    ASSERT_EQ(sqlite3_close_v2(externalDb), SQLITE_OK);
    Insert(2000, 1);
    EXPECT_EQ(store->Backup(std::string(""), {}), E_OK) << "backup should success after interrupt";
    EXPECT_EQ(store->GetBackupStatus(), SlaveStatus::BACKUP_FINISHED);

    RdbStoreConfig slaveConfig(RdbStoreRestoreBusyTest::slaveDatabaseName);
    RdbStoreRestoreBusyTest::Callback slaveHelper;
    RdbStoreRestoreBusyTest::slaveStore = RdbHelper::GetRdbStore(slaveConfig, 1, slaveHelper, errCode);
    ASSERT_NE(RdbStoreRestoreBusyTest::slaveStore, nullptr);
    RdbStoreRestoreBusyTest::CheckNumber(store, 101);
    RdbStoreRestoreBusyTest::CheckNumber(slaveStore, 101);
}

/**
 * @tc.name: ManualTrigger_RestoreBusyCancelInterrupt_001
 * @tc.desc: open MANUAL_TRIGGER db, write, backup once to create the slave, hold wal write lock of the main db
 *           (restore destination) by another connection, restore in thread, interrupt while busy, the busy
 *           retry detects the cancel and returns E_CANCEL instead of reopening connections and returning
 *           busy, release lock, store usable, backup and restore success, check count
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreRestoreBusyTest, ManualTrigger_RestoreBusyCancelInterrupt_001, TestSize.Level1)
{
    // Arrange: open MANUAL_TRIGGER db, insert data and create the slave by one successful backup
    int errCode = E_OK;
    RdbStoreConfig config(RdbStoreRestoreBusyTest::databaseName);
    config.SetHaMode(HAMode::MANUAL_TRIGGER);
    RdbStoreRestoreBusyTest::Callback helper;
    store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_EQ(errCode, E_OK);
    ASSERT_NE(store, nullptr);
    Insert(10, 100);
    ASSERT_EQ(store->Backup(std::string(""), {}), E_OK);
    LOG_INFO("ManualTrigger_RestoreBusyCancelInterrupt_001 first backup finish");

    // Arrange: hold the wal write lock of the main db (restore destination) by an external connection
    sqlite3 *externalDb = nullptr;
    ASSERT_EQ(sqlite3_open_v2(databaseName.c_str(), &externalDb, SQLITE_OPEN_READWRITE, nullptr), SQLITE_OK)
        << "open external connection failed";
    ASSERT_EQ(sqlite3_exec(externalDb, "BEGIN IMMEDIATE", nullptr, nullptr, nullptr), SQLITE_OK)
        << "begin immediate failed";
    ASSERT_EQ(sqlite3_exec(externalDb, "INSERT INTO test(name) VALUES('busy')", nullptr, nullptr, nullptr),
        SQLITE_OK) << "hold write lock failed";

    // Act: restore in thread, interrupt while it is busy, lock must stay held until join so the cancel is
    // observed before the busy retry reopens connections
    int restoreCode = E_OK;
    std::thread thread([&restoreCode]() {
        LOG_INFO("ManualTrigger_RestoreBusyCancelInterrupt_001 restore begin");
        restoreCode = store->Restore(std::string(""), {});
        LOG_INFO("ManualTrigger_RestoreBusyCancelInterrupt_001 restore end, code:%{public}d", restoreCode);
    });
    LOG_INFO("ManualTrigger_RestoreBusyCancelInterrupt_001 begin interrupt");
    TryInterruptBackup();
    LOG_INFO("ManualTrigger_RestoreBusyCancelInterrupt_001 interrupt end");
    thread.join();

    // Assert: restore is cancelled by the interrupt instead of retrying on busy and returning busy
    EXPECT_EQ(restoreCode, E_CANCEL) << "restore should be cancelled after interrupt, actual:" << restoreCode;

    // Assert: release lock after cancel, connections untouched by the cancelled retry keep store usable
    ASSERT_EQ(sqlite3_exec(externalDb, "ROLLBACK", nullptr, nullptr, nullptr), SQLITE_OK);
    ASSERT_EQ(sqlite3_close_v2(externalDb), SQLITE_OK);
    Insert(2000, 1);
    RdbStoreRestoreBusyTest::CheckNumber(store, 101);
    EXPECT_EQ(store->Backup(std::string(""), {}), E_OK) << "backup should success after cancel";
    EXPECT_EQ(store->Restore(std::string(""), {}), E_OK) << "restore should success after lock released";

    RdbStoreConfig slaveConfig(RdbStoreRestoreBusyTest::slaveDatabaseName);
    RdbStoreRestoreBusyTest::Callback slaveHelper;
    RdbStoreRestoreBusyTest::slaveStore = RdbHelper::GetRdbStore(slaveConfig, 1, slaveHelper, errCode);
    ASSERT_NE(RdbStoreRestoreBusyTest::slaveStore, nullptr);
    RdbStoreRestoreBusyTest::CheckNumber(store, 101);
    RdbStoreRestoreBusyTest::CheckNumber(slaveStore, 101);
}
