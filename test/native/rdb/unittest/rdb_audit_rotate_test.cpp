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

#include <fcntl.h>
#include <gtest/gtest.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cstdint>
#include <cerrno>
#include <string>

#include "rdb_audit_logger_manager.h"

using namespace testing::ext;
using namespace OHOS::NativeRdb;

namespace {
constexpr const char *ROTATE_BASE_DIR = "/data/test/rdb_audit";
// Small per-file cap so rotation triggers after a handful of lines; every case
// stays far below the 60 lines/s rate limit even when all cases share one window.
constexpr size_t ROTATE_MAX_LOG_SIZE = 256;
constexpr size_t READ_BUF_SIZE = 4096;
// Loop bound for filling events.log past the cap; with ~50-byte lines five
// iterations are enough, the bound only stops a degenerate run.
constexpr int FILL_LINE_BOUND = 20;
const std::string::size_type NPOS = std::string::npos;

std::string RotateDir()
{
    return std::string(ROTATE_BASE_DIR) + "/.rotate/";
}

std::string EventsLogPath()
{
    return RotateDir() + "events.log";
}

std::string EventsLog1Path()
{
    return RotateDir() + "events.1.log";
}

// ~50 bytes per line so the cap is crossed after a few iterations.
std::string RotateLine(const std::string &tag, int index)
{
    return tag + " padding line for events.log rotation test " + std::to_string(index);
}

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

bool IsDirectory(const std::string &path)
{
    struct stat st;
    return stat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

size_t FileSize(const std::string &path)
{
    struct stat st;
    if (stat(path.c_str(), &st) != 0) {
        return 0;
    }
    return static_cast<size_t>(st.st_size);
}

// Append lines until events.log exceeds the size cap. Returns the line count
// written. No rotation happens inside the loop: each append starts while the
// on-disk size is still below the cap (the loop condition).
int FillPastCap(const std::string &tag)
{
    int count = 0;
    while (count < FILL_LINE_BOUND && FileSize(EventsLogPath()) < ROTATE_MAX_LOG_SIZE) {
        RdbAuditLoggerManager::GetInstance().AppendEventSync(RotateLine(tag, count));
        count++;
    }
    return count;
}

// events.1.log may be a leftover archive file or the non-empty directory planted
// by the rename-failure case (guard file inside); remove either shape.
void RemoveEventsLog1()
{
    struct stat st;
    if (stat(EventsLog1Path().c_str(), &st) != 0) {
        return;
    }
    if (S_ISDIR(st.st_mode)) {
        unlink((EventsLog1Path() + "/keep").c_str());
        rmdir(EventsLog1Path().c_str());
    } else {
        unlink(EventsLog1Path().c_str());
    }
}

// Per-case reset: the singleton (first Init wins) keeps its O_APPEND fd on the
// events.log inode, so truncate in place instead of unlink; remove the archive.
void ResetRotateFiles()
{
    RemoveEventsLog1();
    truncate(EventsLogPath().c_str(), 0);
}
} // namespace

class RdbAuditRotateTest : public testing::Test {
public:
    void SetUp() override
    {
        MakeDirRecursive(RotateDir(), AUDIT_DIR_MODE);
        // First call in this process wins (small cap injected for rotation tests);
        // later calls with identical arguments are no-ops.
        RdbAuditLoggerManager::GetInstance().Init(RotateDir(), ROTATE_MAX_LOG_SIZE);
        ResetRotateFiles();
    }

    void TearDown() override
    {
        ResetRotateFiles();
    }
};

/**
 * @tc.name: Rdb_RotateLog_NormalRotation_001
 * @tc.desc: When events.log exceeds the size cap, the next append archives it to
 *           events.1.log and starts a fresh events.log containing only the trigger line.
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditRotateTest, Rdb_RotateLog_NormalRotation_001, TestSize.Level0)
{
    // 1. Arrange: fill events.log past the 256-byte cap
    int filled = FillPastCap("case001");
    ASSERT_GT(filled, 0) << "fill loop wrote nothing";
    ASSERT_GE(FileSize(EventsLogPath()), ROTATE_MAX_LOG_SIZE) <<
        "size=" << FileSize(EventsLogPath());
    ASSERT_FALSE(FileExists(EventsLog1Path())) << "no archive before first rotation";

    // 2. Act: the next append triggers the rotation
    RdbAuditLoggerManager::GetInstance().AppendEventSync("first rotation trigger line padding");

    // 3. Assert: old lines archived, fresh events.log holds only the trigger line
    std::string archived = ReadFileContent(EventsLog1Path());
    EXPECT_NE(archived.find("case001"), NPOS) << "archived=" << archived;
    EXPECT_EQ(CountLines(archived), static_cast<size_t>(filled)) << "archived=" << archived;
    std::string active = ReadFileContent(EventsLogPath());
    EXPECT_EQ(CountLines(active), 1) << "active=" << active;
    EXPECT_NE(active.find("trigger"), NPOS) << "active=" << active;
}

/**
 * @tc.name: Rdb_RotateLog_SingleArchiveReplaced_002
 * @tc.desc: A second rotation replaces the single events.1.log archive instead of
 *           stacking archives.
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditRotateTest, Rdb_RotateLog_SingleArchiveReplaced_002, TestSize.Level1)
{
    // 1. Arrange: first generation archived by the first rotation, then a second
    //    generation fills the active file past the cap again
    FillPastCap("gen1");
    RdbAuditLoggerManager::GetInstance().AppendEventSync("first rotation trigger line padding");
    ASSERT_TRUE(FileExists(EventsLog1Path())) << "first rotation must have archived";
    FillPastCap("gen2");

    // 2. Act: the next append triggers the second rotation
    RdbAuditLoggerManager::GetInstance().AppendEventSync("second rotation trigger line padding");

    // 3. Assert: the archive holds the latest generation only (single archive,
    //    replaced — plus the previous trigger line at the rotation boundary);
    //    the active log is fresh
    std::string archived = ReadFileContent(EventsLog1Path());
    EXPECT_NE(archived.find("gen2"), NPOS) << "archived=" << archived;
    EXPECT_EQ(archived.find("gen1"), NPOS) << "old archive must be replaced, archived=" << archived;
    std::string active = ReadFileContent(EventsLogPath());
    EXPECT_EQ(CountLines(active), 1) << "active=" << active;
    EXPECT_NE(active.find("second rotation trigger"), NPOS) << "active=" << active;
}

/**
 * @tc.name: Rdb_RotateLog_RenameFailFallbackTruncates_003
 * @tc.desc: When events.log exceeds the cap and the rotation rename fails, the
 *           fallback truncates the oversized active file so it stays bounded and
 *           keeps receiving events; the failed archive is not clobbered.
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditRotateTest, Rdb_RotateLog_RenameFailFallbackTruncates_003, TestSize.Level0)
{
    // 1. Arrange: plant events.1.log as a non-empty directory — remove() falls back
    //    to rmdir() on directories and fails with ENOTEMPTY, and rename() of a file
    //    onto a directory fails with EISDIR, so both rotation steps fail
    //    deterministically; fill events.log past the cap
    ASSERT_EQ(mkdir(EventsLog1Path().c_str(), AUDIT_DIR_MODE), 0) << "path=" << EventsLog1Path();
    int guardFd = open((EventsLog1Path() + "/keep").c_str(), O_CREAT | O_WRONLY, S_IRUSR | S_IWUSR);
    ASSERT_GE(guardFd, 0) << "guard=" << EventsLog1Path() << "/keep";
    close(guardFd);
    int filled = FillPastCap("stuckgen");
    ASSERT_GT(filled, 0) << "fill loop wrote nothing";
    ASSERT_GE(FileSize(EventsLogPath()), ROTATE_MAX_LOG_SIZE) <<
        "size=" << FileSize(EventsLogPath());

    // 2. Act: the next append attempts rotation (rename fails) and must fall back
    //    to truncating the oversized active file
    RdbAuditLoggerManager::GetInstance().AppendEventSync("rename failure trigger line padding");

    // 3. Assert: the active file was truncated and the trigger line starts at
    //    offset 0; the planted directory is untouched; further appends still land
    EXPECT_LT(FileSize(EventsLogPath()), ROTATE_MAX_LOG_SIZE) <<
        "size=" << FileSize(EventsLogPath());
    std::string active = ReadFileContent(EventsLogPath());
    EXPECT_EQ(active.find("rename failure trigger"), 0u) << "trigger must start the file, active=" << active;
    EXPECT_EQ(CountLines(active), 1) << "active=" << active;
    EXPECT_TRUE(IsDirectory(EventsLog1Path())) << "planted directory must stay untouched";
    RdbAuditLoggerManager::GetInstance().AppendEventSync("post fallback line padding");
    std::string after = ReadFileContent(EventsLogPath());
    EXPECT_EQ(CountLines(after), 2) << "after=" << after;
    EXPECT_NE(after.find("post fallback"), NPOS) << "after=" << after;
}

/**
 * @tc.name: Rdb_RotateLog_PathVanishedNoTruncate_004
 * @tc.desc: When the events.log path was already rotated away by another process
 *           (rename fails ENOENT), the freshly reopened file is below the cap and the
 *           fallback must not truncate it.
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditRotateTest, Rdb_RotateLog_PathVanishedNoTruncate_004, TestSize.Level1)
{
    // 1. Arrange: fill past the cap, then unlink the path — the singleton's fd still
    //    refers to the old oversized inode, so the rotation threshold still passes
    int filled = FillPastCap("vanished");
    ASSERT_GT(filled, 0) << "fill loop wrote nothing";
    ASSERT_GE(FileSize(EventsLogPath()), ROTATE_MAX_LOG_SIZE) <<
        "size=" << FileSize(EventsLogPath());
    ASSERT_EQ(unlink(EventsLogPath().c_str()), 0) << "path=" << EventsLogPath();

    // 2. Act: the next append attempts rotation; rename fails ENOENT and reopen
    //    creates a fresh (empty, below-cap) events.log
    RdbAuditLoggerManager::GetInstance().AppendEventSync("path vanished trigger line padding");

    // 3. Assert: the fresh file is left intact (no truncate) and holds only the
    //    trigger line; no archive appears
    std::string active = ReadFileContent(EventsLogPath());
    EXPECT_EQ(CountLines(active), 1) << "active=" << active;
    EXPECT_NE(active.find("path vanished trigger"), NPOS) << "active=" << active;
    EXPECT_LT(FileSize(EventsLogPath()), ROTATE_MAX_LOG_SIZE) <<
        "size=" << FileSize(EventsLogPath());
    EXPECT_FALSE(FileExists(EventsLog1Path())) << "no archive on ENOENT rename";
}
