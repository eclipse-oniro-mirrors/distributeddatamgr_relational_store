 */

#ifndef RDB_DB_LOGGER_MANAGER_H
#define RDB_DB_LOGGER_MANAGER_H

#include <atomic>
#include <cstdint>
#include <functional>
#include <mutex>
#include <string>

#include "rdb_db_info_record.h"

namespace OHOS {
namespace NativeRdb {

// Singleton owning the audit.json persistence for the four overwrite blocks:
// lastOpen / ioError / dbDelete / inodeChange / corrupt. This object operates ONLY on
// audit.json (and its per-db lock file); events.log is handled by the separate
// RdbAuditLoggerManager. Both share the same audit root directory, which the
// RdbAuditLogger façade probes once and passes in via Init (per confirmed design).
//
// Per-database file naming (derived from dbPath):
//   audit json:  {auditDir}/{el}{dbName}_audit.json
//   audit lock:  {auditDir}/{el}{dbName}_audit.lock   (fresh fd per write)
//
// Writes are best-effort and asynchronous (TaskExecutor), never blocking the DB
// caller.
class RdbDbLoggerManager {
public:
    static RdbDbLoggerManager &GetInstance();
    ~RdbDbLoggerManager();
    RdbDbLoggerManager(const RdbDbLoggerManager &) = delete;
    RdbDbLoggerManager &operator=(const RdbDbLoggerManager &) = delete;

    // Receive the probed audit root directory from the façade. Idempotent.
    void Init(const std::string &auditDir);

    bool IsInitialized() const { return initialized_.load(std::memory_order_acquire); }

    // Synchronous audit.json writes. Called from inside an executor task.
    void RecordOpenSync(const std::string &dbPath, const LastOpenDbInfo &lastOpen);
    void WriteIoErrorSync(const std::string &dbPath, const IoErrorInfo &ioError);
    void WriteDeleteSync(const std::string &dbPath, const DeleteInfo &del);
    void WriteCorruptSync(const std::string &dbPath, const CorruptInfo &corrupt);

    // Convenience: collect caller/files + build the record, then write asynchronously.
    void RecordCorrupt(const std::string &dbPath, int rc, int osErrno, const std::string &detail);
    void RecordIoError(const std::string &op, const std::string &file, int rc, int osErrno);

private:
    RdbDbLoggerManager();

    // read-mutate-write audit.json under a per-db fresh-fd flock.
    void WithAuditRecord(const std::string &dbPath, const std::function<void(RdbDbInfoRecord &)> &mutator);

    std::string BuildAuditPath(const std::string &dbPath, const std::string &suffix) const;

    std::string auditDir_;
    std::atomic<bool> initialized_ = false;
    mutable std::mutex mutex_;
};

} // namespace NativeRdb
} // namespace OHOS

#endif // RDB_DB_LOGGER_MANAGER_H

/*
 * Copyright (c) 2023 Huawei Device Co., Ltd.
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

#ifndef NATIVE_RDB_STORE_MANAGER_H
#define NATIVE_RDB_STORE_MANAGER_H

#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <utility>

#include "lru_bucket.h"
#include "rdb_open_callback.h"
#include "rdb_store_config.h"
#include "silent_proxy.h"

namespace OHOS {
namespace NativeRdb {
class RdbStoreImpl;
class RdbStoreManager {
public:
    static RdbStoreManager &GetInstance();
    RdbStoreManager();
    virtual ~RdbStoreManager();
    std::shared_ptr<RdbStore> GetRdbStore(
        const RdbStoreConfig &config, int &errCode, int version, RdbOpenCallback &openCallback);
    std::shared_ptr<RdbStore> GetRdb(const RdbStoreConfig &config);
    void Clear();
    void Init();
    bool Destroy();
    bool Remove(const std::string &path, bool shouldClose);
    bool Delete(const RdbStoreConfig &config, bool shouldClose);
    std::string GetSelfBundleName();

private:
    using Param = DistributedRdb::RdbSyncerParam;
    using Info = DistributedRdb::RdbDebugInfo;
    using DebugInfos = std::map<std::string, RdbStoreManager::Info>;
    using DfxInfo = DistributedRdb::RdbDfxInfo;
    bool IsConfigInvalidChanged(const std::string &path, RdbStoreConfig &config);
    // Fault-injection mock, open path in default error mode (see the cpp).
    static bool ShouldInjectOpenError(const std::string &path);
    int32_t GetParamFromService(DistributedRdb::RdbSyncerParam &param);
    bool IsPermitted(const DistributedRdb::RdbSyncerParam &param, const std::string &path);
    int32_t CheckConfig(const RdbStoreConfig &config, const std::string &path);
    // Silent-accessible verdict for the ACL decision: a local-only database
    // is never silent accessible; SUPPORT follows the configuration and
    // UNKNOWN falls back to the proxy manager's query (potential service IPC).
    bool IsSilentAccessibleDb(const RdbStoreConfig &config);
    static Param GetSyncParam(const RdbStoreConfig &config);
    static int32_t Collector(const RdbStoreConfig &config, DebugInfos &debugInfos, DfxInfo &dfxInfo);
    std::shared_ptr<RdbStoreImpl> GetStoreFromCache(
        const std::string &path, const RdbStoreConfig &config, int &errCode);
    void CheckDBVisitor(const std::string &storeName);

    static constexpr uint32_t BUCKET_MAX_SIZE = 4;
    static constexpr uint32_t PROMISEINFO_CACHE_SIZE = 32;
    static const bool regCollector_;
    std::mutex mutex_;
    std::map<std::string, std::weak_ptr<RdbStoreImpl>> storeCache_;
    LRUBucket<std::string, Param> configCache_;
    LRUBucket<std::string, bool> promiseInfoCache_;
    SilentProxyManager silentProxyManager_;
};
} // namespace NativeRdb
} // namespace OHOS
#endif

/*
 * Copyright (c) 2021 Huawei Device Co., Ltd.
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

#ifndef NATIVE_RDB_SQLITE_SHARED_RESULT_SET_H
#define NATIVE_RDB_SQLITE_SHARED_RESULT_SET_H

#include <chrono>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "abs_shared_result_set.h"
#include "connection.h"
#include "shared_block.h"
#include "statement.h"
#include "value_object.h"

namespace OHOS {
namespace NativeRdb {
class SqliteSharedResultSet : public AbsSharedResultSet {
public:
    using Values = std::vector<ValueObject>;
    using Conn = std::shared_ptr<Connection>;
    using Time = std::chrono::steady_clock::time_point;
    SqliteSharedResultSet(Time start, Conn conn, std::string sql, const Values &args, const std::string &path);
    ~SqliteSharedResultSet() override;
    int Close() override;
    int32_t OnGo(int oldPosition, int newPosition) override;
    void SetBlock(AppDataFwk::SharedBlock *block) override;
    int PickFillBlockStartPosition(int resultSetPosition, int blockCapacity) const;
    void SetFillBlockForwardOnly(bool isOnlyFillResultSetBlockInput);

protected:
    void Finalize() override;
    std::pair<int, std::vector<std::string>> GetColumnNames() override;

private:
    std::pair<std::shared_ptr<Statement>, int> PrepareStep();
    int32_t FillBlock(int requiredPos);
    int32_t ExecuteForSharedBlock(AppDataFwk::SharedBlock *block, int start, int required);

private:
    // The specified value is -1 when there is no data
    static constexpr int NO_COUNT = -1;
    // The pick position of the shared block for search
    static constexpr int PICK_POS = 3;
    // Max times of retrying query
    static const int MAX_RETRY_TIMES = 50;
    // Interval of retrying query in millisecond
    static const int RETRY_INTERVAL = 1000;
    // Controls fetching of rows relative to requested position
    bool isOnlyFillBlock_ = false;
    uint32_t blockCapacity_ = 0;
    // The number of rows in the cursor
    int rowNum_ = NO_COUNT;

    std::shared_ptr<Connection> conn_;
    std::shared_ptr<Statement> statement_;
    std::string qrySql_;
    std::vector<ValueObject> bindArgs_;
    std::mutex mutex_;
};
} // namespace NativeRdb
} // namespace OHOS

#endif
/*
* Copyright (c) 2023 Huawei Device Co., Ltd.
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

#ifndef NATIVE_RDB_DELAY_NOTIFY_H
#define NATIVE_RDB_DELAY_NOTIFY_H
#include <atomic>
#include <chrono>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>

#include "rdb_types.h"

namespace OHOS {
class ExecutorPool;
namespace NativeRdb {
class DelayNotify : public std::enable_shared_from_this<DelayNotify> {
public:
    using Task = std::function<int(const DistributedRdb::RdbChangedData &, const DistributedRdb::RdbNotifyConfig &)>;
    using Time = std::chrono::steady_clock::time_point;
    DelayNotify();
    ~DelayNotify();
    void SetExecutorPool(std::shared_ptr<ExecutorPool> pool);
    void SetTask(Task task);
    void UpdateNotify(const DistributedRdb::RdbChangedData &changedData, bool isFull = false);
    void SetAutoSyncInterval(uint32_t autoSyncInterval);
    void Pause();
    void Resume();

private:
    static constexpr uint32_t AUTO_SYNC_INTERVAL = 200;
    static constexpr uint32_t MAX_NOTIFY_INTERVAL = 5000;
    static constexpr uint32_t SERVICE_INTERVAL = 10000;
    bool isInitialized_ = false;
    bool isFull_ = false;
    bool tableChanged_ = false;
    Time lastTimePoint_;
    std::atomic_int32_t pauseCount_;
    uint64_t delaySyncTaskId_ = 0;
    Task task_;
    std::shared_ptr<ExecutorPool> pool_;
    std::mutex mutex_;
    DistributedRdb::RdbChangedData changedData_;

    void StartTimer();
    // The caller must hold mutex_.
    void StopTimer();
    void ExecuteTask();
    void MergeChangeData(const DistributedRdb::RdbChangedData &changedData);
    void RestoreDefaultSyncInterval();
    uint32_t autoSyncInterval_ = AUTO_SYNC_INTERVAL;
};

class PauseDelayNotify {
public:
    explicit PauseDelayNotify(std::shared_ptr<DelayNotify> delayNotifier);
    ~PauseDelayNotify();

private:
    static constexpr uint32_t AUTO_SYNC_MAX_INTERVAL = 3000;
    std::shared_ptr<DelayNotify> delayNotifier_;
};
} // namespace NativeRdb
} // namespace OHOS
#endif // NATIVE_RDB_DELAY_NOTIFY_H
/*
 * Copyright (c) 2021 Huawei Device Co., Ltd.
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

#ifndef NATIVE_RDB_STEP_RESULT_SET_H
#define NATIVE_RDB_STEP_RESULT_SET_H

#include <memory>
#include <shared_mutex>
#include <thread>
#include <vector>

#include "abs_result_set.h"
#include "connection.h"
#include "connection_pool.h"
#include "rdb_types.h"
#include "statement.h"

namespace OHOS {
namespace NativeRdb {
class StepResultSet : public AbsResultSet {
public:
    using Values = std::vector<ValueObject>;
    using Conn = std::shared_ptr<Connection>;
    using Time = std::chrono::steady_clock::time_point;
    using QueryOptions = DistributedRdb::QueryOptions;
    StepResultSet(Time start, Conn conn, const std::string &sql, const Values &args, QueryOptions options,
        bool safe = false);
    ~StepResultSet() override;
    int GetColumnType(int columnIndex, ColumnType &columnType) override;
    int GoToRow(int position) override;
    int GoToNextRow() override;
    int GetSize(int columnIndex, size_t &size) override;
    int Get(int32_t col, ValueObject &value) override;
    int Close() override;
    int GetRowCount(int &count) override;

protected:
    std::pair<int, std::vector<std::string>> GetColumnNames() override;

    std::string GetLastErrorMsg() const override;

private:
    template<typename T>
    int GetValue(int32_t col, T &value);
    std::pair<int, ValueObject> GetValueObject(int32_t col, size_t index);
    std::shared_ptr<Statement> GetStatement();
    int Reset();
    int PrepareStep();

    // Max times of retrying step query
    static const int STEP_QUERY_RETRY_MAX_TIMES = 50;
    // Interval of retrying step query in millisecond
    static const int STEP_QUERY_RETRY_INTERVAL = 1000;
    static const int EMPTY_ROW_COUNT = 0;

    bool isSupportCountRow_ = true;
    bool isGotoNextRowReturnLastError_ = false;
    std::shared_ptr<Statement> statement_;
    std::shared_ptr<Connection> conn_;

    std::string sql_;
    std::vector<ValueObject> args_;
};
} // namespace NativeRdb
} // namespace OHOS
#endif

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

#include "rdb_data_types_util.h"

#include <utility>
#include <vector>

namespace OHOS {
namespace ITypesUtil {
template<>
bool Marshalling(const NativeRdb::ValueObject &input, MessageParcel &data)
{
    return Marshal(data, input.value);
}

template<>
bool Unmarshalling(NativeRdb::ValueObject &output, MessageParcel &data)
{
    return Unmarshal(data, output.value);
}

template<>
bool Marshalling(const NativeRdb::ValuesBucket &input, MessageParcel &data)
{
    return Marshal(data, input.values_);
}

template<>
bool Unmarshalling(NativeRdb::ValuesBucket &output, MessageParcel &data)
{
    return Unmarshal(data, output.values_);
}

template<>
bool Marshalling(const NativeRdb::AssetValue &input, MessageParcel &data)
{
    return Marshal(data, input.version, input.name, input.size, input.modifyTime, input.uri, input.extension);
}

template<>
bool Unmarshalling(NativeRdb::AssetValue &output, MessageParcel &data)
{
    return Unmarshal(data, output.version, output.name, output.size, output.modifyTime, output.uri, output.extension);
}

template<>
bool Marshalling(const NativeRdb::BigInteger &input, MessageParcel &data)
{
    return Marshal(data, input.Sign(), input.Value());
}

template<>
bool Unmarshalling(NativeRdb::BigInteger &output, MessageParcel &data)
{
    int32_t sign = 0;
    std::vector<uint64_t> value;
    if (!Unmarshal(data, sign, value)) {
        return false;
    }
    output = NativeRdb::BigInteger(sign, std::move(value));
    return true;
}
} // namespace ITypesUtil
} // namespace OHOS

/*
 * Copyright (c) 2024 Huawei Device Co., Ltd.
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

#ifndef OHOS_DISTRIBUTED_DATA_RELATIONAL_STORE_FRAMEWORKS_NATIVE_RDB_INCLUDE_STATEMENT_H
#define OHOS_DISTRIBUTED_DATA_RELATIONAL_STORE_FRAMEWORKS_NATIVE_RDB_INCLUDE_STATEMENT_H
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "rdb_types.h"
#include "value_object.h"
#include "values_bucket.h"
namespace OHOS::NativeRdb {
struct SharedBlockInfo;
class Statement {
public:
    static constexpr int32_t COLUMN_TYPE_INVALID = 0;
    static constexpr int32_t COLUMN_TYPE_ASSET = 1000;
    static constexpr int32_t COLUMN_TYPE_ASSETS = 1001;
    static constexpr int32_t COLUMN_TYPE_FLOATS = 1002;
    static constexpr int32_t COLUMN_TYPE_BIGINT = 1003;
    static constexpr int RETRY_TIME = 50;
    virtual ~Statement() = default;
    virtual int32_t Prepare(const std::string &sql) = 0;
    virtual int32_t Bind(const std::vector<ValueObject> &args = {}) = 0;
    virtual std::pair<int32_t, int32_t> Count() = 0;
    virtual int32_t Step() = 0;
    virtual int32_t Reset() = 0;
    virtual int32_t Finalize() = 0;
    virtual int32_t Execute(const std::vector<ValueObject> &args = {}) = 0;
    virtual int32_t Execute(const std::vector<std::reference_wrapper<ValueObject>> &args) = 0;
    virtual std::pair<int, ValueObject> ExecuteForValue(const std::vector<ValueObject> &args = {}) = 0;
    virtual std::pair<int, std::vector<ValuesBucket>> ExecuteForRows(
        const std::vector<ValueObject> &args = {}, int32_t maxCount = ReturningConfig::DEFAULT_RETURNING_COUNT) = 0;
    virtual std::pair<int, std::vector<ValuesBucket>> ExecuteForRows(
        const std::vector<std::reference_wrapper<ValueObject>> &args = {},
        int32_t maxCount = ReturningConfig::DEFAULT_RETURNING_COUNT) = 0;
    virtual int32_t Changes() const = 0;
    virtual int64_t LastInsertRowId() const = 0;

    virtual int32_t GetColumnCount() const = 0;
    virtual std::pair<int32_t, std::string> GetColumnName(int32_t index) const = 0;
    virtual std::pair<int32_t, int32_t> GetColumnType(int32_t index) const = 0;
    virtual std::pair<int32_t, size_t> GetSize(int32_t index) const = 0;
    virtual std::pair<int32_t, ValueObject> GetColumn(int32_t index) const = 0;
    virtual std::pair<int32_t, std::vector<ValuesBucket>> GetRows(
        int32_t maxCount = ReturningConfig::DEFAULT_RETURNING_COUNT) = 0;
    virtual bool ReadOnly() const = 0;
    virtual bool SupportBlockInfo() const = 0;
    virtual int32_t FillBlockInfo(SharedBlockInfo *info, int retryTime = RETRY_TIME) const = 0;
    virtual int ModifyLockStatus(
        const std::string &table, const std::vector<std::vector<uint8_t>> &hashKeys, bool isLock)
    {
        return 0;
    }

    virtual std::string GetLastErrorMsg() const { return ""; }

    static constexpr int INVALID_COUNT = -1;
};
} // namespace OHOS::NativeRdb
#endif // OHOS_DISTRIBUTED_DATA_RELATIONAL_STORE_FRAMEWORKS_NATIVE_RDB_INCLUDE_STATEMENT_H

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

#define LOG_TAG "RdbManager"
#include "rdb_manager.h"

#include "logger.h"
#include "rdb_errno.h"

namespace OHOS::DistributedRdb {
using namespace OHOS::NativeRdb;
using namespace OHOS::Rdb;
std::mutex RdbManager::mutex_;
RdbManager* RdbManager::instance_ = nullptr;

RdbManager &RdbManager::GetInstance()
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (instance_ == nullptr) {
        static RdbManager instance;
        return instance;
    }
    return *instance_;
}

bool RdbManager::RegisterInstance(RdbManager *instance)
{
    if (instance == nullptr) {
        return false;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    if (instance_ != nullptr) {
        return false;
    }
    instance_ = instance;
    return true;
}

RdbManager::RdbManager()
{
    LOG_WARN("no instance, using default RdbManager");
}

std::pair<int32_t, std::shared_ptr<RdbService>> RdbManager::GetRdbService(const RdbSyncerParam &param)
{
    return { E_NOT_SUPPORT, nullptr };
}

std::string RdbManager::GetSelfBundleName()
{
    return "";
}

void RdbManager::OnRemoteDied()
{
}

bool RdbManager::IsProxy() const
{
    return true;
}

} // namespace OHOS::DistributedRdb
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

#define LOG_TAG "SqlTimeoutGuard"
#include "sql_timeout_guard.h"

#include "connection.h"
#include "logger.h"
#include "task_executor.h"

namespace OHOS {
namespace NativeRdb {
using namespace OHOS::Rdb;

SqlTimeoutGuard::SqlTimeoutGuard(int64_t timeoutMs)
{
    if (timeoutMs <= 0) {
        return;
    }
    if (timeoutMs < MIN_TIMEOUT_MS) {
        timeoutMs = MIN_TIMEOUT_MS;
    }
    executor_ = TaskExecutor::GetInstance().GetExecutor();
    if (executor_ == nullptr) {
        LOG_WARN("SqlTimeoutGuard: executor unavailable, mid-execution interrupt disabled");
        return;
    }
    enabled_ = true;
    deadline_ = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeoutMs);
}

void SqlTimeoutGuard::SetConnection(std::weak_ptr<Connection> conn)
{
    if (!enabled_ || executor_ == nullptr) {
        return;
    }
    auto delay = deadline_ - std::chrono::steady_clock::now();
    if (delay < std::chrono::milliseconds(0)) {
        delay = std::chrono::milliseconds(0);
    }
    taskId_ = executor_->Schedule(
        [conn]() {
            auto connection = conn.lock();
            if (connection != nullptr) {
                LOG_WARN("SqlTimeoutGuard: SQL execution exceeded deadline, interrupting connId=%{public}d",
                    connection->GetId());
                connection->Interrupt();
            }
        },
        delay,
        std::chrono::milliseconds(INTERRUPT_RETRY_INTERVAL_MS),
        INTERRUPT_RETRY_COUNT);
}

SqlTimeoutGuard::~SqlTimeoutGuard()
{
    if (!enabled_ || taskId_ == 0 || executor_ == nullptr) {
        return;
    }
    (void)executor_->Remove(taskId_, true);
}
} // namespace NativeRdb
} // namespace OHOS

/*
* Copyright (c) 2023 Huawei Device Co., Ltd.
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

#define LOG_TAG "TaskExecutor"
#include "task_executor.h"

#include "logger.h"

namespace OHOS::NativeRdb {
using namespace OHOS::Rdb;
TaskExecutor::TaskExecutor()
{
}

TaskExecutor::~TaskExecutor()
{
    pool_ = nullptr;
}

TaskExecutor &TaskExecutor::GetInstance()
{
    static TaskExecutor instance;
    return instance;
}

void TaskExecutor::Init()
{
    std::unique_lock<decltype(mutex_)> lock(mutex_);
    if (pool_ != nullptr) {
        return;
    }
    pool_ = std::make_shared<ExecutorPool>(MAX_THREADS, MIN_THREADS, "TaskExecutorRDB");
};

std::shared_ptr<ExecutorPool> TaskExecutor::GetExecutor()
{
    std::unique_lock<decltype(mutex_)> lock(mutex_);
    if (pool_ == nullptr) {
        pool_ = std::make_shared<ExecutorPool>(MAX_THREADS, MIN_THREADS, "TaskExecutorRDB");
    }
    return pool_;
}

void TaskExecutor::SetExecutor(std::shared_ptr<ExecutorPool> executor)
{
    std::unique_lock<decltype(mutex_)> lock(mutex_);
    pool_ = executor;
}

bool TaskExecutor::Stop()
{
    std::unique_lock<decltype(mutex_)> lock(mutex_);
    if (pool_ != nullptr && pool_.use_count() > 1) {
        LOG_WARN("There are other threads using the thread pool. count:%{public}ld", pool_.use_count());
        return false;
    }
    pool_ = nullptr;
    return true;
}

} // namespace OHOS::NativeRdb

/*
 * Copyright (c) 2021 Huawei Device Co., Ltd.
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

#ifndef NATIVE_RDB_SQLITE_SQL_BUILDER_H
#define NATIVE_RDB_SQLITE_SQL_BUILDER_H

#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "rdb_store.h"
namespace OHOS {
namespace NativeRdb {
class SqliteSqlBuilder {
public:
    using RefValue = std::reference_wrapper<ValueObject>;
    using BatchRefSqls = std::vector<std::pair<std::string, std::vector<std::vector<RefValue>>>>;
    SqliteSqlBuilder();
    ~SqliteSqlBuilder();
    static int BuildQueryString(bool distinct, const std::string &table, const std::string &joinClause,
        const std::vector<std::string> &columns, const std::string &whereClause, const std::string &groupBy,
        const std::string &indexName, const std::string &orderBy, int limit, int offset, std::string &outSql);
    static std::string BuildQueryString(const AbsRdbPredicates &predicates, const std::vector<std::string> &columns);
    static std::string BuildCountString(const AbsRdbPredicates &predicates);
    static std::string BuildClauseFromPredicates(const AbsRdbPredicates &predicates);
    static std::string BuildCursorQueryString(const AbsRdbPredicates &predicates,
        const std::vector<std::string> &columns, const std::string &logTable, const std::pair<bool, bool> &queryStatus);
    static std::string BuildUpdateLogString(const AbsRdbPredicates &predicates, const std::string &logTable,
        const DistributedRdb::DistributedInfo &distributedInfo);
    static std::string BuildLockRowQueryString(
        const AbsRdbPredicates &predicates, const std::vector<std::string> &columns, const std::string &logTable);
    static std::string GetSqlArgs(size_t size);

    static std::string GetReturningSql(const std::vector<std::string> &fields);

    static BatchRefSqls GenerateSqls(const std::string &table, const ValuesBuckets &buckets, int limit,
        ConflictResolution resolution = ConflictResolution::ON_CONFLICT_REPLACE);
    static void UpdateAssetStatus(const ValueObject &value, int32_t status);

private:
    static BatchRefSqls MakeExecuteSqls(
        const std::string &sql, const std::vector<RefValue> &args, int fieldSize, int limit);
    static void AppendClause(
        std::string &builder, const std::string &name, const std::string &clause, const std::string &table = "");
    static void AppendColumns(
        std::string &builder, const std::vector<std::string> &columns, const std::string &table = "");
    static void AppendLimitAndOffset(std::string &builder, int limit, int offset);
    static std::string GetSelectClause(const std::vector<std::string> &columns, bool IsDistinct,
        const std::string &ast, const std::string &table = "");
    static constexpr const char *SHARING_RESOURCE = "sharing_resource";
    static constexpr const char *RDBLOG = "_log_";
    static constexpr uint32_t EXPANSION = 2;
    static ValueObject nullObject_;
    static std::reference_wrapper<ValueObject> nullRef_;
};
} // namespace NativeRdb
} // namespace OHOS
#endif

/*
* Copyright (c) 2022 Huawei Device Co., Ltd.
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
#define LOG_TAG "SecurityPolicy"
#include "security_policy.h"

#include "logger.h"
#include "rdb_errno.h"
#include "security_label.h"
#include "sqlite_utils.h"

namespace OHOS {
namespace NativeRdb {
using namespace OHOS::Rdb;
using namespace FileManagement::ModuleSecurityLabel;
std::string SecurityPolicy::GetSecurityLevelValue(SecurityLevel securityLevel)
{
    switch (securityLevel) {
        case SecurityLevel::S1:
            return "s1";
        case SecurityLevel::S2:
            return "s2";
        case SecurityLevel::S3:
            return "s3";
        case SecurityLevel::S4:
            return "s4";
        default:
            return "";
    }
}

std::string SecurityPolicy::GetFileSecurityLevel(const std::string &filePath)
{
    return SecurityLabel::GetSecurityLabel(filePath);
}

int SecurityPolicy::SetSecurityLabel(const RdbStoreConfig &config)
{
    if (config.GetStorageMode() != StorageMode::MODE_MEMORY && config.GetSecurityLevel() != SecurityLevel::LAST) {
        auto toSetLevel = GetSecurityLevelValue(config.GetSecurityLevel());
        auto errCode = SecurityLabel::SetSecurityLabel(config.GetPath(), toSetLevel) ? E_OK : E_CONFIG_INVALID_CHANGE;
        if (errCode != E_OK) {
            auto setLabelErrno = errno;
            auto currentLevel = GetFileSecurityLevel(config.GetPath());
            LOG_ERROR("storeName:%{public}s SetSecurityLabel failed. Set security level from %{public}s to %{public}s,"
                      "result:%{public}d, setLabelErrno:%{public}d, errno:%{public}d.",
                SqliteUtils::Anonymous(config.GetName()).c_str(), currentLevel.c_str(), toSetLevel.c_str(), errCode,
                setLabelErrno, errno);
        }
        return errCode;
    }
    return E_OK;
}
} // namespace NativeRdb
} // namespace OHOS
/*
 * Copyright (c) 2024 Huawei Device Co., Ltd.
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

#ifndef DISTRIBUTEDDATAMGR_RDB_RADAR_REPORTER_H
#define DISTRIBUTEDDATAMGR_RDB_RADAR_REPORTER_H

#include <mutex>
#include <string>
namespace OHOS::NativeRdb {

enum Scene : int {
    SCENE_SYNC = 1,
};

enum State : int {
    STATE_START = 1,
    STATE_FINISH = 2,
};

enum SyncStage : int {
    SYNC_STAGE_RUN = 1,
};

enum StageRes : int {
    RES_IDLE = 0,
    RES_SUCCESS = 1,
    RES_FAILED = 2,
    RES_CANCELLED = 3,
    RES_UNKNOW = 4,
};

class RdbRadar {
public:
    RdbRadar(Scene scene, const char *funcName, std::string bundleName);
    ~RdbRadar();

    RdbRadar &operator=(int x);
    operator int() const;

private:
    int errCode_{ 0 };
    Scene scene_;
    const char *funcName_;
    std::string bundleName_;

    static std::string hostPkg_;
    static std::mutex mutex_;

    void LocalReport(int bizSence, const char *funcName, int state, int errCode = 0);
    std::string GetHostPkgInfo();
};
} // namespace OHOS::NativeRdb
#endif //DISTRIBUTEDDATAMGR_RDB_RADAR_REPORTER_H

/*
 * Copyright (c) 2024 Huawei Device Co., Ltd.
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

#ifndef NATIVE_RDB_TRANS_DB_H
#define NATIVE_RDB_TRANS_DB_H
#include <memory>
#include <mutex>

#include "connection.h"
#include "rdb_errno.h"
#include "rdb_store.h"
#include "statement.h"
namespace OHOS::NativeRdb {
class TransDB : public RdbStore {
public:
    TransDB(std::shared_ptr<Connection> conn, const std::string &path);
    std::pair<RdbErr, int64_t> InsertWithDetail(
        const std::string &table, const Row &row, const InsertConfig &config = {}) override;
    std::pair<RdbErr, int64_t> BatchInsertWithDetail(const std::string &table, const RefRows &rows) override;
    std::pair<RdbErr, Results> BatchInsertWithDetail(const std::string &table, const RefRows &rows,
        const BatchInsertConfig &config) override;
    std::pair<RdbErr, Results> UpdateWithDetail(
        const Row &row, const AbsRdbPredicates &predicates, const UpdateConfig &config = {}) override;
    std::pair<RdbErr, Results> DeleteWithDetail(
        const AbsRdbPredicates &predicates, const DeleteConfig &config = {}) override;
    std::shared_ptr<AbsSharedResultSet> QuerySql(
        const std::string &sql, const Values &args, const QueryConfig &config = {}) override;
    std::shared_ptr<ResultSet> QueryByStep(const std::string &sql, const Values &args,
        const QueryOptions &options, const QueryConfig &config = {}) override;
    std::pair<RdbErr, ValueObject> ExecuteWithDetail(
        const std::string &sql, const Values &args = {}, int64_t trxId = 0,
        const ExecuteConfig &config = {}) override;
    std::pair<int32_t, Results> ExecuteExt(const std::string &sql, const Values &args) override;
    int GetVersion(int &version) override;
    int SetVersion(int version) override;
    int Sync(const SyncOption &option, const std::vector<std::string> &tables, const AsyncDetail &async) override;

private:
    std::pair<RdbErr, std::shared_ptr<Statement>> GetStatement(
        const std::string &sql, const std::string &returningSql = "") const;
    void HandleSchemaDDL(std::shared_ptr<Statement> statement);
    static std::pair<int32_t, Results> GenerateResult(int32_t code, std::shared_ptr<Statement> statement,
        std::vector<ValuesBucket> &&returningValues, bool isDML, int32_t rowIndex = ReturningConfig::FIRST_ROW_INDEX);
    int32_t dbType_ = DB_SQLITE;
    int32_t maxArgs_ = 0;
    int64_t vSchema_ = 0;
    std::weak_ptr<Connection> conn_;
    std::string path_;
};
} // namespace OHOS::NativeRdb
#endif // NATIVE_RDB_TRANS_DB_H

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

#ifndef NATIVE_RDB_SILENT_PROXY_H
#define NATIVE_RDB_SILENT_PROXY_H

#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <vector>

#include "lru_bucket.h"
#include "serializable.h"

namespace OHOS {
namespace NativeRdb {
struct SilentProxy final : public Serializable {
    std::string bundleName;
    std::vector<std::string> storeNames;
    bool Marshal(Serializable::json &node) const override;
    bool Unmarshal(const Serializable::json &node) override;
};

struct SilentProxys final : public Serializable {
    std::vector<SilentProxy> silentProxys{};
    bool Marshal(Serializable::json &node) const override;
    bool Unmarshal(const Serializable::json &node) override;
};

class SilentProxyManager {
public:
    explicit SilentProxyManager(const std::string &configPath = "");
    ~SilentProxyManager() = default;

    std::pair<int32_t, bool> IsSupportSilent(const std::string &bundleName, const std::string &storeName);
    void ClearCache();

private:
    std::pair<int32_t, bool> IsSupportSilentFromProxy(const std::string &bundleName, const std::string &storeName);
    std::pair<int32_t, bool> IsSupportSilentFromService(const std::string &bundleName, const std::string &storeName);

    std::string configPath_;
    std::mutex mutex_;
    LRUBucket<std::string, std::set<std::string>> silentCache_;
};
} // namespace NativeRdb
} // namespace OHOS
#endif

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

#ifndef RDB_STAT_REPORTER_H
#define RDB_STAT_REPORTER_H

#include <ctime>
#include <memory>

#include "rdb_store_config.h"
#include "rdb_types.h"
namespace OHOS::NativeRdb {
enum StatType : int32_t {
    RDB_PERF = 1,
};

enum SubType : int32_t {
    INSERT = 1,
    BATCHINSERT,
    UPDATE,
    DELETE,
    EXECUTESQL,
    EXECUTE,
    BEGINTRANSACTION,
    COMMIT,
    ROLLBACK,
};

enum TimeType : int32_t {
    TIME_LEVEL_NONE = 0,
    TIME_LEVEL_FIRST,
    TIME_LEVEL_SECOND,
    TIME_LEVEL_THIRD,
};

class RdbStatReporter {
public:
    using ReportFunc = std::function<void(const DistributedRdb::RdbStatEvent &)>;
    RdbStatReporter(StatType statType, SubType subType, const RdbStoreConfig &config, std::shared_ptr<ReportFunc> func);
    ~RdbStatReporter();
    static TimeType GetTimeType(uint32_t costTime);
private:
    std::chrono::steady_clock::time_point startTime_;
    DistributedRdb::RdbStatEvent statEvent_;
    std::shared_ptr<ReportFunc> reportFunc_ = nullptr;
    static std::atomic<std::chrono::steady_clock::time_point> reportTime_;
};

} // namespace OHOS::NativeRdb
#endif // RDB_STAT_REPORTER_H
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

#ifndef NATIVE_RDB_CACHE_BLOCK_H
#define NATIVE_RDB_CACHE_BLOCK_H

#include <cinttypes>
#include <cstdint>
#include <string>
#include <vector>

#include "abs_shared_block.h"
#include "rdb_visibility.h"
namespace OHOS {
namespace NativeRdb {
class ValuesBucket;
}
namespace AppDataFwk {
class CacheBlock : public AbsSharedBlock {
public:
    CacheBlock(int32_t maxCount, const std::vector<std::string> &columns);
    ~CacheBlock() override;
    int Clear() override;
    int SetColumnNum(uint32_t numColumns) override;
    int AllocRow() override;
    int FreeLastRow() override;
    int PutBlob(uint32_t row, uint32_t column, const void *value, size_t Size) override;
    int PutString(uint32_t row, uint32_t column, const char *value, size_t sizeIncludingNull) override;
    int PutLong(uint32_t row, uint32_t column, int64_t value) override;
    int PutDouble(uint32_t row, uint32_t column, double value) override;
    int PutAsset(uint32_t row, uint32_t column, const void *value, size_t size) override;
    int PutAssets(uint32_t row, uint32_t column, const void *value, size_t size) override;
    int PutFloats(uint32_t row, uint32_t column, const void *value, size_t size) override;
    int PutBigInt(uint32_t row, uint32_t column, const void *value, size_t size) override;
    int PutNull(uint32_t row, uint32_t column) override;
    bool HasException();
    std::vector<NativeRdb::ValuesBucket> StealRows();
private:
    std::vector<NativeRdb::ValuesBucket> rows_;
    const std::vector<std::string> columns_;
    const int32_t maxCount_;
    bool isFull_ = false;
    bool hasException_ = false;
};
} // namespace AppDataFwk
} // namespace OHOS
#endif

/*
 * Copyright (c) 2024 Huawei Device Co., Ltd.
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

#ifndef OHOS_DISTRIBUTED_DATA_RELATIONAL_STORE_FRAMEWORKS_NATIVE_RDB_SQL_STATISTIC_H
#define OHOS_DISTRIBUTED_DATA_RELATIONAL_STORE_FRAMEWORKS_NATIVE_RDB_SQL_STATISTIC_H
#include <atomic>
#include <chrono>
#include <memory>

#include "rdb_types.h"
#include "rdb_visibility.h"

namespace OHOS {
template<typename _Key, typename _Tp>
class ConcurrentMap;
namespace DistributedRdb {
class SqlStatistic {
public:
    enum Step : int32_t {
        STEP_TOTAL,
        STEP_TOTAL_REF,
        STEP_TOTAL_RES,
        STEP_WAIT,
        STEP_PREPARE,
        STEP_EXECUTE,
        STEP_BUTT,
    };
    API_EXPORT static int Subscribe(std::shared_ptr<SqlObserver> observer);
    API_EXPORT static int Unsubscribe(std::shared_ptr<SqlObserver> observer);
    SqlStatistic(const std::string &sql, int32_t step, uint32_t seqId = 0);
    ~SqlStatistic();

private:
    using SqlExecInfo = SqlObserver::SqlExecutionInfo;
    static void Release(SqlExecInfo *execInfo);
    static ConcurrentMap<SqlObserver *, std::shared_ptr<SqlObserver>> observers_;
    static ConcurrentMap<uint64_t, std::shared_ptr<SqlExecInfo>> execInfos_;
    static bool enabled_;
    static std::atomic_uint32_t seqId_;
    int32_t step_ = 0;
    uint64_t key_ = 0;
    std::chrono::steady_clock::time_point time_;
    std::shared_ptr<SqlExecInfo> execInfo_;
};
} // namespace DistributedRdb
} // namespace OHOS
#endif // OHOS_DISTRIBUTED_DATA_RELATIONAL_STORE_FRAMEWORKS_NATIVE_RDB_SQL_STATISTIC_H

/*
 * Copyright (c) 2024 Huawei Device Co., Ltd.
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

#ifndef SQLITE_FUNCTION_REGISTRY_H
#define SQLITE_FUNCTION_REGISTRY_H

#include <sqlite3.h>

#include <map>

#include "value_object.h"

namespace OHOS {
namespace NativeRdb {
struct SqliteFunction {
    const char *name;
    int numArgs;
    void (*function)(sqlite3_context *, int, sqlite3_value **);
};

class SqliteFunctionRegistry {
private:
    static void MergeAssets(sqlite3_context *ctx, int argc, sqlite3_value **argv);
    static void MergeAsset(sqlite3_context *ctx, int argc, sqlite3_value **argv);
    static void CompAssets(
        std::map<std::string, ValueObject::Asset> &oldAssets, std::map<std::string, ValueObject::Asset> &newAssets);
    static void MergeAsset(ValueObject::Asset &oldAsset, ValueObject::Asset &newAsset);
    static void ImportDB(sqlite3_context *ctx, int argc, sqlite3_value **argv);
    static void SqliteResultError(sqlite3_context *ctx, const int &errCode, const std::string &msg);
    static int32_t IntegrityCheck(sqlite3 *dbHandle);
    static int32_t BackUpDB(sqlite3 *source, sqlite3 *dest);
    static constexpr SqliteFunction FUNCTIONS[] = {
        { "merge_assets", 2, &SqliteFunctionRegistry::MergeAssets },
        { "merge_asset", 2, &SqliteFunctionRegistry::MergeAsset },
        { "import_db_from_path", 1, &SqliteFunctionRegistry::ImportDB },
    };

public:
    static constexpr std::pair<const SqliteFunction*, size_t> GetFunctions()
    {
        return { FUNCTIONS, sizeof(FUNCTIONS) / sizeof(FUNCTIONS[0]) };
    };
};

} // namespace NativeRdb
} // namespace OHOS
#endif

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

#ifndef RDB_DB_INFO_MANAGER_H
#define RDB_DB_INFO_MANAGER_H

#include <string>

#include "rdb_db_info_record.h"

namespace OHOS {
namespace NativeRdb {

/*
 * Provides collection utilities for per-database diagnostic records.
 * Persistence (formerly "<dbPath>.rdbdfx.json") has been migrated to the
 * unified "{auditDir}/{el}{dbName}audit.json" written by RdbAuditLoggerManager;
 * this class now only exposes best-effort collectors used by AuditLogger.
 *
 * All collection failures are best-effort: empty/partial fields are returned,
 * never throwing and never blocking the caller's open/delete/restore/backup.
 */
class RdbDbInfoManager {
public:
    static RdbDbInfoManager &GetInstance();

    // Build the last-successful-open record (audit.json block 1). Caller
    // serializes and hands it to RdbAuditLoggerManager for persistence.
    LastOpenDbInfo BuildLastOpen(const std::string &dbPath, bool created);

    // Utilities used by AuditLogger / RdbAuditLoggerManager.
    DbFileInfo CollectDbFileInfo(const std::string &dbPath);
    CallerInfo CollectCaller();

private:
    RdbDbInfoManager() = default;
    RdbDbInfoManager(const RdbDbInfoManager &) = delete;
    RdbDbInfoManager &operator=(const RdbDbInfoManager &) = delete;

    FileInfo BuildFileInfo(const std::string &path);
    BinlogInfo CollectBinlog(const std::string &dbPath);
    KeyInfo CollectKey(const std::string &dbPath);
};
} // namespace NativeRdb
} // namespace OHOS
#endif // RDB_DB_INFO_MANAGER_H

/*
 * Copyright (c) 2021 Huawei Device Co., Ltd.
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

#ifndef NATIVE_RDB_STRINGUTILS_H
#define NATIVE_RDB_STRINGUTILS_H

#include <string>
#include <vector>

namespace OHOS {
namespace NativeRdb {
class StringUtils {
public:
    static std::string SurroundWithQuote(const std::string &value, const std::string &quote);
    static std::string SurroundWithFunction(
        const std::string &function, const std::string &separator, const std::vector<std::string> &array);

    static std::vector<std::string> Split(const std::string &str, const std::string &delim);
    static std::string ExtractFilePath(const std::string &fileFullName);
    static std::string ExtractFileName(const std::string &fileFullName);
    static std::string TruncateAfterFirstParen(const std::string& str);
    static std::string GetParentPath(const std::string &path);
    static bool IsEmpty(std::string source)
    {
        return (source.empty());
    }

    static std::string Trim(const std::string &source)
    {
        if (source.empty()) {
            return "";
        }
        std::string replaceResult = source;
        replaceResult.erase(0, replaceResult.find_first_not_of(" "));
        replaceResult.erase(replaceResult.find_last_not_of(" ") + 1);
        return source;
    }

private:
    StringUtils();
    ~StringUtils();
};
} // namespace NativeRdb
} // namespace OHOS

#endif
/*
 * Copyright (c) 2022 Huawei Device Co., Ltd.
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

#ifndef DISTRIBUTEDDATAMGR_APPDATAMGR_BASE_TRANSACTION_H
#define DISTRIBUTEDDATAMGR_APPDATAMGR_BASE_TRANSACTION_H

#include <iostream>

namespace OHOS::NativeRdb {
enum TransType {
    ROLLBACK_SELF = 1,
    ROLLBACK_PARENT,
};

class BaseTransaction {
public:
    explicit BaseTransaction(int id);
    ~BaseTransaction();
    bool IsAllBeforeSuccessful() const;
    void SetAllBeforeSuccessful(bool allBeforeSuccessful);
    bool IsMarkedSuccessful() const;
    void SetMarkedSuccessful(bool markedSuccessful);
    int GetType() const;
    bool IsChildFailure() const;
    void SetChildFailure(bool failureFlag);
    std::string GetTransactionStr();
    std::string GetCommitStr();
    std::string GetRollbackStr();

private:
    bool allBeforeSuccessful;
    bool markedSuccessful;
    bool childFailure;
    int type;
    int id;

    const std::string BEGIN_IMMEDIATE = "BEGIN EXCLUSIVE";
    const std::string TRANS_STR = "TRANS_STR";
    const std::string SAVE_POINT = "SAVEPOINT";
    const std::string COMMIT = "COMMIT";
    const std::string ROLLBACK = "ROLLBACK";
    const std::string ROLLBACK_TO = "ROLLBACK TO";
};
} // namespace OHOS::NativeRdb
#endif

/*
 * Copyright (c) 2024 Huawei Device Co., Ltd.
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

#define LOG_TAG "RdbLocalDbObserver"
#include "rdb_local_db_observer.h"

#include "raw_data_parser.h"
#include "value_object.h"

namespace OHOS {
namespace NativeRdb {
using namespace OHOS::DistributedRdb;

void RdbStoreLocalDbObserver::OnChange(DistributedDB::StoreObserver::StoreChangedInfo &&data)
{
    RdbStoreObserver::ChangeInfo changeInfo;
    for (const auto &dataInfo : data) {
        Convert(dataInfo, changeInfo, RdbStoreObserver::ChangeType::CHG_TYPE_INSERT);
        Convert(dataInfo, changeInfo, RdbStoreObserver::ChangeType::CHG_TYPE_UPDATE);
        Convert(dataInfo, changeInfo, RdbStoreObserver::ChangeType::CHG_TYPE_DELETE);
    }
    Origin origin;
    RdbStoreObserver::PrimaryFields fields;
    observer_->OnChange(origin, fields, std::move(changeInfo));
}

void RdbStoreLocalDbObserver::Convert(const DistributedDB::ChangedData &dataInfo,
    RdbStoreObserver::ChangeInfo &changeInfo, RdbStoreObserver::ChangeType changeType)
{
    if (changeType < RdbStoreObserver::ChangeType::CHG_TYPE_INSERT ||
        changeType >= RdbStoreObserver::ChangeType::CHG_TYPE_BUTT) {
        return;
    }
    changeInfo.try_emplace(dataInfo.tableName);
    for (const auto &primary : dataInfo.primaryData[changeType]) {
        RdbStoreObserver::PrimaryKey primaryKey;
        RawDataParser::Convert(std::move(primary[0]), primaryKey);
        changeInfo[dataInfo.tableName][changeType].push_back(std::move(primaryKey));
    }
}

} // namespace NativeRdb
} // namespace OHOS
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
#include "rdb_time_utils.h"
#include <chrono>
#include <iomanip>
#include <sstream>

namespace OHOS::NativeRdb {

constexpr int MAX_TIME_BUF_LEN = 32;
constexpr int MILLISECONDS_LEN = 3;
constexpr int NANO_TO_MILLI = 1000000;
constexpr int MILLI_PRE_SEC = 1000;

std::string RdbTimeUtils::GetCurSysTimeWithMs()
{
    auto now = std::chrono::system_clock::now();
    std::time_t time = std::chrono::system_clock::to_time_t(now);
    std::chrono::nanoseconds nsec = std::chrono::duration_cast<std::chrono::nanoseconds>(now.time_since_epoch());
    return GetTimeWithMs(time, nsec.count());
}

std::string RdbTimeUtils::GetTimeWithMs(time_t sec, int64_t nsec)
{
    std::stringstream oss;
    char buffer[MAX_TIME_BUF_LEN] = { 0 };
    std::tm local_time;
    localtime_r(&sec, &local_time);
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &local_time);
    oss << buffer << '.' << std::setfill('0') << std::setw(MILLISECONDS_LEN) << (nsec / NANO_TO_MILLI) % MILLI_PRE_SEC;
    return oss.str();
}

std::string RdbTimeUtils::TimeToStr(time_t sec)
{
    char buffer[MAX_TIME_BUF_LEN] = { 0 };
    std::tm local_time;
    localtime_r(&sec, &local_time);
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &local_time);
    return std::string(buffer);
}

} // namespace OHOS::NativeRdb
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

#ifndef DISTRIBUTED_RDB_KNOWLEDGE_SCHEMA_HELPER_H
#define DISTRIBUTED_RDB_KNOWLEDGE_SCHEMA_HELPER_H

#include <memory>
#include <vector>
#include <shared_mutex>
#include <string>

#include "knowledge_types.h"
#include "rdb_types.h"

namespace OHOS::NativeRdb {
class KnowledgeSchemaHelper : public std::enable_shared_from_this<KnowledgeSchemaHelper> {
public:
    KnowledgeSchemaHelper() = default;
    ~KnowledgeSchemaHelper();

    void Init(const RdbStoreConfig &config, const DistributedRdb::RdbKnowledgeSchema &schema);
    std::pair<int, DistributedRdb::RdbKnowledgeSchema> GetRdbKnowledgeSchema(const std::string &dbName);
    void DonateKnowledgeData(const DistributedRdb::RdbChangedData &rdbChangedData);
    void Close();
private:
    void LoadKnowledgeLib();
    void LoadKnowledgeSchemaManager(void *handle);
    bool IsLoadLib() const;
    void StartTask(const DistributedRdb::RdbChangedData &rdbChangedData);

    mutable std::shared_mutex libMutex_;
    DistributedRdb::IKnowledgeSchemaManager *schemaManager_ = nullptr;
    bool inited_ = false;
#ifndef CROSS_PLATFORM
    void *dlHandle_ = nullptr;
#endif
    std::string bundleName_ = "";
    std::string dbName_ = "";
};
}
#endif // DISTRIBUTED_RDB_KNOWLEDGE_SCHEMA_HELPER_H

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

#define LOG_TAG "global_resource"
#include "global_resource.h"

#include "rdb_errno.h"

namespace OHOS::NativeRdb {
static GlobalResource::Cleaner g_cleaners[GlobalResource::CLEAN_BUTT];
int32_t GlobalResource::RegisterClean(CleanType type, Cleaner clean)
{
    if (type < static_cast<int32_t>(GlobalResource::ICU) || type >= static_cast<int32_t>(GlobalResource::CLEAN_BUTT) ||
        clean == nullptr) {
        return E_INVALID_ARGS;
    }

    if (g_cleaners[type] != nullptr) {
        return E_OK;
    }

    g_cleaners[type] = clean;
    return E_OK;
}

int32_t GlobalResource::CleanUp(int32_t type)
{
    if (type < static_cast<int32_t>(GlobalResource::CLEAN_HEAD) ||
        type >= static_cast<int32_t>(GlobalResource::CLEAN_BUTT)) {
        return E_INVALID_ARGS;
    }

    int32_t ret = E_OK;
    if (g_cleaners[type] != nullptr) {
        ret = g_cleaners[type]();
    }

    return ret;
}
} // namespace OHOS::NativeRdb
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
#ifndef OHOS_DISTRIBUTED_DATA_RELATIONAL_STORE_FRAMEWORKS_NATIVE_RDB_OBS_MANAGER_H
#define OHOS_DISTRIBUTED_DATA_RELATIONAL_STORE_FRAMEWORKS_NATIVE_RDB_OBS_MANAGER_H
#include <list>
#include <memory>
#include <string>

#include "concurrent_map.h"
#include "rdb_types.h"

namespace OHOS::NativeRdb {
class RdbObsManager {
public:
    RdbObsManager() = default;
    virtual ~RdbObsManager();
    int32_t Register(const std::string &uri, std::shared_ptr<DistributedRdb::RdbStoreObserver> rdbStoreObserver);
    int32_t Unregister(const std::string &uri, std::shared_ptr<DistributedRdb::RdbStoreObserver> rdbStoreObserver);
    int32_t Notify(const std::string &uri);

private:
    using RegisterFunc = int32_t (*)(const std::string &, std::shared_ptr<DistributedRdb::RdbStoreObserver>);
    using UnregisterFunc = int32_t (*)(const std::string &, std::shared_ptr<DistributedRdb::RdbStoreObserver>);
    using NotifyFunc = int32_t (*)(const std::string &);
    using CleanFunc = bool (*)();
    struct ObsAPIInfo {
        RegisterFunc registerFunc = nullptr;
        UnregisterFunc unregisterFunc = nullptr;
        NotifyFunc notifyFunc = nullptr;
        CleanFunc cleanFunc = nullptr;
    };
    static ObsAPIInfo GetApiInfo();
    static int32_t CleanUp();
    static std::mutex mutex_;
    static ObsAPIInfo apiInfo_;
    static void *handle_;
    ConcurrentMap<std::string, std::list<std::shared_ptr<DistributedRdb::RdbStoreObserver>>> obs_;
};
} // namespace OHOS::NativeRdb
#endif //OHOS_DISTRIBUTED_DATA_RELATIONAL_STORE_FRAMEWORKS_NATIVE_RDB_OBS_MANAGER_H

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

#ifndef NATIVE_RDB_INCLUDE_SQL_TIMEOUT_GUARD_H
#define NATIVE_RDB_INCLUDE_SQL_TIMEOUT_GUARD_H

#include <chrono>
#include <cstdint>
#include <memory>

namespace OHOS {
class ExecutorPool;
namespace NativeRdb {
class Connection;

constexpr int64_t MIN_TIMEOUT_MS = 1000;
constexpr int64_t INTERRUPT_RETRY_INTERVAL_MS = 50;
constexpr uint64_t INTERRUPT_RETRY_COUNT = 3;

class SqlTimeoutGuard {
public:
    explicit SqlTimeoutGuard(int64_t timeoutMs = 0);
    ~SqlTimeoutGuard();

    void SetConnection(std::weak_ptr<Connection> conn);

    SqlTimeoutGuard(const SqlTimeoutGuard &) = delete;
    SqlTimeoutGuard &operator=(const SqlTimeoutGuard &) = delete;
    SqlTimeoutGuard(SqlTimeoutGuard &&) = delete;
    SqlTimeoutGuard &operator=(SqlTimeoutGuard &&) = delete;

private:
    std::chrono::steady_clock::time_point deadline_{};
    bool enabled_ = false;
    uint64_t taskId_ = 0;
    std::shared_ptr<ExecutorPool> executor_;
};
} // namespace NativeRdb
} // namespace OHOS
#endif // OHOS_DISTRIBUTED_DATA_RELATIONAL_STORE_FRAMEWORKS_NATIVE_RDB_INCLUDE_SQL_TIMEOUT_GUARD_H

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

#ifndef CORRUPTED_HANDLE_MANAGER_H
#define CORRUPTED_HANDLE_MANAGER_H

#include <memory>
#include "concurrent_map.h"
#include "rdb_store.h"
#include "rdb_types.h"

namespace OHOS {
namespace NativeRdb {

class CorruptedHandleManager {
public:
    API_EXPORT static CorruptedHandleManager &GetInstance();
    ~CorruptedHandleManager() = default;

    API_EXPORT int Register(const RdbStoreConfig &config, std::shared_ptr<CorruptHandler> corruptHandler);
    API_EXPORT int Unregister(const RdbStoreConfig &config);
    std::shared_ptr<CorruptHandler> GetHandler(const RdbStoreConfig &config);
    void HandleCorrupt(const RdbStoreConfig &config);
    void PauseCallback();
    void ResumeCallback();

private:
    CorruptedHandleManager() = default;
    CorruptedHandleManager(const CorruptedHandleManager &) = delete;
    CorruptedHandleManager &operator=(const CorruptedHandleManager &) = delete;
    ConcurrentMap<std::string, std::shared_ptr<CorruptHandler>> handlers_;
    ConcurrentMap<uint64_t, int> pausedPaths_;
};

} // namespace NativeRdb
} // namespace OHOS

#endif // HANDLE_MANAGER_H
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

#ifndef OHOS_DISTRIBUTED_DATA_RELATIONAL_STORE_FRAMEWORKS_NATIVE_RDB_SQL_LOG_H