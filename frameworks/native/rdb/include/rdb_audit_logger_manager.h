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

#ifndef RDB_AUDIT_LOGGER_MANAGER_H
#define RDB_AUDIT_LOGGER_MANAGER_H

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <sys/stat.h>

namespace OHOS {
namespace NativeRdb {

// Directory mode for audit subdirectories: owner+group rwx, others no access.
// Directories require execute (x) permission to be traversable and to allow
// file creation inside; 0660 (rw-rw----) lacks x and would block file creation.
constexpr mode_t AUDIT_DIR_MODE = 0770;

// Size cap of one events.log file; the pair (events.log + events.1.log) bounds the
// audit trail on disk at twice this value. Injected per root via Init so tests (and
// later root-specific values) can use a different cap.
constexpr size_t AUDIT_MAX_LOG_SIZE = 256 * 1024; // 256 KB per log file

// Singleton owning the events.log persistence (the append-only jsonl audit
// trail). This object operates ONLY on events.log (+ events.lock); the four
// overwrite blocks of audit.json are handled by the separate RdbDbLoggerManager.
// Both share the same audit root directory, which the RdbAuditLogger façade
// probes once and passes in via Init (per confirmed design).
//
// Writes are best-effort and asynchronous (TaskExecutor), never blocking the DB
// caller. Callers dispatch the entire pipeline (data collection + JSON building
// + file write) onto the executor thread themselves; AppendEventSync is the
// synchronous write used inside that pipeline.
//
// Directory layout (resolved by the façade via ResolveAuditDir):
//   SA:  /data/log/hiaudit/rdb/{uid}/ — pre-created by the data management service
//        for SAs it is aware of; probed only, never created by this component.
//   App: /data/storage/el2/log/rdb/   — sandbox-private; the rdb subdirectory is
//        created by this component (no one else will provide it inside the sandbox).
// Files: events.log, events.1.log, events.lock
class RdbAuditLoggerManager {
public:
    static RdbAuditLoggerManager &GetInstance();
    ~RdbAuditLoggerManager();
    RdbAuditLoggerManager(const RdbAuditLoggerManager &) = delete;
    RdbAuditLoggerManager &operator=(const RdbAuditLoggerManager &) = delete;

    // Receive the resolved audit root directory from the façade. Idempotent (the
    // first call wins). maxLogSize overrides the per-file size cap (tests inject a
    // small cap to exercise rotation; production uses AUDIT_MAX_LOG_SIZE).
    void Init(const std::string &auditDir, size_t maxLogSize = AUDIT_MAX_LOG_SIZE);

    bool IsInitialized() const { return initialized_.load(std::memory_order_acquire); }

    // Synchronous append of a jsonl line to events.log. Called from inside an
    // executor task — not intended for direct caller use.
    void AppendEventSync(const std::string &jsonLine);

    // Convenience: build an IGR log line and append it asynchronously.
    // Convenience: build a PRG log line (PRAGMA statement + rc) and append asynchronously.
    void OnPragma(const std::string &dbPath, const std::string &sql, int rc, const std::string &result);

private:
    RdbAuditLoggerManager();

    void MaybeRotateLog();
    void WriteLineLocked(const std::string &line);

    std::string auditDir_;
    size_t maxLogSize_ = AUDIT_MAX_LOG_SIZE; // per-file size cap, injected via Init
    int writeFd_ = -1;  // persistent fd for events.log
    int lockFd_ = -1;  // persistent fd for events.lock (cross-process)
    std::atomic<bool> initialized_ = false;
    // Rate limit: at most 60 lines per second. Excess lines are dropped; one
    // RATE_LIMIT summary line replaces all dropped lines at the next window start.
    int64_t rateLimitWindowStart_ = 0;
    size_t rateLimitCount_ = 0;
    size_t droppedCount_ = 0;
    mutable std::mutex mutex_;
};

} // namespace NativeRdb
} // namespace OHOS

#endif // RDB_AUDIT_LOGGER_MANAGER_H
