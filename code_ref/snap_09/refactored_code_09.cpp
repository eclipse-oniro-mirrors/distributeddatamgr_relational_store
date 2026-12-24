    }
    if (err != E_OK || service == nullptr) {
        LOG_ERROR("GetRdbService failed, err is %{public}d.", err);
        return E_ERROR;
    }
    err = service->BeforeOpen(param);
    return err != DistributedRdb::RDB_OK ? E_ERROR : E_OK;
}

bool RdbStoreManager::IsPermitted(const DistributedRdb::RdbSyncerParam &param, const std::string &path)
{
    bool result = false;
    // ToDo: Scenario for handling cache refresh
    if (promiseInfoCache_.Get(path, result)) {
        return true;
    };
    auto [err, service] = RdbMgr::GetInstance().GetRdbService(param);
    if (err == E_NOT_SUPPORT) {
        return false;
    }
    if (err != E_OK || service == nullptr) {
        LOG_ERROR("GetRdbService failed, bundleName:%{public}s, err:%{public}d.", param.bundleName_.c_str(), err);
        return false;
    }
    err = service->VerifyPromiseInfo(param);
    if (err == DistributedRdb::RDB_OK) {
        promiseInfoCache_.Set(path, true);
        return true;
    }
    LOG_ERROR("failed, bundleName:%{public}s, store:%{public}s, err:%{public}d.", param.bundleName_.c_str(),
        SqliteUtils::Anonymous(param.storeName_).c_str(), err);
    return false;
}

void RdbStoreManager::Clear()
{
    configCache_.ResetCapacity(0);
    configCache_.ResetCapacity(BUCKET_MAX_SIZE);
    promiseInfoCache_.ResetCapacity(0);
    promiseInfoCache_.ResetCapacity(PROMISEINFO_CACHE_SIZE);
    silentProxyManager_.ClearCache();
    std::lock_guard<std::mutex> lock(mutex_);
    auto iter = storeCache_.begin();
    while (iter != storeCache_.end()) {
        auto rdbStore = iter->second.lock();
        if (rdbStore != nullptr && rdbStore.use_count() > 1) {
            LOG_WARN("store[%{public}s] in use by %{public}ld holders",
                SqliteUtils::Anonymous(rdbStore->GetPath()).c_str(), rdbStore.use_count());
        }
        iter = storeCache_.erase(iter);
    }
    storeCache_.clear();
}

void RdbStoreManager::Init()
{
    TaskExecutor::GetInstance().Init();
}

bool RdbStoreManager::Destroy()
{
    Clear();
    return TaskExecutor::GetInstance().Stop();
}

bool RdbStoreManager::Remove(const std::string &path, bool shouldClose)
{
    std::shared_ptr<RdbStoreImpl> rdbStore;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        configCache_.Delete(path);
        auto it = storeCache_.find(path);
        if (it == storeCache_.end()) {
            return false;
        }
        rdbStore = it->second.lock();
        LOG_INFO("store in use by %{public}ld holders", rdbStore.use_count());
        storeCache_.erase(it); // clean invalid store ptr
        if (rdbStore == nullptr) {
            return true;
        }
    }
    // Outside the lock: WaitAfterOpen/Close may block.
    rdbStore->WaitAfterOpen();
    if (shouldClose) {
        rdbStore->Close();
    }
    return true;
}

bool RdbStoreManager::Delete(const RdbStoreConfig &config, bool shouldClose)
{
    auto path = config.GetPath();
    bool removed = Remove(path, shouldClose);
    auto tokens = StringUtils::Split(path, "/");
    if (!tokens.empty()) {
        DistributedRdb::RdbSyncerParam param;
        param.bundleName_ = config.GetBundleName();
        param.storeName_ = *tokens.rbegin();
        param.subUser_ = config.GetSubUser();
        param.area_ = config.GetArea();
        param.hapName_ = config.GetModuleName();
        param.customDir_ = config.GetCustomDir();
        param.isLocalOnly_ = config.IsLocalOnly();
        auto [err, service] = RdbMgr::GetInstance().GetRdbService(param);
        if (err != E_OK || service == nullptr) {
            LOG_DEBUG("GetRdbService failed, err is %{public}d.", err);
            return removed;
        }
        err = service->Delete(param);
        if (err != E_OK) {
            LOG_ERROR("service delete store, storeName:%{public}s, err = %{public}d",
                SqliteUtils::Anonymous(param.storeName_).c_str(), err);
        }
    }
    return removed;
}

std::string RdbStoreManager::GetSelfBundleName()
{
    return RdbMgr::GetInstance().GetSelfBundleName();
}

int32_t RdbStoreManager::Collector(const RdbStoreConfig &config, DebugInfos &debugInfos, DfxInfo &dfxInfo)
{
    Param param = GetSyncParam(config);
    auto [err, service] = RdbMgr::GetInstance().GetRdbService(param);
    if (err != E_OK || service == nullptr) {
        LOG_DEBUG("GetRdbService failed, err is %{public}d.", err);
        return E_ERROR;
    }

    err = service->GetDebugInfo(param, debugInfos);
    if (err != E_OK) {
        LOG_ERROR("GetDebugInfo failed, storeName:%{public}s, err = %{public}d",
            SqliteUtils::Anonymous(param.storeName_).c_str(), err);
        return E_ERROR;
    }

    err = service->GetDfxInfo(param, dfxInfo);
    if (err != E_OK) {
        LOG_ERROR("GetDfxInfo failed, storeName:%{public}s, err = %{public}d",
            SqliteUtils::Anonymous(param.storeName_).c_str(), err);
        return E_ERROR;
    }
    return E_OK;
}

int32_t RdbStoreManager::CheckConfig(const RdbStoreConfig &config, const std::string &path)
{
    if (config.GetRoleType() == VISITOR_WRITE && !IsPermitted(GetSyncParam(config), path)) {
        return E_NOT_SUPPORT;
    }
    if (config.IsMemoryRdb()) {
        if (config.IsEncrypt() || config.IsVector() || config.GetRoleType() != OWNER ||
            config.GetHaMode() != HAMode::SINGLE || config.IsSearchable() || config.IsReadOnly() ||
            !config.GetDataGroupId().empty() || !config.GetCustomDir().empty()) {
            LOG_ERROR("not support!config:%{public}s", config.ToString().c_str());
            return E_NOT_SUPPORT;
        }
    }
    uint32_t binlogSize = config.GetBinlogFileSize();
    if (binlogSize < RdbStoreConfig::BINLOG_FILE_SIZE_MIN || binlogSize > RdbStoreConfig::BINLOG_FILE_SIZE_MAX) {
        LOG_ERROR("binlogFileSize invalid, size:%{public}u", binlogSize);
        return E_NOT_SUPPORT;
    }
    return E_OK;
}

} // namespace NativeRdb
} // namespace OHOS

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

#define LOG_TAG "CacheResultSet"
#include "cache_result_set.h"

#include <algorithm>
#include <string>

#include "abs_result_set.h"
#include "logger.h"
#include "rdb_errno.h"
#include "rdb_trace.h"
namespace OHOS {
namespace NativeRdb {
CacheResultSet::CacheResultSet() : row_(0), maxRow_(0), maxCol_(0)
{
}
CacheResultSet::CacheResultSet(std::vector<NativeRdb::ValuesBucket> &&valueBuckets, int initPos)
    : row_(initPos), maxCol_(0), valueBuckets_(std::move(valueBuckets))
{
    maxRow_ = static_cast<int>(valueBuckets_.size());
    if (maxRow_ > 0) {
        for (auto it = valueBuckets_[0].values_.begin(); it != valueBuckets_[0].values_.end(); it++) {
            colNames_.push_back(it->first);
            colTypes_.push_back(it->second.GetType());
        }
        maxCol_ = static_cast<int>(colNames_.size());
    }
}

CacheResultSet::~CacheResultSet()
{
}

int CacheResultSet::GetRowCount(int &count)
{
    if (isClosed_) {
        return E_ALREADY_CLOSED;
    }
    count = static_cast<int>(maxRow_);
    return E_OK;
}

int CacheResultSet::GetAllColumnNames(std::vector<std::string> &columnNames)
{
    if (isClosed_) {
        return E_ALREADY_CLOSED;
    }
    columnNames = colNames_;
    return E_OK;
}

int CacheResultSet::GetBlob(int columnIndex, std::vector<uint8_t> &blob)
{
    if (isClosed_) {
        return E_ALREADY_CLOSED;
    }
    if (columnIndex < 0 || columnIndex >= maxCol_) {
        return E_COLUMN_OUT_RANGE;
    }
    auto name = colNames_[columnIndex];
    std::shared_lock<decltype(rwMutex_)> lock(rwMutex_);
    if (row_ < 0 || row_ >= maxRow_) {
        return E_ROW_OUT_RANGE;
    }
    return valueBuckets_[row_].values_[name].GetBlob(blob);
}

int CacheResultSet::GetString(int columnIndex, std::string &value)
{
    if (isClosed_) {
        return E_ALREADY_CLOSED;
    }
    if (columnIndex < 0 || columnIndex >= maxCol_) {
        return E_COLUMN_OUT_RANGE;
    }
    auto name = colNames_[columnIndex];
    std::shared_lock<decltype(rwMutex_)> lock(rwMutex_);
    if (row_ < 0 || row_ >= maxRow_) {
        return E_ROW_OUT_RANGE;
    }
    return valueBuckets_[row_].values_[name].GetString(value);
}

int CacheResultSet::GetInt(int columnIndex, int &value)
{
    if (isClosed_) {
        return E_ALREADY_CLOSED;
    }
    if (columnIndex < 0 || columnIndex >= maxCol_) {
        return E_COLUMN_OUT_RANGE;
    }
    auto name = colNames_[columnIndex];
    std::shared_lock<decltype(rwMutex_)> lock(rwMutex_);
    if (row_ < 0 || row_ >= maxRow_) {
        return E_ROW_OUT_RANGE;
    }
    return valueBuckets_[row_].values_[name].GetInt(value);
}

int CacheResultSet::GetLong(int columnIndex, int64_t &value)
{
    if (isClosed_) {
        return E_ALREADY_CLOSED;
    }
    if (columnIndex < 0 || columnIndex >= maxCol_) {
        return E_COLUMN_OUT_RANGE;
    }
    auto name = colNames_[columnIndex];
    std::shared_lock<decltype(rwMutex_)> lock(rwMutex_);
    if (row_ < 0 || row_ >= maxRow_) {
        return E_ROW_OUT_RANGE;
    }
    return valueBuckets_[row_].values_[name].GetLong(value);
}

int CacheResultSet::GetDouble(int columnIndex, double &value)
{
    if (isClosed_) {
        return E_ALREADY_CLOSED;
    }
    if (columnIndex < 0 || columnIndex >= maxCol_) {
        return E_COLUMN_OUT_RANGE;
    }
    auto name = colNames_[columnIndex];
    std::shared_lock<decltype(rwMutex_)> lock(rwMutex_);
    if (row_ < 0 || row_ >= maxRow_) {
        return E_ROW_OUT_RANGE;
    }
    return valueBuckets_[row_].values_[name].GetDouble(value);
}

int CacheResultSet::IsColumnNull(int columnIndex, bool &isNull)
{
    if (isClosed_) {
        return E_ALREADY_CLOSED;
    }
    if (columnIndex < 0 || columnIndex >= maxCol_) {
        return E_COLUMN_OUT_RANGE;
    }
    auto name = colNames_[columnIndex];
    std::shared_lock<decltype(rwMutex_)> lock(rwMutex_);
    if (row_ < 0 || row_ >= maxRow_) {
        return E_ROW_OUT_RANGE;
    }
    isNull = valueBuckets_[row_].values_[name].GetType() == ValueObject::TYPE_NULL;
    return E_OK;
}

int CacheResultSet::GetRow(RowEntity &rowEntity)
{
    if (isClosed_) {
        return E_ALREADY_CLOSED;
    }
    // Record the failure flag under the shared lock; write the message only after
    // the lock is released (SetLastErrorMsg takes the exclusive lock itself) so
    // the shared-lock region never writes lastErrMsg_.
    int errCode = E_OK;
    {
        std::shared_lock<decltype(rwMutex_)> lock(rwMutex_);
        if (row_ < 0 || row_ >= maxRow_) {
            return E_ROW_OUT_RANGE;
        }
        rowEntity.Clear(colNames_.size());
        int32_t index = 0;
        for (auto &columnName : colNames_) {
            ValueObject object;
            if (!valueBuckets_[row_].GetObject(columnName, object)) {
                errCode = E_ERROR;
                break;
            }
            rowEntity.Put(columnName, index, std::move(object));
            index++;
        }
    }
    if (errCode != E_OK) {
        SetLastErrorMsg("Failed to get row: column value not found in cache");
        return E_ERROR;
    }
    return E_OK;
}

int CacheResultSet::GoToRow(int position)
{
    if (isClosed_) {
        return E_ALREADY_CLOSED;
    }
    std::unique_lock<decltype(rwMutex_)> lock(rwMutex_);
    if (position >= maxRow_) {
        row_ = maxRow_;
        return E_ROW_OUT_RANGE;
    }
    if (position < 0) {
        row_ = -1;
        return E_ROW_OUT_RANGE;
    }
    row_ = position;
    return E_OK;
}

int CacheResultSet::GetColumnType(int columnIndex, ColumnType &columnType)
{
    if (isClosed_) {
        return E_ALREADY_CLOSED;
    }
    if (columnIndex < 0 || columnIndex >= maxCol_) {
        return E_COLUMN_OUT_RANGE;
    }
    auto index = colTypes_[columnIndex];
    if (index < ValueObject::TYPE_NULL || index >= ValueObject::TYPE_MAX) {
        return E_INVALID_COLUMN_TYPE;
    }
    columnType = COLUMNTYPES[index];
    return E_OK;
}

int CacheResultSet::GetRowIndex(int &position) const
{
    if (isClosed_) {
        return E_ALREADY_CLOSED;
    }
    std::shared_lock<decltype(rwMutex_)> lock(rwMutex_);
    position = row_;
    return E_OK;
}

int CacheResultSet::GoTo(int offset)
{
    int target = offset;
    {
        std::shared_lock<decltype(rwMutex_)> lock(rwMutex_);
        target += row_;
    }
    return GoToRow(target);
}

int CacheResultSet::GoToFirstRow()
{
    return GoToRow(0);
}

int CacheResultSet::GoToLastRow()
{
    return GoToRow(maxRow_ - 1);
}

int CacheResultSet::GoToNextRow()
{
    return GoTo(1);
}

int CacheResultSet::GoToPreviousRow()
{
    return GoTo(-1);
}

int CacheResultSet::IsAtFirstRow(bool &result) const
{
    if (isClosed_) {
        return E_ALREADY_CLOSED;
    }
    std::shared_lock<decltype(rwMutex_)> lock(rwMutex_);
    result = row_ == 0;
    return E_OK;
}

int CacheResultSet::IsAtLastRow(bool &result)
{
    if (isClosed_) {
        return E_ALREADY_CLOSED;
    }
    std::shared_lock<decltype(rwMutex_)> lock(rwMutex_);
    result = row_ == maxRow_ - 1;
    return E_OK;
}

int CacheResultSet::IsStarted(bool &result) const
{
    if (isClosed_) {
        return E_ALREADY_CLOSED;
    }
    std::shared_lock<decltype(rwMutex_)> lock(rwMutex_);
    result = row_ == -1;
    return E_OK;
}

int CacheResultSet::IsEnded(bool &result)
{
    if (isClosed_) {
        return E_ALREADY_CLOSED;
    }
    std::shared_lock<decltype(rwMutex_)> lock(rwMutex_);
    result = maxRow_ == 0 || row_ == maxRow_;
    return E_OK;
}

int CacheResultSet::GetColumnCount(int &count)
{
    if (isClosed_) {
        return E_ALREADY_CLOSED;
    }
    count = maxCol_;
    return E_OK;
}

int CacheResultSet::GetColumnIndex(const std::string &columnName, int &columnIndex)
{
    if (isClosed_) {
        return E_ALREADY_CLOSED;
    }
    for (int i = 0; i < maxCol_; ++i) {
        if (colNames_[i] == columnName) {
            columnIndex = i;
            return E_OK;
        }
    }
    SetLastErrorMsg("Failed to get column index: column name not found in cache");
    return E_ERROR;
}

int CacheResultSet::GetColumnName(int columnIndex, std::string &columnName)
{
    if (isClosed_) {
        return E_ALREADY_CLOSED;
    }
    if (columnIndex < 0 || columnIndex >= maxCol_) {
        return E_COLUMN_OUT_RANGE;
    }
    columnName = colNames_[columnIndex];
    return E_OK;
}

bool CacheResultSet::IsClosed() const
{
    return isClosed_;
}

int CacheResultSet::Close()
{
    if (!isClosed_) {
        auto colNames = std::move(colNames_);
        auto colTypes = std::move(colTypes_);
        auto valueBuckets = std::move(valueBuckets_);
        row_ = -1;
        maxRow_ = -1;
        maxCol_ = -1;
        isClosed_ = true;
    }
    return E_OK;
}

int CacheResultSet::GetAsset(int32_t col, ValueObject::Asset &value)
{
    if (isClosed_) {
        return E_ALREADY_CLOSED;
    }
    if (col < 0 || col >= maxCol_) {
        return E_COLUMN_OUT_RANGE;
    }
    auto name = colNames_[col];
    std::shared_lock<decltype(rwMutex_)> lock(rwMutex_);
    if (row_ < 0 || row_ >= maxRow_) {
        return E_ROW_OUT_RANGE;
    }
    return valueBuckets_[row_].values_[name].GetAsset(value);
}

int CacheResultSet::GetAssets(int32_t col, ValueObject::Assets &value)
{
    if (isClosed_) {
        return E_ALREADY_CLOSED;
    }
    if (col < 0 || col >= maxCol_) {
        return E_COLUMN_OUT_RANGE;
    }
    auto name = colNames_[col];
    std::shared_lock<decltype(rwMutex_)> lock(rwMutex_);
    if (row_ < 0 || row_ >= maxRow_) {
        return E_ROW_OUT_RANGE;
    }
    return valueBuckets_[row_].values_[name].GetAssets(value);
}

int CacheResultSet::GetFloat32Array(int32_t index, ValueObject::FloatVector &vecs)
{
    if (isClosed_) {
        return E_ALREADY_CLOSED;
    }
    if (index < 0 || index >= maxCol_) {
        return E_COLUMN_OUT_RANGE;
    }
    auto name = colNames_[index];
    std::shared_lock<decltype(rwMutex_)> lock(rwMutex_);
    if (row_ < 0 || row_ >= maxRow_) {
        return E_ROW_OUT_RANGE;
    }
    return valueBuckets_[row_].values_[name].GetVecs(vecs);
}

int CacheResultSet::Get(int32_t col, ValueObject &value)
{
    if (isClosed_) {
        return E_ALREADY_CLOSED;
    }
    if (col < 0 || col >= maxCol_) {
        return E_COLUMN_OUT_RANGE;
    }
    auto name = colNames_[col];
    std::shared_lock<decltype(rwMutex_)> lock(rwMutex_);
    if (row_ < 0 || row_ >= maxRow_) {
        return E_ROW_OUT_RANGE;
    }
    value = valueBuckets_[row_].values_[name];
    return E_OK;
}

int CacheResultSet::GetSize(int columnIndex, size_t &size)
{
    if (isClosed_) {
        return E_ALREADY_CLOSED;
    }
    ColumnType type;
    int32_t errCode = GetColumnType(columnIndex, type);
    if (errCode != E_OK) {
        return errCode;
    }
    ValueObject object;
    errCode = Get(columnIndex, object);
    if (errCode != E_OK) {
        return errCode;
    }
    if (type == ColumnType::TYPE_BLOB) {
        std::vector<uint8_t> value = object;
        size = value.size();
    } else if (type == ColumnType::TYPE_STRING) {
        // Add 1 to size for the string terminator (null character).
        std::string value = object;
        size = value.size() + 1;
    } else if (type == ColumnType::TYPE_NULL) {
        size = 0;
    } else {
        return E_INVALID_COLUMN_TYPE;
    }
    return E_OK;
}
} // namespace NativeRdb
} // namespace OHOS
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

#ifndef NATIVE_RDB_RDB_STORE_IMPL_H
#define NATIVE_RDB_RDB_STORE_IMPL_H

#include <atomic>
#include <cstdint>
#include <future>
#include <list>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <shared_mutex>
#include <thread>

#include "concurrent_map.h"
#include "connection_pool.h"
#include "knowledge_schema_helper.h"
#include "rdb_audit_logger.h"
#include "rdb_errno.h"
#include "rdb_obs_manager.h"
#include "rdb_open_callback.h"
#include "rdb_service.h"
#include "rdb_store.h"
#include "rdb_store_config.h"
#include "rdb_types.h"
#include "sql_timeout_guard.h"
#include "sqlite_sql_builder.h"
#include "sqlite_statement.h"
#include "value_object.h"


namespace OHOS {
class ExecutorPool;
}

namespace OHOS::NativeRdb {
class DelayNotify;
class RdbStoreLocalDbObserver;
using RdbStoreObserver = DistributedRdb::RdbStoreObserver;
class RdbStoreLocalObserver {
public:
    explicit RdbStoreLocalObserver(std::shared_ptr<RdbStoreObserver> observer) : observer_(observer){};
    virtual ~RdbStoreLocalObserver(){};
    void OnChange()
    {
        auto obs = observer_.lock();
        if (obs != nullptr) {
            obs->OnChange();
        }
    }
    std::shared_ptr<RdbStoreObserver> getObserver()
    {
        return observer_.lock();
    }

private:
    std::weak_ptr<RdbStoreObserver> observer_;
};

/**
 * @brief RAII guard that holds drained transaction connections during MANUAL_TRIGGER backup.
 *
 * On destruction:
 *   1. If releaseNow is true, marks each held connection non-recyclable so that
 *      ConnectionPool::Container::ReleaseTrans destroys them (instead of returning to idle pool).
 *   2. Releases heldConns (triggers RAII release via Convert2AutoConn lambda).
 *   3. If pool is non-null, re-enables the transaction container via pool->EnableTrans().
 *
 * Construct an empty guard when not in MANUAL_TRIGGER mode; its destructor is a no-op.
 */
class TransAcquireGuard {
public:
    std::shared_ptr<ConnectionPool> pool;
    ConnectionPool::SharedConns heldConns;
    bool releaseNow = false; // set to true only when backup succeeds

    ~TransAcquireGuard();

    /**
     * @brief Factory: blocks new trans conns and waits up to 2s for existing ones to drain.
     * @param pool The connection pool (by value; cheap copy of shared_ptr).
     * @return {errCode, guard}. On success guard holds the drained conns and pool.
     *         On timeout returns {E_DATABASE_BUSY, empty guard}; the container is already
     *         auto-re-enabled by AcquireAndDisableTrans, and the returned guard's destructor
     *         is a no-op (pool is null). If pool is null, returns {E_OK, empty guard}.
     */
    static std::pair<int32_t, TransAcquireGuard> FromPool(std::shared_ptr<ConnectionPool> pool);

private:
    void MarkHeldConnsNonRecyclable() const;
};

class RdbStoreImpl : public RdbStore {
public:
    RdbStoreImpl(const RdbStoreConfig &config);
    ~RdbStoreImpl() override;
    virtual int32_t Init(
        int version, RdbOpenCallback &openCallback, bool isNeedSetAcl = false, bool isSilentAccessible = false);
    std::shared_ptr<AbsSharedResultSet> QuerySql(
        const std::string &sql, const Values &args, const QueryConfig &config = {}) override;
    std::shared_ptr<ResultSet> QueryByStep(const std::string &sql, const Values &args, const QueryOptions &options,
        const QueryConfig &config = {}) override;
    std::shared_ptr<ResultSet> RemoteQuery(
        const std::string &device, const AbsRdbPredicates &predicates, const Fields &columns, int &errCode) override;
    std::pair<int32_t, std::shared_ptr<ResultSet>> QuerySharingResource(
        const AbsRdbPredicates &predicates, const Fields &columns) override;
    std::pair<int32_t, Results> ExecuteExt(const std::string &sql, const Values &args) override;
    int ExecuteAndGetLong(int64_t &outValue, const std::string &sql, const Values &args) override;
    int ExecuteAndGetString(std::string &outValue, const std::string &sql, const Values &args) override;
    int ExecuteForLastInsertedRowId(int64_t &outValue, const std::string &sql, const Values &args) override;
    int ExecuteForChangedRowCount(int64_t &outValue, const std::string &sql, const Values &args) override;
    std::pair<RdbErr, int64_t> BeginTransWithDetail() override;
    bool IsInTransaction() override;
    int Release(const ReleaseOption &option) override;
    int32_t SetTokenizer(Tokenizer tokenizer) override;
    bool IsOpen() const override;
    std::string GetPath() override;
    bool IsReadOnly() const override;
    bool IsMemoryRdb() const override;
    bool IsHoldingConnection() override;
    bool IsSlaveDiffFromMaster() const override;
    bool IsSlave_available() const override;
    int ForceRestore(const std::string &backupPath, const std::vector<uint8_t> &newKey) override;
    int Count(int64_t &outValue, const AbsRdbPredicates &predicates) override;
    RdbErr RetainDeviceDataWithDetail(const std::map<std::string, std::vector<std::string>> &retainDevices) override;
    std::pair<RdbErr, int32_t> UpdateDistributedInfoWithDetail(
        const DistributedRdb::DistributedInfo &distributedInfo, const AbsRdbPredicates &predicates) override;
    std::string ObtainDistributedTableName(const std::string &device, const std::string &table, int &errCode) override;
    int StopCloudSync() override;
    int Subscribe(const SubscribeOption &option, std::shared_ptr<RdbStoreObserver> observer) override;
    int UnSubscribe(const SubscribeOption &option, std::shared_ptr<RdbStoreObserver> observer) override;
    int SubscribeObserver(const SubscribeOption &option, const std::shared_ptr<RdbStoreObserver> &observer) override;
    int UnsubscribeObserver(const SubscribeOption &option, const std::shared_ptr<RdbStoreObserver> &observer) override;
    int RegisterAutoSyncCallback(std::shared_ptr<DetailProgressObserver> observer) override;
    int UnregisterAutoSyncCallback(std::shared_ptr<DetailProgressObserver> observer) override;
    int Notify(const std::string &event) override;
    int SetSearchable(bool isSearchable) override;
    int RequestFullDataDonation(const std::vector<std::string> &tables) override;
    ModifyTime GetModifyTime(
        const std::string &table, const std::string &columnName, std::vector<PRIKey> &keys) override;
    int GetRebuilt(RebuiltType &rebuilt) override;
    RdbErr ModifyLockStatusWithDetail(const AbsRdbPredicates &predicates, bool isLock) override;
    int32_t GetDbType() const override;
    std::pair<int32_t, uint32_t> LockCloudContainer() override;
    int32_t UnlockCloudContainer() override;
    int InterruptBackup() override;
    int32_t GetBackupStatus() const override;
    int32_t GetInitStatus() const;
    int CleanDirtyLog(const std::string &table, uint64_t cursor) override;
    int InitKnowledgeSchema(const DistributedRdb::RdbKnowledgeSchema &schema) override;
    int RegisterAlgo(const std::string &clstAlgoName, ClusterAlgoFunc func) override;
    int ConfigLocale(const std::string &localeStr) override;
    int ArchiveSyncedData(const std::string &table, uint64_t cursor) override;
    int DeleteSyncedData(const std::string &table, const std::vector<std::vector<PRIKey>> &keys) override;
    int SetScreenState(ScreenLockState state) override;
    int SetDeviceHealthyState(DeviceHealthyState state) override;
    int AddPolicy(const std::string &policy) override;
    int RemovePolicy(const std::string &policyName) override;

    RdbErr ExecuteSqlWithDetail(const std::string &sql, const Values &args) override;
    std::pair<RdbErr, ValueObject> ExecuteWithDetail(
        const std::string &sql, const Values &args, int64_t trxId, const ExecuteConfig &config = {}) override;

    std::pair<RdbErr, int64_t> ExecuteForLastInsertedRowIdWithTimeout(
        const std::string &sql, const Values &args, int64_t timeoutMs);

    RdbErr GetVersionWithDetail(int &version) override;
    RdbErr SetVersionWithDetail(int version) override;
    RdbErr BeginTransactionWithDetail() override;
    RdbErr RollBackWithDetail() override;
    RdbErr RollBackWithDetail(int64_t trxId) override;
    RdbErr CommitWithDetail() override;
    RdbErr CommitWithDetail(int64_t trxId) override;
    RdbErr BackupWithDetail(
        const std::string &databasePath, const std::vector<uint8_t> &encryptKey, bool verifyDb) override;
    RdbErr RestoreWithDetail(const std::string &backupPath, const std::vector<uint8_t> &newKey) override;

    std::pair<RdbErr, int32_t> AttachWithDetail(
        const RdbStoreConfig &config, const std::string &attachName, int32_t waitTime) override;
    std::pair<RdbErr, int32_t> DetachWithDetail(const std::string &attachName, int32_t waitTime) override;
    RdbErr SetDistributedTablesWithDetail(const std::vector<std::string> &tables, int32_t type,
        const DistributedRdb::DistributedConfig &distributedConfig) override;
    int Rekey(const RdbStoreConfig::CryptoParam &cryptoParam) override;
    int RekeyEx(const RdbStoreConfig::CryptoParam &cryptoParam) override;
    int Sync(const SyncOption &option, const AbsRdbPredicates &predicate, const AsyncBrief &async) override;
    int SyncEx(const SyncOption &option, const AbsRdbPredicates &predicate, const AsyncBriefEx &callback) override;
    int Sync(const SyncOption &option, const std::vector<std::string> &tables, const AsyncDetail &async) override;
    int Sync(const SyncOption &option, const AbsRdbPredicates &predicate, const AsyncDetail &async) override;

    std::pair<RdbErr, std::shared_ptr<Transaction>> CreateTransactionWithDetail(int32_t type) override;
    std::pair<RdbErr, int64_t> InsertWithDetail(
        const std::string &table, const Row &row, const InsertConfig &config) override;
    std::pair<RdbErr, int64_t> BatchInsertWithDetail(const std::string &table, const ValuesBuckets &rows) override;
    std::pair<RdbErr, Results> BatchInsertWithDetail(
        const std::string &table, const RefRows &rows, const BatchInsertConfig &config) override;
    std::pair<RdbErr, Results> UpdateWithDetail(
        const Row &row, const AbsRdbPredicates &predicates, const UpdateConfig &config) override;
    std::pair<RdbErr, Results> DeleteWithDetail(
        const AbsRdbPredicates &predicates, const DeleteConfig &config) override;

private:
    bool CheckRekeyMode(const RdbStoreConfig::CryptoParam &cryptoParam);
    int ExecuteRekey(
        const std::shared_ptr<ConnectionPool> &pool, const RdbStoreConfig::CryptoParam &cryptoParam);
    int ExecuteRekeyEx(
        const std::shared_ptr<ConnectionPool> &pool, const RdbStoreConfig::CryptoParam &cryptoParam);

public:
    // not virtual functions /
    const RdbStoreConfig &GetConfig();
    std::string GetName();
    int32_t ExchangeSlaverToMaster();
    void Close();
    int RestorePoolOnTimeout(std::shared_ptr<ConnectionPool> pool,
        const std::shared_ptr<DistributedRdb::RdbService> &service, const char *reason);

protected:
    std::string GetLogTableName(const std::string &tableName) override;

public:
    // Wait for the in-flight async AfterOpen so its service-side meta cannot race with a later close/release/delete.
    int WaitAfterOpen() override;
    std::pair<int, PrimaryAndReplicaInfo> GetPrimaryReplicaInfo(const std::vector<std::string> &tableNames) override;

private:
    using Stmt = std::shared_ptr<Statement>;
    using RdbParam = DistributedRdb::RdbSyncerParam;
    using Options = DistributedRdb::RdbService::Option;
    using Memo = DistributedRdb::PredicatesMemo;
    using ReportFunc = std::function<void(const DistributedRdb::RdbStatEvent &)>;

protected:
    // Exposed for the fault-injection decorator (RdbStoreDecorator), which
    // carries the RdbStatReporter instrumentation moved out of the sink
    // methods; the report function itself stays owned by the store.
    std::shared_ptr<ReportFunc> GetReportFunc() const
    {
        return reportFunc_;
    }

    // Transaction-object factory used by CreateTransaction; the
    // fault-injection decorator overrides it to construct the decorated
    // transaction with the store's injector member.
    virtual std::pair<int32_t, std::shared_ptr<Transaction>> CreateTransactionObj(
        int32_t type, std::shared_ptr<Connection> conn);

private:
    class CloudTables {
    public:
        int32_t AddTables(const std::vector<std::string> &tables);
        int32_t RmvTables(const std::vector<std::string> &tables);
        bool Contains(const std::string &table);

    private:
        std::mutex mutex_;
        std::set<std::string> tables_;
    };
    static void AfterOpen(
        const RdbParam &param, int32_t retry = 0, const std::shared_ptr<std::promise<void>> &promise = nullptr);
    void AfterOpenAsync(const RdbParam &param);
    static void RegisterMatrix(const RdbStoreConfig &config, const RdbParam &param, int32_t retry = 0,
        std::weak_ptr<ConnectionPool> connPool = {});
    int32_t ProcessOpenCallback(int version, RdbOpenCallback &openCallback);
    int32_t CreatePool(bool &created);
    bool DisableServiceForReplicaMigration();
    void EnableServiceForReplicaMigration();
    static void RegisterDataChangeCallback(
        std::shared_ptr<DelayNotify> delayNotifier, std::weak_ptr<ConnectionPool> connPool, int retry);
    int InnerOpen();
    static bool SetFileGid(const RdbStoreConfig &config, int32_t gid);
    void InitReportFunc(const RdbParam &param);
    void InitSyncerParam(const RdbStoreConfig &config, bool created);
    int32_t SetSecurityLabel(const RdbStoreConfig &config);
    RdbErr ExecuteByTrxId(const std::string &sql, int64_t trxId, bool closeConnAfterExecute = false,
        const std::vector<ValueObject> &bindArgs = {});
    RdbErr ExecuteCommitStatement(const std::string &sqlStr, size_t id, bool outer);
    std::pair<int32_t, ValueObject> HandleDifferentSqlTypes(
        std::shared_ptr<Statement> &&statement, const std::string &sql, int32_t code, int sqlType);
    RdbErr CheckAttach(const std::string &sql);
    std::pair<RdbErr, Stmt> BeginExecuteSql(const std::string &sql);
    int GetDataBasePath(const std::string &databasePath, std::string &backupFilePath);
    void DoCloudSync();
    int32_t InitOwner(int version, RdbOpenCallback &openCallback);
    std::pair<RdbErr, int64_t> ExecuteBatchInsert(const std::shared_ptr<ConnectionPool> &pool,
        const std::shared_ptr<Connection> &conn, const SqliteSqlBuilder::BatchRefSqls &executeSqlArgs,
        const std::string &table);
    std::pair<RdbErr, int64_t> ExecuteBatchArgs(const std::shared_ptr<ConnectionPool> &pool, const Stmt &statement,
        const std::vector<std::vector<SqliteSqlBuilder::RefValue>> &bindArgs, const std::string &table);
    static int InnerSync(
        const RdbParam &param, const Options &option, const Memo &predicates, const AsyncDetail &async);
    int InnerBackup(const std::string &databasePath,
        const std::vector<uint8_t> &destEncryptKey = std::vector<uint8_t>(), bool verifyDb = true);
    // Backs up to slave db file; for MANUAL_TRIGGER mode blocks new trans conns and
    // waits up to 2s for existing ones to drain before performing the backup.
    int BackupSlaveDb(const std::string &databasePath, bool verifyDb);
    ModifyTime GetModifyTimeByRowId(const std::string &logTable, std::vector<PRIKey> &keys);
    std::string GetUri(const std::string &event);
    int SubscribeLocal(const SubscribeOption &option, std::shared_ptr<RdbStoreObserver> observer);
    int SubscribeLocalShared(const SubscribeOption &option, std::shared_ptr<RdbStoreObserver> observer);
    int32_t SubscribeLocalDetail(const SubscribeOption &option, const std::shared_ptr<RdbStoreObserver> &observer);
    int SubscribeRemote(const SubscribeOption &option, std::shared_ptr<RdbStoreObserver> observer);
    int UnSubscribeLocal(const SubscribeOption &option, std::shared_ptr<RdbStoreObserver> observer);
    int UnSubscribeLocalShared(const SubscribeOption &option, std::shared_ptr<RdbStoreObserver> observer);
    int32_t UnsubscribeLocalDetail(const SubscribeOption &option, const std::shared_ptr<RdbStoreObserver> &observer);
    int UnSubscribeRemote(const SubscribeOption &option, std::shared_ptr<RdbStoreObserver> observer);
    int RegisterDataChangeCallback();
    void InitDelayNotifier();
    std::shared_ptr<DelayNotify> GetDelayNotifier() const;
    void TryDump(int32_t code, const char *dumpHeader);
    static std::pair<int32_t, std::shared_ptr<Connection>> CreateWritableConn(
        const RdbStoreConfig &config, const std::weak_ptr<ConnectionPool> &pool = {});
    std::vector<ValueObject> CreateBackupBindArgs(
        const std::string &databasePath, const std::vector<uint8_t> &destEncryptKey);
    std::pair<RdbErr, Stmt> GetStatement(
        const std::string &sql, std::shared_ptr<Connection> conn, const std::string &returningSql = "") const;
    std::pair<RdbErr, Stmt> GetStatement(const std::string &sql, bool read, SqlTimeoutGuard &guard, int64_t timeoutMs,
        const std::string &returningSql = "") const;
    std::pair<RdbErr, Stmt> GetStatement(
        const std::string &sql, bool read = false, const std::string &returningSql = "") const;
    std::pair<RdbErr, Stmt> AdoptCreateResult(
        std::pair<int32_t, Stmt> result, const std::shared_ptr<Connection> &conn) const;
    RdbErr ExecuteAttachStatement(const std::string &sql, const std::shared_ptr<Connection> &conn,
        const std::vector<ValueObject> &bindArgs, bool forceErrorOnPrepare);
    RdbErr AttachInner(const RdbStoreConfig &config, const std::string &attachName, const std::string &dbPath,
        const std::vector<uint8_t> &key, int32_t waitTime);
    RdbErr SetDefaultEncryptSql(
        const std::shared_ptr<Statement> &statement, std::string sql, const RdbStoreConfig &config);
    RdbErr SetDefaultEncryptAlgo(const ConnectionPool::SharedConn &conn, const RdbStoreConfig &config);
    RdbErr GetHashKeyForLockRow(const AbsRdbPredicates &predicates, std::vector<std::vector<uint8_t>> &hashKeys);
    std::string GetSlaveName(const std::string &dbName);
    void NotifyDataChange();
    bool TryGetMasterSlaveBackupPath(const std::string &srcPath, std::string &destPath, bool isRestore = false);
    int GetDestPath(const std::string &backupPath, std::string &destPath);
    std::shared_ptr<ConnectionPool> GetPool() const;
    int HandleCloudSyncAfterSetDistributedTables(
        const std::vector<std::string> &tables, const DistributedRdb::DistributedConfig &distributedConfig);
    RdbErr CleanDirtyDataWithDetail(const std::string &table, uint64_t cursor) override;
    RdbErr CleanDeviceDirtyDataWithDetail(const std::string &table, uint64_t cursor) override;
    std::pair<RdbErr, std::shared_ptr<Connection>> GetConn(bool isRead);
    void InterruptHolders(const std::shared_ptr<ConnectionPool> &pool);
    void AppendErrorContext(RdbErr &err, const std::string &table) const;
    std::pair<RdbErr, Results> ExecuteForRow(const std::string &sql, const Values &args,
        const ReturningConfig &config = {}, const std::string &returningSql = "", int64_t timeoutMs = 0);
    std::pair<int32_t, Results> GenerateResult(int32_t code, std::shared_ptr<Statement> statement,
        std::vector<ValuesBucket> &&returningValues, bool isDML, int32_t rowIndex = ReturningConfig::FIRST_ROW_INDEX);
    int32_t HandleSchemaDDL(std::shared_ptr<Statement> &&statement, const std::string &sql);
    using BatchSqlArgs =
        std::vector<std::pair<std::string, std::vector<std::vector<std::reference_wrapper<ValueObject>>>>>;
    std::pair<RdbErr, Results> ExecuteBatchInsertReturning(const BatchSqlArgs &sqlArgs,
        const std::shared_ptr<Connection> &conn, const ReturningConfig &config, Resolution resolution);
    void BatchInsertArgsDfx(int argsSize);
    void SetKnowledgeSchema();
    std::shared_ptr<NativeRdb::KnowledgeSchemaHelper> GetKnowledgeSchemaHelper();
    void SwitchOver(bool isUseReplicaDb);
    bool TryAsyncRepair();
    bool IsInAsyncRestore(const std::string &dbPath);
    int StartAsyncRestore(std::shared_ptr<ConnectionPool> pool, const bool isForceRestore = false) const;
    int StartAsyncBackupIfNeed(std::shared_ptr<SlaveStatus> slaveStatus);
    RdbErr RestoreInner(const std::string &destPath, const std::vector<uint8_t> &newKey, const bool isForceRestore,
        std::shared_ptr<ConnectionPool> pool);
    RdbErr RestoreCommon(const std::string &backupPath, const std::vector<uint8_t> &newKey, const bool isForceRestore);
    RdbErr PrepareBackupFile(const std::string &backupFilePath, std::string &tempPath);
    void FinalizeBackupFile(const std::string &backupFilePath, const std::string &tempPath, int ret);
    bool IsInvalidDistributedConfig(const DistributedRdb::DistributedConfig &distributedConfig);
    static int32_t RestoreWithPool(
        std::shared_ptr<ConnectionPool> pool, const std::string &path, const bool isForceRestore = false);
    static bool IsKnowledgeDataChange(const DistributedRdb::RdbChangedData &rdbChangedData);
    static bool IsNotifyService(const DistributedRdb::RdbChangedData &rdbChangedData,
        const DistributedRdb::RdbNotifyConfig &rdbNotifyConfig, const std::shared_ptr<CloudTables> &cloudInfo);
    static bool IsCloudTableChanged(
        const DistributedRdb::RdbChangedData &rdbChangedData, const std::shared_ptr<CloudTables> &cloudInfo);
    static void ReplayCallbackImpl(const RdbStoreConfig &config, std::weak_ptr<ConnectionPool> pool = {});
    std::pair<RdbErr, std::vector<std::string>> ConvertToUuids(const std::vector<std::string> &devices);

    static constexpr char SCHEME_RDB[] = "rdb://";
    static constexpr uint32_t EXPANSION = 2;
    static inline constexpr uint32_t INTERVAL = 200;
    static inline constexpr uint32_t AFTER_OPEN_WAIT_INTERVAL = 2000;
    static inline constexpr uint32_t RETRY_INTERVAL = 5; // s
    static inline constexpr int32_t MAX_RETRY_TIMES = 5;
    static constexpr const char *ROW_ID = "ROWID";
    bool isOpen_ = false;
    bool isReadOnly_ = false;
    bool isMemoryRdb_ = false;
    bool isUseReplicaDb_ = false;
    std::atomic<bool> isNeedSetAcl_{ false };
    bool isSilentAccessible_ = false;
    uint32_t rebuild_ = RebuiltType::NONE;
    int32_t initStatus_ = -1;
    const std::shared_ptr<SlaveStatus> slaveStatus_ = std::make_shared<SlaveStatus>(SlaveStatus::UNDEFINED);
    int64_t vSchema_ = 0;
    std::atomic<int64_t> newTrxId_ = 1;
    std::shared_ptr<RdbStoreConfig> configHolder_;
    const RdbStoreConfig &config_;
    // Can only be modified within the constructor
    DistributedRdb::RdbSyncerParam syncerParam_;
    DistributedRdb::RdbStatEvent statEvent_;
    std::shared_ptr<ReportFunc> reportFunc_ = nullptr;
    std::string path_;
    const std::string name_;
    mutable std::shared_mutex poolMutex_;
    std::mutex mutex_;
    std::mutex initMutex_;
    const std::unique_ptr<RdbAuditLogger> auditLoggerHolder_;
    RdbAuditLogger &auditLogger_;
    std::shared_ptr<ConnectionPool> connectionPool_ = nullptr;
    mutable std::mutex delayNotifierMutex_;
    std::shared_ptr<DelayNotify> delayNotifier_ = nullptr;
    std::shared_ptr<CloudTables> cloudInfo_ = std::make_shared<CloudTables>();
    RdbObsManager obsManger_;
    std::map<std::string, std::list<std::shared_ptr<RdbStoreLocalObserver>>> localObservers_;
    std::list<std::shared_ptr<RdbStoreLocalDbObserver>> localDetailObservers_;
    ConcurrentMap<std::string, std::string> attachedInfo_;
    ConcurrentMap<int64_t, std::shared_ptr<Connection>> trxConnMap_ = {};
    std::list<std::weak_ptr<Transaction>> transactions_;
    std::mutex helperMutex_;
    std::shared_ptr<NativeRdb::KnowledgeSchemaHelper> knowledgeSchemaHelper_;
    std::shared_ptr<std::promise<void>> afterOpenPromise_;
    std::shared_future<void> afterOpenFuture_;
    std::mutex afterOpenMutex_;
    std::atomic<bool> isKnowledgeSchemaReady_{ false };
};
} // namespace OHOS::NativeRdb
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
#define LOG_TAG "AbsRdbPredicates"
#include "abs_rdb_predicates.h"

#include <variant>

#include "logger.h"
#include "rdb_trace.h"
#include "sqlite_sql_builder.h"

namespace OHOS::NativeRdb {
using namespace OHOS::Rdb;

AbsRdbPredicates::AbsRdbPredicates(const std::string &tableName)
{
    if (tableName.empty()) {
        tableName_ = "";
        LOG_DEBUG("No tableName specified.");
        return;
    }
    tableName_ = std::move(tableName);
    predicates_.tables_.push_back(tableName_);
}

AbsRdbPredicates::AbsRdbPredicates(const std::vector<std::string> &tables)
{
    if (tables.empty()) {
        tableName_ = "";
        LOG_DEBUG("No tableName specified.");
        return;
    }
    tableName_ = *(tables.begin());
    predicates_.tables_ = std::move(tables);
}

void AbsRdbPredicates::Clear()
{
    AbsPredicates::Clear();
    InitialParam();
}

void AbsRdbPredicates::InitialParam()
{
    joinTypes.clear();
    joinTableNames.clear();
    joinConditions.clear();
    joinCount = 0;
}

std::vector<std::string> AbsRdbPredicates::GetJoinTypes()
{
    return joinTypes;
}

/**
 * Sets the join types in the predicates. The value can be {@code INNER JOIN}, {@code LEFT OUTER JOIN},
 * and {@code CROSS JOIN}.
 */
void AbsRdbPredicates::SetJoinTypes(const std::vector<std::string> &joinTypes)
{
    this->joinTypes = joinTypes;
}

/**
 * Obtains the database table names of the joins in the predicates.
 */
std::vector<std::string> AbsRdbPredicates::GetJoinTableNames()
{
    return joinTableNames;
}

/**
 * Sets the database table names of the joins in the predicates.
 */
void AbsRdbPredicates::SetJoinTableNames(const std::vector<std::string> &joinTableNames)
{
    this->joinTableNames = joinTableNames;
}

/**
 * Obtains the join conditions in the predicates.
 */
std::vector<std::string> AbsRdbPredicates::GetJoinConditions()
{
    return joinConditions;
}

/**
 * Restricts the value of the field to be greater than the specified value.
 */
AbsRdbPredicates *AbsRdbPredicates::GreaterThan(const std::string &field, const ValueObject &value)
{
    if (auto pval = std::get_if<double>(&value.value)) {
        int64_t intVal = static_cast<int64_t>(*pval);
        predicates_.AddOperation(DistributedRdb::GREATER_THAN, field, intVal);
    } else if (auto pval = std::get_if<int64_t>(&value.value)) {
        predicates_.AddOperation(DistributedRdb::GREATER_THAN, field, *pval);
    }
    return (AbsRdbPredicates *)AbsPredicates::GreaterThan(field, value);
}

/**
 * Restricts the value of the field to be less than the specified value.
 */
AbsRdbPredicates *AbsRdbPredicates::LessThan(const std::string &field, const ValueObject &value)
{
    if (auto pval = std::get_if<double>(&value.value)) {
        int64_t intVal = static_cast<int64_t>(*pval);
        predicates_.AddOperation(DistributedRdb::LESS_THAN, field, intVal);
    } else if (auto pval = std::get_if<int64_t>(&value.value)) {
        predicates_.AddOperation(DistributedRdb::LESS_THAN, field, *pval);
    }
    return (AbsRdbPredicates *)AbsPredicates::LessThan(field, value);
}

/**
 * Restricts the value of the field to be less than or equal to the specified value.
 */
AbsRdbPredicates *AbsRdbPredicates::LessThanOrEqualTo(const std::string &field, const ValueObject &value)
{
    if (auto pval = std::get_if<double>(&value.value)) {
        int64_t intVal = static_cast<int64_t>(*pval);
        predicates_.AddOperation(DistributedRdb::LESS_THAN_OR_EQUAL, field, intVal);
    } else if (auto pval = std::get_if<int64_t>(&value.value)) {
        predicates_.AddOperation(DistributedRdb::LESS_THAN_OR_EQUAL, field, *pval);
    }
    return (AbsRdbPredicates *)AbsPredicates::LessThanOrEqualTo(field, value);
}

/**
 * Restricts the value of the field to be greater than or equal to the specified value.
 */
AbsRdbPredicates *AbsRdbPredicates::GreaterThanOrEqualTo(const std::string &field, const ValueObject &value)
{
    if (auto pval = std::get_if<double>(&value.value)) {
        int64_t intVal = static_cast<int64_t>(*pval);
        predicates_.AddOperation(DistributedRdb::GREATER_THAN_OR_EQUAL, field, intVal);
    } else if (auto pval = std::get_if<int64_t>(&value.value)) {
        predicates_.AddOperation(DistributedRdb::GREATER_THAN_OR_EQUAL, field, *pval);
    }
    return (AbsRdbPredicates *)AbsPredicates::GreaterThanOrEqualTo(field, value);
}

/**
 * Sets the join conditions required in the predicates.
 */
void AbsRdbPredicates::SetJoinConditions(const std::vector<std::string> &joinConditions)
{
    this->joinConditions = joinConditions;
}

/**
 * Obtains the join clause in the predicates.
 */
std::string AbsRdbPredicates::GetJoinClause() const
{
    return "";
}

/**
 * Obtains the number of joins in the predicates.
 */
int AbsRdbPredicates::GetJoinCount() const
{
    return joinCount;
}

/**
 * Sets the number of joins in the predicates.
 */
void AbsRdbPredicates::SetJoinCount(int joinCount)
{
    this->joinCount = joinCount;
}

/**
 * Obtains the table name.
 */
std::string AbsRdbPredicates::GetTableName() const
{
    return tableName_;
}

std::string AbsRdbPredicates::ToString() const
{
    std::string args;
    for (const auto &item : GetWhereArgs()) {
        args += item + ", ";
    }
    return "TableName = " + GetTableName() + ", {WhereClause:" + GetWhereClause() + ", bindArgs:{" + args + "}"
           + ", order:" + GetOrder() + ", group:" + GetGroup() + ", index:" + GetIndex()
           + ", limit:" + std::to_string(GetLimit()) + ", offset:" + std::to_string(GetOffset())
           + ", distinct:" + std::to_string(IsDistinct()) + ", isNeedAnd:" + std::to_string(IsNeedAnd())
           + ", isSorted:" + std::to_string(IsSorted()) + "}";
}

AbsRdbPredicates *AbsRdbPredicates::InDevices(std::vector<std::string> &devices)
{
    predicates_.devices_ = devices;
    return this;
}

AbsRdbPredicates *AbsRdbPredicates::InAllDevices()
{
    predicates_.devices_.clear();
    return this;
}

const DistributedRdb::PredicatesMemo &AbsRdbPredicates::GetDistributedPredicates() const
{
    int limit = GetLimit();
    if (limit >= 0) {
        predicates_.AddOperation(
            DistributedRdb::RdbPredicateOperator::LIMIT, std::to_string(limit), std::to_string(GetOffset()));
    }
    return predicates_;
}

AbsRdbPredicates *AbsRdbPredicates::EqualTo(const std::string &field, const ValueObject &value)
{
    if (auto pval = std::get_if<std::string>(&value.value)) {
        predicates_.AddOperation(DistributedRdb::EQUAL_TO, field, *pval);
    } else if (auto pval = std::get_if<double>(&value.value)) {
        int64_t intVal = static_cast<int64_t>(*pval);
        predicates_.AddOperation(DistributedRdb::EQUAL_TO, field, intVal);
    } else if (auto pval = std::get_if<int64_t>(&value.value)) {
        predicates_.AddOperation(DistributedRdb::EQUAL_TO, field, *pval);
    } else if (auto pval = std::get_if<ValueObject::Asset>(&value.value)) {
        predicates_.AddOperation(DistributedRdb::RdbPredicateOperator::ASSETS_ONLY, field, (*pval).name);
    }
    if (auto pval = std::get_if<ValueObject::Assets>(&value.value)) {
        std::vector<std::string> names;
        for (const auto &asset : *pval) {
            names.push_back(asset.name);
        }
        predicates_.AddOperation(DistributedRdb::RdbPredicateOperator::ASSETS_ONLY, field, names);
    }
    return (AbsRdbPredicates *)AbsPredicates::EqualTo(field, value);
}

AbsRdbPredicates *AbsRdbPredicates::NotEqualTo(const std::string &field, const ValueObject &value)
{
    if (auto pval = std::get_if<std::string>(&value.value)) {
        predicates_.AddOperation(DistributedRdb::NOT_EQUAL_TO, field, *pval);
    } else if (auto pval = std::get_if<double>(&value.value)) {
        int64_t intVal = static_cast<int64_t>(*pval);
        predicates_.AddOperation(DistributedRdb::NOT_EQUAL_TO, field, intVal);
    } else if (auto pval = std::get_if<int64_t>(&value.value)) {
        predicates_.AddOperation(DistributedRdb::NOT_EQUAL_TO, field, *pval);
    }
    return (AbsRdbPredicates *)AbsPredicates::NotEqualTo(field, value);
}

AbsRdbPredicates *AbsRdbPredicates::And()
{
    predicates_.AddOperation(DistributedRdb::AND, "", "");
    return (AbsRdbPredicates *)AbsPredicates::And();
}

AbsRdbPredicates *AbsRdbPredicates::Or()
{
    predicates_.AddOperation(DistributedRdb::OR, "", "");
    return (AbsRdbPredicates *)AbsPredicates::Or();
}

AbsRdbPredicates *AbsRdbPredicates::OrderByAsc(const std::string &field)
{
    std::string isAsc = "true";
    predicates_.AddOperation(DistributedRdb::ORDER_BY, field, isAsc);
    return (AbsRdbPredicates *)AbsPredicates::OrderByAsc(field);
}

AbsRdbPredicates *AbsRdbPredicates::OrderByDesc(const std::string &field)
{
    std::string isAsc = "false";
    predicates_.AddOperation(DistributedRdb::ORDER_BY, field, isAsc);
    return (AbsRdbPredicates *)AbsPredicates::OrderByDesc(field);
}

AbsPredicates *AbsRdbPredicates::BeginWrap()
{
    predicates_.AddOperation(DistributedRdb::BEGIN_GROUP, {}, "");
    return (AbsRdbPredicates *)AbsPredicates::BeginWrap();
}

AbsPredicates *AbsRdbPredicates::EndWrap()
{
    predicates_.AddOperation(DistributedRdb::END_GROUP, {}, "");
    return (AbsRdbPredicates *)AbsPredicates::EndWrap();
}

AbsPredicates *AbsRdbPredicates::In(const std::string &field, const std::vector<ValueObject> &values)
{
    std::vector<std::string> vals_string;
    std::vector<int64_t> vals_int;
    vals_string.reserve(values.size());
    vals_int.reserve(values.size());
    bool isString = false;
    for (const auto &value : values) {
        if (auto pval = std::get_if<std::string>(&value.value)) {
            vals_string.emplace_back(*pval);
            isString = true;
        } else if (auto pval = std::get_if<double>(&value.value)) {
            int64_t intVal = static_cast<int64_t>(*pval);
            vals_int.emplace_back(intVal);
        } else if (auto pval = std::get_if<int64_t>(&value.value)) {
            vals_int.emplace_back(*pval);
        } else {
            return (AbsRdbPredicates *)AbsPredicates::In(field, values);
        }
    }
    if (isString) {
        predicates_.AddOperation(DistributedRdb::IN, field, vals_string);
    } else {
        predicates_.AddOperation(DistributedRdb::IN, field, vals_int);
    }
    
    return (AbsRdbPredicates *)AbsPredicates::In(field, values);
}

AbsPredicates *AbsRdbPredicates::In(const std::string &field, const std::vector<std::string> &values)
{
    predicates_.AddOperation(DistributedRdb::IN, field, values);
    return (AbsRdbPredicates *)AbsPredicates::In(field, values);
}

AbsRdbPredicates *AbsRdbPredicates::Contains(const std::string &field, const std::string &value)
{
    predicates_.AddOperation(DistributedRdb::CONTAIN, field, value);
    return (AbsRdbPredicates *)AbsPredicates::Contains(field, value);
}

AbsRdbPredicates *AbsRdbPredicates::NotContains(const std::string &field, const std::string &value)
{
    predicates_.AddOperation(DistributedRdb::NOT_CONTAINS, field, value);
    return (AbsRdbPredicates *)AbsPredicates::NotContains(field, value);
}

AbsRdbPredicates *AbsRdbPredicates::BeginsWith(const std::string &field, const std::string &value)
{
    predicates_.AddOperation(DistributedRdb::BEGIN_WITH, field, value);
    return (AbsRdbPredicates *)AbsPredicates::BeginsWith(field, value);
}
AbsRdbPredicates *AbsRdbPredicates::EndsWith(const std::string &field, const std::string &value)
{
    predicates_.AddOperation(DistributedRdb::END_WITH, field, value);
    return (AbsRdbPredicates *)AbsPredicates::EndsWith(field, value);
}
AbsRdbPredicates *AbsRdbPredicates::IsNull(const std::string &field)
{
    predicates_.AddOperation(DistributedRdb::IS_NULL, field, "");
    return (AbsRdbPredicates *)AbsPredicates::IsNull(field);
}
AbsRdbPredicates *AbsRdbPredicates::IsNotNull(const std::string &field)
{
    predicates_.AddOperation(DistributedRdb::IS_NOT_NULL, field, "");
    return (AbsRdbPredicates *)AbsPredicates::IsNotNull(field);
}
AbsRdbPredicates *AbsRdbPredicates::Like(const std::string &field, const std::string &value)
{
    predicates_.AddOperation(DistributedRdb::LIKE, field, value);
    return (AbsRdbPredicates *)AbsPredicates::Like(field, value);
}
AbsRdbPredicates *AbsRdbPredicates::NotLike(const std::string &field, const std::string &value)
{
    predicates_.AddOperation(DistributedRdb::NOT_LIKE, field, value);
    return (AbsRdbPredicates *)AbsPredicates::NotLike(field, value);
}
AbsRdbPredicates *AbsRdbPredicates::Glob(const std::string &field, const std::string &value)
{
    predicates_.AddOperation(DistributedRdb::GLOB, field, value);
    return (AbsRdbPredicates *)AbsPredicates::Glob(field, value);
}
AbsRdbPredicates *AbsRdbPredicates::NotGlob(const std::string &field, const std::string &value)
{
    predicates_.AddOperation(DistributedRdb::NOT_GLOB, field, value);
    return (AbsRdbPredicates *)AbsPredicates::NotGlob(field, value);
}
AbsRdbPredicates *AbsRdbPredicates::Distinct()
{
    predicates_.AddOperation(DistributedRdb::DISTINCT, "", "");
    return (AbsRdbPredicates *)AbsPredicates::Distinct();
}
AbsRdbPredicates *AbsRdbPredicates::IndexedBy(const std::string &indexName)
{
    predicates_.AddOperation(DistributedRdb::INDEXED_BY, indexName, "");
    return (AbsRdbPredicates *)AbsPredicates::IndexedBy(indexName);
}
AbsRdbPredicates *AbsRdbPredicates::NotIn(const std::string &field, const std::vector<std::string> &values)
{
    predicates_.AddOperation(DistributedRdb::NOT_IN, field, values);
    return (AbsRdbPredicates *)AbsPredicates::NotIn(field, values);
}
AbsRdbPredicates *AbsRdbPredicates::NotIn(const std::string &field, const std::vector<ValueObject> &values)
{
    std::vector<std::string> vals_string;
    std::vector<int64_t> vals_int;
    vals_string.reserve(values.size());
    vals_int.reserve(values.size());
    bool isString = false;
    for (const auto &value : values) {
        if (auto pval = std::get_if<std::string>(&value.value)) {
            vals_string.emplace_back(*pval);
            isString = true;
        } else if (auto pval = std::get_if<double>(&value.value)) {
            int64_t intVal = static_cast<int64_t>(*pval);
            vals_int.emplace_back(intVal);
        } else if (auto pval = std::get_if<int64_t>(&value.value)) {
            vals_int.emplace_back(*pval);
        } else {
            return (AbsRdbPredicates *)AbsPredicates::NotIn(field, values);
        }
    }
    return (AbsRdbPredicates *)AbsPredicates::NotIn(field, values);
std::string AbsRdbPredicates::GetStatement() const
{
    return SqliteSqlBuilder::BuildClauseFromPredicates(*this);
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
#define LOG_TAG "StepResultSet"
#include "step_result_set.h"

#include <unistd.h>

#include "connection_pool.h"
#include "logger.h"
#include "rdb_errno.h"
#include "sqlite3sym.h"
#include "sqlite_errno.h"
#include "sqlite_statement.h"
#include "sqlite_utils.h"
#include "value_object.h"

namespace OHOS {
namespace NativeRdb {
using namespace OHOS::Rdb;

constexpr int64_t TIME_OUT = 1500;
StepResultSet::StepResultSet(
    Time start, Conn conn, const std::string &sql, const Values &args, QueryOptions options,
    bool safe)
    : AbsResultSet(safe), conn_(std::move(conn)), sql_(sql), args_(args)
{
    if (conn_ == nullptr) {
        isClosed_ = true;
        return;
    }

    isGotoNextRowReturnLastError_ = options.isGotoNextRowReturnLastError;
    auto prepareStart = std::chrono::steady_clock::now();
    auto errCode = PrepareStep();
    if (errCode != E_OK) {
        LOG_ERROR("step resultset ret %{public}d", errCode);
        return;
    }
    auto prepareEnd = std::chrono::steady_clock::now();
    auto statement = GetStatement();
    if (statement == nullptr) {
        return;
    }
    if (options.preCount) {
        std::tie(lastErr_, rowCount_) = statement->Count();
    } else {
        isSupportCountRow_ = false;
    }
    if (lastErr_ == E_NOT_SUPPORT && rowCount_ == Statement::INVALID_COUNT) {
        isSupportCountRow_ = false;
        lastErr_ = E_OK;
    }
    auto queryEnd = std::chrono::steady_clock::now();
    int64_t totalCost = std::chrono::duration_cast<std::chrono::milliseconds>(queryEnd - start).count();
    if (totalCost >= TIME_OUT) {
        int64_t acquireCost = std::chrono::duration_cast<std::chrono::milliseconds>(prepareStart - start).count();
        int64_t prepareCost = std::chrono::duration_cast<std::chrono::milliseconds>(prepareEnd - prepareStart).count();
        int64_t countCost = std::chrono::duration_cast<std::chrono::milliseconds>(queryEnd - prepareEnd).count();
        LOG_WARN("total[%{public}" PRId64 "]<%{public}" PRId64 ",%{public}" PRId64 ",%{public}" PRId64
                 "> count[%{public}d] sql[%{public}s]",
            totalCost, acquireCost, prepareCost, countCost, rowCount_, SqliteUtils::SqlAnonymous(sql_).c_str());
    }
}

StepResultSet::~StepResultSet()
{
    Close();
}

/**
 * Obtain session and prepare precompile statement for step query
 */
int StepResultSet::PrepareStep()
{
    std::lock_guard<decltype(globalMtx_)> lockGuard(globalMtx_);
    if (statement_ != nullptr) {
        return E_OK;
    }

    if (isClosed_ || conn_ == nullptr) {
        lastErr_ = E_ALREADY_CLOSED;
        return lastErr_;
    }

    auto type = SqliteUtils::GetSqlStatementType(sql_, conn_->GetDBType());
    if (type == SqliteUtils::STATEMENT_ERROR) {
        LOG_ERROR("invalid sql_ %{public}s!", SqliteUtils::SqlAnonymous(sql_).c_str());
        lastErr_ = E_INVALID_ARGS;
        return lastErr_;
    }

    auto [errCode, statement] = conn_->CreateStatement(sql_, conn_);
    if (statement == nullptr || errCode != E_OK) {
        lastErr_ = errCode;
        lastErrMsg_ = conn_->GetLastErrorMsg();
        LOG_ERROR("CreateStatement failed. sql_ %{public}s!", SqliteUtils::SqlAnonymous(sql_).c_str());
        return E_STATEMENT_NOT_PREPARED;
    }

    if (!statement->ReadOnly()) {
        LOG_ERROR("failed, %{public}s is not query sql!", SqliteUtils::SqlAnonymous(sql_).c_str());
        lastErr_ = E_NOT_SELECT;
        return lastErr_;
    }

    errCode = statement->Bind(args_);
    if (errCode != E_OK) {
        LOG_ERROR("Bind arg faild! Ret is %{public}d", errCode);
        statement->Reset();
        statement = nullptr;
        lastErr_ = errCode;
        return lastErr_;
    }

    statement_ = std::move(statement);
    return E_OK;
}

std::pair<int, std::vector<std::string>> StepResultSet::GetColumnNames()
{
    if (lastErr_ != E_OK) {
        return { lastErr_, {} };
    }
    auto statement = GetStatement();
    if (statement == nullptr) {
        LOG_ERROR("Statement is nullptr.");
        return { E_ALREADY_CLOSED, {} };
    }
    auto colCount = statement->GetColumnCount();
    std::vector<std::string> names;
    for (int i = 0; i < colCount; i++) {
        auto [code, colName] = statement->GetColumnName(i);
        if (code) {
            LOG_ERROR("GetColumnName ret %{public}d", code);
            return { code, {} };
        }
        names.push_back(colName);
    }

    return { E_OK, std::move(names) };
}

int StepResultSet::GetColumnType(int columnIndex, ColumnType &columnType)
{
    if (isClosed_) {
        return E_ALREADY_CLOSED;
    }
    if (rowPos_ == INIT_POS || ((isSupportCountRow_ || rowCount_ != Statement::INVALID_COUNT) && IsEnded().second)) {
        LOG_ERROR("query not executed.");
        SetLastErrorMsg(BuildRowRangeCtx());
        return E_ROW_OUT_RANGE;
    }
    auto statement = GetStatement();
    if (statement == nullptr) {
        LOG_ERROR("Statement is nullptr.");
        return E_ALREADY_CLOSED;
    }

    auto [errCode, outPutType] = statement->GetColumnType(columnIndex);
    if (errCode != E_OK) {
        LOG_ERROR("GetColumnType ret %{public}d", errCode);
        return errCode;
    }
    columnType = static_cast<ColumnType>(outPutType);
    return E_OK;
}

/**
 * Moves the result set to a specified position
 */
int StepResultSet::GoToRow(int position)
{
    if (isClosed_) {
        return E_ALREADY_CLOSED;
    }

    if (lastErr_ != E_OK) {
        return lastErr_;
    }

    if (isSupportCountRow_ && position >= rowCount_) {
        rowPos_ = (position >= rowCount_ && rowCount_ != 0) ? rowCount_ : rowPos_;
        LOG_ERROR("position[%{public}d] rowCount[%{public}d] rowPos_[%{public}d]!", position, rowCount_, rowPos_);
        SetLastErrorMsg(BuildRowRangeCtx());
        return E_ROW_OUT_RANGE;
    }

    if (position < 0) {
        SetLastErrorMsg(BuildRowRangeCtx());
        return E_ROW_OUT_RANGE;
    }

    if (position < rowPos_) {
        Reset();
        return GoToRow(position);
    }
    while (position != rowPos_) {
        int errCode = GoToNextRow();
        if (errCode != E_OK) {
            LOG_WARN("GoToNextRow ret %{public}d", errCode);
            return errCode;
        }
    }
    return E_OK;
}

/**
 * Move the result set to the next row
 */
int StepResultSet::GoToNextRow()
{
    if (isGotoNextRowReturnLastError_ && lastErr_ != E_OK) {
        return lastErr_;
    }
    if (isClosed_) {
        LOG_ERROR("resultSet closed.");
        return E_ALREADY_CLOSED;
    }

    auto statement = GetStatement();
    if (statement == nullptr) {
        LOG_ERROR("Statement is nullptr.");
        return E_ALREADY_CLOSED;
    }

    int retryCount = 0;
    auto errCode = statement->Step();

    while (errCode == E_SQLITE_LOCKED || errCode == E_SQLITE_BUSY) {
        // The table is locked, retry
        if (retryCount > STEP_QUERY_RETRY_MAX_TIMES) {
            LOG_ERROR("Step in busy ret is %{public}d", errCode);
            SetLastErrorMsg("Step query exceeded max retry times for busy or locked table");
            return E_STEP_RESULT_QUERY_EXCEEDED;
        } else {
            // Sleep to give the thread holding the lock a chance to finish
            usleep(STEP_QUERY_RETRY_INTERVAL);
            errCode = statement->Step();
            retryCount++;
        }
    }

    if (errCode == E_OK) {
        rowPos_++;
        return E_OK;
    } else if (errCode == E_NO_MORE_ROWS) {
        if (isSupportCountRow_ || rowCount_ != Statement::INVALID_COUNT) {
            rowPos_ = rowCount_ != 0 ? rowCount_ : rowPos_;
        } else {
            ++rowPos_;
            rowCount_ = rowPos_;
        }
        SetLastErrorMsg(BuildRowRangeCtx());
        return E_ROW_OUT_RANGE;
    } else {
        if (errCode == E_SQLITE_INTERRUPT) {
            LOG_WARN("resultSet interrupted, close it. err:%{public}d", errCode);
            Close();
            return errCode;
        }
        SetLastErrorMsg(statement->GetLastErrorMsg());
        Reset();
        rowPos_ = rowCount_;
        return errCode;
    }
}

int StepResultSet::Close()
{
    if (isClosed_) {
        return E_OK;
    }
    isClosed_ = true;
    {
        std::lock_guard<decltype(globalMtx_)> lockGuard(globalMtx_);
        conn_ = nullptr;
        statement_ = nullptr;
        auto args = std::move(args_);
        auto sql = std::move(sql_);
    }
    Reset();
    return E_OK;
}

int StepResultSet::GetRowCount(int &count)
{
    if (isSupportCountRow_ || rowCount_ != Statement::INVALID_COUNT) {
        return AbsResultSet::GetRowCount(count);
    }

    int oldPosition = 0;
    // Get the start position of the query result
    GetRowIndex(oldPosition);
    int ret = E_OK;
    while (ret == E_OK) {
        ret = GoToNextRow();
        if (ret == E_ROW_OUT_RANGE) {
            rowCount_ = rowPos_;
            break;
        }
        if (ret != E_OK) {
            LOG_ERROR("Get row cnt err %{public}d, rowCount_ %{public}d, rowPos_ %{public}d", ret, rowCount_, rowPos_);
            return ret;
        }
    };
    count = rowCount_;
    // Reset the start position of the query result
    if (oldPosition != INIT_POS) {
        GoToRow(oldPosition);
    } else {
        Reset();
    }
    return E_OK;
}

/**
 * Reset the statement
 */
int StepResultSet::Reset()
{
    rowPos_ = INIT_POS;
    auto statement = GetStatement();
    if (statement != nullptr) {
        return statement->Reset();
    }
    return E_OK;
}

int StepResultSet::Get(int32_t col, ValueObject &value)
{
    if (isClosed_) {
        return E_ALREADY_CLOSED;
    }
    return GetValue(col, value);
}

int StepResultSet::GetSize(int columnIndex, size_t &size)
{
    if (isClosed_) {
        return E_ALREADY_CLOSED;
    }
    if (rowPos_ == INIT_POS || ((isSupportCountRow_ || rowCount_ != Statement::INVALID_COUNT) && IsEnded().second)) {
        size = 0;
        SetLastErrorMsg(BuildRowRangeCtx());
        return E_ROW_OUT_RANGE;
    }

    auto statement = GetStatement();
    if (statement == nullptr) {
        LOG_ERROR("Statement is nullptr.");
        return E_ALREADY_CLOSED;
    }
    auto errCode = E_ERROR;
    std::tie(errCode, size) = statement->GetSize(columnIndex);
    return errCode;
}

template<typename T>
int StepResultSet::GetValue(int32_t col, T &value)
{
    auto [errCode, object] = GetValueObject(col, ValueObject::TYPE_INDEX<decltype(value)>);
    if (errCode != E_OK) {
        LOG_ERROR("ret is %{public}d", errCode);
        return errCode;
    }
    value = static_cast<T>(object);
    return E_OK;
}

std::pair<int, ValueObject> StepResultSet::GetValueObject(int32_t col, size_t index)
{
    if (rowPos_ == INIT_POS || ((isSupportCountRow_ || rowCount_ != Statement::INVALID_COUNT) && IsEnded().second)) {
        SetLastErrorMsg(BuildRowRangeCtx());
        return { E_ROW_OUT_RANGE, ValueObject() };
    }
    auto statement = GetStatement();
    if (statement == nullptr) {
        return { E_ALREADY_CLOSED, ValueObject() };
    }
    auto [ret, value] = statement->GetColumn(col);
    if (ret == E_COLUMN_OUT_RANGE) {
        SetLastErrorMsg("The columnIndex: " + std::to_string(col) + " is out of range");
    }
    if (index < ValueObject::TYPE_MAX && value.value.index() != index) {
        return { E_INVALID_COLUMN_TYPE, ValueObject() };
    }
    return { ret, std::move(value) };
}

std::shared_ptr<Statement> StepResultSet::GetStatement()
{
    std::lock_guard<decltype(globalMtx_)> lockGuard(globalMtx_);
    if (isClosed_ || conn_ == nullptr) {
        return nullptr;
    }