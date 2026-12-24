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
#include "connection.h"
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
constexpr size_t MAX_PRIMARY_REPLICA_INFO_TABLES = 16;

TransAcquireGuard::~TransAcquireGuard()
{
    if (releaseNow) {
        MarkHeldConnsNonRecyclable();
    }
    heldConns.clear();
    if (pool != nullptr) {
        pool->EnableTrans();
    }
}

void TransAcquireGuard::MarkHeldConnsNonRecyclable() const
{
    for (const auto &c : heldConns) {
        if (c != nullptr) {
            c->SetIsRecyclable(false);
        }
    }
}

std::pair<int32_t, TransAcquireGuard> TransAcquireGuard::FromPool(std::shared_ptr<ConnectionPool> pool)
{
    TransAcquireGuard guard;
    if (pool == nullptr) {
        return { E_OK, std::move(guard) };
    }
    auto [waitErr, heldConns] = pool->AcquireAndDisableTrans(std::chrono::seconds(2));
    if (waitErr != E_OK) {
        return { waitErr, std::move(guard) };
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
    if (isReadOnly_ || isMemoryRdb_ || config_.IsCustomEncryptParam() || (config_.GetRoleType() != OWNER)) {
        return E_OK;
    }
    if (config_.GetEnableSemanticIndex()) {
        SetKnowledgeSchema();
    }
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
    auto [err, conn] = GetConn(false);
    if (err.code == E_OK && conn != nullptr) {
        conn->RegisterReplayCallback(config_, nullptr);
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
