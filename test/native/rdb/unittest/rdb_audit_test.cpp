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

#include <dirent.h>
#include <fcntl.h>
#include <gtest/gtest.h>
#include <sys/stat.h>
#include <unistd.h>

#include <chrono>
#include <climits>
#include <cstdint>

#include <chrono>
#include <cstdint>
#include <cstring>
#include <string>
#include <thread>

#include "rdb_audit_logger.h"
#include "rdb_audit_logger_manager.h"
#include "rdb_audit_utils.h"
#include "rdb_db_info_manager.h"
#include "rdb_db_logger_manager.h"
#include "rdb_errno.h"
#include "rdb_helper.h"
#include "rdb_open_callback.h"
#include "rdb_predicates.h"
#include "rdb_store_config.h"
#include "rdb_types.h"
#include "sqlite_utils.h"
#include "string_utils.h"
#include "values_bucket.h"

using namespace testing::ext;
using namespace OHOS::NativeRdb;

namespace {
constexpr const char *TEST_BASE_DIR = "/data/test/rdb_audit";
constexpr size_t READ_BUF_SIZE = 4096;
constexpr int TEST_ERR_CODE = 14;
constexpr int TEST_OS_ERRNO = 13;
constexpr int TEST_IO_ERR_CODE = 10;
constexpr int TEST_IO_OS_ERRNO = 5;
constexpr int64_t TEST_DELETE_ROWS = 5;
constexpr int64_t TEST_INSERT_ROWS = 100;
constexpr int POLL_INTERVAL_MS = 1000;
const std::string::size_type NPOS = std::string::npos;
// Observation window (ms) to confirm no stale async tasks recreate audit.json
// after SetupAudit unlinks it. Must be long enough for the TaskExecutor
// (MAX_THREADS=2) to drain pending writes from preceding test cases.
constexpr int DRAIN_OBSERVE_MS = 2000;
// Wait timeout (ms) for async audit output to land.
constexpr int WAIT_TIMEOUT_MS = 3000;

// Return codes used in On* calls.
constexpr int RC_OK = 0;
constexpr int TEST_CORRUPT_RC = 11; // SQLITE_CORRUPT

// InodeChange test snapshots.
constexpr int64_t INODE_BEFORE = 100;
constexpr int64_t INODE_AFTER = 200;
constexpr int64_t SIZE_BEFORE = 1024;
constexpr int64_t SIZE_AFTER = 2048;

// Expected events.log line counts.
// EVENT_LINES_OPEN: real DB open writes PRG (integrity check) + OPEN.
// EVENT_LINES_OPEN_PLUS_OP: open (2 lines) + one SQL/PRAGMA op.
// EVENT_LINES_TWO_OPS: two direct On* calls (e.g. DROP + TRUNCATE).
constexpr size_t EVENT_LINES_OPEN = 2;
constexpr size_t EVENT_LINES_OPEN_PLUS_OP = 3;
constexpr size_t EVENT_LINES_TWO_OPS = 2;

// Fixture uid used by the ResolveAuditDir probe cases.
constexpr int32_t PROBE_UID = 4321;

bool MakeDirRecursive(const std::string &path, mode_t mode)
{
    if (path.empty()) {
        return false;
    }
    struct stat st;
    if (stat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode)) {
        return true;
    }
    size_t pos = 1;
    while ((pos = path.find('/', pos)) != std::string::npos) {
        std::string sub = path.substr(0, pos);
        if (stat(sub.c_str(), &st) != 0) {
            mkdir(sub.c_str(), mode);
        }
        pos++;
    }
    if (stat(path.c_str(), &st) != 0) {
        return mkdir(path.c_str(), mode) == 0 || errno == EEXIST;
    }
    return true;
}

std::string ReadFileContent(const std::string &path)
{
    int fd = open(path.c_str(), O_RDONLY);
    if (fd < 0) {
        return "";
    }
    std::string content;
    char buf[READ_BUF_SIZE];
    ssize_t n = 0;
    while ((n = read(fd, buf, sizeof(buf))) > 0) {
        content.append(buf, static_cast<size_t>(n));
    }
    close(fd);
    return content;
}

size_t CountLines(const std::string &content)
{
    if (content.empty()) {
        return 0;
    }
    size_t count = 0;
    for (char c : content) {
        if (c == '\n') {
            count++;
        }
    }
    return count;
}

bool FileExists(const std::string &path)
{
    struct stat st;
    return stat(path.c_str(), &st) == 0;
}

// Recursively remove a directory tree (or a single file). Returns true when the
// path is gone, including the "nothing to remove" case.
bool RemoveDirRecursive(const std::string &path)
{
    if (path.empty()) {
        return false;
    }
    struct stat st;
    if (stat(path.c_str(), &st) != 0) {
        return true;
    }
    if (!S_ISDIR(st.st_mode)) {
        return unlink(path.c_str()) == 0;
    }
    DIR *dir = opendir(path.c_str());
    if (dir == nullptr) {
        return false;
    }
    struct dirent *entry = nullptr;
    while ((entry = readdir(dir)) != nullptr) {
        std::string name = entry->d_name;
        if (name != "." && name != "..") {
            RemoveDirRecursive(path + "/" + name);
        }
    }
    closedir(dir);
    return rmdir(path.c_str()) == 0;
}

std::string AuditDir()
{
    return std::string(TEST_BASE_DIR) + "/.audit/";
}

// dbPath must contain an "/el" segment so SqliteUtils::GetArea returns non-empty
// (e.g. "el2"); otherwise RdbDbLoggerManager::BuildAuditPath returns "" and
// audit.json is never written.
std::string DbPath()
{
    return std::string(TEST_BASE_DIR) + "/el2/database/test.db";
}

std::string DbDir()
{
    std::string path = DbPath();
    size_t pos = path.rfind('/');
    return (pos == std::string::npos) ? TEST_BASE_DIR : path.substr(0, pos);
}

std::string EventsLogPath()
{
    return AuditDir() + "events.log";
}

// Mirrors RdbDbLoggerManager::BuildAuditPath naming: {el}{dbName}_audit.json.
// Reuse SqliteUtils parsers (R10) so the path tracks DbPath() changes.
std::string AuditJsonPath()
{
    return AuditDir() + SqliteUtils::GetArea(DbPath()) +
        SqliteUtils::RemoveSuffix(StringUtils::ExtractFileName(DbPath())) + "_audit.json";
}

// After unlinking audit.json, stale async tasks from preceding test cases may
// still be queued in TaskExecutor (MAX_THREADS=2). When they execute they
// recreate audit.json via WithAuditRecord's read-modify-write, polluting the
// next test's baseline. Drain them by observing the file: if it reappears
// within the observation window, unlink again and restart the window. The file
// is considered drained only when it stays absent for the full window.
void DrainPendingAuditWrites()
{
    auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(WAIT_TIMEOUT_MS);
    auto observeEnd = std::chrono::steady_clock::now() + std::chrono::milliseconds(DRAIN_OBSERVE_MS);
    size_t prevLines = CountLines(ReadFileContent(EventsLogPath()));
    while (std::chrono::steady_clock::now() < deadline) {
        bool changed = false;
        if (FileExists(AuditJsonPath())) {
            unlink(AuditJsonPath().c_str());
            changed = true;
        }
        size_t curLines = CountLines(ReadFileContent(EventsLogPath()));
        if (curLines != prevLines) {
            prevLines = curLines;
            changed = true;
        }
        if (changed) {
            observeEnd = std::chrono::steady_clock::now() + std::chrono::milliseconds(DRAIN_OBSERVE_MS);
        } else if (std::chrono::steady_clock::now() >= observeEnd) {
            return;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(POLL_INTERVAL_MS));
    }
}

// Initialize both singleton managers via the public idempotent Init() (no private
// access, no friend). First call opens events.log fd + sets auditDir; later
// calls are no-ops. Truncate events.log in place so the singleton's O_APPEND fd
// stays valid (truncate does not change the inode) while clearing prior output.
void SetupAudit()
{
    MakeDirRecursive(AuditDir(), AUDIT_DIR_MODE);
    RdbAuditLoggerManager::GetInstance().Init(AuditDir());
    RdbDbLoggerManager::GetInstance().Init(AuditDir());
    DrainPendingAuditWrites();
    truncate(EventsLogPath().c_str(), 0);
    unlink(AuditJsonPath().c_str());
}

size_t WaitEventLines(size_t expected, int timeoutMs = WAIT_TIMEOUT_MS)
{
    auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeoutMs);
    while (std::chrono::steady_clock::now() < deadline) {
        if (CountLines(ReadFileContent(EventsLogPath())) >= expected) {
            return CountLines(ReadFileContent(EventsLogPath()));
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(POLL_INTERVAL_MS));
    }
    return CountLines(ReadFileContent(EventsLogPath()));
}

bool WaitFileExists(const std::string &path, int timeoutMs = WAIT_TIMEOUT_MS)
{
    auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeoutMs);
    while (std::chrono::steady_clock::now() < deadline) {
        if (FileExists(path)) {
            return true;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(POLL_INTERVAL_MS));
    }
    return FileExists(path);
}

// Poll until audit.json contains `key` (async Write*Sync lands), or timeout.
bool WaitJsonContains(const std::string &key, int timeoutMs = WAIT_TIMEOUT_MS)
{
    auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeoutMs);
    while (std::chrono::steady_clock::now() < deadline) {
        if (ReadFileContent(AuditJsonPath()).find(key) != NPOS) {
            return true;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(POLL_INTERVAL_MS));
    }
    return ReadFileContent(AuditJsonPath()).find(key) != NPOS;
}

RdbStoreConfig MakeAuditConfig()
{
    RdbStoreConfig config(DbPath());
    config.SetBundleName("audit_test_app");
    config.SetAuditEnabled(true);
    config.SetIntegrityCheck(IntegrityCheck::FULL);
    return config;
}
} // namespace

class AuditOpenCallback : public RdbOpenCallback {
public:
    int OnCreate(RdbStore &store) override
    {
        return store.ExecuteSql("CREATE TABLE IF NOT EXISTS users (id INTEGER PRIMARY KEY, name TEXT)");
    }
    int OnUpgrade(RdbStore &store, int oldVersion, int newVersion) override
    {
        return E_OK;
    }
};

class RdbAuditTest : public testing::Test {
public:
    static void SetUpTestCase(void)
    {
        RdbHelper::DeleteRdbStore(DbPath());
    }
    static void TearDownTestCase(void)
    {
        RdbHelper::DeleteRdbStore(DbPath());
    }

    void SetUp() override
    {
        RdbHelper::DeleteRdbStore(DbPath());
        MakeDirRecursive(TEST_BASE_DIR, AUDIT_DIR_MODE);
        MakeDirRecursive(DbDir(), AUDIT_DIR_MODE);
        SetupAudit();
    }

    void TearDown() override
    {
        RdbHelper::DeleteRdbStore(DbPath());
        // Safety net for the ResolveAuditDir probe cases (each case also cleans up
        // its own .probe/<case> subtree).
        RemoveDirRecursive(std::string(TEST_BASE_DIR) + "/.probe");
    }
};

// ===== Part 1: RdbAuditUtils pure logic (no I/O, no singleton) =====

/**
 * @tc.name: RdbAudit_ParseDropTruncate_001
 * @tc.desc: ParseDropTruncateOp classifies DROP/TRUNCATE TABLE; ParseDropTruncateTable extracts the name
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditTest, ParseDropTruncate_001, TestSize.Level0)
{
    EXPECT_EQ(RdbAuditUtils::ParseDropTruncateOp("DROP TABLE foo"), "DROP");
    EXPECT_EQ(RdbAuditUtils::ParseDropTruncateOp("DROP TABLE IF EXISTS foo"), "DROP");
    EXPECT_EQ(RdbAuditUtils::ParseDropTruncateOp("TRUNCATE TABLE bar"), "TRUNCATE");
    EXPECT_EQ(RdbAuditUtils::ParseDropTruncateOp("DROP INDEX idx"), "");
    EXPECT_EQ(RdbAuditUtils::ParseDropTruncateOp("DROP VIEW v1"), "");
    EXPECT_EQ(RdbAuditUtils::ParseDropTruncateTable("DROP TABLE foo"), "foo");
    EXPECT_EQ(RdbAuditUtils::ParseDropTruncateTable("DROP TABLE IF EXISTS foo"), "foo");
    EXPECT_EQ(RdbAuditUtils::ParseDropTruncateTable("TRUNCATE TABLE bar"), "bar");
    EXPECT_EQ(RdbAuditUtils::ParseDropTruncateTable("DROP TABLE"), "");
}

// ===== Part 2: AuditLogger On* direct API -> events.log / audit.json =====

/**
 * @tc.name: RdbAudit_OnOpenOk_003
 * @tc.desc: OnOpenOk writes OPEN event + lastOpen block
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditTest, OnOpenOk_003, TestSize.Level0)
{
    RdbAuditLoggerImpl logger;
    logger.OnOpenOk(DbPath(), false);
    EXPECT_EQ(WaitEventLines(1), 1);
    EXPECT_NE(ReadFileContent(EventsLogPath()).find("OPEN:"), NPOS);
    EXPECT_TRUE(WaitFileExists(AuditJsonPath()));
    EXPECT_NE(ReadFileContent(AuditJsonPath()).find("lastOpen"), NPOS);
}

/**
 * @tc.name: RdbAudit_OnOpenFail_004
 * @tc.desc: OnOpenFail writes OFAIL event with error context
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditTest, OnOpenFail_004, TestSize.Level0)
{
    RdbAuditLoggerImpl logger;
    logger.OnOpenFail(DbPath(), TEST_ERR_CODE, TEST_OS_ERRNO);
    EXPECT_EQ(WaitEventLines(1), 1);
    auto content = ReadFileContent(EventsLogPath());
    EXPECT_NE(content.find("OFAIL:"), NPOS);
    EXPECT_NE(content.find("rc=14"), NPOS);
    EXPECT_NE(content.find("os_errno=13"), NPOS);
}

/**
 * @tc.name: RdbAudit_OnSqlDelete_005
 * @tc.desc: DELETE with rows>0 writes SQL event immediately (no throttle)
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditTest, OnSqlDelete_005, TestSize.Level0)
{
    RdbAuditLoggerImpl logger;
    logger.OnSqlAudit(DbPath(), "DELETE", "", TEST_DELETE_ROWS);
    EXPECT_EQ(WaitEventLines(1), 1);
    auto content = ReadFileContent(EventsLogPath());
    EXPECT_NE(content.find("SQL:"), NPOS);
    EXPECT_NE(content.find("op=DELETE"), NPOS);
    EXPECT_NE(content.find("rows=5"), NPOS);
}

/**
 * @tc.name: RdbAudit_OnPragma_006
 * @tc.desc: OnPragma writes PRG event with sql + rc + result
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditTest, OnPragma_006, TestSize.Level0)
{
    RdbAuditLoggerImpl logger;
    logger.OnPragma(DbPath(), "PRAGMA integrity_check", RC_OK, "ok");
    EXPECT_EQ(WaitEventLines(1), 1);
    auto content = ReadFileContent(EventsLogPath());
    EXPECT_NE(content.find("PRG:"), NPOS);
    EXPECT_NE(content.find("rc=0"), NPOS);
    EXPECT_NE(content.find("result=ok"), NPOS);
}

/**
 * @tc.name: RdbAudit_OnCorrupt_007
 * @tc.desc: OnCorrupt writes corrupt block to audit.json
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditTest, OnCorrupt_007, TestSize.Level0)
{
    RdbAuditLoggerImpl logger;
    logger.OnCorrupt(DbPath(), TEST_CORRUPT_RC, RC_OK, "row missing from index");
    EXPECT_TRUE(WaitFileExists(AuditJsonPath()));
    auto json = ReadFileContent(AuditJsonPath());
    EXPECT_NE(json.find("corrupt"), NPOS);
    EXPECT_NE(json.find("row missing from index"), NPOS);
}

/**
 * @tc.name: RdbAudit_OnIoErrorAndDbDelete_008
 * @tc.desc: OnIoError writes ioError block and OnDbDelete writes dbDelete block to audit.json (async)
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditTest, OnIoErrorAndDbDelete_008, TestSize.Level0)
{
    RdbAuditLoggerImpl logger;
    logger.OnIoError("execute", DbPath(), TEST_IO_ERR_CODE, TEST_IO_OS_ERRNO);
    EXPECT_TRUE(WaitJsonContains("ioError"));
    logger.OnDbDelete(DbPath(), "delete_store");
    EXPECT_TRUE(WaitJsonContains("dbDelete"));
}

/**
 * @tc.name: RdbAudit_AuditDisabled_010
 * @tc.desc: auditEnabled=false: base RdbAuditLogger On* are no-ops, nothing written
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditTest, AuditDisabled_010, TestSize.Level0)
{
    size_t linesBefore = CountLines(ReadFileContent(EventsLogPath()));
    std::string jsonBefore = ReadFileContent(AuditJsonPath());
    RdbAuditLogger logger; // no-op base instance (audit disabled)
    logger.OnOpenOk(DbPath(), false);
    logger.OnOpenFail(DbPath(), TEST_ERR_CODE, TEST_OS_ERRNO);
    logger.OnSqlAudit(DbPath(), "DELETE", "", 1);
    logger.OnPragma(DbPath(), "PRAGMA integrity_check", RC_OK, "ok");
    logger.OnCorrupt(DbPath(), TEST_CORRUPT_RC, RC_OK, "detail");
    logger.OnIoError("execute", DbPath(), TEST_IO_ERR_CODE, TEST_IO_OS_ERRNO);
    logger.OnDbDelete(DbPath(), "delete_store");
    logger.OnTransaction(DbPath(), "BEGIN", RC_OK, true);
    EXPECT_EQ(CountLines(ReadFileContent(EventsLogPath())), linesBefore);
    EXPECT_EQ(ReadFileContent(AuditJsonPath()), jsonBefore);
}

// ===== Part 3: real DB integration (RdbHelper::GetRdbStore triggers audit) =====

/**
 * @tc.name: RdbAudit_RealDbOpen_011
 * @brief Wait for both the OPEN event and the asynchronously written lastOpen block.
 * @tc.desc: Real DB open writes OPEN event + lastOpen block
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditTest, RealDbOpen_011, TestSize.Level0)
{
    AuditOpenCallback cb;
    int err = E_OK;
    auto store = RdbHelper::GetRdbStore(MakeAuditConfig(), 1, cb, err);
    ASSERT_NE(store, nullptr);
    EXPECT_EQ(WaitEventLines(EVENT_LINES_OPEN), EVENT_LINES_OPEN);
    EXPECT_TRUE(WaitFileExists(AuditJsonPath()));
    EXPECT_TRUE(WaitJsonContains("lastOpen")) << "OPEN event was recorded but lastOpen was not written";
}

/**
 * @tc.name: RdbAudit_RealDbDelete_012
 * @tc.desc: Real DB INSERT+DELETE writes SQL event
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditTest, RealDbDelete_012, TestSize.Level0)
{
    AuditOpenCallback cb;
    int err = E_OK;
    auto store = RdbHelper::GetRdbStore(MakeAuditConfig(), 1, cb, err);
    ASSERT_NE(store, nullptr);
    ValuesBucket b;
    b.Put("id", 1);
    b.Put("name", "a");
    store->Insert("users", b);
    RdbPredicates p("users");
    p.EqualTo("id", 1);
    store->Delete(p);
    EXPECT_EQ(WaitEventLines(EVENT_LINES_OPEN_PLUS_OP), EVENT_LINES_OPEN_PLUS_OP);
    EXPECT_NE(ReadFileContent(EventsLogPath()).find("op=DELETE"), NPOS);
}

/**
 * @tc.name: RdbAudit_RealDbDropTable_013
 * @tc.desc: Real DB DROP TABLE writes SQL event with op=DROP
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditTest, RealDbDropTable_013, TestSize.Level0)
{
    AuditOpenCallback cb;
    int err = E_OK;
    auto store = RdbHelper::GetRdbStore(MakeAuditConfig(), 1, cb, err);
    ASSERT_NE(store, nullptr);
    store->ExecuteSql("DROP TABLE IF EXISTS users");
    EXPECT_EQ(WaitEventLines(EVENT_LINES_OPEN_PLUS_OP), EVENT_LINES_OPEN_PLUS_OP);
    EXPECT_NE(ReadFileContent(EventsLogPath()).find("op=DROP"), NPOS);
}

/**
 * @tc.name: RdbAudit_RealDbPragma_014
 * @tc.desc: Real DB PRAGMA integrity_check writes PRG event (open-time result=ok)
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditTest, RealDbPragma_014, TestSize.Level0)
{
    AuditOpenCallback cb;
    int err = E_OK;
    auto store = RdbHelper::GetRdbStore(MakeAuditConfig(), 1, cb, err);
    ASSERT_NE(store, nullptr);
    store->ExecuteSql("PRAGMA integrity_check");
    EXPECT_EQ(WaitEventLines(EVENT_LINES_OPEN_PLUS_OP), EVENT_LINES_OPEN_PLUS_OP);
    auto content = ReadFileContent(EventsLogPath());
    EXPECT_NE(content.find("PRG:"), NPOS);
    EXPECT_NE(content.find("result=ok"), NPOS);
}

/**
 * @tc.name: RdbAudit_RealDbDeleteStore_015
 * @tc.desc: DeleteRdbStore writes dbDelete block to audit.json
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditTest, RealDbDeleteStore_015, TestSize.Level0)
{
    {
        AuditOpenCallback cb;
        int err = E_OK;
        auto store = RdbHelper::GetRdbStore(MakeAuditConfig(), 1, cb, err);
        ASSERT_NE(store, nullptr);
    }
    EXPECT_TRUE(WaitFileExists(AuditJsonPath()));
    RdbHelper::DeleteRdbStore(MakeAuditConfig());
    EXPECT_TRUE(WaitJsonContains("dbDelete"));
}

/**
 * @tc.name: RdbAudit_RealDbAuditDisabled_016
 * @tc.desc: audit disabled: real DB open/insert/pragma produce no audit output
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditTest, RealDbAuditDisabled_016, TestSize.Level0)
{
    RdbStoreConfig config(DbPath());
    config.SetBundleName("audit_test_app");
    AuditOpenCallback cb;
    int err = E_OK;
    auto store = RdbHelper::GetRdbStore(config, 1, cb, err);
    ASSERT_NE(store, nullptr);
    size_t linesBefore = CountLines(ReadFileContent(EventsLogPath()));
    std::string jsonBefore = ReadFileContent(AuditJsonPath());
    ValuesBucket b;
    b.Put("id", 1);
    b.Put("name", "a");
    store->Insert("users", b);
    store->ExecuteSql("PRAGMA integrity_check");
    EXPECT_EQ(CountLines(ReadFileContent(EventsLogPath())), linesBefore);
    EXPECT_EQ(ReadFileContent(AuditJsonPath()), jsonBefore);
}

// ===== Part 4: singletons, DbInfoManager collectors, inodeChange block =====

/**
 * @tc.name: RdbAudit_OnSqlDropTruncate_017
 * @tc.desc: DROP/TRUNCATE are always logged regardless of rows
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditTest, OnSqlDropTruncate_017, TestSize.Level0)
{
    RdbAuditLoggerImpl logger;
    logger.OnSqlAudit(DbPath(), "", "DROP TABLE temp", RC_OK);
    logger.OnSqlAudit(DbPath(), "", "TRUNCATE TABLE temp2", RC_OK);
    EXPECT_EQ(WaitEventLines(EVENT_LINES_TWO_OPS), EVENT_LINES_TWO_OPS);
    auto content = ReadFileContent(EventsLogPath());
    EXPECT_NE(content.find("op=DROP"), NPOS);
    EXPECT_NE(content.find("op=TRUNCATE"), NPOS);
}

/**
 * @tc.name: RdbAudit_InodeChange_018
 * @tc.desc: RecordOpenSync writes inodeChange block when main file changes
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditTest, InodeChange_018, TestSize.Level0)
{
    LastOpenDbInfo info1;
    info1.main.db.node = INODE_BEFORE;
    info1.main.db.size = SIZE_BEFORE;
    info1.time = "2026-09-23 10:00:00.000";
    info1.callerInfo = RdbDbInfoManager::GetInstance().CollectCaller();
    RdbDbLoggerManager::GetInstance().RecordOpenSync(DbPath(), info1);
    EXPECT_TRUE(WaitFileExists(AuditJsonPath()));
    LastOpenDbInfo info2;
    info2.main.db.node = INODE_AFTER;
    info2.main.db.size = SIZE_AFTER;
    info2.time = "2026-09-23 11:00:00.000";
    info2.callerInfo = RdbDbInfoManager::GetInstance().CollectCaller();
    RdbDbLoggerManager::GetInstance().RecordOpenSync(DbPath(), info2);
    auto json = ReadFileContent(AuditJsonPath());
    EXPECT_NE(json.find("inodeChange"), NPOS);
    EXPECT_NE(json.find("before"), NPOS);
    EXPECT_NE(json.find("after"), NPOS);
    EXPECT_NE(json.find("changedFields"), NPOS);
}

/**
 * @tc.name: RdbAudit_DbInfoManager_019
 * @tc.desc: BuildLastOpen/CollectDbFileInfo/CollectCaller collect for a path
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditTest, DbInfoManager_019, TestSize.Level0)
{
    // DbPath does not exist yet -> collected file info is empty but valid.
    auto lastOpen = RdbDbInfoManager::GetInstance().BuildLastOpen(DbPath(), true);
    EXPECT_TRUE(lastOpen.main.IsEmpty());
    auto files = RdbDbInfoManager::GetInstance().CollectDbFileInfo(DbPath());
    EXPECT_TRUE(files.IsEmpty());
    auto caller = RdbDbInfoManager::GetInstance().CollectCaller();
    EXPECT_GE(caller.pid, 0);
}

/**
 * @tc.name: RdbAudit_ManagerState_020
 * @tc.desc: Manager IsInitialized + AppendEventSync sync write + INSERT throttle
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditTest, ManagerState_020, TestSize.Level0)
{
    EXPECT_TRUE(RdbAuditLoggerManager::GetInstance().IsInitialized());
    EXPECT_TRUE(RdbDbLoggerManager::GetInstance().IsInitialized());
    // AppendEventSync: synchronous write to events.log
    RdbAuditLoggerManager::GetInstance().AppendEventSync("{\"evt\":\"TEST\",\"v\":1}");
    EXPECT_NE(ReadFileContent(EventsLogPath()).find("\"evt\":\"TEST\""), NPOS);
    // OnSqlInsertThrottle: INSERT accumulated within 60s window, no events.log write (still 1 line)
    RdbAuditLoggerImpl logger;
    logger.OnSqlAudit(DbPath(), "INSERT", "", TEST_INSERT_ROWS);
    EXPECT_EQ(CountLines(ReadFileContent(EventsLogPath())), 1);
}

// ===== Part 5: coverage supplements (Create / BatchInsert / Update / Execute / ExecuteExt) =====

/**
 * @tc.name: RdbAudit_Create_021
 * @tc.desc: Create(true) returns Impl (writes events); Create(false) returns no-op base
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditTest, Create_021, TestSize.Level0)
{
    auto enabled = RdbAuditLogger::Create(true);
    enabled->OnOpenOk(DbPath(), false);
    EXPECT_EQ(WaitEventLines(1), 1);
    EXPECT_NE(ReadFileContent(EventsLogPath()).find("OPEN:"), NPOS);
    size_t before = CountLines(ReadFileContent(EventsLogPath()));
    auto disabled = RdbAuditLogger::Create(false);
    disabled->OnOpenOk(DbPath(), false);
    disabled->OnSqlAudit(DbPath(), "DELETE", "", 1);
    disabled->OnPragma(DbPath(), "PRAGMA integrity_check", RC_OK, "ok");
    disabled->OnTransaction(DbPath(), "BEGIN", RC_OK, true);
    EXPECT_EQ(CountLines(ReadFileContent(EventsLogPath())), before);
}

/**
 * @tc.name: RdbAudit_RealDbBatchInsert_022
 * @tc.desc: Real DB BatchInsert writes SQL event with op=BatchInsert
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditTest, RealDbBatchInsert_022, TestSize.Level0)
{
    AuditOpenCallback cb;
    int err = E_OK;
    auto store = RdbHelper::GetRdbStore(MakeAuditConfig(), 1, cb, err);
    ASSERT_NE(store, nullptr);
    std::vector<ValuesBucket> vbs;
    ValuesBucket b;
    b.Put("id", 1);
    b.Put("name", "a");
    vbs.push_back(std::move(b));
    store->BatchInsert("users", vbs);
    EXPECT_EQ(WaitEventLines(EVENT_LINES_OPEN_PLUS_OP), EVENT_LINES_OPEN_PLUS_OP);
    EXPECT_NE(ReadFileContent(EventsLogPath()).find("op=BatchInsert"), NPOS);
}

/**
 * @tc.name: RdbAudit_RealDbUpdate_023
 * @tc.desc: Real DB Update writes SQL event with op=UPDATE
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditTest, RealDbUpdate_023, TestSize.Level0)
{
    AuditOpenCallback cb;
    int err = E_OK;
    auto store = RdbHelper::GetRdbStore(MakeAuditConfig(), 1, cb, err);
    ASSERT_NE(store, nullptr);
    ValuesBucket b;
    b.Put("id", 1);
    b.Put("name", "a");
    store->Insert("users", b);
    ValuesBucket upd;
    upd.Put("name", "b");
    RdbPredicates p("users");
    p.EqualTo("id", 1);
    // Update goes through the 60s throttle; the 2nd update emits a THROTTLE
    // line (suppression starts), and flush is triggered when accumulatedRows
    // reaches FLUSH_THRESHOLD (1000). Exactly 1000 updates so no post-flush
    // THROTTLE from a reset entry.
    // events.log = 2 (open) + THROTTLE(1) + SQL flush(1) = 4.
    for (int i = 0; i < 1000; ++i) {
        store->Update(upd, p, ReturningConfig{});
    }
    EXPECT_EQ(WaitEventLines(EVENT_LINES_OPEN_PLUS_OP + 1, 10000), EVENT_LINES_OPEN_PLUS_OP + 1);
    auto content = ReadFileContent(EventsLogPath());
    EXPECT_NE(content.find("op=UPDATE"), NPOS);
    EXPECT_NE(content.find("THROTTLE:"), NPOS);
}

/**
 * @tc.name: RdbAudit_RealDbExecutePragma_024
 * @tc.desc: Real DB Execute(PRAGMA) writes PRG event (via Execute path)
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditTest, RealDbExecutePragma_024, TestSize.Level0)
{
    AuditOpenCallback cb;
    int err = E_OK;
    auto store = RdbHelper::GetRdbStore(MakeAuditConfig(), 1, cb, err);
    ASSERT_NE(store, nullptr);
    auto ret = store->Execute("PRAGMA integrity_check");
    EXPECT_EQ(ret.first, E_OK);
    EXPECT_EQ(WaitEventLines(EVENT_LINES_OPEN_PLUS_OP), EVENT_LINES_OPEN_PLUS_OP);
    EXPECT_NE(ReadFileContent(EventsLogPath()).find("PRG:"), NPOS);
}

/**
 * @tc.name: RdbAudit_RealDbExecuteDropTable_025
 * @tc.desc: Real DB Execute(DROP TABLE) writes SQL event with op=DROP (HandleDifferentSqlTypes)
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditTest, RealDbExecuteDropTable_025, TestSize.Level0)
{
    AuditOpenCallback cb;
    int err = E_OK;
    auto store = RdbHelper::GetRdbStore(MakeAuditConfig(), 1, cb, err);
    ASSERT_NE(store, nullptr);
    store->Execute("DROP TABLE IF EXISTS users");
    EXPECT_EQ(WaitEventLines(EVENT_LINES_OPEN_PLUS_OP), EVENT_LINES_OPEN_PLUS_OP);
    EXPECT_NE(ReadFileContent(EventsLogPath()).find("op=DROP"), NPOS);
}

/**
 * @tc.name: RdbAudit_RealDbExecuteExtDropTable_026
 * @tc.desc: Real DB ExecuteExt(DROP TABLE) writes SQL event with op=DROP (ExecuteExt path)
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditTest, RealDbExecuteExtDropTable_026, TestSize.Level0)
{
    AuditOpenCallback cb;
    int err = E_OK;
    auto store = RdbHelper::GetRdbStore(MakeAuditConfig(), 1, cb, err);
    ASSERT_NE(store, nullptr);
    store->ExecuteExt("DROP TABLE IF EXISTS users");
    EXPECT_EQ(WaitEventLines(EVENT_LINES_OPEN_PLUS_OP), EVENT_LINES_OPEN_PLUS_OP);
    EXPECT_NE(ReadFileContent(EventsLogPath()).find("op=DROP"), NPOS);
}

/**
 * @tc.name: Rdb_ResolveAuditDir_SaDirExists_027
 * @tc.desc: The SA uid directory pre-created by the data management service resolves
 *           to itself; this component creates no directory on the SA path.
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditTest, Rdb_ResolveAuditDir_SaDirExists_027, TestSize.Level1)
{
    // 1. Arrange: pre-create the SA <uid> directory; do not create the sandbox root
    std::string base = std::string(TEST_BASE_DIR) + "/.probe/027";
    std::string saRoot = base + "/sa";
    std::string appRoot = base + "/app";
    std::string saUidDir = saRoot + "/" + std::to_string(PROBE_UID);
    ASSERT_TRUE(MakeDirRecursive(saUidDir, AUDIT_DIR_MODE)) << "saUidDir=" << saUidDir;

    // 2. Act: resolve the audit directory
    std::string dir = ResolveAuditDir(saRoot, appRoot, PROBE_UID);

    // 3. Assert: the pre-created SA directory is returned; nothing else is created
    EXPECT_EQ(dir, saUidDir + "/") << "resolved=" << dir;
    EXPECT_FALSE(FileExists(appRoot)) << "app root must not be created";
    RemoveDirRecursive(base);
}

/**
 * @tc.name: Rdb_ResolveAuditDir_SaRootWithoutUidFallsToApp_028
 * @tc.desc: SA root exists but the uid directory is not pre-created, so the caller is
 *           not a registered SA and the app sandbox path is used instead.
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditTest, Rdb_ResolveAuditDir_SaRootWithoutUidFallsToApp_028, TestSize.Level1)
{
    // 1. Arrange: SA root without the uid directory; sandbox root exists
    std::string base = std::string(TEST_BASE_DIR) + "/.probe/028";
    std::string saRoot = base + "/sa";
    std::string appRoot = base + "/app";
    ASSERT_TRUE(MakeDirRecursive(saRoot, AUDIT_DIR_MODE)) << "saRoot=" << saRoot;
    ASSERT_TRUE(MakeDirRecursive(appRoot, AUDIT_DIR_MODE)) << "appRoot=" << appRoot;

    // 2. Act: resolve the audit directory
    std::string dir = ResolveAuditDir(saRoot, appRoot, PROBE_UID);

    // 3. Assert: root presence alone does not mark an SA (uid granularity); the
    // sandbox path wins and its rdb subdirectory is created
    EXPECT_EQ(dir, appRoot + "/rdb/") << "resolved=" << dir;
    EXPECT_TRUE(FileExists(appRoot + "/rdb")) << "rdb subdirectory should be created";
    EXPECT_FALSE(FileExists(saRoot + "/" + std::to_string(PROBE_UID))) << "uid dir must not be created";
    RemoveDirRecursive(base);
}

/**
 * @tc.name: Rdb_ResolveAuditDir_AppRootOnly_029
 * @tc.desc: Without any SA directory, an existing app sandbox log root resolves to the
 *           sandbox rdb subdirectory, which this component creates.
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditTest, Rdb_ResolveAuditDir_AppRootOnly_029, TestSize.Level1)
{
    // 1. Arrange: app sandbox root only
    std::string base = std::string(TEST_BASE_DIR) + "/.probe/029";
    std::string saRoot = base + "/sa";
    std::string appRoot = base + "/app";
    ASSERT_TRUE(MakeDirRecursive(appRoot, AUDIT_DIR_MODE)) << "appRoot=" << appRoot;

    // 2. Act: resolve the audit directory
    std::string dir = ResolveAuditDir(saRoot, appRoot, PROBE_UID);

    // 3. Assert: sandbox path is returned with the rdb subdirectory created
    EXPECT_EQ(dir, appRoot + "/rdb/") << "resolved=" << dir;
    EXPECT_TRUE(FileExists(appRoot + "/rdb")) << "rdb subdirectory should be created";
    RemoveDirRecursive(base);
}

/**
 * @tc.name: Rdb_ResolveAuditDir_NoRootsDisabled_030
 * @tc.desc: Neither the SA directory nor the app sandbox root exists: the SA is
 *           completely unknown to the data management service and resolution is "".
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditTest, Rdb_ResolveAuditDir_NoRootsDisabled_030, TestSize.Level3)
{
    // 1. Arrange: neither root exists
    std::string base = std::string(TEST_BASE_DIR) + "/.probe/030";
    std::string saRoot = base + "/sa";
    std::string appRoot = base + "/app";

    // 2. Act: resolve the audit directory
    std::string dir = ResolveAuditDir(saRoot, appRoot, PROBE_UID);

    // 3. Assert: empty result (audit disabled) and no directory is created
    EXPECT_TRUE(dir.empty()) << "resolved=" << dir;
    EXPECT_FALSE(FileExists(saRoot)) << "sa root must not be created";
    EXPECT_FALSE(FileExists(appRoot)) << "app root must not be created";
    RemoveDirRecursive(base);
}

/**
 * @tc.name: Rdb_ResolveAuditDir_SaPathIsFileFallsToApp_031
 * @tc.desc: The SA uid path exists but is a regular file, which does not count as a
 *           directory, so resolution degrades to the app sandbox path.
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditTest, Rdb_ResolveAuditDir_SaPathIsFileFallsToApp_031, TestSize.Level3)
{
    // 1. Arrange: uid path occupied by a regular file; sandbox root exists
    std::string base = std::string(TEST_BASE_DIR) + "/.probe/031";
    std::string saRoot = base + "/sa";
    std::string appRoot = base + "/app";
    ASSERT_TRUE(MakeDirRecursive(saRoot, AUDIT_DIR_MODE)) << "saRoot=" << saRoot;
    std::string uidFile = saRoot + "/" + std::to_string(PROBE_UID);
    int fd = open(uidFile.c_str(), O_CREAT | O_WRONLY, S_IRUSR | S_IWUSR);
    ASSERT_GE(fd, 0) << "uidFile=" << uidFile;
    close(fd);
    ASSERT_TRUE(MakeDirRecursive(appRoot, AUDIT_DIR_MODE)) << "appRoot=" << appRoot;

    // 2. Act: resolve the audit directory
    std::string dir = ResolveAuditDir(saRoot, appRoot, PROBE_UID);

    // 3. Assert: a non-directory uid path is ignored; the sandbox path is used
    EXPECT_EQ(dir, appRoot + "/rdb/") << "resolved=" << dir;
    RemoveDirRecursive(base);
}

/**
 * @tc.name: Rdb_ResolveAuditDir_AppRootIsFile_032
 * @tc.desc: The app sandbox log root exists but is a regular file, which does not
 *           count as a directory, so resolution returns "" (audit disabled).
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditTest, Rdb_ResolveAuditDir_AppRootIsFile_032, TestSize.Level3)
{
    // 1. Arrange: app root occupied by a regular file; no SA uid directory
    std::string base = std::string(TEST_BASE_DIR) + "/.probe/032";
    std::string saRoot = base + "/sa";
    std::string appRoot = base + "/app";
    ASSERT_TRUE(MakeDirRecursive(base, AUDIT_DIR_MODE)) << "base=" << base;
    int fd = open(appRoot.c_str(), O_CREAT | O_WRONLY, S_IRUSR | S_IWUSR);
    ASSERT_GE(fd, 0) << "appRoot=" << appRoot;
    close(fd);

    // 2. Act: resolve the audit directory
    std::string dir = ResolveAuditDir(saRoot, appRoot, PROBE_UID);

    // 3. Assert: a non-directory app root is ignored; nothing is created
    EXPECT_TRUE(dir.empty()) << "resolved=" << dir;
    EXPECT_FALSE(FileExists(appRoot + "/rdb")) << "rdb subdirectory must not be created";
    RemoveDirRecursive(base);
}

/**
 * @tc.name: Rdb_ResolveAuditDir_MkdirFailsDisabled_033
 * @tc.desc: When creating the sandbox rdb subdirectory fails (app root nested so deep
 *           that appending "/rdb" exceeds PATH_MAX, mkdir returns ENAMETOOLONG),
 *           resolution returns "" (audit disabled).
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditTest, Rdb_ResolveAuditDir_MkdirFailsDisabled_033, TestSize.Level3)
{
    // 1. Arrange: an app root whose length is close to PATH_MAX, so the rdb
    //    subdirectory path (app root + "/rdb/") exceeds the limit and mkdir fails
    //    with ENAMETOOLONG instead of EEXIST
    const std::string segment = "/nnnnnnnnnnnnnnnnnnnn"; // 1 + 20 = 21 chars
    const size_t targetLen = PATH_MAX - 3; // stat-able root, subdirectory path overflows
    std::string base = std::string(TEST_BASE_DIR) + "/.probe/033";
    std::string saRoot = base + "/sa";
    std::string appRoot = base;
    while (appRoot.size() + segment.size() <= targetLen) {
        appRoot += segment;
    }
    if (appRoot.size() < targetLen) {
        appRoot += "/" + std::string(targetLen - appRoot.size() - 1, 'n');
    }
    ASSERT_EQ(appRoot.size(), targetLen) << "appRoot len=" << appRoot.size();
    ASSERT_TRUE(MakeDirRecursive(appRoot, AUDIT_DIR_MODE)) << "appRoot too deep to create";

    // 2. Act: resolve the audit directory (mkdir of the rdb subdirectory fails)
    std::string dir = ResolveAuditDir(saRoot, appRoot, PROBE_UID);

    // 3. Assert: the failed mkdir disables audit and creates nothing
    EXPECT_TRUE(dir.empty()) << "resolved=" << dir;
    EXPECT_FALSE(FileExists(appRoot + "/rdb")) << "rdb subdirectory must not be created";
    RemoveDirRecursive(base);
}

