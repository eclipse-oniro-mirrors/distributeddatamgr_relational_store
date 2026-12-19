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

#define LOG_TAG "RdbAuditLoggerManager"
#include "rdb_audit_logger_manager.h"

#include <algorithm>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cerrno>
#include <chrono>
#include <cstring>
#include <sstream>

#include "logger.h"
#include "rdb_db_info_manager.h"
#include "rdb_time_utils.h"
#include "sqlite_utils.h"
#include "string_utils.h"
#include "task_executor.h"

namespace OHOS {
namespace NativeRdb {
using namespace OHOS::Rdb;

namespace {
constexpr const char *EVENTS_LOG = "events.log";
constexpr const char *EVENTS_LOG_1 = "events.1.log";
constexpr const char *EVENTS_LOCK = "events.lock";
// Length of the "YYYY-" year prefix in "YYYY-MM-DD HH:MM:SS.mmm" (stripped by TsLog).
constexpr size_t YEAR_PREFIX_LEN = 5;

constexpr uint64_t AUDIT_FD_TAG_ID = 0xD001650;
const uint64_t AUDIT_FD_TAG = fdsan_create_owner_tag(FDSAN_OWNER_TYPE_FILE, AUDIT_FD_TAG_ID);

// Hard rate limit: at most 60 lines written to events.log per second.
constexpr int64_t RATE_LIMIT_WINDOW_MS = 1000;
constexpr size_t RATE_LIMIT_MAX_LINES = 60;

int64_t NowMs()
{
    auto dur = std::chrono::steady_clock::now().time_since_epoch();
    return std::chrono::duration_cast<std::chrono::milliseconds>(dur).count();
}

// hilog-style timestamp: "MM-DD HH:MM:SS.mmm" (strip the year prefix).
std::string TsLog()
{
    std::string ts = RdbTimeUtils::GetCurSysTimeWithMs();
    return ts.size() > YEAR_PREFIX_LEN ? ts.substr(YEAR_PREFIX_LEN) : ts;
}

std::string BuildPragmaLine(
    const std::string &dbPath, const std::string &sql, int rc, const std::string &result)
{
    std::string ts = TsLog();
    auto caller = RdbDbInfoManager::GetInstance().CollectCaller();
    std::string dbName = SqliteUtils::Anonymous(StringUtils::ExtractFileName(dbPath));
    std::ostringstream os;
    os << ts << " " << caller.pid << " " << caller.tid << " PRG:"
       << " db=" << dbName << " sql=" << SqliteUtils::SqlAnonymous(sql)
       << " rc=" << rc << " result=" << result;
    return os.str();
}

std::string BuildRateLimitLine(size_t dropped)
{
    std::string ts = TsLog();
    auto caller = RdbDbInfoManager::GetInstance().CollectCaller();
    std::ostringstream os;
    os << ts << " " << caller.pid << " " << caller.tid << " RATE_LIMIT:"
       << " dropped=" << dropped;
    return os.str();
}

// Replace embedded newlines with spaces so a single events.log line cannot be
// split into forged lines by field content containing 0x0A / 0x0D (AUD-3).
std::string SanitizeOneLine(const std::string &line)
{
    std::string safe = line;
    std::replace(safe.begin(), safe.end(), '\n', ' ');
    std::replace(safe.begin(), safe.end(), '\r', ' ');
    return safe;
}
} // namespace

RdbAuditLoggerManager &RdbAuditLoggerManager::GetInstance()
{
    static RdbAuditLoggerManager instance;
    return instance;
}

RdbAuditLoggerManager::RdbAuditLoggerManager() {}

RdbAuditLoggerManager::~RdbAuditLoggerManager()
{
    if (lockFd_ >= 0) {
        fdsan_close_with_tag(lockFd_, AUDIT_FD_TAG);
        lockFd_ = -1;
    }
    if (writeFd_ >= 0) {
        fdsan_close_with_tag(writeFd_, AUDIT_FD_TAG);
        writeFd_ = -1;
    }
}

void RdbAuditLoggerManager::Init(const std::string &auditDir, size_t maxLogSize)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (initialized_.load(std::memory_order_acquire)) {
        return;
    }
    if (auditDir.empty()) {
        return;
    }
    auditDir_ = auditDir;
    maxLogSize_ = maxLogSize;
    std::string logPath = auditDir_ + EVENTS_LOG;
    writeFd_ = open(logPath.c_str(), O_WRONLY | O_CREAT | O_APPEND, S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP);
    if (writeFd_ < 0) {
        LOG_ERROR("Init: failed to open audit log, path=%{public}s, errno=%{public}d", logPath.c_str(), errno);
        auditDir_.clear();
        return;
    }
    fdsan_exchange_owner_tag(writeFd_, 0, AUDIT_FD_TAG);
    lockFd_ = open((auditDir_ + EVENTS_LOCK).c_str(),
        O_WRONLY | O_CREAT, S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP);
    if (lockFd_ >= 0) {
        fdsan_exchange_owner_tag(lockFd_, 0, AUDIT_FD_TAG);
    }
    initialized_.store(true, std::memory_order_release);
}

void RdbAuditLoggerManager::AppendEventSync(const std::string &jsonLine)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_.load(std::memory_order_acquire) || writeFd_ < 0 || jsonLine.empty()) {
        return;
    }
    int64_t now = NowMs();
    if (now - rateLimitWindowStart_ >= RATE_LIMIT_WINDOW_MS) {
        // Window expired. If lines were dropped, emit one summary line that
        // replaces all the dropped lines.
        if (droppedCount_ > 0) {
            WriteLineLocked(BuildRateLimitLine(droppedCount_));
            rateLimitCount_ = 1;
        } else {
            rateLimitCount_ = 0;
        }
        rateLimitWindowStart_ = now;
        droppedCount_ = 0;
    }
    if (rateLimitCount_ >= RATE_LIMIT_MAX_LINES) {
        droppedCount_++;
        return;
    }
    rateLimitCount_++;
    WriteLineLocked(jsonLine);
}

void RdbAuditLoggerManager::WriteLineLocked(const std::string &line)
{
    // Non-blocking flock: never block the TaskExecutor thread (AUD-2).
    if (lockFd_ >= 0 && flock(lockFd_, LOCK_EX | LOCK_NB) != 0) {
        LOG_WARN("AppendEventSync: flock LOCK_EX|NB failed, errno=%{public}d", errno);
    }
    MaybeRotateLog();
    std::string buf = SanitizeOneLine(line) + "\n";
    size_t total = 0;
    while (total < buf.size()) {
        ssize_t n = write(writeFd_, buf.data() + total, buf.size() - total);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            LOG_ERROR("AppendEventSync: write failed, fd=%{public}d, errno=%{public}d", writeFd_, errno);
            break;
        }
        total += static_cast<size_t>(n);
    }
    if (lockFd_ >= 0) {
        flock(lockFd_, LOCK_UN);
    }
}

void RdbAuditLoggerManager::OnPragma(
    const std::string &dbPath, const std::string &sql, int rc, const std::string &result)
{
    auto executor = TaskExecutor::GetInstance().GetExecutor();
    if (executor == nullptr) {
        return;
    }
    executor->Execute([dbPath, sql, rc, result, this]() {
        AppendEventSync(BuildPragmaLine(dbPath, sql, rc, result));
    });
}

void RdbAuditLoggerManager::MaybeRotateLog()
{
    struct stat st;
    if (fstat(writeFd_, &st) != 0 || static_cast<size_t>(st.st_size) < maxLogSize_) {
        return;
    }
    fdsan_close_with_tag(writeFd_, AUDIT_FD_TAG);
    writeFd_ = -1;
    std::string logPath = auditDir_ + EVENTS_LOG;
    std::string log1Path = auditDir_ + EVENTS_LOG_1;
    if (remove(log1Path.c_str()) != 0 && errno != ENOENT) {
        LOG_ERROR("MaybeRotateLog: remove old events.1.log failed, errno=%{public}d", errno);
    }
    bool rotated = (rename(logPath.c_str(), log1Path.c_str()) == 0);
    if (!rotated) {
        LOG_ERROR("MaybeRotateLog: rename failed, errno=%{public}d", errno);
    }
    int openFlags = rotated ? (O_CREAT | O_TRUNC | O_APPEND | O_RDWR)
                            : (O_CREAT | O_APPEND | O_RDWR);
    writeFd_ = open(logPath.c_str(), openFlags, S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP);
    if (writeFd_ < 0) {
        LOG_ERROR("MaybeRotateLog: reopen events.log failed, errno=%{public}d", errno);
        return;
    }
    fdsan_exchange_owner_tag(writeFd_, 0, AUDIT_FD_TAG);
    if (!rotated) {
        // Fallback: the archive rename failed, so cap the active file in place by
        // truncating it. Audit is best-effort and the size cap wins over history;
        // the file keeps receiving events and the next threshold crossing retries
        // the rename. Only truncate while still oversized, so a file freshly
        // recreated by another process's rotation is left intact.
        struct stat rst;
        if (fstat(writeFd_, &rst) == 0 && static_cast<size_t>(rst.st_size) >= maxLogSize_
            && ftruncate(writeFd_, 0) != 0) {
            LOG_ERROR("MaybeRotateLog: fallback truncate failed, errno=%{public}d", errno);
        }
    }
}

} // namespace NativeRdb
} // namespace OHOS
