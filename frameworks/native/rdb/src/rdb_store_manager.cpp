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
#define LOG_TAG "RdbStoreManager"
#include "rdb_store_manager.h"

#include <cinttypes>
#include <sstream>

#include "logger.h"
#include "rdb_errno.h"
#include "rdb_fault_hiview_reporter.h"
#include "rdb_fault_injector.h"
#include "rdb_manager.h"
#include "rdb_radar_reporter.h"
#include "rdb_store_decorator.h"
#include "rdb_store_impl.h"
#include "rdb_time_utils.h"
#include "restricted_db_manager.h"
#include "security_policy.h"
#include "sqlite_global_config.h"
#include "sqlite_utils.h"
#include "string_utils.h"
#include "task_executor.h"

namespace OHOS {
namespace NativeRdb {
using namespace OHOS::Rdb;
using Reportor = RdbFaultHiViewReporter;
using RdbMgr = DistributedRdb::RdbManager;
// Inject-and-return guard for the open paths (GetRdbStore/GetRdb): on a hit
// the open fails before the database is touched, and GetRdbStore also
// reports the corruption code through its out parameter. Gated by the
// root-build switch (relational_store.gni): with RDB_FAULT_INJECTION_ENABLE
// undefined in user builds the guard expands to nothing and the open
// proceeds as if unconfigured.
#ifdef RDB_FAULT_INJECTION_ENABLE
#define RDB_MANAGER_OPEN_INJECT_GUARD(...) \
    if (ShouldInjectOpenError(path)) { \
        __VA_ARGS__; \
        return nullptr; \
    }
// One open decision on a short-lived injector (see ShouldInjectOpenError):
// the verdict and its budget naturally reset per open cycle.
#define RDB_MANAGER_OPEN_INJECT_VERDICT(path) RdbFaultInjector(path).ConsumeOpen()
#else
#define RDB_MANAGER_OPEN_INJECT_GUARD(...)
#define RDB_MANAGER_OPEN_INJECT_VERDICT(path) false
#endif
__attribute__((used))
const bool RdbStoreManager::regCollector_ = RdbFaultHiViewReporter::RegCollector(RdbStoreManager::Collector);
RdbStoreManager &RdbStoreManager::GetInstance()
{
    static RdbStoreManager manager;
    return manager;
}

RdbStoreManager::~RdbStoreManager()
{
    Clear();
}

RdbStoreManager::RdbStoreManager() : configCache_(BUCKET_MAX_SIZE), promiseInfoCache_(PROMISEINFO_CACHE_SIZE)
{
}

std::shared_ptr<RdbStoreImpl> RdbStoreManager::GetStoreFromCache(
    const std::string &path, const RdbStoreConfig &config, int &errCode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    std::shared_ptr<RdbStoreImpl> rdbStore = nullptr;
    auto it = storeCache_.find(path);
    if (it == storeCache_.end()) {
        // Fault-injection mock: the decorator is the default store object.
        rdbStore = std::make_shared<RdbStoreDecorator>(config);
        storeCache_[path] = rdbStore;
        return rdbStore;
    }

    rdbStore = it->second.lock();
    if (rdbStore == nullptr) {
        rdbStore = std::make_shared<RdbStoreDecorator>(config);
        storeCache_[path] = rdbStore;
        return rdbStore;
    }

    const auto &cachedConfig = rdbStore->GetConfig();
    if (!(cachedConfig == config)) {
        auto log = RdbStoreConfig::FormatCfg(cachedConfig, config);
        LOG_WARN("Diff config! app[%{public}s:%{public}s] path[%{public}s] cfg[%{public}s]",
            config.GetBundleName().c_str(), config.GetModuleName().c_str(), SqliteUtils::Anonymous(path).c_str(),
            log.c_str());
        Reportor::ReportFault(RdbFaultDbFileEvent(RdbFaultType::FT_OPEN, E_CONFIG_INVALID_CHANGE, config, log));
        if (cachedConfig.HasVectorSecurityConflict(config) || cachedConfig.IsMemoryRdb() || config.IsMemoryRdb() ||
            config.GetVersion() >= ConfigVersion::INVALID_CONFIG_CHANGE_NOT_ALLOWED ||
            cachedConfig.GetVersion() >= ConfigVersion::INVALID_CONFIG_CHANGE_NOT_ALLOWED ||
            ((cachedConfig.GetReplicaPath() != config.GetReplicaPath() ||
            cachedConfig.GetBinlogFileSize() != config.GetBinlogFileSize()) &&
            config.GetHaMode() != HAMode::SINGLE)) {
            errCode = E_CONFIG_INVALID_CHANGE;
            rdbStore = nullptr;
            return rdbStore;
        }
        rdbStore = std::make_shared<RdbStoreDecorator>(config);
        storeCache_[path] = rdbStore;
    }
    return rdbStore;
}

// Fault-injection mock, open path in default error mode: return the
// corruption error directly without opening, repairing or rebuilding;
// the code flows through the existing corruption callback and fault
// reporting chain. The verdict macro runs a short-lived injector so the
// decision (and the open budget) is naturally per open cycle, and folds
// to an inline miss in user builds.
bool RdbStoreManager::ShouldInjectOpenError(const std::string &path)
{
    return RDB_MANAGER_OPEN_INJECT_VERDICT(path);
}

bool RdbStoreManager::IsSilentAccessibleDb(const RdbStoreConfig &config)
{
    if (config.IsLocalOnly()) {
        return false;
    }
    if (config.GetSilentAccessibleStatus() == SilentAccessibleStatus::SUPPORT) {
        return true;
    }
    return config.GetSilentAccessibleStatus() == SilentAccessibleStatus::UNKNOWN &&
        silentProxyManager_.IsSupportSilent(config.GetBundleName(), config.GetName()).second;
}

std::shared_ptr<RdbStore> RdbStoreManager::GetRdbStore(
    const RdbStoreConfig &config, int &errCode, int version, RdbOpenCallback &openCallback)
{
    std::string path;
    errCode = SqliteGlobalConfig::GetDbPath(config, path);
    if (errCode != E_OK) {
        return nullptr;
    }
    errCode = CheckConfig(config, path);
    if (errCode != E_OK) {
        return nullptr;
    }
    // Fault-injection mock, open path in default error mode (see
    // ShouldInjectOpenError).
    RDB_MANAGER_OPEN_INJECT_GUARD(errCode = E_SQLITE_CORRUPT)
    std::shared_ptr<RdbStoreImpl> rdbStore = nullptr;
    RdbStoreConfig modifyConfig = config;
    if (config.GetRoleType() == OWNER && IsConfigInvalidChanged(path, modifyConfig)) {
        errCode = E_CONFIG_INVALID_CHANGE;
        rdbStore = nullptr;
        return rdbStore;
    }
    rdbStore = GetStoreFromCache(path, modifyConfig, errCode);
    if (rdbStore == nullptr) {
        return rdbStore;
    }
    // Determine if ACL is needed based on searchable and silent accessible status
    // If silent accessible status is UNKNOWN, use proxy manager's result
    // If configured to SUPPORT, always need ACL
    // If configured to NOSUPPORT, never need ACL
    // If it is a distributeddata request, never need ACL
    // If it is a local-only database, never need ACL
    bool isSilentAccessible = IsSilentAccessibleDb(config);
    bool isNeedAcl = (RdbMgr::GetInstance().IsProxy()) && (config.GetRoleType() == OWNER) &&
                    (!config.IsLocalOnly()) && (config.IsSearchable() || isSilentAccessible);
    errCode = rdbStore->Init(version, openCallback, isNeedAcl, isSilentAccessible);
    if (errCode != E_OK) {
        if (modifyConfig.IsEncrypt() != config.IsEncrypt()) {
            rdbStore = nullptr;
            rdbStore = GetStoreFromCache(path, config, errCode);
            if (rdbStore == nullptr) {
                return rdbStore;
            }
            errCode = rdbStore->Init(version, openCallback, isNeedAcl, isSilentAccessible);
        }
        if (errCode != E_OK || rdbStore == nullptr) {
            rdbStore = nullptr;
            return rdbStore;
        }
    }

    if (!rdbStore->GetConfig().IsMemoryRdb()) {
        configCache_.Set(path, GetSyncParam(rdbStore->GetConfig()));
    }
    CheckDBVisitor(config.GetName());
    return rdbStore;
}

void RdbStoreManager::CheckDBVisitor(const std::string &storeName)
{
    auto task = [storeName]() {
        if (!RestrictedDBManager::GetInstance().IsTargetDB(storeName)) {
            return;
        }
        std::string caller = RdbMgr::GetInstance().GetSelfBundleName();
        bool isIllegalAccess = RestrictedDBManager::GetInstance().IsDbAccessOutOfBounds(caller);
        if (isIllegalAccess) {
            LOG_ERROR("database visitor:%{public}s.", caller.c_str());
            Reportor::ReportFault(RdbFaultEvent(RdbFaultType::VISITOR_FAULT, E_DFX_VISITOR_VERIFY_FAULT, caller,
                "database visitor is not target process"));
        }
    };

    auto poolTask = TaskExecutor::GetInstance().GetExecutor();
    if (poolTask != nullptr) {
        poolTask->Execute(task);
    } else {
        task();
    }
}

std::shared_ptr<RdbStore> RdbStoreManager::GetRdb(const RdbStoreConfig &config)
{
    std::string path;
    int errCode = SqliteGlobalConfig::GetDbPath(config, path);
    if (errCode != E_OK) {
        return nullptr;
    }
    // Open path in default error mode (see ShouldInjectOpenError).
    RDB_MANAGER_OPEN_INJECT_GUARD()
    std::lock_guard<std::mutex> lock(mutex_);
    std::shared_ptr<RdbStoreImpl> rdbStore = nullptr;
    auto it = storeCache_.find(path);
    if (it == storeCache_.end()) {
        return nullptr;
    }

    rdbStore = it->second.lock();
    if (rdbStore == nullptr || rdbStore->GetInitStatus() != E_OK) {
        return nullptr;
    }
    return rdbStore;
}

bool RdbStoreManager::IsConfigInvalidChanged(const std::string &path, RdbStoreConfig &config)
{
    if (config.IsMemoryRdb()) {
        return false;
    }
    if (config.GetBundleName().empty()) {
        LOG_WARN("no bundleName");
        return false;
    }
    Param lastParam = GetSyncParam(config);
    if (!configCache_.Get(path, lastParam) && GetParamFromService(lastParam) != E_OK) {
        LOG_WARN("Not found config cache, path: %{public}s", SqliteUtils::Anonymous(path).c_str());
        return false;
    };
    configCache_.Set(path, lastParam);
    // The lastParam is possible that the same named db parameters of different paths when GetParamFromService
    if (lastParam.customDir_ != config.GetCustomDir() || lastParam.hapName_ != config.GetModuleName() ||
        lastParam.area_ != config.GetArea()) {
        std::stringstream ss;
        ss << "Diff db with the same name! customDir:" << SqliteUtils::Anonymous(lastParam.customDir_).c_str() << "->"
           << SqliteUtils::Anonymous(config.GetCustomDir()).c_str()
           << ", hapName:" << SqliteUtils::Anonymous(lastParam.hapName_).c_str() << "->"
           << SqliteUtils::Anonymous(config.GetModuleName()).c_str() << ", area:" << lastParam.area_ << "->"
           << config.GetArea();
        LOG_WARN("%{public}s", ss.str().c_str());
        Reportor::ReportFault(RdbFaultDbFileEvent(RdbFaultType::FT_OPEN, E_CONFIG_INVALID_CHANGE, config, ss.str()));
        return false;
    }
    if (config.GetSecurityLevel() != SecurityLevel::LAST &&
        static_cast<int32_t>(config.GetSecurityLevel()) < lastParam.level_) {
        LOG_WARN("Illegal change, storePath:%{public}s, securityLevel: %{public}d -> %{public}d",
            SqliteUtils::Anonymous(path).c_str(), lastParam.level_, static_cast<int32_t>(config.GetSecurityLevel()));
    }

    if (lastParam.isEncrypt_ != config.IsEncrypt()) {
        LOG_WARN("Reset encrypt, storePath %{public}s, input:%{public}d  original:%{public}d",
            SqliteUtils::Anonymous(path).c_str(), config.IsEncrypt(), lastParam.isEncrypt_);
        config.SetEncryptStatus(lastParam.isEncrypt_);
        config.SetAllowRebuild(false);
    }
    return false;
}

DistributedRdb::RdbSyncerParam RdbStoreManager::GetSyncParam(const RdbStoreConfig &config)
{
    DistributedRdb::RdbSyncerParam syncerParam;
    syncerParam.bundleName_ = config.GetBundleName();
    syncerParam.hapName_ = config.GetModuleName();
    syncerParam.storeName_ = config.GetName();
    syncerParam.customDir_ = config.GetCustomDir();
    syncerParam.area_ = config.GetArea();
    syncerParam.level_ = static_cast<int32_t>(config.GetSecurityLevel());
    syncerParam.isEncrypt_ = config.IsEncrypt();
    syncerParam.isAutoClean_ = config.GetAutoClean();
    syncerParam.isAutoCleanDevice_ = config.GetAutoCleanDevice();
    syncerParam.isSearchable_ = config.IsSearchable();
    syncerParam.dumpStackOnFileDeletion_ = config.IsDumpStackOnFileDeletionEnabled();
    syncerParam.roleType_ = config.GetRoleType();
    syncerParam.haMode_ = config.GetHaMode();
    syncerParam.tokenIds_ = config.GetPromiseInfo().tokenIds_;
    syncerParam.uids_ = config.GetPromiseInfo().uids_;
    syncerParam.user_ = config.GetPromiseInfo().user_;
    syncerParam.permissionNames_ = config.GetPromiseInfo().permissionNames_;
    syncerParam.subUser_ = config.GetSubUser();
    syncerParam.isLocalOnly_ = config.IsLocalOnly();
    syncerParam.replicaPath_ = config.GetReplicaPath();
    syncerParam.binlogFileSize_ = config.GetBinlogFileSize();
    return syncerParam;
}

int32_t RdbStoreManager::GetParamFromService(DistributedRdb::RdbSyncerParam &param)
{
    auto [err, service] = RdbMgr::GetInstance().GetRdbService(param);
    if (err == E_NOT_SUPPORT) {
        return E_ERROR;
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
                RdbFaultEvent(RdbFaultType::FT_CURD, err.code, config_.GetBundleName(),
                    "RollBusy, errMsg:" + err.msg));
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
            Reportor::ReportFault(
                RdbFaultEvent(RdbFaultType::FT_CURD, err.code, config_.GetBundleName(),
                    "RollBusy, errMsg:" + err.msg));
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
                RdbFaultEvent(RdbFaultType::FT_CURD, rdbErr.code, config_.GetBundleName(),
                    "ComBusy, errMsg:" + rdbErr.msg));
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
            Reportor::ReportFault(
                RdbFaultEvent(RdbFaultType::FT_CURD, err, config_.GetBundleName(),
                    "ComBusy, errMsg:" + rdbErr.msg));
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
// round 4 comment one
// round 4 comment two
// round 4 comment three

} // namespace NativeRdb
} // namespace OHOS
