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
#define LOG_TAG "RdbStoreImpl"
#include <dlfcn.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <chrono>
#include <cinttypes>
#include <cstdint>
#include <fstream>
#include <memory>
#include <mutex>
#include <new>
#include <sstream>
#include <string>

#include "cache_result_set.h"
#include "connection.h"
#include "connection_pool.h"
#include "delay_notify.h"
#include "directory_ex.h"
#include "knowledge_schema_helper.h"
#include "logger.h"
#include "raw_data_parser.h"
#include "rdb_audit_logger.h"
#include "rdb_audit_utils.h"
#include "rdb_common.h"
#include "rdb_db_info_manager.h"
#include "rdb_errno.h"
#include "rdb_fault_hiview_reporter.h"
#include "rdb_local_db_observer.h"
#include "rdb_manager.h"
#include "rdb_perfStat.h"
#include "rdb_radar_reporter.h"
#include "rdb_security_manager.h"
#include "rdb_service.h"
#include "rdb_sql_log.h"
#include "rdb_sql_statistic.h"
#include "rdb_sql_utils.h"
#include "rdb_stat_reporter.h"
#include "rdb_store.h"
#include "rdb_store_impl.h"
#include "rdb_time_utils.h"
#include "rdb_trace.h"
#include "rdb_types.h"
#include "relational_store_client.h"
#include "relational_store_manager.h"
#include "security_policy.h"
#include "hmfs_tag_util.h"
#include "sqlite_global_config.h"
#include "sqlite_sql_builder.h"
#include "sqlite_utils.h"
#include "step_result_set.h"
#include "string_utils.h"
#include "suspender.h"
#include "sql_timeout_guard.h"
#include "task_executor.h"
#include "traits.h"
#include "transaction.h"
#include "values_buckets.h"
#if !defined(CROSS_PLATFORM)
#include "sqlite_shared_result_set.h"
#endif

#ifdef WINDOWS_PLATFORM
#define ISFILE(filePath) ((filePath.find("\\") == std::string::npos))
#else
#define ISFILE(filePath) ((filePath.find("/") == std::string::npos))
#endif
#include "rdb_time_utils.h"

namespace OHOS::NativeRdb {
using namespace OHOS::Rdb;
using namespace std::chrono;
using RdbStatus = OHOS::DistributedRdb::RdbStatus;
using SqlStatistic = DistributedRdb::SqlStatistic;
using PerfStat = DistributedRdb::PerfStat;
using RdbNotifyConfig = DistributedRdb::RdbNotifyConfig;
using Reportor = RdbFaultHiViewReporter;
using RdbMgr = DistributedRdb::RdbManager;

static constexpr const char *BEGIN_TRANSACTION_SQL = "begin;";
static constexpr const char *COMMIT_TRANSACTION_SQL = "commit;";
static constexpr const char *ROLLBACK_TRANSACTION_SQL = "rollback;";
static constexpr const char *BACKUP_RESTORE = "backup.restore";
static constexpr const char *ASYNC_RESTORE = "-async.restore";
constexpr int32_t SERVICE_GID = 3012;
constexpr int64_t TIME_OUT = 1500;
// The exchange event is raised inside the replay task which holds the binlog lock, so wait up to 2s for it.
constexpr int32_t EXCHANGE_LOCK_RETRY_TIMES = 20;
constexpr int32_t EXCHANGE_LOCK_RETRY_INTERVAL_US = 100000; // 100ms
// Upper bound on the tableNames accepted by GetPrimaryReplicaInfo: a diagnostic
// call with more tables than this is rejected at the entry with E_INVALID_ARGS to
// avoid unbounded per-table logging and work in the diagnostic path.
constexpr size_t MAX_PRIMARY_REPLICA_INFO_TABLES = 16;

TransAcquireGuard::~TransAcquireGuard()
{
    if (releaseNow) {
        MarkHeldConnsNonRecyclable();
    }
    heldConns.clear(); // triggers RAII release (destroy on success, return on failure)
    if (pool != nullptr) {
        pool->EnableTrans();
    }
}

void TransAcquireGuard::MarkHeldConnsNonRecyclable() const
{
    for (const auto &c : heldConns) {
        if (c != nullptr) {
            c->SetIsRecyclable(false); // ReleaseTrans will total_-- instead of push_back
        }
    }
}

std::pair<int32_t, TransAcquireGuard> TransAcquireGuard::FromPool(std::shared_ptr<ConnectionPool> pool)
{
    TransAcquireGuard guard;
    if (pool == nullptr) {
        return { E_OK, std::move(guard) }; // nothing to wait on; container untouched
    }
    auto [waitErr, heldConns] = pool->AcquireAndDisableTrans(std::chrono::seconds(2));
    if (waitErr != E_OK) {
        return { waitErr, std::move(guard) }; // container already auto-re-enabled; guard.pool is null
    }
    guard.pool = pool;
    guard.heldConns = std::move(heldConns);
    return { E_OK, std::move(guard) };
}

void RdbStoreImpl::InitSyncerParam(const RdbStoreConfig &config, bool created)
{
    syncerParam_.bundleName_ = config.GetBundleName();
    syncerParam_.hapName_ = config.GetModuleName();
    syncerParam_.storeName_ = config.GetName();
    syncerParam_.customDir_ = config.GetCustomDir();
    syncerParam_.area_ = config.GetArea();
    syncerParam_.level_ = static_cast<int32_t>(config.GetSecurityLevel());
    syncerParam_.type_ = config.GetDistributedType();
    syncerParam_.isEncrypt_ = config.IsEncrypt();
    syncerParam_.isAutoClean_ = config.GetAutoClean();
    syncerParam_.isAutoCleanDevice_ = config.GetAutoCleanDevice();
    syncerParam_.isSearchable_ = config.IsSearchable();
    syncerParam_.password_ = config.GetEncryptKey();
    syncerParam_.haMode_ = config.GetHaMode();
    syncerParam_.roleType_ = config.GetRoleType();
    syncerParam_.tokenIds_ = config.GetPromiseInfo().tokenIds_;
    syncerParam_.uids_ = config.GetPromiseInfo().uids_;
    syncerParam_.user_ = config.GetPromiseInfo().user_;
    syncerParam_.permissionNames_ = config.GetPromiseInfo().permissionNames_;
    syncerParam_.subUser_ = config.GetSubUser();
    syncerParam_.isLocalOnly_ = config.IsLocalOnly();
    syncerParam_.replicaPath_ = config.GetReplicaPath();
    syncerParam_.dumpStackOnFileDeletion_ = config.IsDumpStackOnFileDeletionEnabled();
    syncerParam_.binlogFileSize_ = config.GetBinlogFileSize();
    syncerParam_.dfxInfo_.lastOpenTime_ = RdbTimeUtils::GetCurSysTimeWithMs();
    std::string serverPath = config.GetServerPath();
    if (!serverPath.empty() && (serverPath.find(syncerParam_.bundleName_) != std::string::npos) &&
        (serverPath.find(SqliteUtils::INVALID_PATH_PART) == std::string::npos)) {
        syncerParam_.dbPath_ = serverPath;
    }
    if (created) {
        syncerParam_.infos_ = Connection::Collect(config);
    }
}

int RdbStoreImpl::InnerOpen()
{
    // Only owner mode can store metadata information.
    if (isReadOnly_ || isMemoryRdb_ || config_.IsCustomEncryptParam() || (config_.GetRoleType() != OWNER)) {
        return E_OK;
    }
    if (config_.GetEnableSemanticIndex()) {
        SetKnowledgeSchema();
    }
    // Data-share silent accessible stores rely on the service-side meta, keep AfterOpen synchronous.
    if (config_.IsSearchable() || isSilentAccessible_) {
        AfterOpen(syncerParam_);
    } else {
        AfterOpenAsync(syncerParam_);
    }
    if (config_.GetDBType() == DB_VECTOR || (!config_.IsSearchable() && !config_.GetEnableSemanticIndex())) {
        return E_OK;
    }
    if (config_.IsSearchable()) {
        RegisterMatrix(config_, syncerParam_, 0, GetPool());
    }

    int errCode = RegisterDataChangeCallback();
    if (errCode != E_OK) {
        LOG_ERROR("RegisterCallBackObserver is failed, err is %{public}d.", errCode);
    }
    return E_OK;
}

void RdbStoreImpl::InitReportFunc(const RdbParam &param)
{
    reportFunc_ = std::make_shared<ReportFunc>([reportParam = param](const DistributedRdb::RdbStatEvent &event) {
        auto [err, service] = RdbMgr::GetInstance().GetRdbService(reportParam);
        if (err != E_OK || service == nullptr) {
            LOG_ERROR("GetRdbService failed, err: %{public}d, storeName: %{public}s.", err,
                SqliteUtils::Anonymous(reportParam.storeName_).c_str());
            return;
        }
        err = service->ReportStatistic(reportParam, event);
        if (err != E_OK) {
            LOG_ERROR("ReportStatistic failed, err: %{public}d, storeName: %{public}s.", err,
                SqliteUtils::Anonymous(reportParam.storeName_).c_str());
        }
        return;
    });
}

void RdbStoreImpl::Close()
{
    WaitAfterOpen();
    {
        std::unique_lock<decltype(poolMutex_)> lock(poolMutex_);
        if (connectionPool_) {
            connectionPool_->CloseAllConnections();
            connectionPool_.reset();
        }
    }
    {
        std::lock_guard<decltype(mutex_)> guard(mutex_);
        for (auto &it : transactions_) {
            auto trans = it.lock();
            if (trans != nullptr) {
                trans->Close();
            }
        }
        transactions_ = {};
    }
    {
        std::lock_guard<decltype(helperMutex_)> autoLock(helperMutex_);
        if (knowledgeSchemaHelper_ != nullptr) {
            knowledgeSchemaHelper_->Close();
        }
    }
}

int RdbStoreImpl::RestorePoolOnTimeout(std::shared_ptr<ConnectionPool> pool,
    const std::shared_ptr<DistributedRdb::RdbService> &service, const char *reason)
{
    if (pool != nullptr) {
        pool->Dump(true, reason);
        pool->Dump(false, reason);
        std::unique_lock<decltype(poolMutex_)> lock(poolMutex_);
        connectionPool_ = std::move(pool);
    }
    if (service != nullptr) {
        service->Enable(syncerParam_);
    }
    return E_DATABASE_BUSY;
}

void RdbStoreImpl::InterruptHolders(const std::shared_ptr<ConnectionPool> &pool)
{
    if (pool != nullptr) {
        pool->Interrupt(ConnectionPool::READ | ConnectionPool::WRITE | ConnectionPool::TRANS
            | ConnectionPool::TEMP);
    }
    if (slaveStatus_ != nullptr && *slaveStatus_ == SlaveStatus::BACKING_UP) {
        *slaveStatus_ = SlaveStatus::BACKUP_INTERRUPT;
    }
    std::list<std::weak_ptr<Transaction>> transactions;
    {
        std::lock_guard<decltype(mutex_)> guard(mutex_);
        transactions = std::move(transactions_);
        transactions_ = {};
    }
    for (auto &it : transactions) {
        auto trans = it.lock();
        if (trans != nullptr) {
            trans->Close();
        }
    }
    trxConnMap_.Clear();
}

int RdbStoreImpl::Release(const ReleaseOption &option)
{
    WaitAfterOpen();
    auto start = steady_clock::now();
    std::shared_ptr<ConnectionPool> pool;
    {
        std::unique_lock<decltype(poolMutex_)> lock(poolMutex_);
        if (connectionPool_ == nullptr) {
            return E_ALREADY_CLOSED;
        }
        pool = std::move(connectionPool_);
    }
    auto [err, service] = RdbMgr::GetInstance().GetRdbService(syncerParam_);
    if (service != nullptr) {
        service->Disable(syncerParam_);
    }
    if (option.interrupt) {
        InterruptHolders(pool);
    }
    if (pool != nullptr) {
        auto used = duration_cast<milliseconds>(steady_clock::now() - start);
        auto remain = milliseconds(option.waitTime) - used;
        if (remain <= milliseconds::zero()) {
            return RestorePoolOnTimeout(pool, service, "Release budget exhausted");
        }
        auto acquired = pool->AcquireAll(remain);
        if (acquired.first == nullptr && acquired.second.empty()) {
            return RestorePoolOnTimeout(pool, service, "Release AcquireAll timeout");
        }
    }
    {
        std::lock_guard<decltype(helperMutex_)> autoLock(helperMutex_);
        if (knowledgeSchemaHelper_ != nullptr) {
            knowledgeSchemaHelper_->Close();
        }
    }
    if (service == nullptr) {
        return E_OK;
    }
    if (option.clearMetadata) {
        err = service->Delete(syncerParam_);
        if (err != E_OK) {
            LOG_ERROR("Release clearMetadata failed, err:%{public}d, name:%{public}s.",
                err, SqliteUtils::Anonymous(config_.GetName()).c_str());
        }
    }
    service->Enable(syncerParam_);
    return E_OK;
}

std::shared_ptr<ConnectionPool> RdbStoreImpl::GetPool() const
{
    std::shared_lock<decltype(poolMutex_)> lock(poolMutex_);
    return connectionPool_;
}

std::pair<RdbErr, std::shared_ptr<Connection>> RdbStoreImpl::GetConn(bool isRead)
{
    auto pool = GetPool();
    if (pool == nullptr) {
        return { RdbErr{ E_ALREADY_CLOSED }, nullptr };
    }
    auto connection = pool->AcquireConnection(isRead);
    if (connection == nullptr) {
        // Keep the failing database identifiable in the 14800015 message
        return { RdbErr{ E_DATABASE_BUSY, "Database busy, dbName: " + name_ }, nullptr };
    }
    return { RdbErr{ E_OK }, connection };
}

bool RdbStoreImpl::SetFileGid(const RdbStoreConfig &config, int32_t gid)
{
    std::string bundleName = config.GetServerPath().empty() ? "" : config.GetBundleName();
    bool setDir = SqliteUtils::SetDbDirGid(config.GetPath(), gid, false, bundleName);
    if (!setDir) {
        LOG_ERROR("SetDbDir fail, bundleName is %{public}s, store is %{public}s.", config.GetBundleName().c_str(),
            SqliteUtils::Anonymous(config.GetName()).c_str());
    }
    std::vector<std::string> dbFiles = Connection::GetDbFiles(config);
    bool setDbFile = SqliteUtils::SetDbFileGid(config.GetPath(), dbFiles, gid);
    if (!setDbFile) {
        LOG_ERROR("SetDbFile fail, bundleName is %{public}s, store is %{public}s.", config.GetBundleName().c_str(),
            SqliteUtils::Anonymous(config.GetName()).c_str());
    }

    if (config.GetHaMode() == HAMode::SINGLE || config.IsEncrypt() || config.IsMemoryRdb()) {
        return setDir && setDbFile;
    }
    // With a custom replicaPath the replica files live in a different dir; the service
    // needs traversal + access there too, same as the binlog dir below.
    std::string replicaDir = StringUtils::ExtractFilePath(SqliteUtils::GetSlavePath(config));
    if (replicaDir != StringUtils::ExtractFilePath(config.GetPath())) {
        bool setReplicaDir = SqliteUtils::SetDbDirGid(replicaDir, gid, true);
        if (!setReplicaDir) {
            LOG_ERROR("SetReplicaDir fail, bundleName is %{public}s, store is %{public}s.",
                config.GetBundleName().c_str(), SqliteUtils::Anonymous(config.GetName()).c_str());
        }
        setDir = setDir && setReplicaDir;
    }
    std::string binlogDir = SqliteUtils::GetBinlogFolderPath(config);
    bool setBinlog = SqliteUtils::SetDbDirGid(binlogDir, gid, true);
    if (!setBinlog) {
        LOG_ERROR("SetBinlog fail, bundleName is %{public}s, store is %{public}s.", config.GetBundleName().c_str(),
            SqliteUtils::Anonymous(config.GetName()).c_str());
    }
    return setDir && setDbFile && setBinlog;
}

void RdbStoreImpl::AfterOpen(const RdbParam &param, int32_t retry,
    const std::shared_ptr<std::promise<void>> &promise)
{
    auto [err, service] = RdbMgr::GetInstance().GetRdbService(param);
    if (err == E_NOT_SUPPORT) {
        if (promise != nullptr) {
            promise->set_value();
        }
        return;
    }
    if (err != E_OK || service == nullptr) {
        if (err != E_INVALID_ARGS) {
            LOG_ERROR("GetRdbService failed, err: %{public}d, storeName: %{public}s.", err,
                SqliteUtils::Anonymous(param.storeName_).c_str());
        }
        // Release the waiter on the first failure; retries continue in the background without it.
        if (promise != nullptr) {
            promise->set_value();
        }
        auto pool = TaskExecutor::GetInstance().GetExecutor();
        if (err == E_SERVICE_NOT_FOUND && pool != nullptr && retry < MAX_RETRY_TIMES) {
            retry++;
            pool->Schedule(std::chrono::seconds(RETRY_INTERVAL), [param, retry]() { AfterOpen(param, retry); });
        }
        return;
    }
    err = service->AfterOpen(param);
    if (err != E_OK) {
        LOG_ERROR("AfterOpen failed, err: %{public}d, storeName: %{public}s.", err,
            SqliteUtils::Anonymous(param.storeName_).c_str());
    } else {
        LOG_INFO("AfterOpen finished, err:%{public}d, retry:%{public}d, storeName:%{public}s", err, retry,
            SqliteUtils::Anonymous(param.storeName_).c_str());
    }
    if (promise != nullptr) {
        promise->set_value();
    }
}

void RdbStoreImpl::AfterOpenAsync(const RdbParam &param)
{
    auto promise = std::make_shared<std::promise<void>>();
    {
        std::lock_guard<std::mutex> lock(afterOpenMutex_);
        afterOpenPromise_ = promise;
        afterOpenFuture_ = promise->get_future().share();
    }
    auto pool = TaskExecutor::GetInstance().GetExecutor();
    if (pool == nullptr) {
        AfterOpen(param, 0, promise);
        return;
    }
    auto taskId = pool->Execute([promise, param]() { AfterOpen(param, 0, promise); });
    if (taskId == TaskExecutor::INVALID_TASK_ID) {
        AfterOpen(param, 0, promise);
    }
}

int RdbStoreImpl::WaitAfterOpen()
{
    std::shared_future<void> future;
    {
        std::lock_guard<std::mutex> lock(afterOpenMutex_);
        future = afterOpenFuture_;
    }
    if (!future.valid()) {
        return E_OK;
    }
    if (future.wait_for(std::chrono::milliseconds(AFTER_OPEN_WAIT_INTERVAL)) != std::future_status::ready) {
        LOG_WARN("Wait after open timeout, continue IPC, storeName:%{public}s", SqliteUtils::Anonymous(name_).c_str());
        Reportor::ReportFault(RdbFaultEvent(RdbFaultType::FT_OPEN, E_DFX_WAIT_AFTER_OPEN_TIMEOUT,
            config_.GetBundleName(),
            config_.GetName() + " wait after open timeout:" + std::to_string(AFTER_OPEN_WAIT_INTERVAL) + "ms"));
        return E_OK;
    }
    return E_OK;
}

void RdbStoreImpl::RegisterMatrix(const RdbStoreConfig &config, const RdbParam &param, int32_t retry,
    std::weak_ptr<ConnectionPool> connPool)
{
    auto [errCode, service] = RdbMgr::GetInstance().GetRdbService(param);
    if (errCode != E_OK || service == nullptr) {
        if (errCode != E_INVALID_ARGS) {
            LOG_ERROR("GetRdbService failed, err: %{public}d, storeName: %{public}s.", errCode,
                SqliteUtils::Anonymous(param.storeName_).c_str());
        }
        auto executor = TaskExecutor::GetInstance().GetExecutor();
        if (errCode == E_SERVICE_NOT_FOUND && executor != nullptr && retry < MAX_RETRY_TIMES) {
            retry++;
            LOG_INFO("RegisterMatrix set retry schedule times: %{public}d", retry);
            executor->Schedule(std::chrono::seconds(RETRY_INTERVAL), [config, param, connPool, retry]() {
                RegisterMatrix(config, param, retry, connPool);
            });
        }
        return;
    }
    DistributedRdb::MatrixFileInfo fileInfo = {};
    errCode = service->RegisterMatrix(param, fileInfo);
    if (errCode != E_OK) {
        LOG_ERROR("RegisterMatrix failed, err: %{public}d, storeName: %{public}s.", errCode,
            SqliteUtils::Anonymous(param.storeName_).c_str());
        return;
    }

    auto realPool = connPool.lock();
    if (realPool == nullptr) {
        LOG_WARN("RegisterMatrix skipped, pool expired, storeName: %{public}s.",
            SqliteUtils::Anonymous(param.storeName_).c_str());
        return;
    }
    auto [createErr, conn] = realPool->CreateConn(false, config);
    if (createErr != E_OK || conn == nullptr) {
        LOG_ERROR("Create connection failed when register matrix, ret: %{public}d, storeName: %{public}s.",
            createErr, SqliteUtils::Anonymous(param.storeName_).c_str());
        return;
    }

    errCode = conn->SetMatrixFileInfo(fileInfo);
    LOG_INFO("Set tracker matrix info res: %{public}d", errCode);
}

RdbStore::ModifyTime RdbStoreImpl::GetModifyTime(
    const std::string &table, const std::string &columnName, std::vector<PRIKey> &keys)
{
    if (table.empty() || columnName.empty() || keys.empty()) {
        LOG_ERROR("Invalid para.");
        return {};
    }

    auto logTable = DistributedDB::RelationalStoreManager::GetDistributedLogTableName(table);
    if (SqliteUtils::StrToUpper(columnName) == ROW_ID) {
        return GetModifyTimeByRowId(logTable, keys);
    }
    std::vector<ValueObject> hashKeys;
    hashKeys.reserve(keys.size());
    std::map<std::vector<uint8_t>, PRIKey> keyMap;
    std::map<std::string, DistributedDB::Type> tmp;
    for (const auto &key : keys) {
        DistributedDB::Type value;
        RawDataParser::Convert(key, value);
        tmp[columnName] = value;
        auto hashKey = DistributedDB::RelationalStoreManager::CalcPrimaryKeyHash(tmp);
        if (hashKey.empty()) {
            LOG_DEBUG("Hash key fail.");
            continue;
        }
        hashKeys.emplace_back(ValueObject(hashKey));
        keyMap[hashKey] = key;
    }

    std::string sql;
    sql.append("select hash_key as key, timestamp/10000 as modify_time from ");
    sql.append(logTable);
    sql.append(" where hash_key in (");
    sql.append(SqliteSqlBuilder::GetSqlArgs(hashKeys.size()));
    sql.append(")");
    QueryOptions options{ .preCount = true, .isGotoNextRowReturnLastError = false };
    auto resultSet = QueryByStep(sql, hashKeys, options);
    int count = 0;
    if (resultSet == nullptr || resultSet->GetRowCount(count) != E_OK || count <= 0) {
        LOG_ERROR("Get resultSet err.");
        return {};
    }
    return { resultSet, keyMap, false };
}

RdbStore::ModifyTime RdbStoreImpl::GetModifyTimeByRowId(const std::string &logTable, std::vector<PRIKey> &keys)
{
    std::string sql;
    sql.append("select data_key as key, timestamp/10000 as modify_time from ");
    sql.append(logTable);
    sql.append(" where data_key in (");
    sql.append(SqliteSqlBuilder::GetSqlArgs(keys.size()));
    sql.append(")");
    std::vector<ValueObject> args;
    args.reserve(keys.size());
    for (auto &key : keys) {
        ValueObject::Type value;
        RawDataParser::Convert(key, value);
        args.emplace_back(ValueObject(value));
    }
    QueryOptions options{ .preCount = true, .isGotoNextRowReturnLastError = false };
    auto resultSet = QueryByStep(sql, args, options);
    int count = 0;
    if (resultSet == nullptr || resultSet->GetRowCount(count) != E_OK || count <= 0) {
        LOG_ERROR("Get resultSet err.");
        return {};
    }
    return ModifyTime(resultSet, {}, true);
}

RdbErr RdbStoreImpl::CleanDirtyDataWithDetail(const std::string &table, uint64_t cursor)
{
    if (isReadOnly_ || (config_.GetDBType() == DB_VECTOR) || isMemoryRdb_) {
        LOG_ERROR("Not support. table:%{public}s, isRead:%{public}d, dbType:%{public}d, isMemoryRdb:%{public}d.",
            SqliteUtils::Anonymous(table).c_str(), isReadOnly_, config_.GetDBType(), isMemoryRdb_);
        return RdbErr{ E_NOT_SUPPORT };
    }
    auto [rdbErr, conn] = GetConn(false);
    if (rdbErr.code != E_OK) {
        LOG_ERROR("The database is busy or closed.");
        return rdbErr;
    }
    if (table.empty()) {
        LOG_ERROR("table is empty");
        return RdbErr{ E_INVALID_ARGS, "Invalid args: table is empty for clean dirty data" };
    }
    rdbErr.code = conn->CleanDirtyData(table, cursor);
    return rdbErr.code == E_OK ? RdbErr{ E_OK } : RdbErr{ E_ERROR };
}

RdbErr RdbStoreImpl::CleanDeviceDirtyDataWithDetail(const std::string &table, uint64_t cursor)
{
    if (isReadOnly_ || (config_.GetDBType() == DB_VECTOR) || isMemoryRdb_) {
        LOG_ERROR("Not support. table:%{public}s, isRead:%{public}d, dbType:%{public}d, isMemoryRdb:%{public}d.",
            SqliteUtils::Anonymous(table).c_str(), isReadOnly_, config_.GetDBType(), isMemoryRdb_);
        return RdbErr{ E_NOT_SUPPORT };
    }
    if (table.empty()) {
        LOG_ERROR("table is empty");
        return RdbErr{ E_INVALID_ARGS, "Invalid args: table is empty for clean device dirty data" };
    }
    auto [rdbErr, conn] = GetConn(false);
    if (rdbErr.code != E_OK) {
        LOG_ERROR("The database is busy or closed.");
        return rdbErr;
    }

    rdbErr.code = conn->CleanDirtyData(table, cursor);
    return RdbErr{ rdbErr.code };
}

std::string RdbStoreImpl::GetLogTableName(const std::string &tableName)
{
    return DistributedDB::RelationalStoreManager::GetDistributedLogTableName(tableName);
}

std::pair<int32_t, std::shared_ptr<ResultSet>> RdbStoreImpl::QuerySharingResource(
    const AbsRdbPredicates &predicates, const Fields &columns)
{
    if (config_.GetDBType() == DB_VECTOR) {
        return { E_NOT_SUPPORT, nullptr };
    }
    auto [errCode, service] = RdbMgr::GetInstance().GetRdbService(syncerParam_);
    if (errCode != E_OK) {
        return { errCode, nullptr };
    }
    auto [status, resultSet] =
        service->QuerySharingResource(syncerParam_, predicates.GetDistributedPredicates(), columns);
    if (status != E_OK) {
        return { status, nullptr };
    }
    return { status, resultSet };
}

std::shared_ptr<ResultSet> RdbStoreImpl::RemoteQuery(
    const std::string &device, const AbsRdbPredicates &predicates, const Fields &columns, int &errCode)
{
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    if (config_.GetDBType() == DB_VECTOR || isMemoryRdb_) {
        return nullptr;
    }
    std::vector<std::string> selectionArgs = predicates.GetWhereArgs();
    std::string sql = SqliteSqlBuilder::BuildQueryString(predicates, columns);
    auto [err, service] = RdbMgr::GetInstance().GetRdbService(syncerParam_);
    if (err == E_NOT_SUPPORT) {
        errCode = err;
        return nullptr;
    }
    if (err != E_OK) {
        LOG_ERROR("RdbStoreImpl::RemoteQuery get service failed.");
        errCode = err;
        return nullptr;
    }
    auto [status, resultSet] = service->RemoteQuery(syncerParam_, device, sql, selectionArgs);
    errCode = status;
    return resultSet;
}

void RdbStoreImpl::NotifyDataChange()
{
    if (isReadOnly_ || (config_.GetDBType() == DB_VECTOR) || !config_.GetRegisterInfo(RegisterType::CLIENT_OBSERVER)) {
        return;
    }
    int errCode = RegisterDataChangeCallback();
    if (errCode != E_OK) {
        LOG_ERROR("RegisterDataChangeCallback is failed, err is %{public}d.", errCode);
    }
    DistributedRdb::RdbChangedData rdbChangedData;
    auto delayNotifier = GetDelayNotifier();
    if (delayNotifier != nullptr) {
        delayNotifier->UpdateNotify(rdbChangedData, true);
    }
    if (config_.IsSearchable()) {
        auto [ret, conn] = GetConn(true);
        if (ret.code == E_OK && conn != nullptr) {
            ret.code = conn->UpdateTrackerMatrix(rdbChangedData, true);
            if (ret.code != E_OK) {
                LOG_ERROR("Update matrix file err: %{public}d", ret.code);
            }
        } else {
            LOG_ERROR("The database is busy or closed %{public}d", ret.code);
        }
    }
}

int RdbStoreImpl::RequestFullDataDonation(const std::vector<std::string> &tables)
{
    if (config_.GetDBType() == DB_VECTOR || isReadOnly_ || isMemoryRdb_) {
        return E_NOT_SUPPORT_NEW;
    }
    WaitAfterOpen();
    auto [errCode, service] = RdbMgr::GetInstance().GetRdbService(syncerParam_);
    if (errCode != E_OK || service == nullptr) {
        LOG_ERROR("GetRdbService is failed, err is %{public}d.", errCode);
        return errCode;
    }
    int32_t errorCode = service->RequestFullDataDonation(syncerParam_, true);
    if (errorCode != E_OK) {
        LOG_ERROR("Fail to request full donation, error=%{public}d.", errorCode);
        return errorCode;
    }
    return E_OK;
}

RdbErr RdbStoreImpl::SetDistributedTablesWithDetail(
    const std::vector<std::string> &tables, int32_t type, const DistributedRdb::DistributedConfig &distributedConfig)
{
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    if (config_.GetDBType() == DB_VECTOR || isReadOnly_ || isMemoryRdb_) {
        return RdbErr{ E_NOT_SUPPORT };
    }
    if (IsInvalidDistributedConfig(distributedConfig)) {
        return RdbErr{ E_INVALID_ARGS, "Invalid args: distributed config is invalid" };
    }
    isNeedSetAcl_.store(true);
    SetFileGid(config_, SERVICE_GID);
    if (tables.empty()) {
        LOG_WARN("The distributed tables to be set is empty.");
        return RdbErr{ E_OK };
    }
    WaitAfterOpen();
    auto [errCode, service] = RdbMgr::GetInstance().GetRdbService(syncerParam_);
    if (errCode != E_OK) {
        return RdbErr{ errCode };
    }
    syncerParam_.asyncDownloadAsset_ = distributedConfig.asyncDownloadAsset;
    syncerParam_.enableCloud_ = distributedConfig.enableCloud;
    syncerParam_.customSwitch_ = distributedConfig.customSwitch;
    syncerParam_.distributedTableMode_ = distributedConfig.tableType;
    syncerParam_.autoSyncSwitch_ = distributedConfig.autoSyncSwitch;
    syncerParam_.autoSync_ = distributedConfig.autoSync;
    syncerParam_.assetConflictPolicy_ = distributedConfig.assetConflictPolicy;
    syncerParam_.assetTempPath_ = distributedConfig.assetTempPath;
    syncerParam_.assetDownloadOnDemand_ = distributedConfig.assetDownloadOnDemand;
    int32_t errorCode = service->SetDistributedTables(
        syncerParam_, tables, distributedConfig.references, distributedConfig.isRebuild, type);
    if (errorCode != E_OK) {
        LOG_ERROR("Fail to set distributed tables, error=%{public}d.", errorCode);
        return RdbErr{ errorCode };
    }
    if ((type == DistributedRdb::DISTRIBUTED_DEVICE || type == DistributedRdb::DISTRIBUTED_CLOUD)
        && !config_.GetRegisterInfo(RegisterType::CLIENT_OBSERVER)) {
        int errCode = RegisterDataChangeCallback();
        if (errCode != E_OK) {
            LOG_ERROR("RegisterDataChangeCallback is failed, err is %{public}d.", errCode);
        }
    }
    if (type != DistributedRdb::DISTRIBUTED_CLOUD) {
        return RdbErr{ E_OK };
    }

    return RdbErr{ HandleCloudSyncAfterSetDistributedTables(tables, distributedConfig) };
}

RdbErr RdbStoreImpl::RetainDeviceDataWithDetail(const std::map<std::string, std::vector<std::string>> &retainDevices)
{
    if (config_.GetDBType() == DB_VECTOR || isReadOnly_ || isMemoryRdb_) {
        return RdbErr{ E_NOT_SUPPORT_NEW };
    }
    for (auto &[table, devices] : retainDevices) {
        if (table.empty()) {
            return { E_INVALID_ARGS, "Invalid args: table is empty for retain device data" };
        }
        bool hasEmptyDevice = std::any_of(devices.begin(), devices.end(),
            [](const std::string &device) { return device.empty(); });
        if (hasEmptyDevice) {
            return RdbErr{ E_INVALID_ARGS, "Invalid args: device is empty for retain device data" };
        }
    }
    auto [errCode, service] = RdbMgr::GetInstance().GetRdbService(syncerParam_);
    if (errCode != E_OK || service == nullptr) {
        return RdbErr{ errCode != E_OK ? errCode : E_ERROR };
    }
    auto [errorCode, changeRows] = service->RetainDeviceData(syncerParam_, retainDevices);
    if (errorCode != RdbStatus::RDB_OK) {
        LOG_ERROR("Fail to remove except device data, error:%{public}d, name:%{public}s.", errorCode,
            SqliteUtils::Anonymous(config_.GetName()).c_str());
    }
    Reportor::ReportFault(RdbFaultEvent(RdbFaultType::FT_CURD, E_DFX_RETAIN_DEVICE_DATA, config_.GetBundleName(),
        config_.GetName() + " retain device data result:" + std::to_string(errorCode) +
            ", remove data:" + std::to_string(changeRows)));
    return RdbErr{ SqliteUtils::ConvertRdbStatusNative(errorCode) };
}

std::pair<RdbErr, std::vector<std::string>> RdbStoreImpl::ConvertToUuids(const std::vector<std::string> &devices)
{
    if (devices.empty()) {
        return { RdbErr{ E_OK }, devices };
    }
    auto [errCode, service] = RdbMgr::GetInstance().GetRdbService(syncerParam_);
    if (errCode != E_OK || service == nullptr) {
        return { RdbErr{ errCode != E_OK ? errCode : E_ERROR }, {} };
    }
    auto [errorCode, uuids] = service->ObtainUuid(syncerParam_, devices);
    if (errorCode != RdbStatus::RDB_OK) {
        return { RdbErr{ SqliteUtils::ConvertRdbStatusNative(errorCode) }, {} };
    }
    if (uuids.empty() || uuids.size() != devices.size()) {
        return { RdbErr{ E_INVALID_ARGS, "Invalid args: uuids do not match devices for primary replica info" }, {} };
    }
    return { RdbErr{ E_OK }, uuids };
}

std::pair<RdbErr, int32_t> RdbStoreImpl::UpdateDistributedInfoWithDetail(
    const DistributedRdb::DistributedInfo &distributedInfo, const AbsRdbPredicates &predicates)
{
    if (config_.GetDBType() == DB_VECTOR || isReadOnly_ || isMemoryRdb_) {
        return { RdbErr{ E_NOT_SUPPORT_NEW }, -1 };
    }
    if (distributedInfo.flag.has_value() && distributedInfo.flag == DistributedOrigin::BUTT) {
        return { RdbErr{ E_INVALID_ARGS, "Invalid args: distributed origin flag is BUTT" }, -1 };
    }
    std::string table = predicates.GetTableName();
    std::string logTable = GetLogTableName(predicates.GetTableName());
    if (table.empty() || logTable.empty()) {
        return { RdbErr{ E_INVALID_ARGS, "Invalid args: table is empty for update distributed info" }, -1 };
    }
    std::vector<ValueObject> args;
    if (distributedInfo.oriDevice.has_value() && distributedInfo.oriDevice->empty()) {
        args.push_back(ValueObject(""));
    }
    if (distributedInfo.oriDevice.has_value() && !distributedInfo.oriDevice->empty()) {
        auto [err, uuids] = ConvertToUuids({ distributedInfo.oriDevice.value() });
        if (err.code != E_OK) {
            return { err, -1 };
        }
        if (uuids.empty() || uuids[0].empty()) {
            return { RdbErr{ E_INVALID_ARGS, "Invalid args: uuids do not match devices for primary replica info" },
                -1 };
        }
        args.push_back(ValueObject(uuids[0]));
    }
    for (auto &arg : predicates.GetBindArgs()) {
        args.push_back(arg);
    }
    std::string sql = SqliteSqlBuilder::BuildUpdateLogString(predicates, logTable, distributedInfo);
    auto [err, result] = ExecuteForRow(sql, args);
    if (err.code != RdbStatus::RDB_OK) {
        LOG_ERROR("Fail to update distributed info, error:%{public}d, name:%{public}s.", err.code,
            SqliteUtils::Anonymous(config_.GetName()).c_str());
    }
    Reportor::ReportFault(RdbFaultEvent(RdbFaultType::FT_CURD, E_DFX_UPDATE_DISTRIBUTED_INFO, config_.GetBundleName(),
        config_.GetName() + " update distributed info result:" + std::to_string(err.code) +
            ", update data:" + std::to_string(result.changed)));
    return { err, result.changed };
}

int32_t RdbStoreImpl::Rekey(const RdbStoreConfig::CryptoParam &cryptoParam)
{
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    if (isReadOnly_ || isMemoryRdb_) {
        return E_NOT_SUPPORT;
    }
    if (!cryptoParam.IsValid()) {
        LOG_ERROR("Invalid crypto param, name:%{public}s", SqliteUtils::Anonymous(config_.GetName()).c_str());
        return E_INVALID_ARGS_NEW;
    }
    if (!CheckRekeyMode(cryptoParam)) {
        return E_NOT_SUPPORT;
    }

    auto pool = GetPool();
    if (pool == nullptr) {
        LOG_ERROR("Database already closed.");
        return E_ALREADY_CLOSED;
    }
    return ExecuteRekey(pool, cryptoParam);
}

bool RdbStoreImpl::CheckRekeyMode(const RdbStoreConfig::CryptoParam &cryptoParam)
{
    if (!config_.IsEncrypt() || !config_.GetCryptoParam().Equal(cryptoParam) ||
        (config_.IsCustomEncryptParam() == cryptoParam.encryptKey_.empty())) {
        LOG_ERROR("Not supported! name:%{public}s, [%{public}d,%{public}d,%{public}d,%{public}d,%{public}d,%{public}u]"
                  "->[%{public}d,%{public}d,%{public}d,%{public}d,%{public}d,%{public}u]",
            SqliteUtils::Anonymous(config_.GetName()).c_str(), config_.GetCryptoParam().encryptKey_.empty(),
            config_.GetCryptoParam().iterNum, config_.GetCryptoParam().encryptAlgo, config_.GetCryptoParam().hmacAlgo,
            config_.GetCryptoParam().kdfAlgo, config_.GetCryptoParam().cryptoPageSize, cryptoParam.encryptKey_.empty(),
            cryptoParam.iterNum, cryptoParam.encryptAlgo, cryptoParam.hmacAlgo, cryptoParam.kdfAlgo,
            cryptoParam.cryptoPageSize);
        return false;
    }
    return true;
}

int32_t RdbStoreImpl::ExecuteRekey(const std::shared_ptr<ConnectionPool> &pool,
    const RdbStoreConfig::CryptoParam &cryptoParam)
{
    WaitAfterOpen();
    auto [err, service] = RdbMgr::GetInstance().GetRdbService(syncerParam_);
    if (service != nullptr) {
        service->Disable(syncerParam_);
    }
    LOG_INFO("Start rekey, name:%{public}s, IsCustomEncrypt:%{public}d. ",
        SqliteUtils::Anonymous(config_.GetName()).c_str(), config_.IsCustomEncryptParam());
    auto errCode = pool->Rekey(cryptoParam);

    if (service != nullptr) {
        service->Enable(syncerParam_);
        if (errCode == E_OK && !config_.IsCustomEncryptParam()) {
            auto syncerParam = syncerParam_;
            syncerParam.password_ = config_.GetEncryptKey();
            service->AfterOpen(syncerParam);
        }
    }
    return errCode;
}

int32_t RdbStoreImpl::RekeyEx(const RdbStoreConfig::CryptoParam &cryptoParam)
{
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    if (config_.GetDBType() == DB_VECTOR || isReadOnly_ || isMemoryRdb_ || config_.GetHaMode() != HAMode::SINGLE) {
        return E_NOT_SUPPORT;
    }
    if (!cryptoParam.IsValid()) {
        LOG_ERROR("Invalid crypto param, name:%{public}s", SqliteUtils::Anonymous(config_.GetName()).c_str());
        return E_INVALID_ARGS_NEW;
    }

    auto pool = GetPool();
    if (pool == nullptr) {
        LOG_ERROR("Database already closed.");
        return E_ALREADY_CLOSED;
    }
    return ExecuteRekeyEx(pool, cryptoParam);
}

int32_t RdbStoreImpl::ExecuteRekeyEx(const std::shared_ptr<ConnectionPool> &pool,
    const RdbStoreConfig::CryptoParam &cryptoParam)
{
    WaitAfterOpen();
    auto [err, service] = RdbMgr::GetInstance().GetRdbService(syncerParam_);
    if (service != nullptr) {
        service->Disable(syncerParam_);
    }
    pool->CloseAllConnections();
    auto rekeyCryptoParam = cryptoParam;
    if (rekeyCryptoParam.encryptAlgo != EncryptAlgo::PLAIN_TEXT && rekeyCryptoParam.iterNum == 0) {
        rekeyCryptoParam.encryptAlgo = EncryptAlgo::AES_256_GCM;
    }
    bool isHasAcl = SqliteUtils::HasAccessAcl(config_.GetPath(), SERVICE_GID);
    auto errCode = Connection::RekeyEx(config_, rekeyCryptoParam);
    if (errCode != E_OK) {
        pool->ReopenConns();
        return errCode;
    }
    config_.SetCryptoParam(rekeyCryptoParam);
    pool->ReopenConns();
    if (isHasAcl) {
        SetFileGid(config_, SERVICE_GID);
    }
    if (service != nullptr) {
        service->Enable(syncerParam_);
        if (errCode == E_OK) {
            auto syncerParam = syncerParam_;
            syncerParam.isEncrypt_ = cryptoParam.encryptAlgo != EncryptAlgo::PLAIN_TEXT;
            syncerParam.password_ = (config_.IsEncrypt() && !config_.IsCustomEncryptParam()) ? config_.GetEncryptKey()
                                                                                             : std::vector<uint8_t>{};
            service->AfterOpen(syncerParam);
        }
    }
    return errCode;
}

int RdbStoreImpl::HandleCloudSyncAfterSetDistributedTables(
    const std::vector<std::string> &tables, const DistributedRdb::DistributedConfig &distributedConfig)
{
    auto pool = GetPool();
    if (pool == nullptr) {
        return E_ALREADY_CLOSED;
    }
    auto conn = pool->AcquireConnection(false);
    if (conn != nullptr) {
        auto strategy = conn->GenerateExchangeStrategy(slaveStatus_);
        if (strategy == ExchangeStrategy::BACKUP) {
            (void)conn->Backup({}, {}, false, slaveStatus_);
        }
    }
    if (distributedConfig.enableCloud && distributedConfig.autoSync) {
        cloudInfo_->AddTables(tables);
    } else {
        cloudInfo_->RmvTables(tables);
        return E_OK;
    }
    auto isRebuilt = RebuiltType::NONE;
    GetRebuilt(isRebuilt);
    if (isRebuilt == RebuiltType::REBUILT) {
        DoCloudSync();
    }
    return E_OK;
}

std::string RdbStoreImpl::ObtainDistributedTableName(const std::string &device, const std::string &table, int &errCode)
{
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    if (config_.GetDBType() == DB_VECTOR || isMemoryRdb_) {
        return "";
    }
    auto [err, service] = RdbMgr::GetInstance().GetRdbService(syncerParam_);
    if (err != E_OK || service == nullptr) {
        errCode = err;
        return "";
    }
    auto tableName = service->ObtainDistributedTableName(syncerParam_, device, table);
    errCode = tableName.empty() ? E_ERROR : E_OK;
    return tableName;
}

int RdbStoreImpl::Sync(const SyncOption &option, const AbsRdbPredicates &predicate, const AsyncBrief &callback)
{
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    if (config_.GetDBType() == DB_VECTOR) {
        return E_NOT_SUPPORT;
    }
    return Sync(option, predicate, [callback](Details &&details) {
        Briefs briefs;
        for (auto &[key, value] : details) {
            briefs.insert_or_assign(key, value.code == 0 ? 0 : 1);
        }
        if (callback != nullptr) {
            callback(briefs);
        }
    });
}

int RdbStoreImpl::SyncEx(const SyncOption &option, const AbsRdbPredicates &predicate, const AsyncBriefEx &callback)
{
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    if (isReadOnly_ || (config_.GetDBType() == DB_VECTOR) || isMemoryRdb_) {
        return E_NOT_SUPPORT;
    }
    auto errorCode = Sync(option, predicate, [callback](Details &&details) {
        if (callback != nullptr) {
            BriefsEx briefsEx;
            for (auto &[key, value] : details) {
                SyncResultInfo syncResultInfo;
                syncResultInfo.code = static_cast<uint32_t>(value.code);
                syncResultInfo.device = std::move(key);
                syncResultInfo.message = std::move(value.message);
                briefsEx.emplace_back(std::move(syncResultInfo));
            }
            callback(briefsEx);
        }
    });
    if (errorCode == RdbStatus::RDB_NO_SYNC_PERMISSION) {
        return E_SYNC_PERMISSION_DENIED;
    }
    if (errorCode == RdbStatus::RDB_INVALID_ARGS) {
        return E_INVALID_ARGS;
    }
    return errorCode;
}

int RdbStoreImpl::Sync(const SyncOption &option, const std::vector<std::string> &tables, const AsyncDetail &async)
{
    return Sync(option, AbsRdbPredicates(tables), async);
}

int RdbStoreImpl::Sync(const SyncOption &option, const AbsRdbPredicates &predicate, const AsyncDetail &async)
{
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    if (isMemoryRdb_) {
        return E_NOT_SUPPORT;
    }
    DistributedRdb::RdbService::Option rdbOption;
    rdbOption.mode = option.mode;
    rdbOption.isAsync = !option.isBlock;
    rdbOption.enableErrorDetail = option.enableErrorDetail;
    rdbOption.isDownloadOnly = option.isDownloadOnly;
    rdbOption.isEnablePredicate = option.isEnablePredicate;
    rdbOption.isFullSync = option.isFullSync;
    RdbRadar ret(Scene::SCENE_SYNC, __FUNCTION__, config_.GetBundleName());
    ret = InnerSync(syncerParam_, rdbOption, predicate.GetDistributedPredicates(), async);
    return ret;
}

int RdbStoreImpl::InnerSync(
    const RdbParam &param, const Options &option, const Memo &predicates, const AsyncDetail &async)
{
    auto [errCode, service] = RdbMgr::GetInstance().GetRdbService(param);
    if (errCode == E_NOT_SUPPORT) {
        return errCode;
    }
    if (errCode != E_OK) {
        LOG_ERROR("GetRdbService is failed, err is %{public}d, bundleName is %{public}s.", errCode,
            param.bundleName_.c_str());
        return errCode;
    }
    errCode = service->Sync(param, option, predicates, async);
    if (errCode != E_OK) {
        LOG_ERROR("Sync is failed, err is %{public}d.", errCode);
        return errCode;
    }
    return E_OK;
}

int RdbStoreImpl::StopCloudSync()
{
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    if (config_.IsVector() || isMemoryRdb_ || isReadOnly_) {
        return E_NOT_SUPPORT;
    }
    auto [errCode, service] = RdbMgr::GetInstance().GetRdbService(syncerParam_);
    if (errCode != E_OK || service == nullptr) {
        LOG_ERROR("GetRdbService failed when stop cloud sync, err is %{public}d.", errCode);
        return errCode;
    }
    errCode = service->StopCloudSync(syncerParam_);
    if (errCode != E_OK) {
        LOG_ERROR("StopCloudSync failed, storeName: %{public}s errCode:0x%{public}x.",
            SqliteUtils::Anonymous(name_).c_str(), errCode);
    }
    return errCode;
}

std::string RdbStoreImpl::GetUri(const std::string &event)
{
    std::string rdbUri;
    if (config_.GetDataGroupId().empty()) {
        rdbUri = SCHEME_RDB + config_.GetBundleName() + "/" + path_ + "/" + event;
    } else {
        rdbUri = SCHEME_RDB + config_.GetDataGroupId() + "/" + path_ + "/" + event;
        Reportor::ReportFault(RdbFaultEvent(RdbFaultType::FT_CURD, E_DFX_GROUPID_INFO, config_.GetBundleName(),
            "GetUri GroupId db:[" + SqliteUtils::Anonymous(name_) + "]"));
    }
    return rdbUri;
}

int RdbStoreImpl::SubscribeLocal(const SubscribeOption &option, std::shared_ptr<RdbStoreObserver> observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    localObservers_.try_emplace(option.event);
    auto &list = localObservers_.find(option.event)->second;
    for (auto it = list.begin(); it != list.end(); it++) {
        if ((*it)->getObserver() == observer) {
            LOG_ERROR("Duplicate subscribe.");
            return E_OK;
        }
    }

    localObservers_[option.event].push_back(std::make_shared<RdbStoreLocalObserver>(observer));
    return E_OK;
}

int RdbStoreImpl::SubscribeLocalShared(const SubscribeOption &option, std::shared_ptr<RdbStoreObserver> observer)
{
    return obsManger_.Register(GetUri(option.event), observer);
}

int32_t RdbStoreImpl::SubscribeLocalDetail(
    const SubscribeOption &option, const std::shared_ptr<RdbStoreObserver> &observer)
{
    if (observer == nullptr) {
        return E_OK;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto it = localDetailObservers_.begin(); it != localDetailObservers_.end(); it++) {
        if ((*it)->GetObserver() == observer) {
            LOG_WARN("duplicate subscribe.");
            return E_OK;
        }
    }
    auto localStoreObserver = std::make_shared<RdbStoreLocalDbObserver>(observer);
    auto [err, conn] = GetConn(false);
    if (conn == nullptr) {
        return err.code;
    }
    err.code = conn->Subscribe(localStoreObserver);
    if (err.code != E_OK) {
        LOG_ERROR("Subscribe local detail observer failed. db name:%{public}s errCode:%{public}." PRId32,
            SqliteUtils::Anonymous(config_.GetName()).c_str(), err.code);
        return err.code;
    }
    config_.SetRegisterInfo(RegisterType::STORE_OBSERVER, true);
    localDetailObservers_.emplace_back(localStoreObserver);
    return E_OK;
}

int RdbStoreImpl::SubscribeRemote(const SubscribeOption &option, std::shared_ptr<RdbStoreObserver> observer)
{
    auto [errCode, service] = RdbMgr::GetInstance().GetRdbService(syncerParam_);
    if (errCode != E_OK) {
        return errCode;
    }
    return service->Subscribe(syncerParam_, option, observer);
}

int RdbStoreImpl::Subscribe(const SubscribeOption &option, std::shared_ptr<RdbStoreObserver> observer)
{
    if (config_.GetDBType() == DB_VECTOR) {
        return E_NOT_SUPPORT;
    }
    if (option.mode == SubscribeMode::LOCAL) {
        return SubscribeLocal(option, observer);
    }
    if (isMemoryRdb_) {
        return E_NOT_SUPPORT;
    }
    if (option.mode == SubscribeMode::LOCAL_SHARED) {
        return SubscribeLocalShared(option, observer);
    }
    return SubscribeRemote(option, observer);
}

int RdbStoreImpl::UnSubscribeLocal(const SubscribeOption &option, std::shared_ptr<RdbStoreObserver> observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto obs = localObservers_.find(option.event);
    if (obs == localObservers_.end()) {
        return E_OK;
    }

    auto &list = obs->second;
    for (auto it = list.begin(); it != list.end();) {
        if (observer == nullptr || (*it)->getObserver() == observer) {
            it = list.erase(it);
            if (observer != nullptr) {
                break;
            }
        } else {
            it++;
        }
    }

    if (list.empty()) {
        localObservers_.erase(option.event);
    }
    return E_OK;
}

int RdbStoreImpl::UnSubscribeLocalShared(const SubscribeOption &option, std::shared_ptr<RdbStoreObserver> observer)
{
    return obsManger_.Unregister(GetUri(option.event), observer);
}

int32_t RdbStoreImpl::UnsubscribeLocalDetail(
    const SubscribeOption &option, const std::shared_ptr<RdbStoreObserver> &observer)
{
    auto [rdbErr, conn] = GetConn(false);
    if (conn == nullptr) {
        return rdbErr.code;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto it = localDetailObservers_.begin(); it != localDetailObservers_.end();) {
        if (observer == nullptr || (*it)->GetObserver() == observer) {
            int32_t err = conn->Unsubscribe(*it);
            if (err != 0) {
                LOG_ERROR("Unsubscribe local detail observer failed. db name:%{public}s errCode:%{public}." PRId32,
                    SqliteUtils::Anonymous(config_.GetName()).c_str(), err);
                return err;
            }
            it = localDetailObservers_.erase(it);
            if (observer != nullptr) {
                break;
            }
        } else {
            it++;
        }
    }
    return E_OK;
}

int RdbStoreImpl::UnSubscribeRemote(const SubscribeOption &option, std::shared_ptr<RdbStoreObserver> observer)
{
    auto [errCode, service] = RdbMgr::GetInstance().GetRdbService(syncerParam_);
    if (errCode != E_OK) {
        return errCode;
    }
    return service->UnSubscribe(syncerParam_, option, observer);
}

int RdbStoreImpl::UnSubscribe(const SubscribeOption &option, std::shared_ptr<RdbStoreObserver> observer)
{
    if (config_.GetDBType() == DB_VECTOR) {
        return E_NOT_SUPPORT;
    }
    if (option.mode == SubscribeMode::LOCAL) {
        return UnSubscribeLocal(option, observer);
    }
    if (isMemoryRdb_) {
        return E_NOT_SUPPORT;
    }
    if (option.mode == SubscribeMode::LOCAL_SHARED) {
        return UnSubscribeLocalShared(option, observer);
    }
    return UnSubscribeRemote(option, observer);
}

int RdbStoreImpl::SubscribeObserver(const SubscribeOption &option, const std::shared_ptr<RdbStoreObserver> &observer)
{
    if (config_.GetDBType() == DB_VECTOR || isMemoryRdb_) {
        return E_NOT_SUPPORT;
    }
    return SubscribeLocalDetail(option, observer);
}

int RdbStoreImpl::UnsubscribeObserver(const SubscribeOption &option, const std::shared_ptr<RdbStoreObserver> &observer)
{
    if (config_.GetDBType() == DB_VECTOR || isMemoryRdb_) {
        return E_NOT_SUPPORT;
    }
    return UnsubscribeLocalDetail(option, observer);
}

int RdbStoreImpl::Notify(const std::string &event)
{
    if (config_.GetDBType() == DB_VECTOR) {
        return E_NOT_SUPPORT;
    }

    {
        std::lock_guard<std::mutex> lock(mutex_);
        auto obs = localObservers_.find(event);
        if (obs != localObservers_.end()) {
            auto &list = obs->second;
            for (auto &it : list) {
                it->OnChange();
            }
        }
    }
    if (isMemoryRdb_) {
        return E_OK;
    }
    int32_t err = obsManger_.Notify(GetUri(event));
    if (err != 0) {
        LOG_ERROR("Notify failed.");
    }
    return E_OK;
}

int RdbStoreImpl::SetSearchable(bool isSearchable)
{
    if (config_.GetDBType() == DB_VECTOR || isMemoryRdb_) {
        return E_NOT_SUPPORT;
    }
    auto [errCode, service] = RdbMgr::GetInstance().GetRdbService(syncerParam_);
    if (errCode != E_OK || service == nullptr) {
        LOG_ERROR("GetRdbService is failed, err is %{public}d.", errCode);
        return errCode;
    }
    return service->SetSearchable(syncerParam_, isSearchable);
}

int RdbStoreImpl::RegisterAutoSyncCallback(std::shared_ptr<DetailProgressObserver> observer)
{
    if (config_.GetDBType() == DB_VECTOR || isMemoryRdb_) {
        return E_NOT_SUPPORT;
    }
    auto [errCode, service] = RdbMgr::GetInstance().GetRdbService(syncerParam_);
    if (errCode != E_OK) {
        return errCode;
    }
    return service->RegisterAutoSyncCallback(syncerParam_, observer);
}

int RdbStoreImpl::UnregisterAutoSyncCallback(std::shared_ptr<DetailProgressObserver> observer)
{
    if (config_.GetDBType() == DB_VECTOR || isMemoryRdb_) {
        return E_NOT_SUPPORT;
    }
    auto [errCode, service] = RdbMgr::GetInstance().GetRdbService(syncerParam_);
    if (errCode != E_OK) {
        return errCode;
    }
    return service->UnregisterAutoSyncCallback(syncerParam_, observer);
}

void RdbStoreImpl::InitDelayNotifier()
{
    std::lock_guard<std::mutex> lock(delayNotifierMutex_);
    if (delayNotifier_ != nullptr) {
        return;
    }
    auto delayNotifier = std::make_shared<DelayNotify>();
    if (delayNotifier == nullptr) {
        LOG_ERROR("Init delay notifier failed.");
        return;
    }
    std::weak_ptr<NativeRdb::KnowledgeSchemaHelper> helper = GetKnowledgeSchemaHelper();
    delayNotifier->SetExecutorPool(TaskExecutor::GetInstance().GetExecutor());
    delayNotifier->SetTask(
        [param = syncerParam_, helper = helper, cloudInfo = cloudInfo_](
            const DistributedRdb::RdbChangedData &rdbChangedData, const RdbNotifyConfig &rdbNotifyConfig) -> int {
            if (IsKnowledgeDataChange(rdbChangedData)) {
                auto realHelper = helper.lock();
                if (realHelper == nullptr) {
                    LOG_WARN("knowledge helper is nullptr");
                } else {
                    realHelper->DonateKnowledgeData(rdbChangedData);
                }
            }
            if (!IsNotifyService(rdbChangedData, rdbNotifyConfig, cloudInfo)) {
                return E_OK;
            }
            auto [errCode, service] = RdbMgr::GetInstance().GetRdbService(param);
            if (errCode == E_NOT_SUPPORT) {
                return errCode;
            }
            if (errCode != E_OK || service == nullptr) {
                LOG_ERROR("GetRdbService is failed, err is %{public}d.", errCode);
                return errCode;
            }
            return service->NotifyDataChange(param, rdbChangedData, rdbNotifyConfig);
        });
    delayNotifier_ = std::move(delayNotifier);
}

std::shared_ptr<DelayNotify> RdbStoreImpl::GetDelayNotifier() const
{
    std::lock_guard<std::mutex> lock(delayNotifierMutex_);
    return delayNotifier_;
}

int RdbStoreImpl::RegisterDataChangeCallback()
{
    InitDelayNotifier();
    auto connPool = GetPool();
    if (connPool == nullptr) {
        return E_ALREADY_CLOSED;
    }

    RegisterDataChangeCallback(GetDelayNotifier(), connPool, 0);
    config_.SetRegisterInfo(RegisterType::CLIENT_OBSERVER, true);
    return E_OK;
}

void RdbStoreImpl::RegisterDataChangeCallback(
    std::shared_ptr<DelayNotify> delayNotifier, std::weak_ptr<ConnectionPool> connPool, int retry)
{
    auto relConnPool = connPool.lock();
    if (relConnPool == nullptr) {
        return;
    }
    auto conn = relConnPool->AcquireConnection(false);
    if (conn == nullptr) {
        relConnPool->Dump(true, "DATACHANGE");
        auto pool = TaskExecutor::GetInstance().GetExecutor();
        if (pool != nullptr && retry < MAX_RETRY_TIMES) {
            retry++;
            pool->Schedule(std::chrono::seconds(1),
                [delayNotifier, connPool, retry]() { RegisterDataChangeCallback(delayNotifier, connPool, retry); });
        }
        return;
    }
    auto callBack = [delayNotifier](const DistributedRdb::RdbChangedData &rdbChangedData) {
        if (delayNotifier != nullptr) {
            delayNotifier->UpdateNotify(rdbChangedData);
        }
    };
    auto errCode = conn->SubscribeTableChanges(callBack);
    if (errCode != E_OK) {
        LOG_ERROR("SubscribeTableChanges failed, errCode:%{public}d.", errCode);
        return;
    }
}

RdbErr RdbStoreImpl::GetHashKeyForLockRow(
    const AbsRdbPredicates &predicates, std::vector<std::vector<uint8_t>> &hashKeys)
{
    std::string table = predicates.GetTableName();
    if (table.empty()) {
        return RdbErr{ E_EMPTY_TABLE_NAME };
    }
    auto logTable = GetLogTableName(table);
    std::string sql;
    sql.append("SELECT ").append(logTable).append(".hash_key ").append("FROM ").append(logTable);
    sql.append(" INNER JOIN ").append(table).append(" ON ");
    sql.append(table).append(".ROWID = ").append(logTable).append(".data_key");
    auto whereClause = predicates.GetWhereClause();
    if (!whereClause.empty()) {
        sql.append(" WHERE ").append(SqliteUtils::Replace(whereClause, SqliteUtils::REP, logTable + "."));
    }

    auto result = QuerySql(sql, predicates.GetBindArgs());
    if (result == nullptr) {
        return RdbErr{ E_ALREADY_CLOSED };
    }
    int count = 0;
    if (result->GetRowCount(count) != E_OK) {
        return RdbErr{ E_NO_ROW_IN_QUERY };
    }

    if (count <= 0) {
        return RdbErr{ E_NO_ROW_IN_QUERY };
    }
    while (result->GoToNextRow() == E_OK) {
        std::vector<uint8_t> hashKey;
        if (result->GetBlob(0, hashKey) != E_OK) {
            return RdbErr{ E_ERROR, "Failed to get blob from hash key" };
        }
        hashKeys.push_back(std::move(hashKey));
    }
    return RdbErr{ E_OK };
}

RdbErr RdbStoreImpl::ModifyLockStatusWithDetail(const AbsRdbPredicates &predicates, bool isLock)
{
    if (config_.IsVector() || isMemoryRdb_ || isReadOnly_) {
        return RdbErr{ E_NOT_SUPPORT };
    }
    std::vector<std::vector<uint8_t>> hashKeys;
    auto rdbErr = GetHashKeyForLockRow(predicates, hashKeys);
    if (rdbErr.code != E_OK) {
        LOG_ERROR("GetHashKeyForLockRow failed, err is %{public}d.", rdbErr.code);
        return rdbErr;
    }
    Suspender suspender(Suspender::SQL_LOG);
    auto [err, statement] = GetStatement(GlobalExpr::PRAGMA_VERSION);
    if (statement == nullptr || err.code != E_OK) {
        return err;
    }
    int errCode = statement->ModifyLockStatus(predicates.GetTableName(), hashKeys, isLock);
    if (errCode == E_WAIT_COMPENSATED_SYNC) {
        LOG_DEBUG("Start compensation sync.");
        DistributedRdb::RdbService::Option option = { DistributedRdb::TIME_FIRST, 0, true, true, true, false };
        auto memo = AbsRdbPredicates(predicates.GetTableName()).GetDistributedPredicates();
        InnerSync(syncerParam_, option, memo, nullptr);
        return RdbErr{ E_OK };
    }
    if (errCode != E_OK) {
        LOG_ERROR("ModifyLockStatus failed, err is %{public}d.", errCode);
        return { errCode, statement->GetLastErrorMsg() };
    }
    return RdbErr{ errCode };
}

std::pair<int32_t, uint32_t> RdbStoreImpl::LockCloudContainer()
{
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    if (config_.IsVector() || isMemoryRdb_ || isReadOnly_) {
        return { E_NOT_SUPPORT, 0 };
    }
    RdbRadar ret(Scene::SCENE_SYNC, __FUNCTION__, config_.GetBundleName());
    auto [errCode, service] = RdbMgr::GetInstance().GetRdbService(syncerParam_);
    if (errCode == E_NOT_SUPPORT) {
        LOG_ERROR("not support");
        return { errCode, 0 };
    }
    if (errCode != E_OK) {
        LOG_ERROR("GetRdbService is failed, err is %{public}d, bundleName is %{public}s.", errCode,
            syncerParam_.bundleName_.c_str());
        return { errCode, 0 };
    }
    auto result = service->LockCloudContainer(syncerParam_);
    if (result.first != E_OK) {
        LOG_ERROR("LockCloudContainer failed, err is %{public}d.", result.first);
    }
    return result;
}

int32_t RdbStoreImpl::UnlockCloudContainer()
{
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    if (config_.IsVector() || isMemoryRdb_ || isReadOnly_) {
        return E_NOT_SUPPORT;
    }
    RdbRadar ret(Scene::SCENE_SYNC, __FUNCTION__, config_.GetBundleName());
    auto [errCode, service] = RdbMgr::GetInstance().GetRdbService(syncerParam_);
    if (errCode == E_NOT_SUPPORT) {
        LOG_ERROR("not support");
        return errCode;
    }
    if (errCode != E_OK) {
        LOG_ERROR("GetRdbService is failed, err is %{public}d, bundleName is %{public}s.", errCode,
            syncerParam_.bundleName_.c_str());
        return errCode;
    }
    errCode = service->UnlockCloudContainer(syncerParam_);
    if (errCode != E_OK) {
        LOG_ERROR("UnlockCloudContainer failed, err is %{public}d.", errCode);
    }
    return errCode;
}

RdbStoreImpl::RdbStoreImpl(const RdbStoreConfig &config)
    : isMemoryRdb_(config.IsMemoryRdb()), configHolder_(std::make_shared<RdbStoreConfig>(config)),
      config_(*configHolder_), name_(config.GetName()),
      auditLoggerHolder_(RdbAuditLogger::Create(config_.IsAuditEnabled())),
      auditLogger_(*auditLoggerHolder_)
{
    SqliteGlobalConfig::GetDbPath(config_, path_);
    isReadOnly_ = config.IsReadOnly() || config.GetRoleType() == VISITOR;
}

int32_t RdbStoreImpl::ProcessOpenCallback(int version, RdbOpenCallback &openCallback)
{
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    int32_t errCode = E_OK;
    if (version == -1) {
        return errCode;
    }

    int32_t currentVersion;
    errCode = GetVersion(currentVersion);
    if (errCode != E_OK) {
        return errCode;
    }

    if (version == currentVersion) {
        return openCallback.OnOpen(*this);
    }

    if (currentVersion == 0) {
        errCode = openCallback.OnCreate(*this);
    } else if (version > currentVersion) {
        errCode = openCallback.OnUpgrade(*this, currentVersion, version);
    } else {
        errCode = openCallback.OnDowngrade(*this, currentVersion, version);
    }

    if (errCode == E_OK) {
        errCode = SetVersion(version);
    }

    if (errCode != E_OK) {
        LOG_ERROR("openCallback failed. version: %{public}d -> %{public}d, errCode:%{public}d", currentVersion,
            version, errCode);
        return errCode;
    }

    return openCallback.OnOpen(*this);
}

bool RdbStoreImpl::TryAsyncRepair()
{
    std::string slavePath = SqliteUtils::GetSlavePath(config_);
    if (!SqliteUtils::IsUseAsyncRestore(config_, path_, slavePath)) {
        return false;
    }

    int errCode = Connection::CheckReplicaIntegrity(config_);
    if (errCode != E_OK) {
        std::string appendix = "slave corrupt on open, errCode:" + std::to_string(errCode) +
            ", errno:" + std::to_string(errno);
        auto event = Reportor::Create(config_, E_DFX_SLAVE_CORRUPT, appendix, false);
        event.subCaseDesc = RdbSubCase::BOTH_FAIL;
        event.systemErrorNo = errCode;
        Reportor::ReportSlaveCorruptWithMasterCheck(event, config_,
            "master and slave both corrupt on open");
        return false;
    }

    SqliteUtils::DeleteDirtyFiles(path_);
    auto pool = ConnectionPool::Create(configHolder_, config_, errCode);
    if (errCode != E_OK) {
        LOG_WARN("create new connection failed");
        return false;
    }
    connectionPool_ = pool;
    errCode = StartAsyncRestore(pool);
    if (errCode != E_OK) {
        return false;
    }
    rebuild_ = RebuiltType::REPAIRED;

    Reportor::ReportRestore(Reportor::Create(config_, E_OK, "RestoreType:Rebuild", false), false);
    return true;
}

int32_t RdbStoreImpl::CreatePool(bool &created)
{
    int32_t errCode = E_OK;
    bool serviceDisabled = false;
    if (!isReadOnly_ && SqliteUtils::NeedMigrateDefaultReplica(config_)) {
        serviceDisabled = DisableServiceForReplicaMigration();
    }
    connectionPool_ = ConnectionPool::Create(configHolder_, config_, errCode);
    if (serviceDisabled) {
        EnableServiceForReplicaMigration();
    }
    if (connectionPool_ == nullptr && (errCode == E_SQLITE_CORRUPT || errCode == E_INVALID_SECRET_KEY) &&
        !isReadOnly_) {
        LOG_ERROR("database corrupt, errCode:0x%{public}x, %{public}s, %{public}s", errCode,
            SqliteUtils::Anonymous(name_).c_str(),
            SqliteUtils::FormatDebugInfoBrief(Connection::Collect(config_), "master").c_str());
        InitSyncerParam(config_, false);
        auto [err, service] = RdbMgr::GetInstance().GetRdbService(syncerParam_);
        if (service != nullptr) {
            service->Disable(syncerParam_);
        }
        config_.SetIter(0);
        if (config_.IsEncrypt() && config_.GetAllowRebuild()) {
            auto key = config_.GetEncryptKey();
            RdbSecurityManager::GetInstance().RestoreKeyFile(path_, key);
            key.assign(key.size(), 0);
        }

        if (TryAsyncRepair()) {
            errCode = E_OK;
        } else {
            std::tie(rebuild_, connectionPool_) = ConnectionPool::HandleDataCorruption(configHolder_, config_, errCode);
        }
        created = true;
        if (service != nullptr) {
            service->Enable(syncerParam_);
        }
    }
    return errCode;
}

int32_t RdbStoreImpl::SetSecurityLabel(const RdbStoreConfig &config)
{
    if (config.IsMemoryRdb()) {
        return E_OK;
    }
    return SecurityPolicy::SetSecurityLabel(config);
}

int32_t RdbStoreImpl::Init(int version, RdbOpenCallback &openCallback, bool isNeedSetAcl, bool isSilentAccessible)
{
    if (initStatus_ != -1) {
        return initStatus_;
    }
    isSilentAccessible_ = isSilentAccessible;
    // If it is a distributeddata request, never need ACL. Dump-stack-on-file-deletion
    // reuses the existing ACL path (the service tags db/wal/shm like distributed sync).
    isNeedSetAcl = RdbMgr::GetInstance().IsProxy() &&
                   (isNeedSetAcl || config_.IsDumpStackOnFileDeletionEnabled() ||
                    SqliteUtils::HasAccessAcl(config_.GetPath(), SERVICE_GID) ||
                    SqliteUtils::HasAccessAcl(SqliteUtils::GetSlavePath(config_), SERVICE_GID));
    std::lock_guard<std::mutex> lock(initMutex_);
    if (initStatus_ != -1) {
        return initStatus_;
    }
    int32_t errCode = E_OK;
    bool created = access(path_.c_str(), F_OK) != 0;
    errCode = CreatePool(created);
    if (connectionPool_ == nullptr || errCode != E_OK) {
        connectionPool_ = nullptr;
        LOG_ERROR("Create connPool failed, err is %{public}d, path:%{public}s", errCode,
            SqliteUtils::Anonymous(path_).c_str());
        auditLogger_.OnOpenFail(config_.GetPath(), errCode, 0);
        return errCode;
    }
    if (isNeedSetAcl) {
        isNeedSetAcl_.store(true);
        SetFileGid(config_, SERVICE_GID);
    }
    InitSyncerParam(config_, created);
    InitReportFunc(syncerParam_);
    isOpen_ = true;

    if (config_.GetRoleType() == OWNER && !config_.IsReadOnly()) {
        errCode = InitOwner(version, openCallback);
        if (errCode != E_OK) {
            auditLogger_.OnOpenFail(config_.GetPath(), errCode, 0);
            return errCode;
        }
    }
    if (errCode == E_OK) {
        auditLogger_.OnOpenOk(config_.GetPath(), created);
    }
    InnerOpen();
    initStatus_ = errCode;
    return initStatus_;
}

RdbStoreImpl::~RdbStoreImpl()
{
    WaitAfterOpen();
    // ToD: Scenario for handling binlog replay interrupt
    auto [err, conn] = GetConn(false);
    if (err.code == E_OK && conn != nullptr) {
        conn->RegisterReplayCallback(config_, nullptr);
        conn->RegisterExchangeCallback(config_, nullptr);
        conn = nullptr;
    }
    connectionPool_ = nullptr;
    trxConnMap_ = {};
    for (auto &trans : transactions_) {
        auto realTrans = trans.lock();
        if (realTrans) {
            (void)realTrans->Close();
        }
    }
    transactions_ = {};
    if (knowledgeSchemaHelper_ != nullptr) {
        knowledgeSchemaHelper_->Close();
    }
    *slaveStatus_ = SlaveStatus::DB_CLOSING;
}

void RdbStoreImpl::AppendErrorContext(RdbErr &err, const std::string &table) const
{
    std::string context;
    if (!name_.empty()) {
        context += "database: " + name_;
    }
    if (!table.empty()) {
        if (!context.empty()) {
            context += " ";
        }
        context += "table: " + table;
    }
    if (context.empty()) {
        return;
    }
    if (err.msg.empty()) {
        err.msg = context;
        return;
    }
    err.msg += " " + context;
}

const RdbStoreConfig &RdbStoreImpl::GetConfig()
{
    return config_;
}

std::pair<RdbErr, int64_t> RdbStoreImpl::InsertWithDetail(
    const std::string &table, const Row &row, const InsertConfig &config)
{
    if (isReadOnly_ || (config_.GetDBType() == DB_VECTOR)) {
        return { RdbErr{ E_NOT_SUPPORT }, -1 };
    }
    auto [status, sqlInfo] = RdbSqlUtils::GetInsertSqlInfo(table, row, config.resolution);
    if (status != E_OK) {
        return { RdbErr{ status }, -1 };
    }
    auto [err, rowid] = ExecuteForLastInsertedRowIdWithTimeout(sqlInfo.sql, sqlInfo.args, config.timeoutMs);
    if (err.code == E_OK && rowid > 0) {
        auditLogger_.OnSqlAudit(config_.GetPath(), "INSERT", table, 1);
    }
    if (err.code != E_OK) {
        AppendErrorContext(err, table);
    }

    return { err, rowid };
}

std::pair<RdbErr, int64_t> RdbStoreImpl::BatchInsertWithDetail(const std::string &table, const ValuesBuckets &rows)
{
    if (isReadOnly_) {
        return { RdbErr{ E_NOT_SUPPORT }, -1 };
    }
    if (rows.RowSize() == 0) {
        return { RdbErr{ E_OK }, 0 };
    }

    auto pool = GetPool();
    if (pool == nullptr) {
        return { RdbErr{ E_ALREADY_CLOSED }, -1 };
    }
    auto conn = pool->AcquireConnection(false);
    if (conn == nullptr) {
        return { RdbErr{ E_DATABASE_BUSY }, -1 };
    }
    auto executeSqlArgs = SqliteSqlBuilder::GenerateSqls(table, rows, conn->GetMaxVariable());
    BatchInsertArgsDfx(static_cast<int>(executeSqlArgs.size()));
    if (executeSqlArgs.empty()) {
        return { RdbErr{ E_INVALID_ARGS, "Invalid args: no sqls generated for batch insert" }, -1 };
    }
    PauseDelayNotify pauseDelayNotify(GetDelayNotifier());
    auto [err, result] = ExecuteBatchInsert(pool, conn, executeSqlArgs, table);
    if (result == -1) {
        AppendErrorContext(err, table);
        return { err, -1 };
    }
    conn = nullptr;
    int64_t insertedRows = int64_t(rows.RowSize());
    auditLogger_.OnSqlAudit(config_.GetPath(), "BatchInsert", table, insertedRows);
    return { RdbErr{ E_OK }, insertedRows };
}

void RdbStoreImpl::BatchInsertArgsDfx(int argsSize)
{
    if (argsSize > 1) {
        Reportor::ReportFault(RdbFaultEvent(RdbFaultType::FT_CURD, E_DFX_BATCH_INSERT_ARGS_SIZE,
            config_.GetBundleName(), "BatchInsert executeSqlArgs size[ " + std::to_string(argsSize) + "]"));
    }
}

std::pair<RdbErr, Results> RdbStoreImpl::BatchInsertWithDetail(
    const std::string &table, const RefRows &rows, const BatchInsertConfig &cfg)
{
    if (isReadOnly_ || (config_.GetDBType() == DB_VECTOR)) {
        return { RdbErr{ E_NOT_SUPPORT }, -1 };
    }

    if (rows.RowSize() == 0) {
        return { RdbErr{ E_OK }, 0 };
    }

    auto pool = GetPool();
    if (pool == nullptr) {
        return { RdbErr{ E_ALREADY_CLOSED }, -1 };
    }
    auto acquireMs = cfg.timeoutMs > 0 ? std::chrono::milliseconds(std::max(cfg.timeoutMs, MIN_TIMEOUT_MS))
                                        : ConnectionPool::INVALID_TIME;
    SqlTimeoutGuard guard(cfg.timeoutMs);
    auto conn = pool->AcquireConnection(false, acquireMs);
    if (conn == nullptr) {
        return { RdbErr{ E_DATABASE_BUSY }, -1 };
    }
    guard.SetConnection(conn);
    auto sqlArgs = SqliteSqlBuilder::GenerateSqls(table, rows, conn->GetMaxVariable(), cfg.resolution);
    // To ensure atomicity, execute SQL only once
    const ReturningConfig &config = cfg.returning;
    if (sqlArgs.size() != 1 || sqlArgs.front().second.size() != 1 ||
        !RdbSqlUtils::IsValidReturningMaxCount(config.maxReturningCount)) {
        auto [fields, values] = rows.GetFieldsAndValues();
        LOG_ERROR("invalid! rows:%{public}zu, table:%{public}s, fields:%{public}zu, max:%{public}d.", rows.RowSize(),
            SqliteUtils::Anonymous(table).c_str(), fields != nullptr ? fields->size() : 0, conn->GetMaxVariable());
        return { RdbErr{ E_INVALID_ARGS, "Invalid args: batch insert returning args are invalid" }, -1 };
    }
    auto [err, result] = ExecuteBatchInsertReturning(sqlArgs, conn, config, cfg.resolution);
    if (result.changed > 0) {
        auditLogger_.OnSqlAudit(config_.GetPath(), "BatchInsert", table, result.changed);
    }
    return { err, result };
}

std::pair<RdbErr, Results> RdbStoreImpl::ExecuteBatchInsertReturning(
    const RdbStoreImpl::BatchSqlArgs &sqlArgs, const std::shared_ptr<Connection> &conn,
    const ReturningConfig &config, Resolution resolution)
{
    auto &[sql, bindArgs] = sqlArgs.front();
    auto returningSql = SqliteSqlBuilder::GetReturningSql(config.columns);
    auto [err, statement] = GetStatement(sql, conn, returningSql);

    if (statement == nullptr) {
        LOG_ERROR("statement is nullptr, errCode:0x%{public}x, args:%{public}zu, "
                  "app self can check the SQL",
            err.code, bindArgs.size());
        err.msg = conn->GetLastErrorMsg();
        return { err, -1 };
    }
    PauseDelayNotify pauseDelayNotify(GetDelayNotifier());
    std::vector<ValuesBucket> values;
    int32_t errCode = E_OK;
    std::tie(errCode, values) =
        statement->ExecuteForRows(std::ref(bindArgs.front()), config.maxReturningCount);
    if (errCode == E_SQLITE_LOCKED || errCode == E_SQLITE_BUSY) {
        TryDump(errCode, "BATCH");
        return { RdbErr{ errCode, statement->GetLastErrorMsg() }, -1 };
    }
    if (errCode != E_OK) {
        err.code = errCode;
        err.msg = statement->GetLastErrorMsg();
        LOG_ERROR("failed,errCode:%{public}d,args:%{public}zu,resolution:%{public}d.", errCode,
            bindArgs.front().size(), static_cast<int32_t>(resolution));
    }
    Results result;
    std::tie(errCode, result) = GenerateResult(errCode, statement, std::move(values), true, config.defaultRowIndex);
    err.code = errCode;
    return { err, result };
}

std::pair<RdbErr, Results> RdbStoreImpl::UpdateWithDetail(
    const Row &row, const AbsRdbPredicates &predicates, const UpdateConfig &cfg)
{
    if (isReadOnly_ || (config_.GetDBType() == DB_VECTOR)) {
        return { RdbErr{ E_NOT_SUPPORT }, -1 };
    }
    auto [status, sqlInfo] = RdbSqlUtils::GetUpdateSqlInfo(predicates, row, cfg.resolution);
    if (status != E_OK) {
        return { RdbErr{ status }, -1 };
    }
    auto returningSql = SqliteSqlBuilder::GetReturningSql(cfg.returning.columns);
    auto [err, result] = ExecuteForRow(sqlInfo.sql, sqlInfo.args, cfg.returning, returningSql, cfg.timeoutMs);
    auditLogger_.OnSqlAudit(config_.GetPath(), "UPDATE", predicates.GetTableName(), result.changed);
    if (err.code != E_OK) {
        AppendErrorContext(err, predicates.GetTableName());
    }
    return { err, result };
}

std::pair<RdbErr, Results> RdbStoreImpl::DeleteWithDetail(
    const AbsRdbPredicates &predicates, const DeleteConfig &cfg)
{
    if (isReadOnly_ || (config_.GetDBType() == DB_VECTOR)) {
        return { RdbErr{ E_NOT_SUPPORT }, -1 };
    }
    auto [status, sqlInfo] = RdbSqlUtils::GetDeleteSqlInfo(predicates);
    if (status != E_OK) {
        return { RdbErr{ status }, -1 };
    }
    auto returningSql = SqliteSqlBuilder::GetReturningSql(cfg.returning.columns);
    auto [err, result] =
        ExecuteForRow(sqlInfo.sql, predicates.GetBindArgs(), cfg.returning, returningSql, cfg.timeoutMs);
    auditLogger_.OnSqlAudit(config_.GetPath(), "DELETE", predicates.GetTableName(), result.changed);
    if (err.code != E_OK) {
        AppendErrorContext(err, predicates.GetTableName());
    }
    return { err, result };
}

std::shared_ptr<AbsSharedResultSet> RdbStoreImpl::QuerySql(
    const std::string &sql, const Values &bindArgs, const QueryConfig &config)
{
    if (config_.GetDBType() == DB_VECTOR) {
        return nullptr;
    }
#if !defined(CROSS_PLATFORM)
    auto start = std::chrono::steady_clock::now();
    auto pool = GetPool();
    if (pool == nullptr) {
        LOG_ERROR("Database already closed.");
        return nullptr;
    }
    auto acquireMs = config.timeoutMs > 0
                          ? std::chrono::milliseconds(std::max(config.timeoutMs, MIN_TIMEOUT_MS))
                          : ConnectionPool::INVALID_TIME;
    SqlTimeoutGuard guard(config.timeoutMs);
    auto conn = pool->AcquireRef(true, acquireMs);
    if (conn != nullptr) {
        guard.SetConnection(conn);
    }
    auto resultSet = std::make_shared<SqliteSharedResultSet>(
        start, conn, sql, bindArgs, path_);
    return resultSet;
#else
    (void)sql;
    (void)bindArgs;
    (void)config;
    return nullptr;
#endif
}

std::shared_ptr<ResultSet> RdbStoreImpl::QueryByStep(
    const std::string &sql, const Values &args, const QueryOptions &options, const QueryConfig &config)
{
    auto start = std::chrono::steady_clock::now();
    auto pool = GetPool();
    if (pool == nullptr) {
        LOG_ERROR("Database already closed.");
        return nullptr;
    }
    auto acquireMs = config.timeoutMs > 0
                          ? std::chrono::milliseconds(std::max(config.timeoutMs, MIN_TIMEOUT_MS))
                          : ConnectionPool::INVALID_TIME;
    SqlTimeoutGuard guard(config.timeoutMs);
    auto conn = pool->AcquireRef(true, acquireMs);
    if (conn != nullptr) {
        guard.SetConnection(conn);
    }
    return std::make_shared<StepResultSet>(start, conn, sql, args, options, false);
}

int RdbStoreImpl::Count(int64_t &outValue, const AbsRdbPredicates &predicates)
{
    if (config_.GetDBType() == DB_VECTOR) {
        return E_NOT_SUPPORT;
    }
    std::string sql = SqliteSqlBuilder::BuildCountString(predicates);
    return ExecuteAndGetLong(outValue, sql, predicates.GetBindArgs());
}

void WriteToCompareFile(const std::string &dbPath, const std::string &bundleName, const std::string &sql)
{
    auto poolTask = TaskExecutor::GetInstance().GetExecutor();
    if (poolTask != nullptr) {
        poolTask->Execute([dbPath, bundleName, sql]() {
            std::string comparePath = dbPath + "-compare";
            if (SqliteUtils::CleanFileContent(comparePath)) {
                Reportor::ReportFault(
                    RdbFaultEvent(RdbFaultType::FT_CURD, E_DFX_IS_NOT_EXIST, bundleName, "compare file is deleted"));
            }
            SqliteUtils::WriteSqlToFile(comparePath, sql);
        });
    }
}

int32_t RdbStoreImpl::HandleSchemaDDL(std::shared_ptr<Statement> &&statement, const std::string &sql)
{
    statement->Reset();
    Suspender suspender(Suspender::SQL_STATISTIC);
    statement->Prepare("PRAGMA schema_version");
    auto [err, version] = statement->ExecuteForValue();
    statement = nullptr;
    if (vSchema_ < static_cast<int64_t>(version)) {
        LOG_INFO("db:%{public}s exe DDL schema<%{public}" PRIi64 "->%{public}" PRIi64 ">",
            SqliteUtils::Anonymous(name_).c_str(), vSchema_, static_cast<int64_t>(version));
        vSchema_ = version;
        if (!isMemoryRdb_) {
            std::string dbPath = config_.GetPath();
            std::string bundleName = config_.GetBundleName();
            WriteToCompareFile(dbPath, bundleName, sql);
        }
        statement = nullptr;
        if (config_.GetEnableSemanticIndex() && !isKnowledgeSchemaReady_) {
            SetKnowledgeSchema();
        }
        auto pool = GetPool();
        if (pool == nullptr) {
            return E_ALREADY_CLOSED;
        }
        return pool->RestartConns();
    }
    return E_OK;
}

RdbErr RdbStoreImpl::ExecuteSqlWithDetail(const std::string &sql, const Values &args)
{
    if (config_.GetDBType() == DB_VECTOR || isReadOnly_) {
        return RdbErr{ E_NOT_SUPPORT };
    }
    RdbErr err = CheckAttach(sql);
    if (err.code != E_OK) {
        return err;
    }
    auto [beginErr, statement] = BeginExecuteSql(sql);
    if (statement == nullptr) {
        return beginErr;
    }
    int errCode = statement->Execute(args);
    if (errCode != E_OK) {
        LOG_ERROR("failed, error:0x%{public}x app self can check the SQL:%{public}s", errCode,
            SqliteUtils::SqlAnonymous(sql).c_str());
        TryDump(errCode, "EXECUTE");
        err.code = errCode;
        err.msg = statement->GetLastErrorMsg();
        return err;
    }
    int sqlType = SqliteUtils::GetSqlStatementType(sql);
    if (sqlType == SqliteUtils::STATEMENT_PRAGMA) {
        auditLogger_.OnPragma(config_.GetPath(), sql, errCode, "");
    }
    if (sqlType == SqliteUtils::STATEMENT_DDL) {
        // Audit: DROP TABLE / TRUNCATE TABLE always logged, table whitelist checked by logger.
        // Parse table name from SQL for whitelist matching.
        auditLogger_.OnSqlAudit(config_.GetPath(), "", sql, 0);
        HandleSchemaDDL(std::move(statement), sql);
    }
    statement = nullptr;
    return err;
}

std::pair<RdbErr, ValueObject> RdbStoreImpl::ExecuteWithDetail(
    const std::string &sql, const Values &args, int64_t trxId, const ExecuteConfig &config)
{
    ValueObject object;
    if (isReadOnly_) {
        return { RdbErr{ E_NOT_SUPPORT }, object };
    }

    int sqlType = SqliteUtils::GetSqlStatementType(sql, config_.GetDBType());
    if (!SqliteUtils::IsSupportSqlForExecute(sqlType)) {
        LOG_ERROR("Not support the sqlType: %{public}d, app self can check the SQL:%{public}s", sqlType,
            SqliteUtils::SqlAnonymous(sql).c_str());
        return { RdbErr{ E_NOT_SUPPORT_THE_SQL }, object };
    }

    if (config_.IsVector() && trxId > 0) {
        return { ExecuteByTrxId(sql, trxId, false, args), ValueObject() };
    }

    SqlTimeoutGuard guard(config.timeoutMs);
    auto [err, statement] = GetStatement(sql, false, guard, config.timeoutMs);
    if (err.code != E_OK || statement == nullptr) {
        if (err.code == E_OK) {
            err.code = E_ERROR;
        }
        return { err, object };
    }

    err.code = statement->Execute(args);
    if (err.code != E_OK) {
        err.msg = statement->GetLastErrorMsg();
    }
    TryDump(err.code, "EXECUTE");
    if (config_.IsVector()) {
        return { err, object };
    }

    auto [code, value] = HandleDifferentSqlTypes(std::move(statement), sql, err.code, sqlType);
    err.code = code;
    return { err, value };
}

std::pair<int32_t, ValueObject> RdbStoreImpl::HandleDifferentSqlTypes(
    std::shared_ptr<Statement> &&statement, const std::string &sql, int32_t code, int sqlType)
{
    if (code != E_OK) {
        LOG_ERROR("failed, error:0x%{public}x app self can check the SQL:%{public}s", code,
            SqliteUtils::SqlAnonymous(sql).c_str());
        return { code, ValueObject() };
    }
    if (sqlType == SqliteUtils::STATEMENT_INSERT) {
        int64_t outValue = statement->Changes() > 0 ? statement->LastInsertRowId() : -1;
        return { code, ValueObject(outValue) };
    }

    if (sqlType == SqliteUtils::STATEMENT_UPDATE) {
        int outValue = statement->Changes();
        return { code, ValueObject(outValue) };
    }

    if (sqlType == SqliteUtils::STATEMENT_PRAGMA) {
        auditLogger_.OnPragma(config_.GetPath(), sql, code, "");
        if (statement->GetColumnCount() == 1) {
            return statement->GetColumn(0);
        }

        if (statement->GetColumnCount() > 1) {
            LOG_ERROR("Not support the sql:app self can check the SQL, column count more than 1");
            return { E_NOT_SUPPORT_THE_SQL, ValueObject() };
        }
    }

    if (sqlType == SqliteUtils::STATEMENT_DDL) {
        auditLogger_.OnSqlAudit(config_.GetPath(), "", sql, 0);
        HandleSchemaDDL(std::move(statement), sql);
    }
    return { code, ValueObject() };
}

std::pair<int32_t, Results> RdbStoreImpl::ExecuteExt(const std::string &sql, const Values &args)
{
    if (isReadOnly_ || config_.IsVector()) {
        return { E_NOT_SUPPORT, -1 };
    }

    int sqlType = SqliteUtils::GetSqlStatementType(sql);
    if (!SqliteUtils::IsSupportSqlForExecute(sqlType)) {
        LOG_ERROR("Not support the sqlType: %{public}d, app self can check the SQL", sqlType);
        return { E_NOT_SUPPORT_THE_SQL, -1 };
    }
    auto [err, statement] = GetStatement(sql, false);
    if (err.code != E_OK) {
        return { err.code, -1 };
    }
    std::vector<ValuesBucket> rows;
    int32_t errCode = E_OK;
    std::tie(errCode, rows) = statement->ExecuteForRows(args, ReturningConfig::DEFAULT_RETURNING_COUNT);
    TryDump(errCode, "ExecuteExt");
    Results result;
    std::tie(errCode, result) = GenerateResult(errCode, statement, std::move(rows),
        sqlType == SqliteUtils::STATEMENT_INSERT || sqlType == SqliteUtils::STATEMENT_UPDATE);
    if (errCode != E_OK) {
        err.code = errCode;
        LOG_ERROR("failed, error:0x%{public}x app self can check the SQL:%{public}s", errCode,
            SqliteUtils::SqlAnonymous(sql).c_str());
        return { err.code, result };
    }
    if (sqlType == SqliteUtils::STATEMENT_PRAGMA) {
        auditLogger_.OnPragma(config_.GetPath(), sql, errCode, "");
    }
    if (sqlType == SqliteUtils::STATEMENT_DDL) {
        auditLogger_.OnSqlAudit(config_.GetPath(), "", sql, 0);
        HandleSchemaDDL(std::move(statement), sql);
    }
    return { err.code, result };
}

int RdbStoreImpl::ExecuteAndGetLong(int64_t &outValue, const std::string &sql, const Values &args)
{
    if (config_.GetDBType() == DB_VECTOR) {
        return E_NOT_SUPPORT;
    }
    auto [err, statement] = BeginExecuteSql(sql);
    if (statement == nullptr) {
        return err.code;
    }
    auto [ret, object] = statement->ExecuteForValue(args);
    if (ret != E_OK) {
        LOG_ERROR("failed, app self can check the SQL,  ERROR is %{public}d.", ret);
        err.code = ret;
        err.msg = statement->GetLastErrorMsg();
    }
    outValue = object;
    return ret;
}

int RdbStoreImpl::ExecuteAndGetString(std::string &outValue, const std::string &sql, const Values &args)
{
    if (config_.GetDBType() == DB_VECTOR) {
        return E_NOT_SUPPORT;
    }
    auto [err, statement] = BeginExecuteSql(sql);
    if (statement == nullptr) {
        return err.code;
    }
    auto [errCode, object] = statement->ExecuteForValue(args);
    if (errCode != E_OK) {
        LOG_ERROR("failed, app self can check the SQL,  ERROR is %{public}d.", errCode);
    }
    outValue = static_cast<std::string>(object);
    return errCode;
}

int RdbStoreImpl::ExecuteForLastInsertedRowId(int64_t &outValue, const std::string &sql, const Values &args)
{
    if (isReadOnly_ || (config_.GetDBType() == DB_VECTOR)) {
        return E_NOT_SUPPORT;
    }
    auto begin = std::chrono::steady_clock::now();
    auto [err, statement] = GetStatement(sql, false);
    if (statement == nullptr) {
        return err.code;
    }
    auto beginExec = std::chrono::steady_clock::now();
    err.code = statement->Execute(args);
    if (err.code != E_OK) {
        err.msg = statement->GetLastErrorMsg();
        TryDump(err.code, "INSERT");
        return err.code;
    }
    auto beginResult = std::chrono::steady_clock::now();
    outValue = statement->Changes() > 0 ? statement->LastInsertRowId() : -1;
    auto allEnd = std::chrono::steady_clock::now();
    int64_t totalCostTime = std::chrono::duration_cast<std::chrono::milliseconds>(allEnd - begin).count();
    if (totalCostTime >= TIME_OUT) {
        int64_t prepareCost = std::chrono::duration_cast<std::chrono::milliseconds>(beginExec - begin).count();
        int64_t execCost = std::chrono::duration_cast<std::chrono::milliseconds>(beginResult - beginExec).count();
        int64_t resultCost = std::chrono::duration_cast<std::chrono::milliseconds>(allEnd - beginResult).count();
        LOG_WARN("total[%{public}" PRId64 "] stmt[%{public}" PRId64 "] exec[%{public}" PRId64
                 "] result[%{public}" PRId64 "] "
                 "sql[%{public}s]",
            totalCostTime, prepareCost, execCost, resultCost, SqliteUtils::SqlAnonymous(sql).c_str());
    }
    return E_OK;
}

std::pair<RdbErr, int64_t> RdbStoreImpl::ExecuteForLastInsertedRowIdWithTimeout(
    const std::string &sql, const Values &args, int64_t timeoutMs)
{
    if (isReadOnly_ || (config_.GetDBType() == DB_VECTOR)) {
        return { RdbErr{ E_NOT_SUPPORT }, -1 };
    }
    SqlTimeoutGuard guard(timeoutMs);
    auto [err, statement] = GetStatement(sql, false, guard, timeoutMs);
    if (statement == nullptr) {
        return { err, -1 };
    }
    err.code = statement->Execute(args);
    if (err.code != E_OK) {
        err.msg = statement->GetLastErrorMsg();
        TryDump(err.code, "INSERT");
        return { err, -1 };
    }
    return { RdbErr{ E_OK }, statement->Changes() > 0 ? statement->LastInsertRowId() : -1 };
}

std::pair<RdbErr, Results> RdbStoreImpl::ExecuteForRow(
    const std::string &sql, const Values &args, const ReturningConfig &config,
    const std::string &returningSql, int64_t timeoutMs)
{
    if (isReadOnly_ || (config_.GetDBType() == DB_VECTOR)) {
        return { RdbErr{ E_NOT_SUPPORT }, -1 };
    }
    if (!RdbSqlUtils::IsValidReturningMaxCount(config.maxReturningCount)) {
        return { RdbErr{ E_INVALID_ARGS, "Invalid args: returning max count is invalid" }, -1 };
    }
    SqlTimeoutGuard guard(timeoutMs);
    auto [err, statement] = GetStatement(sql, false, guard, timeoutMs, returningSql);
    if (statement == nullptr) {
        return { err, -1 };
    }
    std::vector<ValuesBucket> values;
    std::tie(err.code, values) = statement->ExecuteForRows(args, config.maxReturningCount);
    if (err.code != E_OK) {
        err.msg = statement->GetLastErrorMsg();
    }
    TryDump(err.code, "UPG DEL");
    Results result;
    std::tie(err.code, result) = GenerateResult(err.code, statement, std::move(values), true, config.defaultRowIndex);
    return { err, result };
}

int RdbStoreImpl::ExecuteForChangedRowCount(int64_t &outValue, const std::string &sql, const Values &args)
{
    auto [err, result] = ExecuteForRow(sql, args);
    outValue = result.changed;
    return err.code;
}

int RdbStoreImpl::GetDataBasePath(const std::string &databasePath, std::string &backupFilePath)
{
    if (databasePath.empty()) {
        return E_INVALID_FILE_PATH;
    }

    if (ISFILE(databasePath)) {
        backupFilePath = StringUtils::ExtractFilePath(path_) + databasePath;
    } else {
        // 2 represents two characters starting from the len - 2 position
        if (!PathToRealPath(StringUtils::ExtractFilePath(databasePath), backupFilePath) || databasePath.back() == '/' ||
            databasePath.substr(databasePath.length() - 2, 2) == "\\") {
            LOG_ERROR("Invalid databasePath.");
            return E_INVALID_FILE_PATH;
        }
        backupFilePath = databasePath;
    }

    if (backupFilePath == path_) {
        LOG_ERROR("The backupPath and path should not be same.");
        return E_INVALID_FILE_PATH;
    }

    LOG_INFO("databasePath is %{public}s.", SqliteUtils::Anonymous(backupFilePath).c_str());
    return E_OK;
}

std::string RdbStoreImpl::GetSlaveName(const std::string &path)
{
    return SqliteUtils::GetSlavePath(path);
}

/**
 * Backup a database from a specified encrypted or unencrypted database file.
 * Support skipping verification.
 */
RdbErr RdbStoreImpl::BackupWithDetail(
    const std::string &databasePath, const std::vector<uint8_t> &encryptKey, bool verifyDb)
{
    LOG_INFO("Backup db: %{public}s, verify: %{public}d.", SqliteUtils::Anonymous(config_.GetName()).c_str(), verifyDb);
    if (isReadOnly_ || isMemoryRdb_) {
        return RdbErr{ E_NOT_SUPPORT };
    }
    std::string backupFilePath;
    if (TryGetMasterSlaveBackupPath(databasePath, backupFilePath)) {
        return RdbErr{ InnerBackup(backupFilePath, encryptKey, verifyDb) };
    }

    int ret = GetDataBasePath(databasePath, backupFilePath);
    if (ret != E_OK) {
        return RdbErr{ ret };
    }
    RdbSecurityManager::KeyFiles keyFiles(path_ + BACKUP_RESTORE);
    keyFiles.Lock();
    std::string tempPath;
    RdbErr err = PrepareBackupFile(backupFilePath, tempPath);
    if (err.code == E_OK) {
        err.code = InnerBackup(backupFilePath, encryptKey);
        FinalizeBackupFile(backupFilePath, tempPath, err.code);
    }
    keyFiles.Unlock();
    return err;
}

RdbErr RdbStoreImpl::PrepareBackupFile(const std::string &backupFilePath, std::string &tempPath)
{
    auto walFile = backupFilePath + "-wal";
    if (access(walFile.c_str(), F_OK) == E_OK) {
        if (!SqliteUtils::DeleteDirtyFiles(backupFilePath)) {
            return { E_ERROR, "Failed to delete dirty backup files" };
        }
    }
    tempPath = backupFilePath + ".tmp";
    if (access(tempPath.c_str(), F_OK) == E_OK) {
        SqliteUtils::DeleteFile(backupFilePath);
    } else {
        if (access(backupFilePath.c_str(), F_OK) == E_OK && !SqliteUtils::RenameFile(backupFilePath, tempPath)) {
            LOG_ERROR("rename backup file failed, path:%{public}s, errno:%{public}d",
                SqliteUtils::Anonymous(backupFilePath).c_str(), errno);
            return { E_ERROR, "Failed to rename backup file" };
        }
    }
    return RdbErr{ E_OK };
}

void RdbStoreImpl::FinalizeBackupFile(const std::string &backupFilePath, const std::string &tempPath, int ret)
{
    auto walFile = backupFilePath + "-wal";
    if (ret != E_OK || access(walFile.c_str(), F_OK) == E_OK) {
        if (ret == E_DB_NOT_EXIST) {
            Reportor::ReportFault(
                RdbFaultEvent(RdbFaultType::FT_EX_FILE, ret, config_.GetBundleName(), "BackupFailed"));
        }
        if (SqliteUtils::DeleteDirtyFiles(backupFilePath)) {
            SqliteUtils::RenameFile(tempPath, backupFilePath);
        }
    } else {
        SqliteUtils::DeleteFile(tempPath);
    }
}

std::vector<ValueObject> RdbStoreImpl::CreateBackupBindArgs(
    const std::string &databasePath, const std::vector<uint8_t> &destEncryptKey)
{
    std::vector<ValueObject> bindArgs;
    bindArgs.emplace_back(databasePath);
    if (!destEncryptKey.empty() && !config_.IsEncrypt()) {
        bindArgs.emplace_back(destEncryptKey);
    } else if (config_.IsEncrypt()) {
        std::vector<uint8_t> key = config_.GetEncryptKey();
        bindArgs.emplace_back(key);
        key.assign(key.size(), 0);
    } else {
        bindArgs.emplace_back("");
    }
    return bindArgs;
}

/**
 * Backup a database from a specified encrypted or unencrypted database file.
 */
int RdbStoreImpl::InnerBackup(
    const std::string &databasePath, const std::vector<uint8_t> &destEncryptKey, bool verifyDb)
{
    if (isReadOnly_) {
        return E_NOT_SUPPORT;
    }

    if (config_.GetDBType() == DB_VECTOR) {
        auto [err, conn] = GetConn(false);
        return err.code != E_OK ? err.code : conn->Backup(databasePath, destEncryptKey, false, slaveStatus_);
    }

    if (config_.GetHaMode() != HAMode::SINGLE && SqliteUtils::IsSlaveDbName(databasePath)) {
        return BackupSlaveDb(databasePath, verifyDb);
    }
    Suspender suspender(Suspender::SQL_LOG);
    auto config = config_;
    config.SetHaMode(HAMode::SINGLE);
    config.SetCreateNecessary(false);
    auto [result, conn] = CreateWritableConn(config, GetPool());
    if (result != E_OK) {
        return result;
    }

    if (config_.IsEncrypt()) {
        auto rdbErr = SetDefaultEncryptAlgo(conn, config_);
        if (rdbErr.code != E_OK) {
            return rdbErr.code;
        }
    }

    std::vector<ValueObject> bindArgs = CreateBackupBindArgs(databasePath, destEncryptKey);
    auto statement = GetStatement(GlobalExpr::ATTACH_BACKUP_SQL, conn).second;
    int errCode = statement->Execute(bindArgs);
    if (errCode != E_OK) {
        return errCode;
    }
    errCode = statement->Prepare(GlobalExpr::PRAGMA_BACKUP_JOUR_MODE_WAL);
    errCode = statement->Execute();
    if (errCode != E_OK) {
        return errCode;
    }
    errCode = statement->Prepare(GlobalExpr::EXPORT_SQL);
    int ret = statement->Execute();
    errCode = statement->Prepare(GlobalExpr::DETACH_BACKUP_SQL);
    int res = statement->Execute();
    return (res == E_OK) ? ret : res;
}

int RdbStoreImpl::BackupSlaveDb(const std::string &databasePath, bool verifyDb)
{
    auto [err, conn] = GetConn(false);
    if (err.code != E_OK) {
        return err.code;
    }
    int errCode = E_OK;
    TransAcquireGuard guard; // empty no-op guard unless MANUAL_TRIGGER fills it below
    if (config_.GetHaMode() == HAMode::MANUAL_TRIGGER) {
        std::tie (errCode, guard) = TransAcquireGuard::FromPool(GetPool());
        if (errCode != E_OK) {
            LOG_ERROR("BackupSlaveDb AcquireAndDisableTrans failed, errCode:%{public}d, "
                "path:%{public}s", errCode, SqliteUtils::Anonymous(config_.GetPath()).c_str());
            Reportor::ReportFault(
                RdbFaultEvent(RdbFaultType::FT_BACKUP, errCode, config_.GetBundleName(), "BackupSlaveTransBusy"));
            return errCode; // E_DATABASE_BUSY; container already auto-re-enabled
        }
    }
    errCode = conn->Backup(databasePath, {}, false, slaveStatus_, verifyDb);
    // force-destroy all trans conns after a successful backup; otherwise return them to the pool
    guard.releaseNow = (errCode == E_OK);
    if (SqliteUtils::HasAccessAcl(config_.GetPath(), SERVICE_GID)) {
        SetFileGid(config_, SERVICE_GID);
    }
    if (errCode == E_OK && config_.IsDumpStackOnFileDeletionEnabled()) {
        // MANUAL_TRIGGER: the slave db/wal/shm are created here, long after AfterOpen ran
        // (the slave did not exist at open time, so the service-side lazy slave tagging was
        // skipped). Notify the service to re-tag idempotently now that the files exist
        // (AC-2.5/BR-6). A null service or an Enable failure degrades silently (BR-5) and is
        // healed at the next AfterOpen/Enable window.
        auto [err, service] = RdbMgr::GetInstance().GetRdbService(syncerParam_);
        if (service != nullptr) {
            service->Enable(syncerParam_);
        }
    }
    return errCode;
}

std::pair<RdbErr, RdbStoreImpl::Stmt> RdbStoreImpl::BeginExecuteSql(const std::string &sql)
{
    int type = SqliteUtils::GetSqlStatementType(sql);
    if (SqliteUtils::IsSpecial(type)) {
        return { RdbErr{ E_NOT_SUPPORT }, nullptr };
    }

    bool assumeReadOnly = SqliteUtils::IsSqlReadOnly(type);
    auto pool = GetPool();
    if (pool == nullptr) {
        return { RdbErr{ E_ALREADY_CLOSED }, nullptr };
    }
    auto conn = pool->AcquireConnection(assumeReadOnly);
    if (conn == nullptr) {
        return { RdbErr{ E_DATABASE_BUSY }, nullptr };
    }

    auto [err, statement] = GetStatement(sql, conn);
    if (statement == nullptr) {
        err.msg = conn->GetLastErrorMsg();
        return { err, nullptr };
    }

    if (statement->ReadOnly() && conn->IsWriter()) {
        statement = nullptr;
        conn = nullptr;
        return GetStatement(sql, true);
    }

    return { err, statement };
}

bool RdbStoreImpl::IsHoldingConnection()
{
    return GetPool() != nullptr;
}

RdbErr RdbStoreImpl::SetDefaultEncryptSql(
    const std::shared_ptr<Statement> &statement, std::string sql, const RdbStoreConfig &config)
{
    auto errCode = statement->Prepare(sql);
    if (errCode != E_OK) {
        LOG_ERROR("Prepare failed: %{public}s, %{public}d, %{public}d, %{public}d, %{public}d, %{public}u",
            SqliteUtils::Anonymous(config.GetName()).c_str(), config.GetCryptoParam().iterNum,
            config.GetCryptoParam().encryptAlgo, config.GetCryptoParam().hmacAlgo, config.GetCryptoParam().kdfAlgo,
            config.GetCryptoParam().cryptoPageSize);
        return { errCode, statement->GetLastErrorMsg() };
    }
    errCode = statement->Execute();
    if (errCode != E_OK) {
        LOG_ERROR("Execute failed: %{public}s, %{public}d, %{public}d, %{public}d, %{public}d, %{public}u",
            SqliteUtils::Anonymous(config.GetName()).c_str(), config.GetCryptoParam().iterNum,
            config.GetCryptoParam().encryptAlgo, config.GetCryptoParam().hmacAlgo, config.GetCryptoParam().kdfAlgo,
            config.GetCryptoParam().cryptoPageSize);
        return { errCode, statement->GetLastErrorMsg() };
    }
    return RdbErr{ E_OK };
}

RdbErr RdbStoreImpl::SetDefaultEncryptAlgo(const ConnectionPool::SharedConn &conn, const RdbStoreConfig &config)
{
    if (conn == nullptr) {
        return RdbErr{ E_DATABASE_BUSY };
    }

    if (!config.GetCryptoParam().IsValid()) {
        LOG_ERROR("Invalid crypto param, name:%{public}s", SqliteUtils::Anonymous(config.GetName()).c_str());
        return { E_INVALID_ARGS, "Invalid args: crypto param is invalid" };
    }

    std::string sql = std::string(GlobalExpr::CIPHER_DEFAULT_ATTACH_CIPHER_PREFIX) +
                      SqliteUtils::EncryptAlgoDescription(config.GetEncryptAlgo()) +
                      std::string(GlobalExpr::ALGO_SUFFIX);
    Suspender suspender(Suspender::SQL_LOG);
    auto [err, statement] = GetStatement(sql, conn);
    if (err.code != E_OK) {
        return err;
    }
    auto rdbErr = SetDefaultEncryptSql(statement, sql, config);
    if (rdbErr.code != E_OK) {
        return rdbErr;
    }

    if (config.GetIter() > 0) {
        sql = std::string(GlobalExpr::CIPHER_DEFAULT_ATTACH_KDF_ITER_PREFIX) + std::to_string(config.GetIter());
        rdbErr = SetDefaultEncryptSql(statement, sql, config);
        if (rdbErr.code != E_OK) {
            return rdbErr;
        }
    }

    sql = std::string(GlobalExpr::CIPHER_DEFAULT_ATTACH_HMAC_ALGO_PREFIX) +
          SqliteUtils::HmacAlgoDescription(config.GetCryptoParam().hmacAlgo) + std::string(GlobalExpr::ALGO_SUFFIX);
    rdbErr = SetDefaultEncryptSql(statement, sql, config);
    if (rdbErr.code != E_OK) {
        return rdbErr;
    }

    sql = std::string(GlobalExpr::CIPHER_DEFAULT_ATTACH_KDF_ALGO_PREFIX) +
          SqliteUtils::KdfAlgoDescription(config.GetCryptoParam().kdfAlgo) + std::string(GlobalExpr::ALGO_SUFFIX);
    rdbErr = SetDefaultEncryptSql(statement, sql, config);
    if (rdbErr.code != E_OK) {
        return rdbErr;
    }

    sql = std::string(GlobalExpr::CIPHER_DEFAULT_ATTACH_PAGE_SIZE_PREFIX) +
          std::to_string(config.GetCryptoParam().cryptoPageSize);
    return SetDefaultEncryptSql(statement, sql, config);
}

RdbErr RdbStoreImpl::AttachInner(const RdbStoreConfig &config, const std::string &attachName,
    const std::string &dbPath, const std::vector<uint8_t> &key, int32_t waitTime)
{
    auto pool = GetPool();
    if (pool == nullptr) {
        return RdbErr{ E_ALREADY_CLOSED };
    }
    Suspender suspender(Suspender::SQL_LOG);
    auto [conn, readers] = pool->AcquireAll(std::chrono::seconds(waitTime));
    if (conn == nullptr) {
        return RdbErr{ E_DATABASE_BUSY };
    }

    if (!isMemoryRdb_ && conn->GetJournalMode() == static_cast<int32_t>(JournalMode::MODE_WAL)) {
        HmfsTagUtil::ClearDbFileTags(path_);
        // close first to prevent the connection from being put back.
        pool->CloseAllConnections();
        conn = nullptr;
        readers.clear();
        auto [err, newConn] = pool->DisableWal();
        if (err != E_OK) {
            return RdbErr{ err };
        }
        conn = newConn;
    }
    std::vector<ValueObject> bindArgs;
    bindArgs.emplace_back(ValueObject(dbPath));
    bindArgs.emplace_back(ValueObject(attachName));
    if (!key.empty()) {
        auto rdbErr = SetDefaultEncryptAlgo(conn, config);
        if (rdbErr.code != E_OK) {
            return rdbErr;
        }
        bindArgs.emplace_back(ValueObject(key));
        return ExecuteAttachStatement(GlobalExpr::ATTACH_WITH_KEY_SQL, conn, bindArgs, true);
    }
    return ExecuteAttachStatement(GlobalExpr::ATTACH_SQL, conn, bindArgs, false);
}

RdbErr RdbStoreImpl::ExecuteAttachStatement(const std::string &sql, const std::shared_ptr<Connection> &conn,
    const std::vector<ValueObject> &bindArgs, bool forceErrorOnPrepare)
{
    auto [err, statement] = GetStatement(sql, conn);
    if (statement == nullptr || err.code != E_OK) {
        LOG_ERROR("Attach get statement failed, code is %{public}d", err.code);
        if (forceErrorOnPrepare) {
            err.code = E_ERROR;
            err.msg = conn->GetLastErrorMsg();
        }
        return err;
    }
    err.code = statement->Execute(bindArgs);
    if (err.code != E_OK) {
        err.msg = statement->GetLastErrorMsg();
    }
    return err;
}

/**
 * Attaches a database.
 */
std::pair<RdbErr, int32_t> RdbStoreImpl::AttachWithDetail(
    const RdbStoreConfig &config, const std::string &attachName, int32_t waitTime)
{
    if (isReadOnly_ || (config_.GetDBType() == DB_VECTOR) || config_.GetHaMode() != HAMode::SINGLE ||
        (config.IsMemoryRdb() && config.IsEncrypt())) {
        return { RdbErr{ E_NOT_SUPPORT }, 0 };
    }
    std::string dbPath;
    int err = SqliteGlobalConfig::GetDbPath(config, dbPath);
    if (err != E_OK || (access(dbPath.c_str(), F_OK) != E_OK && !config.IsMemoryRdb())) {
        return { RdbErr{ E_INVALID_FILE_PATH }, 0 };
    }

    // encrypted databases are not supported to attach a non encrypted database.
    if (!config.IsEncrypt() && config_.IsEncrypt()) {
        return { RdbErr{ E_NOT_SUPPORT }, 0 };
    }

    if (attachedInfo_.Contains(attachName)) {
        return { RdbErr{ E_ATTACHED_DATABASE_EXIST }, 0 };
    }

    std::vector<uint8_t> key;
    config.Initialize();
    if (config.IsEncrypt()) {
        key = config.GetEncryptKey();
    }
    RdbErr rdbErr = AttachInner(config, attachName, dbPath, key, waitTime);
    key.assign(key.size(), 0);
    if (rdbErr.code == E_SQLITE_ERROR) {
        // only when attachName is already in use, SQLITE-ERROR will be reported here.
        return { RdbErr{ E_ATTACHED_DATABASE_EXIST }, 0 };
    } else if (rdbErr.code != E_OK) {
        LOG_ERROR("failed, errCode[%{public}d] fileName[%{public}s] attachName[%{public}s] attach fileName"
                  "[%{public}s]",
            rdbErr.code, SqliteUtils::Anonymous(config_.GetName()).c_str(),
            SqliteUtils::Anonymous(attachName).c_str(), SqliteUtils::Anonymous(config.GetName()).c_str());
        return { rdbErr, 0 };
    }
    if (!attachedInfo_.Insert(attachName, dbPath)) {
        return { RdbErr{ E_ATTACHED_DATABASE_EXIST }, 0 };
    }
    return { RdbErr{ E_OK }, attachedInfo_.Size() };
}

std::pair<RdbErr, int32_t> RdbStoreImpl::DetachWithDetail(const std::string &attachName, int32_t waitTime)
{
    if (isReadOnly_ || (config_.GetDBType() == DB_VECTOR)) {
        return { RdbErr{ E_NOT_SUPPORT }, 0 };
    }
    if (!attachedInfo_.Contains(attachName)) {
        return { RdbErr{ E_OK }, attachedInfo_.Size() };
    }
    Suspender suspender(Suspender::SQL_LOG);
    auto pool = GetPool();
    if (pool == nullptr) {
        return { RdbErr{ E_ALREADY_CLOSED }, 0 };
    }
    auto [connection, readers] = pool->AcquireAll(std::chrono::seconds(waitTime));
    if (connection == nullptr) {
        return { RdbErr{ E_DATABASE_BUSY }, 0 };
    }
    std::vector<ValueObject> bindArgs;
    bindArgs.push_back(ValueObject(attachName));
    auto [err, statement] = GetStatement(GlobalExpr::DETACH_SQL, connection);
    if (statement == nullptr || err.code != E_OK) {
        LOG_ERROR("Detach get statement failed, errCode %{public}d", err.code);
        err.msg = connection->GetLastErrorMsg();
        return { err, 0 };
    }
    int errCode = statement->Execute(bindArgs);
    if (errCode != E_OK) {
        LOG_ERROR("failed, errCode[%{public}d] fileName[%{public}s] attachName[%{public}s] attach", errCode,
            SqliteUtils::Anonymous(config_.GetName()).c_str(), SqliteUtils::Anonymous(attachName).c_str());
        return { RdbErr{ errCode, statement->GetLastErrorMsg() }, 0 };
    }
    attachedInfo_.Erase(attachName);
    if (!attachedInfo_.Empty()) {
        return { RdbErr{ E_OK }, attachedInfo_.Size() };
    }
    statement = nullptr;
    if (!isMemoryRdb_) {
        // close first to prevent the connection from being put back.
        pool->CloseAllConnections();
        connection = nullptr;
        readers.clear();
        errCode = pool->EnableWal();
        if (errCode == E_OK && config_.IsDumpStackOnFileDeletionEnabled()) {
            // AC-2.5: wal/shm files are re-created in WAL mode; notify the service to
            // re-tag db/wal/shm (idempotent, BR-6). Failures degrade silently (BR-5).
            auto [err, service] = RdbMgr::GetInstance().GetRdbService(syncerParam_);
            if (service != nullptr) {
                service->Enable(syncerParam_);
            }
        }
    }
    return { RdbErr{ errCode }, 0 };
}

/**
 * Obtains the database version.
 */
RdbErr RdbStoreImpl::GetVersionWithDetail(int &version)
{
    Suspender suspender(Suspender::SQL_LOG);
    auto [err, statement] = GetStatement(GlobalExpr::PRAGMA_VERSION, isReadOnly_);
    if (statement == nullptr) {
        return err;
    }
    ValueObject value;
    int32_t errCode = E_OK;
    std::tie(errCode, value) = statement->ExecuteForValue();
    if (errCode != E_OK) {
        err.code = errCode;
        err.msg = statement->GetLastErrorMsg();
    }
    auto val = std::get_if<int64_t>(&value.value);
    if (val != nullptr) {
        version = static_cast<int>(*val);
    }
    return err;
}

/**
 * Sets the version of a new database.
 */
RdbErr RdbStoreImpl::SetVersionWithDetail(int version)
{
    if (isReadOnly_) {
        return RdbErr{ E_NOT_SUPPORT };
    }
    Suspender suspender(Suspender::SQL_LOG);
    std::string sql = std::string(GlobalExpr::PRAGMA_VERSION) + " = " + std::to_string(version);
    auto [err, statement] = GetStatement(sql);
    if (statement == nullptr) {
        return err;
    }
    auto execErr = statement->Execute();
    if (execErr != E_OK) {
        err.code = execErr;
        err.msg = statement->GetLastErrorMsg();
    }
    return err;
}
/**
 * Begins a transaction in EXCLUSIVE mode.
 */
RdbErr RdbStoreImpl::BeginTransactionWithDetail()
{
    auto pool = GetPool();
    if (pool == nullptr) {
        return RdbErr{ E_ALREADY_CLOSED };
    }
    if (isReadOnly_ || (config_.GetDBType() == DB_VECTOR)) {
        return RdbErr{ E_NOT_SUPPORT };
    }
    std::lock_guard<std::mutex> lockGuard(pool->GetTransactionStackMutex());
    // size + 1 means the number of transactions in process
    size_t id = pool->GetTransactionStack().size() + 1;
    BaseTransaction transaction(pool->GetTransactionStack().size());
    auto [rdbErr, statement] = GetStatement(transaction.GetTransactionStr());
    if (statement == nullptr) {
        return rdbErr;
    }
    int err = statement->Execute();
    if (err != E_OK) {
        rdbErr.code = err;
        rdbErr.msg = statement->GetLastErrorMsg();
        TryDump(err, "BEGIN");
        LOG_ERROR("[%{public}zu, %{public}s, %{public}d]", id, SqliteUtils::Anonymous(name_).c_str(), err);
        return rdbErr;
    }
    pool->SetInTransaction(true);
    pool->GetTransactionStack().push(transaction);
    // 1 means the number of transactions in process
    if (id > 1) {
        LOG_WARN("[%{public}zu, %{public}s, %{public}d]", id, SqliteUtils::Anonymous(name_).c_str(), err);
    }
    auditLogger_.OnTransaction(config_.GetPath(), "BEGIN", E_OK, id == 1);
    return RdbErr{ E_OK };
}

std::pair<RdbErr, int64_t> RdbStoreImpl::BeginTransWithDetail()
{
    if (!config_.IsVector() || isReadOnly_) {
        return { RdbErr{ E_NOT_SUPPORT }, 0 };
    }
    int64_t tmpTrxId = 0;
    auto pool = GetPool();
    if (pool == nullptr) {
        return { RdbErr{ E_ALREADY_CLOSED }, 0 };
    }
    auto [errCode, connection] = pool->CreateTransConn(false);
    if (connection == nullptr) {
        LOG_ERROR("Get null connection, storeName: %{public}s errCode:0x%{public}x.",
            SqliteUtils::Anonymous(name_).c_str(), errCode);
        return { RdbErr{ errCode }, 0 };
    }

    tmpTrxId = newTrxId_.fetch_add(1);
    trxConnMap_.Insert(tmpTrxId, connection);
    auto rdbErr = ExecuteByTrxId(BEGIN_TRANSACTION_SQL, tmpTrxId);
    if (rdbErr.code != E_OK) {
        trxConnMap_.Erase(tmpTrxId);
    }
    return { rdbErr, tmpTrxId };
}

/**
* Begins a transaction in EXCLUSIVE mode.
*/
RdbErr RdbStoreImpl::RollBackWithDetail()
{
    auto pool = GetPool();
    if (pool == nullptr) {
        return RdbErr{ E_ALREADY_CLOSED };
    }
    if (isReadOnly_ || (config_.GetDBType() == DB_VECTOR)) {
        return RdbErr{ E_NOT_SUPPORT };
    }
    std::lock_guard<std::mutex> lockGuard(pool->GetTransactionStackMutex());
    size_t id = pool->GetTransactionStack().size();

    if (pool->GetTransactionStack().empty()) {
        LOG_ERROR("[%{public}zu, %{public}s]", id, SqliteUtils::Anonymous(name_).c_str());
        return RdbErr{ E_NO_TRANSACTION_IN_SESSION, "No transaction in session for rollback" };
    }
    BaseTransaction transaction = pool->GetTransactionStack().top();
    pool->GetTransactionStack().pop();
    bool outer = pool->GetTransactionStack().empty();
    if (transaction.GetType() != TransType::ROLLBACK_SELF && !pool->GetTransactionStack().empty()) {
        pool->GetTransactionStack().top().SetChildFailure(true);
    }
    auto [err, statement] = GetStatement(transaction.GetRollbackStr());
    if (statement == nullptr) {
        if (err.code == E_DATABASE_BUSY) {
            Reportor::ReportFault(
                RdbFaultEvent(RdbFaultType::FT_CURD, err.code, config_.GetBundleName(), "RollBusy"));
        }
        // size + 1 means the number of transactions in process
        LOG_ERROR("statement err. [%{public}zu, %{public}s]", id + 1, SqliteUtils::Anonymous(name_).c_str());
        auditLogger_.OnTransaction(config_.GetPath(), "ROLLBACK", E_DATABASE_BUSY, outer);
        return { E_DATABASE_BUSY, err.msg };
    }
    err.code = statement->Execute();
    if (err.code != E_OK) {
        err.msg = statement->GetLastErrorMsg();
        if (err.code == E_SQLITE_BUSY || err.code == E_SQLITE_LOCKED) {
            Reportor::ReportFault(RdbFaultEvent(RdbFaultType::FT_CURD, err.code, config_.GetBundleName(), "RollBusy"));
        }
        LOG_ERROR("failed. [%{public}zu, %{public}s, %{public}d]", id, SqliteUtils::Anonymous(name_).c_str(), err.code);
        auditLogger_.OnTransaction(config_.GetPath(), "ROLLBACK", err.code, outer);
        return err;
    }
    if (pool->GetTransactionStack().empty()) {
        pool->SetInTransaction(false);
    }
    // 1 means the number of transactions in process
    if (id > 1) {
        LOG_WARN("[%{public}zu, %{public}s, %{public}d]", id, SqliteUtils::Anonymous(name_).c_str(), err.code);
    }
    auditLogger_.OnTransaction(config_.GetPath(), "ROLLBACK", E_OK, outer);
    return RdbErr{ E_OK };
}

RdbErr RdbStoreImpl::ExecuteByTrxId(
    const std::string &sql, int64_t trxId, bool closeConnAfterExecute, const std::vector<ValueObject> &bindArgs)
{
    if ((!config_.IsVector()) || isReadOnly_) {
        return RdbErr{ E_NOT_SUPPORT };
    }
    if (trxId == 0) {
        return { E_INVALID_ARGS, "Invalid args: transaction id is zero" };
    }

    if (!trxConnMap_.Contains(trxId)) {
        LOG_ERROR("trxId hasn't appeared before %{public}" PRIu64, trxId);
        return { E_INVALID_ARGS, "Invalid args: transaction id not found" };
    }
    auto time = static_cast<uint64_t>(duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count());
    auto result = trxConnMap_.Find(trxId);
    auto connection = result.second;
    if (connection == nullptr) {
        LOG_ERROR("Get null connection, storeName: %{public}s time:%{public}" PRIu64 ".",
            SqliteUtils::Anonymous(name_).c_str(), time);
        return { E_ERROR, "Failed to get connection for execute" };
    }
    auto [err, statement] = GetStatement(sql, connection);
    if (err.code != E_OK) {
        return err;
    }
    int ret = statement->Execute(bindArgs);
    if (ret != E_OK) {
        LOG_ERROR("transaction id: %{public}" PRIu64 ", storeName: %{public}s, errCode: %{public}d" PRIu64, trxId,
            SqliteUtils::Anonymous(name_).c_str(), ret);
        return { ret, statement->GetLastErrorMsg() };
    }
    if (closeConnAfterExecute) {
        trxConnMap_.Erase(trxId);
    }
    return RdbErr{ E_OK };
}

RdbErr RdbStoreImpl::RollBackWithDetail(int64_t trxId)
{
    return ExecuteByTrxId(ROLLBACK_TRANSACTION_SQL, trxId, true);
}

RdbErr RdbStoreImpl::ExecuteCommitStatement(const std::string &sqlStr, size_t id, bool outer)
{
    auto [rdbErr, statement] = GetStatement(sqlStr);
    if (statement == nullptr) {
        if (rdbErr.code == E_DATABASE_BUSY) {
            Reportor::ReportFault(
                RdbFaultEvent(RdbFaultType::FT_CURD, rdbErr.code, config_.GetBundleName(), "ComBusy"));
        }
        LOG_ERROR("statement error. [%{public}zu, %{public}s]", id, SqliteUtils::Anonymous(name_).c_str());
        rdbErr.code = E_DATABASE_BUSY;
        return rdbErr;
    }
    int err = statement->Execute();
    if (err != E_OK) {
        rdbErr.code = err;
        rdbErr.msg = statement->GetLastErrorMsg();
        if (err == E_SQLITE_BUSY || err == E_SQLITE_LOCKED) {
            Reportor::ReportFault(RdbFaultEvent(RdbFaultType::FT_CURD, err, config_.GetBundleName(), "ComBusy"));
        }
        LOG_ERROR("failed. [%{public}zu, %{public}s, %{public}d]", id, SqliteUtils::Anonymous(name_).c_str(), err);
        return rdbErr;
    }
    return RdbErr{ E_OK };
}

/**
* Begins a transaction in EXCLUSIVE mode.
*/
RdbErr RdbStoreImpl::CommitWithDetail()
{
    auto pool = GetPool();
    if (pool == nullptr) {
        return RdbErr{ E_ALREADY_CLOSED };
    }
    if (isReadOnly_ || (config_.GetDBType() == DB_VECTOR)) {
        return RdbErr{ E_NOT_SUPPORT };
    }
    std::lock_guard<std::mutex> lockGuard(pool->GetTransactionStackMutex());
    size_t id = pool->GetTransactionStack().size();

    if (pool->GetTransactionStack().empty()) {
        return RdbErr{ E_OK };
    }
    BaseTransaction transaction = pool->GetTransactionStack().top();
    bool outer = (id == 1);
    std::string sqlStr = transaction.GetCommitStr();
    if (sqlStr.size() <= 1) {
        LOG_WARN("[%{public}zu, %{public}s, %{public}s]", id, SqliteUtils::Anonymous(name_).c_str(),
            SqliteUtils::SqlAnonymous(sqlStr).c_str());
        pool->GetTransactionStack().pop();
        auditLogger_.OnTransaction(config_.GetPath(), "COMMIT", E_OK, outer);
        return RdbErr{ E_OK };
    }
    RdbErr err = ExecuteCommitStatement(sqlStr, id, outer);
    if (err.code != E_OK) {
        auditLogger_.OnTransaction(config_.GetPath(), "COMMIT", err.code, outer);
        return err;
    }
    pool->GetTransactionStack().pop();
    if (pool->GetTransactionStack().empty()) {
        pool->SetInTransaction(false);
    } else {
        LOG_WARN("[%{public}zu, %{public}s, %{public}d]", id, SqliteUtils::Anonymous(name_).c_str(), err.code);
    }
    auditLogger_.OnTransaction(config_.GetPath(), "COMMIT", E_OK, outer);
    return RdbErr{ E_OK };
}

RdbErr RdbStoreImpl::CommitWithDetail(int64_t trxId)
{
    return ExecuteByTrxId(COMMIT_TRANSACTION_SQL, trxId, true);
}

bool RdbStoreImpl::IsInTransaction()
{
    if (isReadOnly_ || (config_.GetDBType() == DB_VECTOR)) {
        return false;
    }
    auto pool = GetPool();
    if (pool == nullptr) {
        return false;
    }
    return pool->IsInTransaction();
}

RdbErr RdbStoreImpl::CheckAttach(const std::string &sql)
{
    size_t index = sql.find_first_not_of(' ');
    if (index == std::string::npos) {
        return RdbErr{ E_OK };
    }

    /* The first 3 characters can determine the type */
    std::string sqlType = sql.substr(index, 3);
    sqlType = SqliteUtils::StrToUpper(sqlType);
    if (sqlType != "ATT") {
        return RdbErr{ E_OK };
    }
    Suspender suspender(Suspender::SQL_LOG);
    auto [err, statement] = GetStatement(GlobalExpr::PRAGMA_JOUR_MODE_EXP);
    if (statement == nullptr) {
        return err;
    }

    int errCode = statement->Execute();
    if (errCode != E_OK) {
        LOG_ERROR("RdbStoreImpl CheckAttach fail to get journal mode : %{public}d", errCode);
        err.code = errCode;
        err.msg = statement->GetLastErrorMsg();
        return err;
    }
    auto [errorCode, valueObject] = statement->GetColumn(0);
    if (errorCode != E_OK) {
        LOG_ERROR("RdbStoreImpl CheckAttach fail to get journal mode : %{public}d", errorCode);
        err.code = errorCode;
        err.msg = statement->GetLastErrorMsg();
        return err;
    }
    auto journal = std::get_if<std::string>(&valueObject.value);
    auto journalMode = SqliteUtils::StrToUpper((journal == nullptr) ? "" : *journal);
    if (journalMode == RdbStoreConfig::DB_DEFAULT_JOURNAL_MODE) {
        LOG_ERROR("RdbStoreImpl attach is not supported in WAL mode");
        return RdbErr{ E_NOT_SUPPORTED_ATTACH_IN_WAL_MODE };
    }
    return RdbErr{ E_OK };
}

bool RdbStoreImpl::IsOpen() const
{
    return isOpen_;
}

std::string RdbStoreImpl::GetPath()
{
    return path_;
}

bool RdbStoreImpl::IsReadOnly() const
{
    return isReadOnly_;
}

bool RdbStoreImpl::IsMemoryRdb() const
{
    return isMemoryRdb_;
}

std::string RdbStoreImpl::GetName()
{
    return name_;
}

void RdbStoreImpl::DoCloudSync()
{
    auto pool = TaskExecutor::GetInstance().GetExecutor();
    if (pool == nullptr) {
        return;
    }
    auto interval =
        std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::milliseconds(INTERVAL));
    pool->Schedule(interval, [param = syncerParam_]() {
        DistributedRdb::RdbService::Option option = { DistributedRdb::TIME_FIRST, 0, true, true, false, false };
        auto memo = AbsRdbPredicates("").GetDistributedPredicates();
        InnerSync(param, option, memo, nullptr);
    });
}

int32_t RdbStoreImpl::InitOwner(int version, RdbOpenCallback &openCallback)
{
    int32_t errCode = SetSecurityLabel(config_);
    if (errCode != E_OK) {
        return errCode;
    }
    (void)ExchangeSlaverToMaster();
    SwitchOver(true);
    errCode = ProcessOpenCallback(version, openCallback);
    SwitchOver(false);
    if (errCode != E_OK) {
        LOG_ERROR("Callback fail, path:%{public}s code:%{public}d", SqliteUtils::Anonymous(path_).c_str(), errCode);
    }
    return errCode;
}

std::pair<RdbErr, int64_t> RdbStoreImpl::ExecuteBatchInsert(const std::shared_ptr<ConnectionPool> &pool,
    const std::shared_ptr<Connection> &conn, const SqliteSqlBuilder::BatchRefSqls &executeSqlArgs,
    const std::string &table)
{
    for (const auto &[sql, bindArgs] : executeSqlArgs) {
        auto [err, statement] = GetStatement(sql, conn);
        if (statement == nullptr) {
            LOG_ERROR("statement is nullptr, errCode:0x%{public}x, args:%{public}zu, table:%{public}s, "
                      "app self can check the SQL",
                err.code, bindArgs.size(), SqliteUtils::Anonymous(table).c_str());
            return { RdbErr{ E_OK }, -1 };
        }
        auto [execErr, execRows] = ExecuteBatchArgs(pool, statement, bindArgs, table);
        if (execRows < 0) {
            return { execErr, -1 };
        }
    }
    return { RdbErr{ E_OK }, 0 };
}

std::pair<RdbErr, int64_t> RdbStoreImpl::ExecuteBatchArgs(const std::shared_ptr<ConnectionPool> &pool,
    const Stmt &statement, const std::vector<std::vector<SqliteSqlBuilder::RefValue>> &bindArgs,
    const std::string &table)
{
    for (const auto &args : bindArgs) {
        auto errCode = statement->Execute(args);
        if (errCode == E_SQLITE_LOCKED || errCode == E_SQLITE_BUSY) {
            pool->Dump(true, "BATCH");
            return { RdbErr{ errCode, statement->GetLastErrorMsg() }, -1 };
        }
        if (errCode != E_OK) {
            LOG_ERROR("failed, errCode:%{public}d,args:%{public}zu,table:%{public}s,app self can check the SQL",
                errCode, bindArgs.size(), SqliteUtils::Anonymous(table).c_str());
            return { RdbErr{ E_OK }, -1 };
        }
    }
    return { RdbErr{ E_OK }, 0 };
}

/**
 * Sets the database locale.
 */
int RdbStoreImpl::ConfigLocale(const std::string &localeStr)
{
    if (!isOpen_) {
        LOG_ERROR("The connection pool has been closed.");
        return E_ALREADY_CLOSED;
    }

    auto pool = GetPool();
    if (pool == nullptr) {
        return E_ALREADY_CLOSED;
    }
    config_.SetCollatorLocales(localeStr);
    return pool->ConfigLocale(localeStr);
}

int32_t RdbStoreImpl::SetTokenizer(Tokenizer tokenizer)
{
    if (tokenizer < NONE_TOKENIZER || tokenizer >= TOKENIZER_END) {
        return E_INVALID_ARGS_NEW;
    }
    if (tokenizer == ICU_TOKENIZER) {
        return E_NOT_SUPPORT;
    }
    auto pool = GetPool();
    if (pool == nullptr) {
        return E_ALREADY_CLOSED;
    }
    if (config_.GetTokenizer() == tokenizer) {
        return E_OK;
    }
    config_.SetTokenizer(tokenizer);
    return pool->SetTokenizer(tokenizer);
}

int RdbStoreImpl::GetDestPath(const std::string &backupPath, std::string &destPath)
{
    int ret = GetDataBasePath(backupPath, destPath);
    if (ret != E_OK) {
        return ret;
    }
    std::string tempPath = destPath + ".tmp";
    if (access(tempPath.c_str(), F_OK) == E_OK) {
        destPath = tempPath;
    }

    if (access(destPath.c_str(), F_OK) != E_OK) {
        LOG_ERROR("The backupFilePath does not exists.");
        return E_INVALID_FILE_PATH;
    }
    return E_OK;
}

void RdbStoreImpl::SwitchOver(bool isUseReplicaDb)
{
    isUseReplicaDb_ = isUseReplicaDb;
}

int32_t RdbStoreImpl::RestoreWithPool(std::shared_ptr<ConnectionPool> pool, const std::string &path,
    const bool isForceRestore)
{
    if (pool == nullptr) {
        return E_OK;
    }
    auto connection = pool->AcquireConnection(false);
    if (connection == nullptr) {
        return E_DATABASE_BUSY;
    }
    pool->ReopenConns();
    auto curStatus = std::make_shared<SlaveStatus>(SlaveStatus::UNDEFINED);
    return connection->Restore(path, {}, curStatus, isForceRestore);
}

int RdbStoreImpl::StartAsyncRestore(std::shared_ptr<ConnectionPool> pool, const bool isForceRestore) const
{
    auto keyFilesPtr = std::make_shared<RdbSecurityManager::KeyFiles>(path_ + ASYNC_RESTORE);
    SqliteUtils::SetSlaveRestoring(path_);
    auto err = keyFilesPtr->Lock(false);
    if (err == E_OK) {
        auto taskPool = TaskExecutor::GetInstance().GetExecutor();
        if (taskPool == nullptr) {
            LOG_ERROR("Get thread pool failed");
            keyFilesPtr->Unlock();
            return E_ERROR;
        }
        const bool isNeedSetAcl = isNeedSetAcl_.load() || SqliteUtils::HasAccessAcl(config_.GetPath(), SERVICE_GID);
        taskPool->Execute([keyFilesPtr, config = config_, pool, isNeedSetAcl, isForceRestore] {
            auto dbPath = config.GetPath();
            LOG_INFO("async restore started for %{public}s", SqliteUtils::Anonymous(dbPath).c_str());
            auto result = RdbStoreImpl::RestoreWithPool(pool, dbPath, isForceRestore);
            if (result != E_OK) {
                LOG_WARN("async restore failed, retry once, %{public}d", result);
                result = RdbStoreImpl::RestoreWithPool(pool, dbPath, isForceRestore);
            }
            if (result != E_OK) {
                LOG_WARN("async restore failed, %{public}d", result);
                SqliteUtils::SetSlaveInvalid(dbPath, SqliteUtils::SlaveInvalidReason::ASYNC_RESTORE);
            }
            SqliteUtils::SetSlaveRestoring(dbPath, false);
            if (pool != nullptr) {
                pool->ReopenConns();
            }
            if (isNeedSetAcl) {
                SetFileGid(config, SERVICE_GID);
            }
            keyFilesPtr->Unlock();
        });

        return E_OK;
    }
    LOG_WARN("Get process lock failed. Async restore is started in another process, %{public}s",
        SqliteUtils::Anonymous(path_).c_str());
    return E_OK;
}

int RdbStoreImpl::StartAsyncBackupIfNeed(std::shared_ptr<SlaveStatus> slaveStatus)
{
    auto taskPool = TaskExecutor::GetInstance().GetExecutor();
    if (taskPool == nullptr) {
        LOG_ERROR("Get thread pool failed");
        return E_ERROR;
    }
    auto config = config_;
    config.SetCreateNecessary(false);
    taskPool->Execute([config, slaveStatus, connPool = std::weak_ptr<ConnectionPool>(GetPool())] {
        if (*slaveStatus == SlaveStatus::DB_CLOSING) {
            return;
        }
        auto [result, conn] = CreateWritableConn(config, connPool);
        if (result != E_OK || conn == nullptr) {
            return;
        }
        auto strategy = conn->GenerateExchangeStrategy(slaveStatus);
        if (*slaveStatus == SlaveStatus::DB_CLOSING) {
            return;
        }
        LOG_INFO("async exchange st:%{public}d,", strategy);
        if (strategy == ExchangeStrategy::BACKUP) {
            (void)conn->Backup({}, {}, false, slaveStatus);
        }
    });
    return E_OK;
}

RdbErr RdbStoreImpl::RestoreInner(
    const std::string &destPath, const std::vector<uint8_t> &newKey, const bool isForceRestore,
    std::shared_ptr<ConnectionPool> pool)
{
    bool isUseAsync = SqliteUtils::IsUseAsyncRestore(config_, path_, destPath);
    LOG_INFO("restore start, using async=%{public}d", isUseAsync);
    if (!isUseAsync) {
        const bool neededAclBeforeRestore = isNeedSetAcl_.load() ||
                                            SqliteUtils::HasAccessAcl(config_.GetPath(), SERVICE_GID);
        auto err = pool->ChangeDbFileForRestore(path_, destPath, newKey, slaveStatus_, isForceRestore);
        LOG_INFO("restore finished, sync mode rc=%{public}d", err);
        // SetDistributedTables may have granted access to the old file during restore.
        if (neededAclBeforeRestore || isNeedSetAcl_.load()) {
            SetFileGid(config_, SERVICE_GID);
        }
        return err == E_OK ? RdbErr{ E_OK } : RdbErr{ err, "Failed to change db file for restore" };
    }

    auto connection = pool->AcquireConnection(false);
    if (connection == nullptr) {
        LOG_WARN("Failed to obtain writer for async restore");
        return RdbErr{ E_DATABASE_BUSY };
    }

    int errCode = connection->CheckReplicaForRestore(isForceRestore);
    if (errCode != E_OK) {
        return { errCode, "Failed to check replica for restore" };
    }
    errCode = StartAsyncRestore(pool, isForceRestore);
    LOG_INFO("restore finished, async mode rc=%{public}d", errCode);
    if (errCode != E_OK) {
        return { errCode, "Failed to get thread pool for async restore" };
    }
    return RdbErr{ E_OK };
}

RdbErr RdbStoreImpl::RestoreCommon(const std::string &backupPath, const std::vector<uint8_t> &newKey,
    const bool isForceRestore)
{
    if (isReadOnly_ || isMemoryRdb_) {
        return RdbErr{ E_NOT_SUPPORT };
    }
    auto pool = GetPool();
    if (pool == nullptr || !isOpen_) {
        LOG_ERROR("The pool is: %{public}d, pool is null: %{public}d", isOpen_, pool == nullptr);
        return RdbErr{ E_ALREADY_CLOSED };
    }

    RdbSecurityManager::KeyFiles keyFiles(path_ + BACKUP_RESTORE);
    keyFiles.Lock();
    std::string destPath;
    bool isOK = TryGetMasterSlaveBackupPath(backupPath, destPath, true);
    if (!isOK) {
        int ret = GetDestPath(backupPath, destPath);
        if (ret != E_OK) {
            keyFiles.Unlock();
            return RdbErr{ ret };
        }
    }
    auto [err, service] = RdbMgr::GetInstance().GetRdbService(syncerParam_);
    if (service != nullptr) {
        service->Disable(syncerParam_);
    }
    bool corrupt = Reportor::IsReportCorruptedFault(path_);
    RdbErr rdbErr = RestoreInner(destPath, newKey, isForceRestore, pool);
    keyFiles.Unlock();
    SecurityPolicy::SetSecurityLabel(config_);
    if (service != nullptr) {
        service->Enable(syncerParam_);
        if (rdbErr.code == E_OK) {
            auto syncerParam = syncerParam_;
            syncerParam.infos_ = Connection::Collect(config_);
            service->AfterOpen(syncerParam);
            NotifyDataChange();
        }
    }
    if (rdbErr.code == E_OK) {
        ExchangeSlaverToMaster();
        Reportor::ReportRestore(Reportor::Create(config_, E_OK, "ErrorType::RdbStoreImpl::Restore", false), corrupt);
        rebuild_ = RebuiltType::NONE;
    } else {
        auto event = Reportor::Create(config_, E_DFX_RESTORE_FAILED,
            "restore failed, err:" + std::to_string(rdbErr.code), false);
        Reportor::ReportCorrupted(event);
    }
    DoCloudSync();
    return rdbErr;
}

RdbErr RdbStoreImpl::RestoreWithDetail(const std::string &backupPath, const std::vector<uint8_t> &newKey)
{
    LOG_INFO("Restore db: %{public}s.", SqliteUtils::Anonymous(config_.GetName()).c_str());
    return RestoreCommon(backupPath, newKey, false);
}

int RdbStoreImpl::ForceRestore(const std::string &backupPath, const std::vector<uint8_t> &newKey)
{
    LOG_INFO("ForceRestore db: %{public}s.", SqliteUtils::Anonymous(config_.GetName()).c_str());
    return RestoreCommon(backupPath, newKey, true).code;
}

std::pair<int32_t, std::shared_ptr<Connection>> RdbStoreImpl::CreateWritableConn(
    const RdbStoreConfig &config, const std::weak_ptr<ConnectionPool> &pool)
{
    auto realPool = pool.lock();
    if (realPool == nullptr) {
        LOG_WARN("CreateWritableConn skipped, pool expired.");
        return { E_ALREADY_CLOSED, nullptr };
    }
    return realPool->CreateConn(true, config);
}

std::pair<RdbErr, std::shared_ptr<Statement>> RdbStoreImpl::AdoptCreateResult(
    std::pair<int32_t, std::shared_ptr<Statement>> result, const std::shared_ptr<Connection> &conn) const
{
    if (result.first != E_OK || result.second == nullptr) {
        return { RdbErr{ result.first != E_OK ? result.first : E_ERROR, conn->GetLastErrorMsg() }, nullptr };
    }
    return { RdbErr{ E_OK }, result.second };
}

std::pair<RdbErr, std::shared_ptr<Statement>> RdbStoreImpl::GetStatement(
    const std::string &sql, std::shared_ptr<Connection> conn, const std::string &returningSql) const
{
    if (conn == nullptr) {
        return { RdbErr{ E_DATABASE_BUSY }, nullptr };
    }

    if (config_.GetHaMode() != HAMode::SINGLE && SqliteUtils::IsSlaveRestoring(config_.GetPath())) {
        auto keyFiles = RdbSecurityManager::KeyFiles(config_.GetPath() + ASYNC_RESTORE);
        int32_t ret = keyFiles.Lock(false);
        if (ret != E_OK) {
            if (isUseReplicaDb_) {
                LOG_INFO("Use replica statement, %{public}s", SqliteUtils::Anonymous(config_.GetPath()).c_str());
                return AdoptCreateResult(conn->CreateReplicaStatement(sql, conn, returningSql), conn);
            }
            return { RdbErr{ E_DATABASE_BUSY }, nullptr };
        }
        SqliteUtils::SetSlaveRestoring(config_.GetPath(), false);
        (void)keyFiles.Unlock();
        auto strategy = conn->GenerateExchangeStrategy(slaveStatus_);
        LOG_WARN("Got lock file but process is not in restore, mark removed, st:%{public}d, %{public}s", strategy,
            SqliteUtils::Anonymous(config_.GetPath()).c_str());
        if (strategy != ExchangeStrategy::RESTORE) {
            return AdoptCreateResult(conn->CreateStatement(sql, conn, returningSql), conn);
        }
        auto result = conn->CheckReplicaForRestore();
        if (result == E_OK) {
            result = StartAsyncRestore(GetPool());
            return AdoptCreateResult(conn->CreateReplicaStatement(sql, conn, returningSql), conn);
        }
    }

    return AdoptCreateResult(conn->CreateStatement(sql, conn, returningSql), conn);
}

std::pair<RdbErr, std::shared_ptr<Statement>> RdbStoreImpl::GetStatement(
    const std::string &sql, bool read, const std::string &returningSql) const
{
    SqlTimeoutGuard guard(0);
    return GetStatement(sql, read, guard, 0, returningSql);
}

std::pair<RdbErr, std::shared_ptr<Statement>> RdbStoreImpl::GetStatement(
    const std::string &sql, bool read, SqlTimeoutGuard &guard, int64_t timeoutMs,
    const std::string &returningSql) const
{
    auto pool = GetPool();
    if (pool == nullptr) {
        return { RdbErr{ E_ALREADY_CLOSED }, nullptr };
    }
    auto acquireMs = timeoutMs > 0
                          ? std::chrono::milliseconds(std::max(timeoutMs, MIN_TIMEOUT_MS))
                          : ConnectionPool::INVALID_TIME;
    auto conn = pool->AcquireConnection(read, acquireMs);
    if (conn == nullptr) {
        return { RdbErr{ E_DATABASE_BUSY }, nullptr };
    }
    guard.SetConnection(conn);
    return GetStatement(sql, conn, returningSql);
}

int RdbStoreImpl::GetRebuilt(RebuiltType &rebuilt)
{
    rebuilt = static_cast<RebuiltType>(rebuild_);
    return E_OK;
}

int RdbStoreImpl::InterruptBackup()
{
    if (config_.GetHaMode() != HAMode::MANUAL_TRIGGER) {
        return E_NOT_SUPPORT;
    }
    // If the backup has not started, do not interrupt it
    if (*slaveStatus_ != SlaveStatus::BACKING_UP) {
        return E_CANCEL;
    }
    auto pool = GetPool();
    if (pool == nullptr) {
        return E_ALREADY_CLOSED;
    }
    // The MANUAL_TRIGGER mode uses write links for backup
    pool->Interrupt(ConnectionPool::WRITE);
    *slaveStatus_ = SlaveStatus::BACKUP_INTERRUPT;
    return E_OK;
}

int32_t RdbStoreImpl::GetBackupStatus() const
{
    if (config_.GetHaMode() != HAMode::MANUAL_TRIGGER && config_.GetHaMode() != HAMode::MAIN_REPLICA) {
        return SlaveStatus::UNDEFINED;
    }
    return *slaveStatus_;
}

int32_t RdbStoreImpl::GetInitStatus() const
{
    return initStatus_;
}

bool RdbStoreImpl::TryGetMasterSlaveBackupPath(const std::string &srcPath, std::string &destPath, bool isRestore)
{
    if (!srcPath.empty() || config_.GetHaMode() == HAMode::SINGLE || config_.GetDBType() != DB_SQLITE) {
        return false;
    }
    destPath = SqliteUtils::GetSlavePath(config_);
    if (isRestore && access(destPath.c_str(), F_OK) != 0) {
        LOG_WARN("The backup path can not access: %{public}s", SqliteUtils::Anonymous(destPath).c_str());
        return false;
    }
    return true;
}

bool RdbStoreImpl::IsSlaveDiffFromMaster() const
{
    std::string slaveDbPath = SqliteUtils::GetSlavePath(config_);
    return SqliteUtils::IsSlaveInvalid(config_.GetPath()) || (access(slaveDbPath.c_str(), F_OK) != 0);
}

bool RdbStoreImpl::IsSlaveAvailable() const
{
    if (config_.GetHaMode() == HAMode::SINGLE || isMemoryRdb_) {
        return false;
    }
    auto pool = GetPool();
    if (pool == nullptr) {
        return false;
    }
    auto conn = pool->AcquireConnection(false);
    if (conn == nullptr) {
        return false;
    }
    return conn->IsSlaveAvailable();
}

bool RdbStoreImpl::IsInAsyncRestore(const std::string &dbPath)
{
    if (!SqliteUtils::IsSlaveRestoring(dbPath)) {
        return false;
    }
    auto keyFilesPtr = std::make_shared<RdbSecurityManager::KeyFiles>(dbPath + ASYNC_RESTORE);
    auto err = keyFilesPtr->Lock(false);
    if (err == E_OK) {
        SqliteUtils::SetSlaveRestoring(dbPath, false);
        keyFilesPtr->Unlock();
        return false;
    }
    return errno == EWOULDBLOCK;
}

bool RdbStoreImpl::DisableServiceForReplicaMigration()
{
    InitSyncerParam(config_, false);
    auto [err, service] = RdbMgr::GetInstance().GetRdbService(syncerParam_);
    if (service == nullptr) {
        return false;
    }
    service->Disable(syncerParam_);
    return true;
}

void RdbStoreImpl::EnableServiceForReplicaMigration()
{
    auto [err, service] = RdbMgr::GetInstance().GetRdbService(syncerParam_);
    if (service != nullptr) {
        service->Enable(syncerParam_);
    }
}

int32_t RdbStoreImpl::ExchangeSlaverToMaster()
{
    if (isReadOnly_ || isMemoryRdb_ || rebuild_ != RebuiltType::NONE) {
        return E_OK;
    }
    auto [err, conn] = GetConn(false);
    if (err.code != E_OK) {
        return err.code;
    }
    conn->RegisterReplayCallback(config_,
        std::bind(&RdbStoreImpl::ReplayCallbackImpl, config_, std::weak_ptr<ConnectionPool>(GetPool())));
    conn->RegisterExchangeCallback(config_,
        std::bind(&RdbStoreImpl::ExchangeCallbackImpl, config_, std::weak_ptr<ConnectionPool>(GetPool()),
            slaveStatus_));
    auto strategy = conn->GenerateExchangeStrategy(slaveStatus_, false);
    if (strategy != ExchangeStrategy::NOT_HANDLE) {
        LOG_WARN("exchange st:%{public}d, %{public}s,", strategy, SqliteUtils::Anonymous(config_.GetName()).c_str());
    }
    int ret = E_OK;
    if (strategy == ExchangeStrategy::RESTORE && !IsInAsyncRestore(config_.GetPath())) {
        conn = nullptr;
        // disable is required before restore
        ret = Restore({}, {});
    } else if (strategy == ExchangeStrategy::BACKUP) {
        // async backup
        ret = conn->Backup({}, {}, true, slaveStatus_);
    } else if (strategy == ExchangeStrategy::PENDING_BACKUP) {
        ret = StartAsyncBackupIfNeed(slaveStatus_);
    }
    return ret;
}

int32_t RdbStoreImpl::GetDbType() const
{
    return config_.GetDBType();
}

std::pair<int32_t, std::shared_ptr<Transaction>> RdbStoreImpl::CreateTransactionObj(
    int32_t type, std::shared_ptr<Connection> conn)
{
    return Transaction::Create(type, std::move(conn), config_.GetPath(), config_.IsAuditEnabled());
}

std::pair<RdbErr, std::shared_ptr<Transaction>> RdbStoreImpl::CreateTransactionWithDetail(int32_t type)
{
    LOG_DEBUG("CreateTransaction start name:%{public}s, type:%{public}d.",
        SqliteUtils::Anonymous(config_.GetName()).c_str(), type);
    if (isReadOnly_) {
        return { RdbErr{ E_NOT_SUPPORT }, nullptr };
    }
    auto pool = GetPool();
    if (pool == nullptr) {
        return { RdbErr{ E_ALREADY_CLOSED }, nullptr };
    }
    auto [errCode, conn] = pool->CreateTransConn();
    if (conn == nullptr) {
        if (errCode == E_DATABASE_BUSY) {
            return { RdbErr{ E_DATABASE_BUSY, "Database busy, dbName: " + name_ }, nullptr };
        }
        return { RdbErr{ errCode }, nullptr };
    }
    std::shared_ptr<Transaction> trans;
    std::tie(errCode, trans) = CreateTransactionObj(type, conn);
    if (trans == nullptr) {
        TryDump(errCode, "TRANS");
        return { RdbErr{ errCode }, nullptr };
    }

    std::lock_guard<decltype(mutex_)> guard(mutex_);
    for (auto it = transactions_.begin(); it != transactions_.end();) {
        if (it->expired()) {
            it = transactions_.erase(it);
        } else {
            it++;
        }
    }
    transactions_.push_back(trans);
    return { RdbErr{ E_OK }, trans };
}

int RdbStoreImpl::CleanDirtyLog(const std::string &table, uint64_t cursor)
{
    if (isReadOnly_ || (config_.GetDBType() == DB_VECTOR) || isMemoryRdb_) {
        LOG_ERROR("Not support. table:%{public}s, isRead:%{public}d, dbType:%{public}d, isMemoryRdb:%{public}d.",
            SqliteUtils::Anonymous(table).c_str(), isReadOnly_, config_.GetDBType(), isMemoryRdb_);
        return E_NOT_SUPPORT;
    }
    auto [err, conn] = GetConn(false);
    if (err.code != E_OK || conn == nullptr) {
        LOG_ERROR("The database is busy or closed errCode:%{public}d", err.code);
        return err.code;
    }
    return conn->CleanDirtyLog(table, cursor);
}

int RdbStoreImpl::ArchiveSyncedData(const std::string &table, uint64_t cursor)
{
    if (isReadOnly_ || (config_.GetDBType() == DB_VECTOR) || isMemoryRdb_) {
        LOG_ERROR("Not support. table:%{public}s, isRead:%{public}d, dbType:%{public}d, isMemoryRdb:%{public}d.",
            SqliteUtils::Anonymous(table).c_str(), isReadOnly_, config_.GetDBType(), isMemoryRdb_);
        return E_NOT_SUPPORT;
    }
    if (table.empty()) {
        LOG_ERROR("table is empty");
        return E_INVALID_ARGS;
    }
    auto [err, conn] = GetConn(false);
    if (err.code != E_OK || conn == nullptr) {
        LOG_ERROR("The database is busy or closed errCode:%{public}d", err.code);
        return err.code;
    }
    return conn->ArchiveSyncedData(table, cursor);
}

int RdbStoreImpl::DeleteSyncedData(const std::string &table, const std::vector<std::vector<PRIKey>> &keys)
{
    if (isReadOnly_ || (config_.GetDBType() == DB_VECTOR) || isMemoryRdb_) {
        LOG_ERROR("Not support. table:%{public}s, isRead:%{public}d, dbType:%{public}d, isMemoryRdb:%{public}d.",
            SqliteUtils::Anonymous(table).c_str(), isReadOnly_, config_.GetDBType(), isMemoryRdb_);
        return E_NOT_SUPPORT;
    }
    if (table.empty()) {
        LOG_ERROR("table is empty");
        return E_INVALID_ARGS;
    }
    auto [err, conn] = GetConn(false);
    if (err.code != E_OK || conn == nullptr) {
        LOG_ERROR("The database is busy or closed errCode:%{public}d", err.code);
        return err.code;
    }
    return conn->DeleteSyncedData(table, keys);
}

int RdbStoreImpl::SetScreenState(ScreenLockState state)
{
    if (config_.GetDBType() != DB_VECTOR) {
        return E_NOT_SUPPORT;
    }
    auto [err, conn] = GetConn(false);
    if (err.code != E_OK || conn == nullptr) {
        LOG_ERROR("The database is busy or closed errCode:%{public}d", err.code);
        return err.code;
    }
    return conn->SetScreenLockState(state);
}

int RdbStoreImpl::SetDeviceHealthyState(DeviceHealthyState state)
{
    if (config_.GetDBType() != DB_VECTOR) {
        return E_NOT_SUPPORT;
    }
    auto [err, conn] = GetConn(false);
    if (err.code != E_OK || conn == nullptr) {
        LOG_ERROR("The database is busy or closed errCode:%{public}d", err.code);
        return err.code;
    }
    return conn->SetDeviceHealthyState(state);
}

int RdbStoreImpl::AddPolicy(const std::string &policy)
{
    if (config_.GetDBType() != DB_VECTOR) {
        return E_NOT_SUPPORT;
    }
    auto [err, conn] = GetConn(false);
    if (err.code != E_OK || conn == nullptr) {
        LOG_ERROR("The database is busy or closed errCode:%{public}d", err.code);
        return err.code;
    }
    return conn->AddPolicy(policy);
}

int RdbStoreImpl::RemovePolicy(const std::string &policyName)
{
    if (config_.GetDBType() != DB_VECTOR) {
        return E_NOT_SUPPORT;
    }
    auto [err, conn] = GetConn(false);
    if (err.code != E_OK || conn == nullptr) {
        LOG_ERROR("The database is busy or closed errCode:%{public}d", err.code);
        return err.code;
    }
    return conn->RemovePolicy(policyName);
}

std::pair<int32_t, Results> RdbStoreImpl::GenerateResult(int32_t code, std::shared_ptr<Statement> statement,
    std::vector<ValuesBucket> &&returningValues, bool isDML, int32_t rowIndex)
{
    Results result{ -1 };
    if (statement == nullptr) {
        return { E_ALREADY_CLOSED, result };
    }
    // There are no data changes in other scenarios
    if (code == E_OK) {
        std::shared_ptr<ResultSet> resultSet = std::make_shared<CacheResultSet>(std::move(returningValues), rowIndex);
        result.results = resultSet;
        result.changed = isDML ? statement->Changes() : 0;
    }
    if (code == E_SQLITE_CONSTRAINT) {
        result.changed = statement->Changes();
    }
    if (isDML && result.changed <= 0) {
        result.results = std::make_shared<CacheResultSet>();
    }
    return { code, result };
}

void RdbStoreImpl::TryDump(int32_t code, const char *dumpHeader)
{
    if (code != E_SQLITE_LOCKED && code != E_SQLITE_BUSY) {
        return;
    }
    auto pool = GetPool();
    if (pool != nullptr) {
        pool->Dump(true, dumpHeader);
    }
}

int32_t RdbStoreImpl::CloudTables::AddTables(const std::vector<std::string> &tables)
{
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto &table : tables) {
        tables_.insert(table);
    }
    return E_OK;
}

int32_t RdbStoreImpl::CloudTables::RmvTables(const std::vector<std::string> &tables)
{
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto &table : tables) {
        tables_.erase(table);
    }
    return E_OK;
}

bool RdbStoreImpl::CloudTables::Contains(const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return tables_.find(table) != tables_.end();
}

void RdbStoreImpl::SetKnowledgeSchema()
{
    auto [errCode, schema] = GetKnowledgeSchemaHelper()->GetRdbKnowledgeSchema(config_.GetName());
    if (errCode != E_OK) {
        return;
    }
    auto [ret, conn] = GetConn(false);
    if (ret.code != E_OK) {
        LOG_ERROR("The database is busy or closed when set knowledge schema ret %{public}d.", ret.code);
        return;
    }
    if (isKnowledgeSchemaReady_) {
        return;
    }
    ret.code = conn->SetKnowledgeSchema(schema);
    if (ret.code != E_OK) {
        LOG_ERROR("Set knowledge schema failed %{public}d.", ret.code);
        return;
    }
    isKnowledgeSchemaReady_ = true;
    auto helper = GetKnowledgeSchemaHelper();
    helper->Init(config_, schema);
    helper->DonateKnowledgeData({});
}

int RdbStoreImpl::InitKnowledgeSchema(const DistributedRdb::RdbKnowledgeSchema &schema)
{
    auto [ret, conn] = GetConn(false);
    if (ret.code != E_OK) {
        LOG_ERROR("The database is busy or closed when set knowledge schema ret %{public}d.", ret.code);
        return ret.code;
    }
    ret.code = conn->SetKnowledgeSchema(schema);
    if (ret.code != E_OK) {
        LOG_ERROR("Set knowledge schema failed %{public}d.", ret.code);
        return ret.code;
    }
    return E_OK;
}

std::shared_ptr<NativeRdb::KnowledgeSchemaHelper> RdbStoreImpl::GetKnowledgeSchemaHelper()
{
    std::lock_guard<std::mutex> autoLock(helperMutex_);
    if (knowledgeSchemaHelper_ == nullptr) {
        knowledgeSchemaHelper_ = std::make_shared<NativeRdb::KnowledgeSchemaHelper>();
    }
    return knowledgeSchemaHelper_;
}

bool RdbStoreImpl::IsKnowledgeDataChange(const DistributedRdb::RdbChangedData &rdbChangedData)
{
    for (const auto &item : rdbChangedData.tableData) {
        if (item.second.isKnowledgeDataChange) {
            return true;
        }
    }
    return false;
}

bool RdbStoreImpl::IsNotifyService(const DistributedRdb::RdbChangedData &rdbChangedData,
    const DistributedRdb::RdbNotifyConfig &rdbNotifyConfig,
    const std::shared_ptr<CloudTables> &cloudInfo)
{
    if (rdbNotifyConfig.isFull_) {
        return true;
    }
    for (const auto &item : rdbChangedData.tableData) {
        if (item.second.isP2pSyncDataChange) {
            return true;
        }
    }
    if (IsCloudTableChanged(rdbChangedData, cloudInfo)) {
        return true;
    }
    return false;
}

bool RdbStoreImpl::IsCloudTableChanged(const DistributedRdb::RdbChangedData &rdbChangedData,
    const std::shared_ptr<CloudTables> &cloudInfo)
{
    if (cloudInfo == nullptr) {
        return false;
    }
    for (const auto &item : rdbChangedData.tableData) {
        if (cloudInfo->Contains(item.first)) {
            return true;
        }
    }
    return false;
}

int RdbStoreImpl::RegisterAlgo(const std::string &clstAlgoName, ClusterAlgoFunc func)
{
    if (!config_.IsVector() || isMemoryRdb_ || isReadOnly_) {
        return E_NOT_SUPPORT;
    }

    auto [ret, conn] = GetConn(false);
    if (ret.code != E_OK) {
        LOG_ERROR("The database is busy or closed when RegisterAlgo ret %{public}d.", ret.code);
        return ret.code;
    }
    return conn->RegisterAlgo(clstAlgoName, func);
}

void RdbStoreImpl::ReplayCallbackImpl(const RdbStoreConfig &config, std::weak_ptr<ConnectionPool> connPool)
{
    auto lockFile = SqliteUtils::GetBinlogFolderPath(config) + SqliteUtils::BINLOG_LOCK_FILE_SUFFIX;
    if (access(lockFile.c_str(), F_OK) != 0) {
        LOG_WARN("binlog lock path does not exist for %{public}s", SqliteUtils::Anonymous(config.GetPath()).c_str());
        return;
    }
    auto readLock = std::make_shared<RdbSecurityManager::KeyFiles>(lockFile);
    if (readLock == nullptr) {
        LOG_WARN("create read lock failed");
        return;
    }
    auto err = readLock->Lock(false);
    if (err != E_OK) {
        LOG_WARN(
            "get lock failed, skip binlog replay for %{public}s", SqliteUtils::Anonymous(config.GetPath()).c_str());
        return;
    }
    auto taskPool = TaskExecutor::GetInstance().GetExecutor();
    if (taskPool == nullptr) {
        LOG_ERROR("[ReplayCallbackImpl] Get pool failed");
        readLock->Unlock();
        return;
    }
    auto taskId = taskPool->Execute([cfg = config, readLock, connPool]() mutable {
        LOG_INFO("task start: binlog replay for %{public}s", SqliteUtils::Anonymous(cfg.GetPath()).c_str());
        cfg.SetCreateNecessary(false);
        auto [result, conn] = CreateWritableConn(cfg, connPool);
        if (result != E_OK || conn == nullptr) {
            LOG_ERROR("task failed: binlog replay");
            readLock->Unlock();
            return;
        }
        conn->ReplayBinlog(cfg, true);
        readLock->Unlock();
        LOG_INFO("task finish: binlog replay");
    });
    if (taskId == TaskExecutor::INVALID_TASK_ID) {
        LOG_WARN("start task failed, remove lock for %{public}s", SqliteUtils::Anonymous(config.GetPath()).c_str());
        readLock->Unlock();
    }
}

std::pair<RdbErr, int64_t> RdbStoreImpl::InsertWithDetail(
    const std::string &table, const Row &row, const InsertConfig &config)
{
    if (isReadOnly_ || (config_.GetDBType() == DB_VECTOR)) {
        return { RdbErr{ E_NOT_SUPPORT }, -1 };
    }
    auto [status, sqlInfo] = RdbSqlUtils::GetInsertSqlInfo(table, row, config.resolution);
    if (status != E_OK) {
        return { RdbErr{ status }, -1 };
    }
    auto [err, rowid] = ExecuteForLastInsertedRowIdWithTimeout(sqlInfo.sql, sqlInfo.args, config.timeoutMs);
    if (err.code == E_OK && rowid > 0) {
        auditLogger_.OnSqlAudit(config_.GetPath(), "INSERT", table, 1);
    }
    if (err.code != E_OK) {
        AppendErrorContext(err, table);
    }

    return { err, rowid };
}

std::pair<RdbErr, int64_t> RdbStoreImpl::BatchInsertWithDetail(const std::string &table, const ValuesBuckets &rows)
{
    if (isReadOnly_) {
        return { RdbErr{ E_NOT_SUPPORT }, -1 };
    }
    if (rows.RowSize() == 0) {
        return { RdbErr{ E_OK }, 0 };
    }

    auto pool = GetPool();
    if (pool == nullptr) {
        return { RdbErr{ E_ALREADY_CLOSED }, -1 };
    }
    auto conn = pool->AcquireConnection(false);
    if (conn == nullptr) {
        return { RdbErr{ E_DATABASE_BUSY }, -1 };
    }
    auto executeSqlArgs = SqliteSqlBuilder::GenerateSqls(table, rows, conn->GetMaxVariable());
    BatchInsertArgsDfx(static_cast<int>(executeSqlArgs.size()));
    if (executeSqlArgs.empty()) {
        return { RdbErr{ E_INVALID_ARGS, "Invalid args: no sqls generated for batch insert" }, -1 };
    }
    PauseDelayNotify pauseDelayNotify(GetDelayNotifier());
    auto [err, result] = ExecuteBatchInsert(pool, conn, executeSqlArgs, table);
    if (result == -1) {
        AppendErrorContext(err, table);
        return { err, -1 };
    }
    conn = nullptr;
    int64_t insertedRows = int64_t(rows.RowSize());
    auditLogger_.OnSqlAudit(config_.GetPath(), "BatchInsert", table, insertedRows);
    return { RdbErr{ E_OK }, insertedRows };
}

void RdbStoreImpl::BatchInsertArgsDfx(int argsSize)
{
    if (argsSize > 1) {
        Reportor::ReportFault(RdbFaultEvent(RdbFaultType::FT_CURD, E_DFX_BATCH_INSERT_ARGS_SIZE,
            config_.GetBundleName(), "BatchInsert executeSqlArgs size[ " + std::to_string(argsSize) + "]"));
    }
}

std::pair<RdbErr, Results> RdbStoreImpl::BatchInsertWithDetail(
    const std::string &table, const RefRows &rows, const BatchInsertConfig &cfg)
{
    if (isReadOnly_ || (config_.GetDBType() == DB_VECTOR)) {
        return { RdbErr{ E_NOT_SUPPORT }, -1 };
    }

    if (rows.RowSize() == 0) {
        return { RdbErr{ E_OK }, 0 };
    }

    auto pool = GetPool();
    if (pool == nullptr) {
        return { RdbErr{ E_ALREADY_CLOSED }, -1 };
    }
    auto acquireMs = cfg.timeoutMs > 0 ? std::chrono::milliseconds(std::max(cfg.timeoutMs, MIN_TIMEOUT_MS))
                                        : ConnectionPool::INVALID_TIME;
    SqlTimeoutGuard guard(cfg.timeoutMs);
    auto conn = pool->AcquireConnection(false, acquireMs);
    if (conn == nullptr) {
        return { RdbErr{ E_DATABASE_BUSY }, -1 };
    }
    guard.SetConnection(conn);
    auto sqlArgs = SqliteSqlBuilder::GenerateSqls(table, rows, conn->GetMaxVariable(), cfg.resolution);
    // To ensure atomicity, execute SQL only once
    const ReturningConfig &config = cfg.returning;
    if (sqlArgs.size() != 1 || sqlArgs.front().second.size() != 1 ||
        !RdbSqlUtils::IsValidReturningMaxCount(config.maxReturningCount)) {
        auto [fields, values] = rows.GetFieldsAndValues();
        LOG_ERROR("invalid! rows:%{public}zu, table:%{public}s, fields:%{public}zu, max:%{public}d.", rows.RowSize(),
            SqliteUtils::Anonymous(table).c_str(), fields != nullptr ? fields->size() : 0, conn->GetMaxVariable());
        return { RdbErr{ E_INVALID_ARGS, "Invalid args: batch insert returning args are invalid" }, -1 };
    }
    auto [err, result] = ExecuteBatchInsertReturning(sqlArgs, conn, config, cfg.resolution);
    if (result.changed > 0) {
        auditLogger_.OnSqlAudit(config_.GetPath(), "BatchInsert", table, result.changed);
    }
    return { err, result };
}

std::pair<RdbErr, Results> RdbStoreImpl::ExecuteBatchInsertReturning(
    const RdbStoreImpl::BatchSqlArgs &sqlArgs, const std::shared_ptr<Connection> &conn,
    const ReturningConfig &config, Resolution resolution)
{
    auto &[sql, bindArgs] = sqlArgs.front();
    auto returningSql = SqliteSqlBuilder::GetReturningSql(config.columns);
    auto [err, statement] = GetStatement(sql, conn, returningSql);

    if (statement == nullptr) {
        LOG_ERROR("statement is nullptr, errCode:0x%{public}x, args:%{public}zu, "
                  "app self can check the SQL",
            err.code, bindArgs.size());
        err.msg = conn->GetLastErrorMsg();
        return { err, -1 };
    }
    PauseDelayNotify pauseDelayNotify(GetDelayNotifier());
    std::vector<ValuesBucket> values;
    int32_t errCode = E_OK;
    std::tie(errCode, values) =
        statement->ExecuteForRows(std::ref(bindArgs.front()), config.maxReturningCount);
    if (errCode == E_SQLITE_LOCKED || errCode == E_SQLITE_BUSY) {
        TryDump(errCode, "BATCH");
        return { RdbErr{ errCode, statement->GetLastErrorMsg() }, -1 };
    }
    if (errCode != E_OK) {
        err.code = errCode;
        err.msg = statement->GetLastErrorMsg();
        LOG_ERROR("failed,errCode:%{public}d,args:%{public}zu,resolution:%{public}d.", errCode,
            bindArgs.front().size(), static_cast<int32_t>(resolution));
    }
    Results result;
    std::tie(errCode, result) = GenerateResult(errCode, statement, std::move(values), true, config.defaultRowIndex);
    err.code = errCode;
    return { err, result };
}

std::pair<RdbErr, Results> RdbStoreImpl::UpdateWithDetail(
    const Row &row, const AbsRdbPredicates &predicates, const UpdateConfig &cfg)
{
    if (isReadOnly_ || (config_.GetDBType() == DB_VECTOR)) {
        return { RdbErr{ E_NOT_SUPPORT }, -1 };
    }
    auto [status, sqlInfo] = RdbSqlUtils::GetUpdateSqlInfo(predicates, row, cfg.resolution);
    if (status != E_OK) {
        return { RdbErr{ status }, -1 };
    }
    auto returningSql = SqliteSqlBuilder::GetReturningSql(cfg.returning.columns);
    auto [err, result] = ExecuteForRow(sqlInfo.sql, sqlInfo.args, cfg.returning, returningSql, cfg.timeoutMs);
    auditLogger_.OnSqlAudit(config_.GetPath(), "UPDATE", predicates.GetTableName(), result.changed);
    if (err.code != E_OK) {
        AppendErrorContext(err, predicates.GetTableName());
    }
    return { err, result };
}

std::pair<RdbErr, Results> RdbStoreImpl::DeleteWithDetail(
    const AbsRdbPredicates &predicates, const DeleteConfig &cfg)
{
    if (isReadOnly_ || (config_.GetDBType() == DB_VECTOR)) {
        return { RdbErr{ E_NOT_SUPPORT }, -1 };
    }
    auto [status, sqlInfo] = RdbSqlUtils::GetDeleteSqlInfo(predicates);
    if (status != E_OK) {
        return { RdbErr{ status }, -1 };
    }
    auto returningSql = SqliteSqlBuilder::GetReturningSql(cfg.returning.columns);
    auto [err, result] =
        ExecuteForRow(sqlInfo.sql, predicates.GetBindArgs(), cfg.returning, returningSql, cfg.timeoutMs);
    auditLogger_.OnSqlAudit(config_.GetPath(), "DELETE", predicates.GetTableName(), result.changed);
    if (err.code != E_OK) {
        AppendErrorContext(err, predicates.GetTableName());
    }
    return { err, result };
}

std::shared_ptr<AbsSharedResultSet> RdbStoreImpl::QuerySql(
    const std::string &sql, const Values &bindArgs, const QueryConfig &config)
{
    if (config_.GetDBType() == DB_VECTOR) {
        return nullptr;
    }
#if !defined(CROSS_PLATFORM)
    auto start = std::chrono::steady_clock::now();
    auto pool = GetPool();
    if (pool == nullptr) {
        LOG_ERROR("Database already closed.");
        return nullptr;
    }
    auto acquireMs = config.timeoutMs > 0
                          ? std::chrono::milliseconds(std::max(config.timeoutMs, MIN_TIMEOUT_MS))
                          : ConnectionPool::INVALID_TIME;
    SqlTimeoutGuard guard(config.timeoutMs);
    auto conn = pool->AcquireRef(true, acquireMs);
    if (conn != nullptr) {
        guard.SetConnection(conn);
    }
    auto resultSet = std::make_shared<SqliteSharedResultSet>(
        start, conn, sql, bindArgs, path_);
    return resultSet;
#else
    (void)sql;
    (void)bindArgs;
    (void)config;
    return nullptr;
#endif
}

std::shared_ptr<ResultSet> RdbStoreImpl::QueryByStep(
    const std::string &sql, const Values &args, const QueryOptions &options, const QueryConfig &config)
{
    auto start = std::chrono::steady_clock::now();
    auto pool = GetPool();
    if (pool == nullptr) {
        LOG_ERROR("Database already closed.");
        return nullptr;
    }
    auto acquireMs = config.timeoutMs > 0
                          ? std::chrono::milliseconds(std::max(config.timeoutMs, MIN_TIMEOUT_MS))
                          : ConnectionPool::INVALID_TIME;
    SqlTimeoutGuard guard(config.timeoutMs);
    auto conn = pool->AcquireRef(true, acquireMs);
    if (conn != nullptr) {
        guard.SetConnection(conn);
    }
    return std::make_shared<StepResultSet>(start, conn, sql, args, options, false);
}

int RdbStoreImpl::Count(int64_t &outValue, const AbsRdbPredicates &predicates)
{
    if (config_.GetDBType() == DB_VECTOR) {
        return E_NOT_SUPPORT;
    }
    std::string sql = SqliteSqlBuilder::BuildCountString(predicates);
    return ExecuteAndGetLong(outValue, sql, predicates.GetBindArgs());
}

void WriteToCompareFile(const std::string &dbPath, const std::string &bundleName, const std::string &sql)
{
    auto poolTask = TaskExecutor::GetInstance().GetExecutor();
    if (poolTask != nullptr) {
        poolTask->Execute([dbPath, bundleName, sql]() {
            std::string comparePath = dbPath + "-compare";
            if (SqliteUtils::CleanFileContent(comparePath)) {
                Reportor::ReportFault(
                    RdbFaultEvent(RdbFaultType::FT_CURD, E_DFX_IS_NOT_EXIST, bundleName, "compare file is deleted"));
            }
            SqliteUtils::WriteSqlToFile(comparePath, sql);
        });
    }
}

int32_t RdbStoreImpl::HandleSchemaDDL(std::shared_ptr<Statement> &&statement, const std::string &sql)
{
    statement->Reset();
    Suspender suspender(Suspender::SQL_STATISTIC);
    statement->Prepare("PRAGMA schema_version");
    auto [err, version] = statement->ExecuteForValue();
    statement = nullptr;
    if (vSchema_ < static_cast<int64_t>(version)) {
        LOG_INFO("db:%{public}s exe DDL schema<%{public}" PRIi64 "->%{public}" PRIi64 ">",
            SqliteUtils::Anonymous(name_).c_str(), vSchema_, static_cast<int64_t>(version));
        vSchema_ = version;
        if (!isMemoryRdb_) {
            std::string dbPath = config_.GetPath();
            std::string bundleName = config_.GetBundleName();
            WriteToCompareFile(dbPath, bundleName, sql);
        }
        statement = nullptr;
        if (config_.GetEnableSemanticIndex() && !isKnowledgeSchemaReady_) {
            SetKnowledgeSchema();
        }
        auto pool = GetPool();
        if (pool == nullptr) {
            return E_ALREADY_CLOSED;
        }
        return pool->RestartConns();
    }
    return E_OK;
}

RdbErr RdbStoreImpl::ExecuteSqlWithDetail(const std::string &sql, const Values &args)
{
    if (config_.GetDBType() == DB_VECTOR || isReadOnly_) {
        return RdbErr{ E_NOT_SUPPORT };
    }
    RdbErr err = CheckAttach(sql);
    if (err.code != E_OK) {
        return err;
    }
    auto [beginErr, statement] = BeginExecuteSql(sql);
    if (statement == nullptr) {
        return beginErr;
    }
    int errCode = statement->Execute(args);
    if (errCode != E_OK) {
        LOG_ERROR("failed, error:0x%{public}x app self can check the SQL:%{public}s", errCode,
            SqliteUtils::SqlAnonymous(sql).c_str());
        TryDump(errCode, "EXECUTE");
        err.code = errCode;
        err.msg = statement->GetLastErrorMsg();
        return err;
    }
    int sqlType = SqliteUtils::GetSqlStatementType(sql);
    if (sqlType == SqliteUtils::STATEMENT_PRAGMA) {
        auditLogger_.OnPragma(config_.GetPath(), sql, errCode, "");
    }
    if (sqlType == SqliteUtils::STATEMENT_DDL) {
        // Audit: DROP TABLE / TRUNCATE TABLE always logged, table whitelist checked by logger.
        // Parse table name from SQL for whitelist matching.
        auditLogger_.OnSqlAudit(config_.GetPath(), "", sql, 0);
        HandleSchemaDDL(std::move(statement), sql);
    }
    statement = nullptr;
    return err;
}

std::pair<RdbErr, ValueObject> RdbStoreImpl::ExecuteWithDetail(
    const std::string &sql, const Values &args, int64_t trxId, const ExecuteConfig &config)
{
    ValueObject object;
    if (isReadOnly_) {
        return { RdbErr{ E_NOT_SUPPORT }, object };
    }

    int sqlType = SqliteUtils::GetSqlStatementType(sql, config_.GetDBType());
    if (!SqliteUtils::IsSupportSqlForExecute(sqlType)) {
        LOG_ERROR("Not support the sqlType: %{public}d, app self can check the SQL:%{public}s", sqlType,
            SqliteUtils::SqlAnonymous(sql).c_str());
        return { RdbErr{ E_NOT_SUPPORT_THE_SQL }, object };
    }

    if (config_.IsVector() && trxId > 0) {
        return { ExecuteByTrxId(sql, trxId, false, args), ValueObject() };
    }

    SqlTimeoutGuard guard(config.timeoutMs);
    auto [err, statement] = GetStatement(sql, false, guard, config.timeoutMs);
    if (err.code != E_OK || statement == nullptr) {
        if (err.code == E_OK) {
            err.code = E_ERROR;
        }
        return { err, object };
    }

    err.code = statement->Execute(args);
    if (err.code != E_OK) {
        err.msg = statement->GetLastErrorMsg();
    }
    TryDump(err.code, "EXECUTE");
    if (config_.IsVector()) {
        return { err, object };
    }

    auto [code, value] = HandleDifferentSqlTypes(std::move(statement), sql, err.code, sqlType);
    err.code = code;
    return { err, value };
}

std::pair<int32_t, ValueObject> RdbStoreImpl::HandleDifferentSqlTypes(
    std::shared_ptr<Statement> &&statement, const std::string &sql, int32_t code, int sqlType)
{
    if (code != E_OK) {
        LOG_ERROR("failed, error:0x%{public}x app self can check the SQL:%{public}s", code,
            SqliteUtils::SqlAnonymous(sql).c_str());
        return { code, ValueObject() };
    }
    if (sqlType == SqliteUtils::STATEMENT_INSERT) {
        int64_t outValue = statement->Changes() > 0 ? statement->LastInsertRowId() : -1;
        return { code, ValueObject(outValue) };
    }

    if (sqlType == SqliteUtils::STATEMENT_UPDATE) {
        int outValue = statement->Changes();
        return { code, ValueObject(outValue) };
    }

    if (sqlType == SqliteUtils::STATEMENT_PRAGMA) {
        auditLogger_.OnPragma(config_.GetPath(), sql, code, "");
        if (statement->GetColumnCount() == 1) {
            return statement->GetColumn(0);
        }

        if (statement->GetColumnCount() > 1) {
            LOG_ERROR("Not support the sql:app self can check the SQL, column count more than 1");
            return { E_NOT_SUPPORT_THE_SQL, ValueObject() };
        }
    }

    if (sqlType == SqliteUtils::STATEMENT_DDL) {
        auditLogger_.OnSqlAudit(config_.GetPath(), "", sql, 0);
        HandleSchemaDDL(std::move(statement), sql);
    }
    return { code, ValueObject() };
}

std::pair<int32_t, Results> RdbStoreImpl::ExecuteExt(const std::string &sql, const Values &args)
{
    if (isReadOnly_ || config_.IsVector()) {
        return { E_NOT_SUPPORT, -1 };
    }

    int sqlType = SqliteUtils::GetSqlStatementType(sql);
    if (!SqliteUtils::IsSupportSqlForExecute(sqlType)) {
        LOG_ERROR("Not support the sqlType: %{public}d, app self can check the SQL", sqlType);
        return { E_NOT_SUPPORT_THE_SQL, -1 };
    }
    auto [err, statement] = GetStatement(sql, false);
    if (err.code != E_OK) {
        return { err.code, -1 };
    }
    std::vector<ValuesBucket> rows;
    int32_t errCode = E_OK;
    std::tie(errCode, rows) = statement->ExecuteForRows(args, ReturningConfig::DEFAULT_RETURNING_COUNT);
    TryDump(errCode, "ExecuteExt");
    Results result;
    std::tie(errCode, result) = GenerateResult(errCode, statement, std::move(rows),
        sqlType == SqliteUtils::STATEMENT_INSERT || sqlType == SqliteUtils::STATEMENT_UPDATE);
    if (errCode != E_OK) {
        err.code = errCode;
        LOG_ERROR("failed, error:0x%{public}x app self can check the SQL:%{public}s", errCode,
            SqliteUtils::SqlAnonymous(sql).c_str());
        return { err.code, result };
    }
    if (sqlType == SqliteUtils::STATEMENT_PRAGMA) {
        auditLogger_.OnPragma(config_.GetPath(), sql, errCode, "");
    }
    if (sqlType == SqliteUtils::STATEMENT_DDL) {
        auditLogger_.OnSqlAudit(config_.GetPath(), "", sql, 0);
        HandleSchemaDDL(std::move(statement), sql);
    }
    return { err.code, result };
}

int RdbStoreImpl::ExecuteAndGetLong(int64_t &outValue, const std::string &sql, const Values &args)
{
    if (config_.GetDBType() == DB_VECTOR) {
        return E_NOT_SUPPORT;
    }
    auto [err, statement] = BeginExecuteSql(sql);
    if (statement == nullptr) {
        return err.code;
    }
    auto [ret, object] = statement->ExecuteForValue(args);
    if (ret != E_OK) {
        LOG_ERROR("failed, app self can check the SQL,  ERROR is %{public}d.", ret);
        err.code = ret;
        err.msg = statement->GetLastErrorMsg();
    }
    outValue = object;
    return ret;
}

int RdbStoreImpl::ExecuteAndGetString(std::string &outValue, const std::string &sql, const Values &args)
{
    if (config_.GetDBType() == DB_VECTOR) {
        return E_NOT_SUPPORT;
    }
    auto [err, statement] = BeginExecuteSql(sql);
    if (statement == nullptr) {
        return err.code;
    }
    auto [errCode, object] = statement->ExecuteForValue(args);
    if (errCode != E_OK) {
        LOG_ERROR("failed, app self can check the SQL,  ERROR is %{public}d.", errCode);
    }
    outValue = static_cast<std::string>(object);
    return errCode;
}

int RdbStoreImpl::ExecuteForLastInsertedRowId(int64_t &outValue, const std::string &sql, const Values &args)
{
    if (isReadOnly_ || (config_.GetDBType() == DB_VECTOR)) {
        return E_NOT_SUPPORT;
    }
    auto begin = std::chrono::steady_clock::now();
    auto [err, statement] = GetStatement(sql, false);
    if (statement == nullptr) {
        return err.code;
    }
    auto beginExec = std::chrono::steady_clock::now();
    err.code = statement->Execute(args);
    if (err.code != E_OK) {
        err.msg = statement->GetLastErrorMsg();
        TryDump(err.code, "INSERT");
        return err.code;
    }
    auto beginResult = std::chrono::steady_clock::now();
    outValue = statement->Changes() > 0 ? statement->LastInsertRowId() : -1;
    auto allEnd = std::chrono::steady_clock::now();
    int64_t totalCostTime = std::chrono::duration_cast<std::chrono::milliseconds>(allEnd - begin).count();
    if (totalCostTime >= TIME_OUT) {
        int64_t prepareCost = std::chrono::duration_cast<std::chrono::milliseconds>(beginExec - begin).count();
        int64_t execCost = std::chrono::duration_cast<std::chrono::milliseconds>(beginResult - beginExec).count();
        int64_t resultCost = std::chrono::duration_cast<std::chrono::milliseconds>(allEnd - beginResult).count();
        LOG_WARN("total[%{public}" PRId64 "] stmt[%{public}" PRId64 "] exec[%{public}" PRId64
                 "] result[%{public}" PRId64 "] "
                 "sql[%{public}s]",
            totalCostTime, prepareCost, execCost, resultCost, SqliteUtils::SqlAnonymous(sql).c_str());
    }
    return E_OK;
}

std::pair<RdbErr, int64_t> RdbStoreImpl::ExecuteForLastInsertedRowIdWithTimeout(
    const std::string &sql, const Values &args, int64_t timeoutMs)
{
    if (isReadOnly_ || (config_.GetDBType() == DB_VECTOR)) {
        return { RdbErr{ E_NOT_SUPPORT }, -1 };
    }
    SqlTimeoutGuard guard(timeoutMs);
    auto [err, statement] = GetStatement(sql, false, guard, timeoutMs);
    if (statement == nullptr) {
        return { err, -1 };
    }
    err.code = statement->Execute(args);
    if (err.code != E_OK) {
        err.msg = statement->GetLastErrorMsg();
        TryDump(err.code, "INSERT");
        return { err, -1 };
    }
    return { RdbErr{ E_OK }, statement->Changes() > 0 ? statement->LastInsertRowId() : -1 };
}

std::pair<RdbErr, Results> RdbStoreImpl::ExecuteForRow(
    const std::string &sql, const Values &args, const ReturningConfig &config,
    const std::string &returningSql, int64_t timeoutMs)
{
    if (isReadOnly_ || (config_.GetDBType() == DB_VECTOR)) {
        return { RdbErr{ E_NOT_SUPPORT }, -1 };
    }
    if (!RdbSqlUtils::IsValidReturningMaxCount(config.maxReturningCount)) {
        return { RdbErr{ E_INVALID_ARGS, "Invalid args: returning max count is invalid" }, -1 };
    }
    SqlTimeoutGuard guard(timeoutMs);
    auto [err, statement] = GetStatement(sql, false, guard, timeoutMs, returningSql);
    if (statement == nullptr) {
        return { err, -1 };
    }
    std::vector<ValuesBucket> values;
    std::tie(err.code, values) = statement->ExecuteForRows(args, config.maxReturningCount);
    if (err.code != E_OK) {
        err.msg = statement->GetLastErrorMsg();
    }
    TryDump(err.code, "UPG DEL");
    Results result;
    std::tie(err.code, result) = GenerateResult(err.code, statement, std::move(values), true, config.defaultRowIndex);
    return { err, result };
}

int RdbStoreImpl::ExecuteForChangedRowCount(int64_t &outValue, const std::string &sql, const Values &args)
{
    auto [err, result] = ExecuteForRow(sql, args);
    outValue = result.changed;
    return err.code;
}

int RdbStoreImpl::GetDataBasePath(const std::string &databasePath, std::string &backupFilePath)
{
    if (databasePath.empty()) {
        return E_INVALID_FILE_PATH;
    }

    if (ISFILE(databasePath)) {
        backupFilePath = StringUtils::ExtractFilePath(path_) + databasePath;
    } else {
        // 2 represents two characters starting from the len - 2 position
        if (!PathToRealPath(StringUtils::ExtractFilePath(databasePath), backupFilePath) || databasePath.back() == '/' ||
            databasePath.substr(databasePath.length() - 2, 2) == "\\") {
            LOG_ERROR("Invalid databasePath.");
            return E_INVALID_FILE_PATH;
        }
        backupFilePath = databasePath;
    }

    if (backupFilePath == path_) {
        LOG_ERROR("The backupPath and path should not be same.");
        return E_INVALID_FILE_PATH;
    }

    LOG_INFO("databasePath is %{public}s.", SqliteUtils::Anonymous(backupFilePath).c_str());
    return E_OK;
}

std::string RdbStoreImpl::GetSlaveName(const std::string &path)
{
    return SqliteUtils::GetSlavePath(path);
}

/**
 * Backup a database from a specified encrypted or unencrypted database file.
 * Support skipping verification.
 */
RdbErr RdbStoreImpl::BackupWithDetail(
    const std::string &databasePath, const std::vector<uint8_t> &encryptKey, bool verifyDb)
{
    LOG_INFO("Backup db: %{public}s, verify: %{public}d.", SqliteUtils::Anonymous(config_.GetName()).c_str(), verifyDb);
    if (isReadOnly_ || isMemoryRdb_) {
        return RdbErr{ E_NOT_SUPPORT };
    }
    std::string backupFilePath;
    if (TryGetMasterSlaveBackupPath(databasePath, backupFilePath)) {
        return RdbErr{ InnerBackup(backupFilePath, encryptKey, verifyDb) };
    }

    int ret = GetDataBasePath(databasePath, backupFilePath);
    if (ret != E_OK) {
        return RdbErr{ ret };
    }
    RdbSecurityManager::KeyFiles keyFiles(path_ + BACKUP_RESTORE);
    keyFiles.Lock();
    std::string tempPath;
    RdbErr err = PrepareBackupFile(backupFilePath, tempPath);
    if (err.code == E_OK) {
        err.code = InnerBackup(backupFilePath, encryptKey);
        FinalizeBackupFile(backupFilePath, tempPath, err.code);
    }
    keyFiles.Unlock();
    return err;
}

RdbErr RdbStoreImpl::PrepareBackupFile(const std::string &backupFilePath, std::string &tempPath)
{
    auto walFile = backupFilePath + "-wal";
    if (access(walFile.c_str(), F_OK) == E_OK) {
        if (!SqliteUtils::DeleteDirtyFiles(backupFilePath)) {
            return { E_ERROR, "Failed to delete dirty backup files" };
        }
    }
    tempPath = backupFilePath + ".tmp";
    if (access(tempPath.c_str(), F_OK) == E_OK) {
        SqliteUtils::DeleteFile(backupFilePath);
    } else {
        if (access(backupFilePath.c_str(), F_OK) == E_OK && !SqliteUtils::RenameFile(backupFilePath, tempPath)) {
            LOG_ERROR("rename backup file failed, path:%{public}s, errno:%{public}d",
                SqliteUtils::Anonymous(backupFilePath).c_str(), errno);
            return { E_ERROR, "Failed to rename backup file" };
        }
    }
    return RdbErr{ E_OK };
}

void RdbStoreImpl::FinalizeBackupFile(const std::string &backupFilePath, const std::string &tempPath, int ret)
{
    auto walFile = backupFilePath + "-wal";
    if (ret != E_OK || access(walFile.c_str(), F_OK) == E_OK) {
        if (ret == E_DB_NOT_EXIST) {
            Reportor::ReportFault(
                RdbFaultEvent(RdbFaultType::FT_EX_FILE, ret, config_.GetBundleName(), "BackupFailed"));
        }
        if (SqliteUtils::DeleteDirtyFiles(backupFilePath)) {
            SqliteUtils::RenameFile(tempPath, backupFilePath);
        }
    } else {
        SqliteUtils::DeleteFile(tempPath);
    }
}

std::vector<ValueObject> RdbStoreImpl::CreateBackupBindArgs(
    const std::string &databasePath, const std::vector<uint8_t> &destEncryptKey)
{
    std::vector<ValueObject> bindArgs;
    bindArgs.emplace_back(databasePath);
    if (!destEncryptKey.empty() && !config_.IsEncrypt()) {
        bindArgs.emplace_back(destEncryptKey);
    } else if (config_.IsEncrypt()) {
        std::vector<uint8_t> key = config_.GetEncryptKey();
        bindArgs.emplace_back(key);
        key.assign(key.size(), 0);
    } else {
        bindArgs.emplace_back("");
    }
    return bindArgs;
}

/**
 * Backup a database from a specified encrypted or unencrypted database file.
 */
int RdbStoreImpl::InnerBackup(
    const std::string &databasePath, const std::vector<uint8_t> &destEncryptKey, bool verifyDb)
{
    if (isReadOnly_) {
        return E_NOT_SUPPORT;
    }

    if (config_.GetDBType() == DB_VECTOR) {
        auto [err, conn] = GetConn(false);
        return err.code != E_OK ? err.code : conn->Backup(databasePath, destEncryptKey, false, slaveStatus_);
    }

    if (config_.GetHaMode() != HAMode::SINGLE && SqliteUtils::IsSlaveDbName(databasePath)) {
        return BackupSlaveDb(databasePath, verifyDb);
    }
    Suspender suspender(Suspender::SQL_LOG);
    auto config = config_;
    config.SetHaMode(HAMode::SINGLE);
    config.SetCreateNecessary(false);
    auto [result, conn] = CreateWritableConn(config, GetPool());
    if (result != E_OK) {
        return result;
    }

    if (config_.IsEncrypt()) {
        auto rdbErr = SetDefaultEncryptAlgo(conn, config_);
        if (rdbErr.code != E_OK) {
            return rdbErr.code;
        }
    }

    std::vector<ValueObject> bindArgs = CreateBackupBindArgs(databasePath, destEncryptKey);
    auto statement = GetStatement(GlobalExpr::ATTACH_BACKUP_SQL, conn).second;
    int errCode = statement->Execute(bindArgs);
    if (errCode != E_OK) {
        return errCode;
    }
    errCode = statement->Prepare(GlobalExpr::PRAGMA_BACKUP_JOUR_MODE_WAL);
    errCode = statement->Execute();
    if (errCode != E_OK) {
        return errCode;
    }
    errCode = statement->Prepare(GlobalExpr::EXPORT_SQL);
    int ret = statement->Execute();
    errCode = statement->Prepare(GlobalExpr::DETACH_BACKUP_SQL);
    int res = statement->Execute();
    return (res == E_OK) ? ret : res;
}

int RdbStoreImpl::BackupSlaveDb(const std::string &databasePath, bool verifyDb)
{
    auto [err, conn] = GetConn(false);
    if (err.code != E_OK) {
        return err.code;
    }
    int errCode = E_OK;
    TransAcquireGuard guard; // empty no-op guard unless MANUAL_TRIGGER fills it below
    if (config_.GetHaMode() == HAMode::MANUAL_TRIGGER) {
        std::tie (errCode, guard) = TransAcquireGuard::FromPool(GetPool());
        if (errCode != E_OK) {
            LOG_ERROR("BackupSlaveDb AcquireAndDisableTrans failed, errCode:%{public}d, "
                "path:%{public}s", errCode, SqliteUtils::Anonymous(config_.GetPath()).c_str());
            Reportor::ReportFault(
                RdbFaultEvent(RdbFaultType::FT_BACKUP, errCode, config_.GetBundleName(), "BackupSlaveTransBusy"));
            return errCode; // E_DATABASE_BUSY; container already auto-re-enabled
        }
    }
    errCode = conn->Backup(databasePath, {}, false, slaveStatus_, verifyDb);
    // force-destroy all trans conns after a successful backup; otherwise return them to the pool
    guard.releaseNow = (errCode == E_OK);
    if (SqliteUtils::HasAccessAcl(config_.GetPath(), SERVICE_GID)) {
        SetFileGid(config_, SERVICE_GID);
    }
    if (errCode == E_OK && config_.IsDumpStackOnFileDeletionEnabled()) {
        // MANUAL_TRIGGER: the slave db/wal/shm are created here, long after AfterOpen ran
        // (the slave did not exist at open time, so the service-side lazy slave tagging was
        // skipped). Notify the service to re-tag idempotently now that the files exist
        // (AC-2.5/BR-6). A null service or an Enable failure degrades silently (BR-5) and is
        // healed at the next AfterOpen/Enable window.
        auto [err, service] = RdbMgr::GetInstance().GetRdbService(syncerParam_);
        if (service != nullptr) {
            service->Enable(syncerParam_);
        }
    }
    return errCode;
}

std::pair<RdbErr, RdbStoreImpl::Stmt> RdbStoreImpl::BeginExecuteSql(const std::string &sql)
{
    int type = SqliteUtils::GetSqlStatementType(sql);
    if (SqliteUtils::IsSpecial(type)) {
        return { RdbErr{ E_NOT_SUPPORT }, nullptr };
    }

    bool assumeReadOnly = SqliteUtils::IsSqlReadOnly(type);
    auto pool = GetPool();
    if (pool == nullptr) {
        return { RdbErr{ E_ALREADY_CLOSED }, nullptr };
    }
    auto conn = pool->AcquireConnection(assumeReadOnly);
    if (conn == nullptr) {
        return { RdbErr{ E_DATABASE_BUSY }, nullptr };
    }

    auto [err, statement] = GetStatement(sql, conn);
    if (statement == nullptr) {
        err.msg = conn->GetLastErrorMsg();
        return { err, nullptr };
    }

    if (statement->ReadOnly() && conn->IsWriter()) {
        statement = nullptr;
        conn = nullptr;
        return GetStatement(sql, true);
    }

    return { err, statement };
}

bool RdbStoreImpl::IsHoldingConnection()
{
    return GetPool() != nullptr;
}

RdbErr RdbStoreImpl::SetDefaultEncryptSql(
    const std::shared_ptr<Statement> &statement, std::string sql, const RdbStoreConfig &config)
{
    auto errCode = statement->Prepare(sql);
    if (errCode != E_OK) {
        LOG_ERROR("Prepare failed: %{public}s, %{public}d, %{public}d, %{public}d, %{public}d, %{public}u",
            SqliteUtils::Anonymous(config.GetName()).c_str(), config.GetCryptoParam().iterNum,
            config.GetCryptoParam().encryptAlgo, config.GetCryptoParam().hmacAlgo, config.GetCryptoParam().kdfAlgo,
            config.GetCryptoParam().cryptoPageSize);
        return { errCode, statement->GetLastErrorMsg() };
    }
    errCode = statement->Execute();
    if (errCode != E_OK) {
        LOG_ERROR("Execute failed: %{public}s, %{public}d, %{public}d, %{public}d, %{public}d, %{public}u",
            SqliteUtils::Anonymous(config.GetName()).c_str(), config.GetCryptoParam().iterNum,
            config.GetCryptoParam().encryptAlgo, config.GetCryptoParam().hmacAlgo, config.GetCryptoParam().kdfAlgo,
            config.GetCryptoParam().cryptoPageSize);
        return { errCode, statement->GetLastErrorMsg() };
    }
    return RdbErr{ E_OK };
}

RdbErr RdbStoreImpl::SetDefaultEncryptAlgo(const ConnectionPool::SharedConn &conn, const RdbStoreConfig &config)
{
    if (conn == nullptr) {
        return RdbErr{ E_DATABASE_BUSY };
    }

    if (!config.GetCryptoParam().IsValid()) {
        LOG_ERROR("Invalid crypto param, name:%{public}s", SqliteUtils::Anonymous(config.GetName()).c_str());
        return { E_INVALID_ARGS, "Invalid args: crypto param is invalid" };
    }

    std::string sql = std::string(GlobalExpr::CIPHER_DEFAULT_ATTACH_CIPHER_PREFIX) +
                      SqliteUtils::EncryptAlgoDescription(config.GetEncryptAlgo()) +
                      std::string(GlobalExpr::ALGO_SUFFIX);
    Suspender suspender(Suspender::SQL_LOG);
    auto [err, statement] = GetStatement(sql, conn);
    if (err.code != E_OK) {
        return err;
    }
    auto rdbErr = SetDefaultEncryptSql(statement, sql, config);
    if (rdbErr.code != E_OK) {
        return rdbErr;
    }

    if (config.GetIter() > 0) {
        sql = std::string(GlobalExpr::CIPHER_DEFAULT_ATTACH_KDF_ITER_PREFIX) + std::to_string(config.GetIter());
        rdbErr = SetDefaultEncryptSql(statement, sql, config);
        if (rdbErr.code != E_OK) {
            return rdbErr;
        }
    }

    sql = std::string(GlobalExpr::CIPHER_DEFAULT_ATTACH_HMAC_ALGO_PREFIX) +
          SqliteUtils::HmacAlgoDescription(config.GetCryptoParam().hmacAlgo) + std::string(GlobalExpr::ALGO_SUFFIX);
    rdbErr = SetDefaultEncryptSql(statement, sql, config);
    if (rdbErr.code != E_OK) {
        return rdbErr;
    }

    sql = std::string(GlobalExpr::CIPHER_DEFAULT_ATTACH_KDF_ALGO_PREFIX) +
          SqliteUtils::KdfAlgoDescription(config.GetCryptoParam().kdfAlgo) + std::string(GlobalExpr::ALGO_SUFFIX);
    rdbErr = SetDefaultEncryptSql(statement, sql, config);
    if (rdbErr.code != E_OK) {
        return rdbErr;
    }

    sql = std::string(GlobalExpr::CIPHER_DEFAULT_ATTACH_PAGE_SIZE_PREFIX) +
          std::to_string(config.GetCryptoParam().cryptoPageSize);
    return SetDefaultEncryptSql(statement, sql, config);
}

RdbErr RdbStoreImpl::AttachInner(const RdbStoreConfig &config, const std::string &attachName,
    const std::string &dbPath, const std::vector<uint8_t> &key, int32_t waitTime)
{
    auto pool = GetPool();
    if (pool == nullptr) {
        return RdbErr{ E_ALREADY_CLOSED };
    }
    Suspender suspender(Suspender::SQL_LOG);
    auto [conn, readers] = pool->AcquireAll(std::chrono::seconds(waitTime));
    if (conn == nullptr) {
        return RdbErr{ E_DATABASE_BUSY };
    }

    if (!isMemoryRdb_ && conn->GetJournalMode() == static_cast<int32_t>(JournalMode::MODE_WAL)) {
        HmfsTagUtil::ClearDbFileTags(path_);
        // close first to prevent the connection from being put back.
        pool->CloseAllConnections();
        conn = nullptr;
        readers.clear();
        auto [err, newConn] = pool->DisableWal();
        if (err != E_OK) {
            return RdbErr{ err };
        }
        conn = newConn;
    }
    std::vector<ValueObject> bindArgs;
    bindArgs.emplace_back(ValueObject(dbPath));
    bindArgs.emplace_back(ValueObject(attachName));
    if (!key.empty()) {
        auto rdbErr = SetDefaultEncryptAlgo(conn, config);
        if (rdbErr.code != E_OK) {
            return rdbErr;
        }
        bindArgs.emplace_back(ValueObject(key));
        return ExecuteAttachStatement(GlobalExpr::ATTACH_WITH_KEY_SQL, conn, bindArgs, true);
    }
    return ExecuteAttachStatement(GlobalExpr::ATTACH_SQL, conn, bindArgs, false);
}

RdbErr RdbStoreImpl::ExecuteAttachStatement(const std::string &sql, const std::shared_ptr<Connection> &conn,
    const std::vector<ValueObject> &bindArgs, bool forceErrorOnPrepare)
{
    auto [err, statement] = GetStatement(sql, conn);
    if (statement == nullptr || err.code != E_OK) {
        LOG_ERROR("Attach get statement failed, code is %{public}d", err.code);
        if (forceErrorOnPrepare) {
            err.code = E_ERROR;
            err.msg = conn->GetLastErrorMsg();
        }
        return err;
    }
    err.code = statement->Execute(bindArgs);
    if (err.code != E_OK) {
        err.msg = statement->GetLastErrorMsg();
    }
    return err;
}

/**
 * Attaches a database.
 */
std::pair<RdbErr, int32_t> RdbStoreImpl::AttachWithDetail(
    const RdbStoreConfig &config, const std::string &attachName, int32_t waitTime)
{
    if (isReadOnly_ || (config_.GetDBType() == DB_VECTOR) || config_.GetHaMode() != HAMode::SINGLE ||
        (config.IsMemoryRdb() && config.IsEncrypt())) {
        return { RdbErr{ E_NOT_SUPPORT }, 0 };
    }
    std::string dbPath;
    int err = SqliteGlobalConfig::GetDbPath(config, dbPath);
    if (err != E_OK || (access(dbPath.c_str(), F_OK) != E_OK && !config.IsMemoryRdb())) {
        return { RdbErr{ E_INVALID_FILE_PATH }, 0 };
    }

    // encrypted databases are not supported to attach a non encrypted database.
    if (!config.IsEncrypt() && config_.IsEncrypt()) {
        return { RdbErr{ E_NOT_SUPPORT }, 0 };
    }

    if (attachedInfo_.Contains(attachName)) {
        return { RdbErr{ E_ATTACHED_DATABASE_EXIST }, 0 };
    }

    std::vector<uint8_t> key;
    config.Initialize();
    if (config.IsEncrypt()) {
        key = config.GetEncryptKey();
    }
    RdbErr rdbErr = AttachInner(config, attachName, dbPath, key, waitTime);
    key.assign(key.size(), 0);
    if (rdbErr.code == E_SQLITE_ERROR) {
        // only when attachName is already in use, SQLITE-ERROR will be reported here.
        return { RdbErr{ E_ATTACHED_DATABASE_EXIST }, 0 };
    } else if (rdbErr.code != E_OK) {
        LOG_ERROR("failed, errCode[%{public}d] fileName[%{public}s] attachName[%{public}s] attach fileName"
                  "[%{public}s]",
            rdbErr.code, SqliteUtils::Anonymous(config_.GetName()).c_str(),
            SqliteUtils::Anonymous(attachName).c_str(), SqliteUtils::Anonymous(config.GetName()).c_str());
        return { rdbErr, 0 };
    }
    if (!attachedInfo_.Insert(attachName, dbPath)) {
        return { RdbErr{ E_ATTACHED_DATABASE_EXIST }, 0 };
    }
    return { RdbErr{ E_OK }, attachedInfo_.Size() };
}

std::pair<RdbErr, int32_t> RdbStoreImpl::DetachWithDetail(const std::string &attachName, int32_t waitTime)
{
    if (isReadOnly_ || (config_.GetDBType() == DB_VECTOR)) {
        return { RdbErr{ E_NOT_SUPPORT }, 0 };
    }
    if (!attachedInfo_.Contains(attachName)) {
        return { RdbErr{ E_OK }, attachedInfo_.Size() };
    }
    Suspender suspender(Suspender::SQL_LOG);
    auto pool = GetPool();
    if (pool == nullptr) {
        return { RdbErr{ E_ALREADY_CLOSED }, 0 };
    }
    auto [connection, readers] = pool->AcquireAll(std::chrono::seconds(waitTime));
    if (connection == nullptr) {
        return { RdbErr{ E_DATABASE_BUSY }, 0 };
    }
    std::vector<ValueObject> bindArgs;
    bindArgs.push_back(ValueObject(attachName));
    auto [err, statement] = GetStatement(GlobalExpr::DETACH_SQL, connection);
    if (statement == nullptr || err.code != E_OK) {
        LOG_ERROR("Detach get statement failed, errCode %{public}d", err.code);
        err.msg = connection->GetLastErrorMsg();
        return { err, 0 };
    }
    int errCode = statement->Execute(bindArgs);
    if (errCode != E_OK) {
        LOG_ERROR("failed, errCode[%{public}d] fileName[%{public}s] attachName[%{public}s] attach", errCode,
            SqliteUtils::Anonymous(config_.GetName()).c_str(), SqliteUtils::Anonymous(attachName).c_str());
        return { RdbErr{ errCode, statement->GetLastErrorMsg() }, 0 };
    }
    attachedInfo_.Erase(attachName);
    if (!attachedInfo_.Empty()) {
        return { RdbErr{ E_OK }, attachedInfo_.Size() };
    }
    statement = nullptr;
    if (!isMemoryRdb_) {
        // close first to prevent the connection from being put back.
        pool->CloseAllConnections();
        connection = nullptr;
        readers.clear();
        errCode = pool->EnableWal();
        if (errCode == E_OK && config_.IsDumpStackOnFileDeletionEnabled()) {
            // AC-2.5: wal/shm files are re-created in WAL mode; notify the service to
            // re-tag db/wal/shm (idempotent, BR-6). Failures degrade silently (BR-5).
            auto [err, service] = RdbMgr::GetInstance().GetRdbService(syncerParam_);
            if (service != nullptr) {
                service->Enable(syncerParam_);
            }
        }
    }
    return { RdbErr{ errCode }, 0 };
}

/**
 * Obtains the database version.
 */
RdbErr RdbStoreImpl::GetVersionWithDetail(int &version)
{
    Suspender suspender(Suspender::SQL_LOG);
    auto [err, statement] = GetStatement(GlobalExpr::PRAGMA_VERSION, isReadOnly_);
    if (statement == nullptr) {
        return err;
    }
    ValueObject value;
    int32_t errCode = E_OK;
    std::tie(errCode, value) = statement->ExecuteForValue();
    if (errCode != E_OK) {
        err.code = errCode;
        err.msg = statement->GetLastErrorMsg();
    }
    auto val = std::get_if<int64_t>(&value.value);
    if (val != nullptr) {
        version = static_cast<int>(*val);
    }
    return err;
}

/**
 * Sets the version of a new database.
 */
RdbErr RdbStoreImpl::SetVersionWithDetail(int version)
{
    if (isReadOnly_) {
        return RdbErr{ E_NOT_SUPPORT };
    }
    Suspender suspender(Suspender::SQL_LOG);
    std::string sql = std::string(GlobalExpr::PRAGMA_VERSION) + " = " + std::to_string(version);
    auto [err, statement] = GetStatement(sql);
    if (statement == nullptr) {
        return err;
    }
    auto execErr = statement->Execute();
    if (execErr != E_OK) {
        err.code = execErr;
        err.msg = statement->GetLastErrorMsg();
    }
    return err;
}
/**
 * Begins a transaction in EXCLUSIVE mode.
 */
RdbErr RdbStoreImpl::BeginTransactionWithDetail()
{
    auto pool = GetPool();
    if (pool == nullptr) {
        return RdbErr{ E_ALREADY_CLOSED };
    }
    if (isReadOnly_ || (config_.GetDBType() == DB_VECTOR)) {
        return RdbErr{ E_NOT_SUPPORT };
    }
    std::lock_guard<std::mutex> lockGuard(pool->GetTransactionStackMutex());
    // size + 1 means the number of transactions in process
    size_t id = pool->GetTransactionStack().size() + 1;
    BaseTransaction transaction(pool->GetTransactionStack().size());
    auto [rdbErr, statement] = GetStatement(transaction.GetTransactionStr());
    if (statement == nullptr) {
        return rdbErr;
    }
    int err = statement->Execute();
    if (err != E_OK) {
        rdbErr.code = err;
        rdbErr.msg = statement->GetLastErrorMsg();
        TryDump(err, "BEGIN");
        LOG_ERROR("[%{public}zu, %{public}s, %{public}d]", id, SqliteUtils::Anonymous(name_).c_str(), err);
        return rdbErr;
    }
    pool->SetInTransaction(true);
    pool->GetTransactionStack().push(transaction);
    // 1 means the number of transactions in process
    if (id > 1) {
        LOG_WARN("[%{public}zu, %{public}s, %{public}d]", id, SqliteUtils::Anonymous(name_).c_str(), err);
    }
    auditLogger_.OnTransaction(config_.GetPath(), "BEGIN", E_OK, id == 1);
    return RdbErr{ E_OK };
}

std::pair<RdbErr, int64_t> RdbStoreImpl::BeginTransWithDetail()
{
    if (!config_.IsVector() || isReadOnly_) {
        return { RdbErr{ E_NOT_SUPPORT }, 0 };
    }
    int64_t tmpTrxId = 0;
    auto pool = GetPool();
    if (pool == nullptr) {
        return { RdbErr{ E_ALREADY_CLOSED }, 0 };
    }
    auto [errCode, connection] = pool->CreateTransConn(false);
    if (connection == nullptr) {
        LOG_ERROR("Get null connection, storeName: %{public}s errCode:0x%{public}x.",
            SqliteUtils::Anonymous(name_).c_str(), errCode);
        return { RdbErr{ errCode }, 0 };
    }

    tmpTrxId = newTrxId_.fetch_add(1);
    trxConnMap_.Insert(tmpTrxId, connection);
    auto rdbErr = ExecuteByTrxId(BEGIN_TRANSACTION_SQL, tmpTrxId);
    if (rdbErr.code != E_OK) {
        trxConnMap_.Erase(tmpTrxId);
    }
    return { rdbErr, tmpTrxId };
}

/**
* Begins a transaction in EXCLUSIVE mode.
*/
RdbErr RdbStoreImpl::RollBackWithDetail()
{
    auto pool = GetPool();
    if (pool == nullptr) {
        return RdbErr{ E_ALREADY_CLOSED };
    }
    if (isReadOnly_ || (config_.GetDBType() == DB_VECTOR)) {
        return RdbErr{ E_NOT_SUPPORT };
    }
    std::lock_guard<std::mutex> lockGuard(pool->GetTransactionStackMutex());
    size_t id = pool->GetTransactionStack().size();

    if (pool->GetTransactionStack().empty()) {
        LOG_ERROR("[%{public}zu, %{public}s]", id, SqliteUtils::Anonymous(name_).c_str());
        return RdbErr{ E_NO_TRANSACTION_IN_SESSION, "No transaction in session for rollback" };
    }
    BaseTransaction transaction = pool->GetTransactionStack().top();
    pool->GetTransactionStack().pop();
    bool outer = pool->GetTransactionStack().empty();
    if (transaction.GetType() != TransType::ROLLBACK_SELF && !pool->GetTransactionStack().empty()) {
        pool->GetTransactionStack().top().SetChildFailure(true);
    }
    auto [err, statement] = GetStatement(transaction.GetRollbackStr());
    if (statement == nullptr) {
        if (err.code == E_DATABASE_BUSY) {
            Reportor::ReportFault(
                RdbFaultEvent(RdbFaultType::FT_CURD, err.code, config_.GetBundleName(), "RollBusy"));
        }
        // size + 1 means the number of transactions in process
        LOG_ERROR("statement err. [%{public}zu, %{public}s]", id + 1, SqliteUtils::Anonymous(name_).c_str());
        auditLogger_.OnTransaction(config_.GetPath(), "ROLLBACK", E_DATABASE_BUSY, outer);
        return { E_DATABASE_BUSY, err.msg };
    }
    err.code = statement->Execute();
    if (err.code != E_OK) {
        err.msg = statement->GetLastErrorMsg();
        if (err.code == E_SQLITE_BUSY || err.code == E_SQLITE_LOCKED) {
            Reportor::ReportFault(RdbFaultEvent(RdbFaultType::FT_CURD, err.code, config_.GetBundleName(), "RollBusy"));
        }
        LOG_ERROR("failed. [%{public}zu, %{public}s, %{public}d]", id, SqliteUtils::Anonymous(name_).c_str(), err.code);
        auditLogger_.OnTransaction(config_.GetPath(), "ROLLBACK", err.code, outer);
        return err;
    }
    if (pool->GetTransactionStack().empty()) {
        pool->SetInTransaction(false);
    }
    // 1 means the number of transactions in process
    if (id > 1) {
        LOG_WARN("[%{public}zu, %{public}s, %{public}d]", id, SqliteUtils::Anonymous(name_).c_str(), err.code);
    }
    auditLogger_.OnTransaction(config_.GetPath(), "ROLLBACK", E_OK, outer);
    return RdbErr{ E_OK };
}

RdbErr RdbStoreImpl::ExecuteByTrxId(
    const std::string &sql, int64_t trxId, bool closeConnAfterExecute, const std::vector<ValueObject> &bindArgs)
{
    if ((!config_.IsVector()) || isReadOnly_) {
        return RdbErr{ E_NOT_SUPPORT };
    }
    if (trxId == 0) {
        return { E_INVALID_ARGS, "Invalid args: transaction id is zero" };
    }

    if (!trxConnMap_.Contains(trxId)) {
        LOG_ERROR("trxId hasn't appeared before %{public}" PRIu64, trxId);
        return { E_INVALID_ARGS, "Invalid args: transaction id not found" };
    }
    auto time = static_cast<uint64_t>(duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count());
    auto result = trxConnMap_.Find(trxId);
    auto connection = result.second;
    if (connection == nullptr) {
        LOG_ERROR("Get null connection, storeName: %{public}s time:%{public}" PRIu64 ".",
            SqliteUtils::Anonymous(name_).c_str(), time);
        return { E_ERROR, "Failed to get connection for execute" };
    }
    auto [err, statement] = GetStatement(sql, connection);
    if (err.code != E_OK) {
        return err;
    }
    int ret = statement->Execute(bindArgs);
    if (ret != E_OK) {
        LOG_ERROR("transaction id: %{public}" PRIu64 ", storeName: %{public}s, errCode: %{public}d" PRIu64, trxId,
            SqliteUtils::Anonymous(name_).c_str(), ret);
        return { ret, statement->GetLastErrorMsg() };
    }
    if (closeConnAfterExecute) {
        trxConnMap_.Erase(trxId);
    }
    return RdbErr{ E_OK };
}

RdbErr RdbStoreImpl::RollBackWithDetail(int64_t trxId)
{
    return ExecuteByTrxId(ROLLBACK_TRANSACTION_SQL, trxId, true);
}

RdbErr RdbStoreImpl::ExecuteCommitStatement(const std::string &sqlStr, size_t id, bool outer)
{
    auto [rdbErr, statement] = GetStatement(sqlStr);
    if (statement == nullptr) {
        if (rdbErr.code == E_DATABASE_BUSY) {
            Reportor::ReportFault(
                RdbFaultEvent(RdbFaultType::FT_CURD, rdbErr.code, config_.GetBundleName(), "ComBusy"));
        }
        LOG_ERROR("statement error. [%{public}zu, %{public}s]", id, SqliteUtils::Anonymous(name_).c_str());
        rdbErr.code = E_DATABASE_BUSY;
        return rdbErr;
    }
    int err = statement->Execute();
    if (err != E_OK) {
        rdbErr.code = err;
        rdbErr.msg = statement->GetLastErrorMsg();
        if (err == E_SQLITE_BUSY || err == E_SQLITE_LOCKED) {
            Reportor::ReportFault(RdbFaultEvent(RdbFaultType::FT_CURD, err, config_.GetBundleName(), "ComBusy"));
        }
        LOG_ERROR("failed. [%{public}zu, %{public}s, %{public}d]", id, SqliteUtils::Anonymous(name_).c_str(), err);
        return rdbErr;
    }
    return RdbErr{ E_OK };
}

/**
* Begins a transaction in EXCLUSIVE mode.
*/
RdbErr RdbStoreImpl::CommitWithDetail()
{
    auto pool = GetPool();
    if (pool == nullptr) {
        return RdbErr{ E_ALREADY_CLOSED };
    }
    if (isReadOnly_ || (config_.GetDBType() == DB_VECTOR)) {
        return RdbErr{ E_NOT_SUPPORT };
    }
    std::lock_guard<std::mutex> lockGuard(pool->GetTransactionStackMutex());
    size_t id = pool->GetTransactionStack().size();

    if (pool->GetTransactionStack().empty()) {
        return RdbErr{ E_OK };
    }
    BaseTransaction transaction = pool->GetTransactionStack().top();
    bool outer = (id == 1);
    std::string sqlStr = transaction.GetCommitStr();
    if (sqlStr.size() <= 1) {
        LOG_WARN("[%{public}zu, %{public}s, %{public}s]", id, SqliteUtils::Anonymous(name_).c_str(),
            SqliteUtils::SqlAnonymous(sqlStr).c_str());
        pool->GetTransactionStack().pop();
        auditLogger_.OnTransaction(config_.GetPath(), "COMMIT", E_OK, outer);
        return RdbErr{ E_OK };
    }
    RdbErr err = ExecuteCommitStatement(sqlStr, id, outer);
    if (err.code != E_OK) {
        auditLogger_.OnTransaction(config_.GetPath(), "COMMIT", err.code, outer);
        return err;
    }
    pool->GetTransactionStack().pop();
    if (pool->GetTransactionStack().empty()) {
        pool->SetInTransaction(false);
    } else {
        LOG_WARN("[%{public}zu, %{public}s, %{public}d]", id, SqliteUtils::Anonymous(name_).c_str(), err.code);
    }
    auditLogger_.OnTransaction(config_.GetPath(), "COMMIT", E_OK, outer);
    return RdbErr{ E_OK };
}

RdbErr RdbStoreImpl::CommitWithDetail(int64_t trxId)
{
    return ExecuteByTrxId(COMMIT_TRANSACTION_SQL, trxId, true);
}

bool RdbStoreImpl::IsInTransaction()
{
    if (isReadOnly_ || (config_.GetDBType() == DB_VECTOR)) {
        return false;
    }
    auto pool = GetPool();
    if (pool == nullptr) {
        return false;
    }
    return pool->IsInTransaction();
}

RdbErr RdbStoreImpl::CheckAttach(const std::string &sql)
{
    size_t index = sql.find_first_not_of(' ');
    if (index == std::string::npos) {
        return RdbErr{ E_OK };
    }

    /* The first 3 characters can determine the type */
    std::string sqlType = sql.substr(index, 3);
    sqlType = SqliteUtils::StrToUpper(sqlType);
    if (sqlType != "ATT") {
        return RdbErr{ E_OK };
    }
    Suspender suspender(Suspender::SQL_LOG);
    auto [err, statement] = GetStatement(GlobalExpr::PRAGMA_JOUR_MODE_EXP);
    if (statement == nullptr) {
        return err;
    }

    int errCode = statement->Execute();
    if (errCode != E_OK) {
        LOG_ERROR("RdbStoreImpl CheckAttach fail to get journal mode : %{public}d", errCode);
        err.code = errCode;
        err.msg = statement->GetLastErrorMsg();
        return err;
    }
    auto [errorCode, valueObject] = statement->GetColumn(0);
    if (errorCode != E_OK) {
        LOG_ERROR("RdbStoreImpl CheckAttach fail to get journal mode : %{public}d", errorCode);
        err.code = errorCode;
        err.msg = statement->GetLastErrorMsg();
        return err;
    }
    auto journal = std::get_if<std::string>(&valueObject.value);
    auto journalMode = SqliteUtils::StrToUpper((journal == nullptr) ? "" : *journal);
    if (journalMode == RdbStoreConfig::DB_DEFAULT_JOURNAL_MODE) {
        LOG_ERROR("RdbStoreImpl attach is not supported in WAL mode");
        return RdbErr{ E_NOT_SUPPORTED_ATTACH_IN_WAL_MODE };
    }
    return RdbErr{ E_OK };
}

bool RdbStoreImpl::IsOpen() const
{
    return isOpen_;
}

std::string RdbStoreImpl::GetPath()
{
    return path_;
}

bool RdbStoreImpl::IsReadOnly() const
{
    return isReadOnly_;
}

bool RdbStoreImpl::IsMemoryRdb() const
{
    return isMemoryRdb_;
}

std::string RdbStoreImpl::GetName()
{
    return name_;
}

void RdbStoreImpl::DoCloudSync()
{
    auto pool = TaskExecutor::GetInstance().GetExecutor();
    if (pool == nullptr) {
        return;
    }
    auto interval =
        std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::milliseconds(INTERVAL));
    pool->Schedule(interval, [param = syncerParam_]() {
        DistributedRdb::RdbService::Option option = { DistributedRdb::TIME_FIRST, 0, true, true, false, false };
        auto memo = AbsRdbPredicates("").GetDistributedPredicates();
        InnerSync(param, option, memo, nullptr);
    });
}

int32_t RdbStoreImpl::InitOwner(int version, RdbOpenCallback &openCallback)
{
    int32_t errCode = SetSecurityLabel(config_);
    if (errCode != E_OK) {
        return errCode;
    }
    (void)ExchangeSlaverToMaster();
    SwitchOver(true);
    errCode = ProcessOpenCallback(version, openCallback);
    SwitchOver(false);
    if (errCode != E_OK) {
        LOG_ERROR("Callback fail, path:%{public}s code:%{public}d", SqliteUtils::Anonymous(path_).c_str(), errCode);
    }
    return errCode;
}

std::pair<RdbErr, int64_t> RdbStoreImpl::ExecuteBatchInsert(const std::shared_ptr<ConnectionPool> &pool,
    const std::shared_ptr<Connection> &conn, const SqliteSqlBuilder::BatchRefSqls &executeSqlArgs,
    const std::string &table)
{
    for (const auto &[sql, bindArgs] : executeSqlArgs) {
        auto [err, statement] = GetStatement(sql, conn);
        if (statement == nullptr) {
            LOG_ERROR("statement is nullptr, errCode:0x%{public}x, args:%{public}zu, table:%{public}s, "
                      "app self can check the SQL",
                err.code, bindArgs.size(), SqliteUtils::Anonymous(table).c_str());
            return { RdbErr{ E_OK }, -1 };
        }
        auto [execErr, execRows] = ExecuteBatchArgs(pool, statement, bindArgs, table);
        if (execRows < 0) {
            return { execErr, -1 };
        }
    }
    return { RdbErr{ E_OK }, 0 };
}

std::pair<RdbErr, int64_t> RdbStoreImpl::ExecuteBatchArgs(const std::shared_ptr<ConnectionPool> &pool,
    const Stmt &statement, const std::vector<std::vector<SqliteSqlBuilder::RefValue>> &bindArgs,
    const std::string &table)
{
    for (const auto &args : bindArgs) {
        auto errCode = statement->Execute(args);
        if (errCode == E_SQLITE_LOCKED || errCode == E_SQLITE_BUSY) {
            pool->Dump(true, "BATCH");
            return { RdbErr{ errCode, statement->GetLastErrorMsg() }, -1 };
        }
        if (errCode != E_OK) {
            LOG_ERROR("failed, errCode:%{public}d,args:%{public}zu,table:%{public}s,app self can check the SQL",
                errCode, bindArgs.size(), SqliteUtils::Anonymous(table).c_str());
            return { RdbErr{ E_OK }, -1 };
        }
    }
    return { RdbErr{ E_OK }, 0 };
}

// patch-exercise round 19 marker 1/3 — removed before git apply -R
// patch-exercise round 19 marker 2/3 — removed before git apply -R
// patch-exercise round 19 marker 3/3 — removed before git apply -R
void RdbStoreImpl::ExchangeCallbackImpl(const RdbStoreConfig &config, std::weak_ptr<ConnectionPool> connPool,
    std::shared_ptr<SlaveStatus> slaveStatus)
{
    if (slaveStatus == nullptr || *slaveStatus == SlaveStatus::DB_CLOSING) {
        LOG_WARN("skip exchange flatten, slave status is unavailable");
        return;
    }
    auto lockFile = SqliteUtils::GetBinlogFolderPath(config) + SqliteUtils::BINLOG_LOCK_FILE_SUFFIX;
    RdbSecurityManager::KeyFiles lock(lockFile);
    int32_t retry = 0;
    while (lock.Lock(false) != E_OK) {
        if (++retry > EXCHANGE_LOCK_RETRY_TIMES) {
            LOG_WARN("binlog replay is running, defer flatten for %{public}s",
                SqliteUtils::Anonymous(config.GetPath()).c_str());
            return;
        }
        usleep(EXCHANGE_LOCK_RETRY_INTERVAL_US);
    }
    auto cfg = config;
    cfg.SetCreateNecessary(false);
    auto [result, conn] = CreateWritableConn(cfg, connPool);
    if (result != E_OK || conn == nullptr) {
        LOG_ERROR("flatten create writable conn failed, err:%{public}d, %{public}s", result,
            SqliteUtils::Anonymous(cfg.GetPath()).c_str());
        lock.Unlock();
        return;
    }
    (void)conn->Backup({}, {}, false, slaveStatus);
    lock.Unlock();
    LOG_INFO("flatten task finish, %{public}s", SqliteUtils::Anonymous(cfg.GetPath()).c_str());
}

bool RdbStoreImpl::IsInvalidDistributedConfig(const DistributedRdb::DistributedConfig &distributedConfig)
{
    if (distributedConfig.assetConflictPolicy != DistributedRdb::AssetConflictPolicy::CONFLICT_POLICY_TEMP_PATH) {
        return false;
    }
    return distributedConfig.assetTempPath.empty() || distributedConfig.assetTempPath.find("../") != std::string::npos;
}

std::pair<int, PrimaryAndReplicaInfo> RdbStoreImpl::GetPrimaryReplicaInfo(const std::vector<std::string> &tableNames)
{
    if (tableNames.size() > MAX_PRIMARY_REPLICA_INFO_TABLES) {
        LOG_ERROR("GetPrimaryReplicaInfo: tableNames size %{public}zu exceeds limit %{public}zu",
            tableNames.size(), MAX_PRIMARY_REPLICA_INFO_TABLES);
        return { E_INVALID_ARGS, {} };
    }
    if (isReadOnly_ || isMemoryRdb_ || config_.GetDBType() == DB_VECTOR) {
        return { E_NOT_SUPPORT, {} };
    }
    if (config_.GetHaMode() == HAMode::SINGLE) {
        return { E_NOT_SUPPORT, {} };
    }
    auto pool = GetPool();
    if (pool == nullptr) {
        return { E_ALREADY_CLOSED, {} };
    }
    auto [connErr, conn] = GetConn(false);
    if (conn == nullptr) {
        return { connErr.code, {} };
    }

    auto [diagErr, info] = conn->GetPrimaryAndReplicaInfo(tableNames);
    if (diagErr != E_OK) {
        LOG_ERROR("GetPrimaryReplicaInfo failed, err: %{public}d", diagErr);
        return { diagErr, std::move(info) };
    }

    int64_t primaryLastModifyTime = info.GetPrimaryLastModifyTime();
    int64_t replicaLastModifyTime = info.GetReplicaLastModifyTime();

    LOG_INFO("GetPrimaryReplicaInfo: primaryDb.mtime=%{public}" PRId64 ", primaryWal.mtime=%{public}" PRId64 ", "
        "replicaDb.mtime=%{public}" PRId64 ", replicaWal.mtime=%{public}" PRId64 ", binlog.exist=%{public}d, "
        "binlog.lastModifyTime=%{public}" PRId64 ", "
        "primaryLastModifyTime=%{public}" PRId64 ", replicaLastModifyTime=%{public}" PRId64,
        info.primaryInfo.dbInfo.mtime,
        info.primaryInfo.walInfo.mtime,
        info.replicaInfo.dbInfo.mtime,
        info.replicaInfo.walInfo.mtime,
        info.binlogInfo.exist,
        info.binlogInfo.lastModifyTime,
        primaryLastModifyTime,
        replicaLastModifyTime);

    return { diagErr, std::move(info) };
}
} // namespace OHOS::NativeRdb
