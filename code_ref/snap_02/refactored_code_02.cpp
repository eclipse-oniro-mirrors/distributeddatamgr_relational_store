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

/*
 * Copyright (c) 2022-2026 Huawei Device Co., Ltd.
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

#define LOG_TAG "SqliteConnection"
#include "sqlite_connection.h"

#include <dlfcn.h>
#include <securec.h>
#include <sqlite3sym.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cerrno>
#include <memory>
#include <sstream>
#include <string>

#include "global_resource.h"
#include "logger.h"
#include "rdb_audit_logger_manager.h"
#include "rdb_db_logger_manager.h"
#include "rdb_errno.h"
#include "rdb_fault_hiview_reporter.h"
#include "rdb_icu_manager.h"
#include "rdb_local_db_observer.h"
#include "rdb_manager.h"
#include "rdb_platform.h"
#include "rdb_security_manager.h"
#include "rdb_service.h"
#include "rdb_sql_log.h"
#include "rdb_sql_statistic.h"
#include "rdb_sql_utils.h"
#include "rdb_store_config.h"
#include "rdb_time_utils.h"
#include "relational/relational_store_sqlite_ext.h"
#include "relational_store_client.h"
#include "sqlite3.h"
#include "sqlite_default_function.h"
#include "sqlite_errno.h"
#include "sqlite_global_config.h"
#include "sqlite_utils.h"
#include "string_utils.h"
#include "suspender.h"
#include "task_executor.h"
#include "value_object.h"

namespace OHOS {
namespace NativeRdb {
using namespace OHOS::Rdb;
using namespace std::chrono;
using RdbKeyFile = RdbSecurityManager::KeyFileType;
using Reportor = RdbFaultHiViewReporter;
constexpr const char *INTEGRITIES[] = { nullptr, "PRAGMA quick_check", "PRAGMA integrity_check" };
constexpr const char *QUERY_TABLE_COUNT_SQL = "SELECT COUNT(*) FROM sqlite_master WHERE type='table'";
constexpr const char *QUERY_USER_TABLE_COUNT_SQL = "SELECT COUNT(*) FROM sqlite_master WHERE type='table'"
    " AND NAME NOT IN ('naturalbase_rdb_aux_metadata', 'ddms_data_search_aux_config',"
    " 'sqlite_stat1', 'sqlite_sequence')";
constexpr const char *QUERY_INDEX_COUNT_SQL = "SELECT COUNT(*) FROM sqlite_master WHERE type='index'";
constexpr SqliteConnection::Suffix SqliteConnection::FILE_SUFFIXES[];
constexpr int SqliteConnection::DEFAULT_BUSY_TIMEOUT_MS;
constexpr int SqliteConnection::BACKUP_PAGES_PRE_STEP; // 1024 * 4 * 12800 == 50m
constexpr int SqliteConnection::BACKUP_PRE_WAIT_TIME;
constexpr int SqliteConnection::RESTORE_PRE_WAIT_TIME;
constexpr ssize_t SqliteConnection::SLAVE_WAL_SIZE_LIMIT;
constexpr ssize_t SqliteConnection::SLAVE_INTEGRITY_CHECK_LIMIT;
constexpr uint32_t SqliteConnection::NO_ITER;
constexpr unsigned short SqliteConnection::BINLOG_FILE_NUMS_LIMIT;
constexpr uint32_t SqliteConnection::DB_INDEX;
constexpr uint32_t SqliteConnection::WAL_INDEX;
constexpr int32_t SERVICE_GID = 3012;
constexpr int32_t BINLOG_FILE_REPLAY_LIMIT = 128;
constexpr int32_t BINLOG_FILE_NOTIFY_LIMIT = 30;
constexpr int64_t BINLOG_REPLAY_REPORT_TIME = 15 * 60 * 1000; // ms
constexpr int64_t BINLOG_REPLAY_RETRY_WAIT = 5000; // wait 5s before retrying a busy replay
ConcurrentMap<uint64_t, Connection::ReplayCallBack> SqliteConnection::replayCallback_ = {};
__attribute__((used))
const int32_t SqliteConnection::regCreator_ = Connection::RegisterCreator(DB_SQLITE, SqliteConnection::Create);
__attribute__((used))
const int32_t SqliteConnection::regRepairer_ = Connection::RegisterRepairer(DB_SQLITE, SqliteConnection::Repair);
__attribute__((used))
const int32_t SqliteConnection::regDeleter_ = Connection::RegisterDeleter(DB_SQLITE, SqliteConnection::Delete);
__attribute__((used))
const int32_t SqliteConnection::regRenamer_ =
    Connection::RegisterRenamer(DB_SQLITE, SqliteConnection::Rename);
__attribute__((used))
const int32_t SqliteConnection::regCollector_ = Connection::RegisterCollector(DB_SQLITE, SqliteConnection::Collect);
__attribute__((used)) const int32_t SqliteConnection::regGetDbFileser_ =
    Connection::RegisterGetDbFileser(DB_SQLITE, SqliteConnection::GetDbFiles);
__attribute__((used)) const int32_t SqliteConnection::regReplicaChecker_ =
    Connection::RegisterReplicaChecker(DB_SQLITE, SqliteConnection::CheckReplicaIntegrity);
__attribute__((used)) const int32_t SqliteConnection::regDbClientCleaner_ =
    GlobalResource::RegisterClean(GlobalResource::DB_CLIENT, SqliteConnection::ClientCleanUp);
__attribute__((used)) const int32_t SqliteConnection::regOpenSSLCleaner_ =
    GlobalResource::RegisterClean(GlobalResource::OPEN_SSL, SqliteConnection::OpenSSLCleanUp);
__attribute__((used)) const int32_t SqliteConnection::regRekeyExcuter_ =
    Connection::RegisterRekeyExcuter(DB_SQLITE, SqliteConnection::RekeyEx);

std::pair<int32_t, std::shared_ptr<Connection>> SqliteConnection::Create(const RdbStoreConfig &config, bool isWrite)
{
    std::pair<int32_t, std::shared_ptr<Connection>> result = { E_ERROR, nullptr };
    auto &[errCode, conn] = result;
    std::tie(errCode, conn) = InnerCreate(config, isWrite, true);
    return result;
}

int32_t SqliteConnection::Delete(const RdbStoreConfig &config)
{
    auto path = config.GetPath();
    auto binlogFolder = SqliteUtils::GetBinlogFolderPath(config);
    size_t num = SqliteUtils::DeleteFolder(binlogFolder);
    if (num > 0 && SqliteUtils::IsSupportBinlog(config)) {
        LOG_INFO("removed %{public}zu binlog related items", num);
    }
    auto slavePath = SqliteUtils::GetSlavePath(config);
    Delete(slavePath);
    Delete(path);
    return E_OK;
}

int32_t SqliteConnection::Rename(const RdbStoreConfig &config, const std::string &tmpPath,
    const std::string &backupPath)
{
    auto path = config.GetPath();
    // Delete stale aux files before rename. In restore flow the old db is being replaced,
    // so losing its wal/shm is acceptable. This avoids stale wal/shm lingering alongside
    // the new db if delete is interrupted after rename success, which would cause SQLite to
    // apply stale wal frames to the new db on next open.
    for (const auto &suffix : FILE_SUFFIXES) {
        if (suffix.suffix_[0] != '\0') {
            SqliteUtils::DeleteFile(path + suffix.suffix_);
        }
    }
    if (!SqliteUtils::RenameFile(tmpPath, path)) {
        return E_ERROR;
    }
    // delete binlog after rename success (avoid losing binlog if interrupted before rename)
    auto binlogFolder = SqliteUtils::GetBinlogFolderPath(config);
    size_t num = SqliteUtils::DeleteFolder(binlogFolder);
    if (num > 0 && SqliteUtils::IsSupportBinlog(config)) {
        LOG_INFO("removed %{public}zu binlog related items", num);
    }
    auto slavePath = SqliteUtils::GetSlavePath(path);
    if (slavePath != backupPath) {
        Delete(slavePath);
    }
    return E_OK;
}

int32_t SqliteConnection::Delete(const std::string &path)
{
    for (const auto &suffix : FILE_SUFFIXES) {
        SqliteUtils::DeleteFile(path + suffix.suffix_);
    }
    return E_OK;
}

std::map<std::string, Connection::Info> SqliteConnection::Collect(const RdbStoreConfig &config)
{
    std::map<std::string, Connection::Info> collection;
    if (config.IsMemoryRdb()) {
        return collection;
    }
    std::string path;
    SqliteGlobalConfig::GetDbPath(config, path);
    for (auto &suffix : FILE_SUFFIXES) {
        if (suffix.debug_ == nullptr) {
            continue;
        }
        auto file = path + suffix.suffix_;
        std::pair<int32_t, RdbDebugInfo> fileInfo = SqliteUtils::Stat(file);
        if (fileInfo.first == E_OK) {
            collection.insert(std::pair{ suffix.debug_, fileInfo.second });
        }
    }
    RdbSecurityManager::KeyFiles keyFiles(path);
    std::string keyPath = keyFiles.GetKeyFile(RdbSecurityManager::PUB_KEY_FILE);
    std::pair<int32_t, RdbDebugInfo> fileInfo = SqliteUtils::Stat(keyPath);
    if (fileInfo.first == E_OK) {
        collection.insert(std::pair{ "key", fileInfo.second });
    }
    std::string newKeyPath = keyFiles.GetKeyFile(RdbSecurityManager::PUB_KEY_FILE_NEW_KEY);
    fileInfo = SqliteUtils::Stat(newKeyPath);
    if (fileInfo.first == E_OK) {
        collection.insert(std::pair{ "newKey", fileInfo.second });
    }
    return collection;
}

std::vector<std::string> SqliteConnection::GetDbFiles(const RdbStoreConfig &config)
{
    std::vector<std::string> dbFiles;
    if (config.IsMemoryRdb()) {
        return dbFiles;
    }
    std::string path;
    SqliteGlobalConfig::GetDbPath(config, path);
    for (auto &suffix : FILE_SUFFIXES) {
        auto file = path + suffix.suffix_;
        struct stat fileStat;
        if (stat(file.c_str(), &fileStat) == 0) {
            dbFiles.push_back(StringUtils::ExtractFileName(file));
        }
    }
    if (config.GetHaMode() == HAMode::SINGLE) {
        return dbFiles;
    }
    path = SqliteUtils::GetSlavePath(config);
    for (auto &suffix : FILE_SUFFIXES) {
        auto file = path + suffix.suffix_;
        struct stat fileStat;
        if (stat(file.c_str(), &fileStat) == 0) {
            // Push the full path: with a custom replicaPath the replica dir differs from
            // the master dir, so the file name alone cannot be located by the caller.
            dbFiles.push_back(file);
        }
    }
    return dbFiles;
}

SqliteConnection::SqliteConnection(const RdbStoreConfig &config, bool isWriteConnection, bool isSlave)
    : dbHandle_(nullptr), isWriter_(isWriteConnection), isReadOnly_(false), isSlave_(isSlave), maxVariableNumber_(0),
      config_(config)
{
    backupId_ = TaskExecutor::INVALID_TASK_ID;
}

std::pair<int32_t, std::shared_ptr<SqliteConnection>> SqliteConnection::CreateSlaveConnection(
    const RdbStoreConfig &config, SlaveOpenPolicy slaveOpenPolicy)
{
    std::pair<int32_t, std::shared_ptr<SqliteConnection>> result = { E_ERROR, nullptr };
    std::map<std::string, DebugInfo> bugInfo = Connection::Collect(config);
    bool isSlaveExist = access(config.GetPath().c_str(), F_OK) == 0;
    bool isSlaveLockExist = SqliteUtils::IsSlaveInterrupted(config_.GetPath());
    bool hasFailure = SqliteUtils::IsSlaveInvalid(config_.GetPath());
    bool walOverLimit = bugInfo.find(FILE_SUFFIXES[WAL_INDEX].debug_) != bugInfo.end() &&
                        bugInfo[FILE_SUFFIXES[WAL_INDEX].debug_].size_ > SLAVE_WAL_SIZE_LIMIT;
    LOG_INFO("slave cfg:[%{public}d,%{public}d,%{public}d,%{public}d,%{public}d,%{public}d,%{public}d]%{public}s "
             "%{public}s,[%{public}d,%{public}d,%{public}d,%{public}d,%{public}d]",
        config.GetDBType(), config.GetHaMode(), config.IsEncrypt(), config.GetArea(), config.GetSecurityLevel(),
        config.GetRoleType(), config.IsReadOnly(),
        SqliteUtils::FormatDebugInfoBrief(bugInfo, SqliteUtils::Anonymous(config.GetName())).c_str(),
        SqliteUtils::FormatDebugInfoBrief(Connection::Collect(config_), "master").c_str(), isSlaveExist,
        isSlaveLockExist, hasFailure, walOverLimit, SqliteUtils::IsSupportBinlog(config_));
    if (config.GetHaMode() == HAMode::MANUAL_TRIGGER &&
        (slaveOpenPolicy == SlaveOpenPolicy::OPEN_IF_DB_VALID &&
            (!isSlaveExist || isSlaveLockExist || hasFailure || walOverLimit))) {
        if (walOverLimit) {
            SqliteUtils::SetSlaveInvalid(config_.GetPath(), SqliteUtils::SlaveInvalidReason::OPEN_WAL_OVER_LIMIT);
            Reportor::ReportFault(RdbFaultEvent(RdbFaultType::FT_WAL_OVER_LIMIT, E_SQLITE_ERROR,
                config.GetBundleName(), "ErrorType: slaveWalOverLimit"));
        }
        return result;
    }

    if (!SqliteUtils::IsValidReplicaPath(config.GetReplicaPath())) {
        Reportor::ReportSlaveInconsistent(config_, "slave open failed, invalid replica path");
        SqliteUtils::SetSlaveInvalid(config_.GetPath(), SqliteUtils::SlaveInvalidReason::OPEN_FAILED);
        LOG_WARN("invalid replicaPath, create slave connection failed:%{public}s",
            SqliteUtils::Anonymous(config.GetReplicaPath()).c_str());
        return result;
    }

    return InnerOpenSlave(config);
}

std::pair<int32_t, std::shared_ptr<SqliteConnection>> SqliteConnection::InnerOpenSlave(const RdbStoreConfig &config)
{
    std::pair<int32_t, std::shared_ptr<SqliteConnection>> result = { E_ERROR, nullptr };
    auto &[errCode, conn] = result;
    std::shared_ptr<SqliteConnection> connection = std::make_shared<SqliteConnection>(config, true, true);
    connection->SetIsSupportBinlog(SqliteUtils::IsSupportBinlog(config_));
    errCode = connection->InnerOpen(config);
    if (errCode != E_OK) {
        SqliteUtils::SetSlaveInvalid(config_.GetPath(), SqliteUtils::SlaveInvalidReason::OPEN_FAILED);
        if (errCode == E_SQLITE_CORRUPT) {
            DeleteCorruptSlave(config.GetPath(), errCode, "InnerOpenSlave");
            // trigger mode does not require rebuild the slave
            if (config.GetHaMode() == HAMode::MANUAL_TRIGGER) {
                return result;
            }
            errCode = connection->InnerOpen(config);
            if (errCode != E_OK) {
                LOG_ERROR("reopen slave failed:%{public}d", errCode);
                return result;
            }
        } else {
            LOG_WARN(
                "open slave failed:%{public}d, %{public}s", errCode, SqliteUtils::Anonymous(config.GetPath()).c_str());
            return result;
        }
    }
    conn = connection;
    return result;
}

RdbStoreConfig SqliteConnection::GetSlaveRdbStoreConfig(const RdbStoreConfig &rdbConfig)
{
    RdbStoreConfig rdbStoreConfig(SqliteUtils::GetSlavePath(rdbConfig));
    rdbStoreConfig.SetEncryptStatus(rdbConfig.IsEncrypt());
    rdbStoreConfig.SetSearchable(rdbConfig.IsSearchable());
    rdbStoreConfig.SetIsVector(rdbConfig.IsVector());
    rdbStoreConfig.SetAutoClean(rdbConfig.GetAutoClean());
    rdbStoreConfig.SetSecurityLevel(rdbConfig.GetSecurityLevel());
    rdbStoreConfig.SetDataGroupId(rdbConfig.GetDataGroupId());
    rdbStoreConfig.SetName(SqliteUtils::GetSlavePath(rdbConfig.GetName()));
    rdbStoreConfig.SetCustomDir(rdbConfig.GetCustomDir());
    rdbStoreConfig.SetAllowRebuild(rdbConfig.GetAllowRebuild());
    rdbStoreConfig.SetReadOnly(rdbConfig.IsReadOnly());
    rdbStoreConfig.SetAutoCheck(rdbConfig.IsAutoCheck());
    rdbStoreConfig.SetCreateNecessary(rdbConfig.IsCreateNecessary());
    rdbStoreConfig.SetJournalSize(rdbConfig.GetJournalSize());
    rdbStoreConfig.SetPageSize(rdbConfig.GetPageSize());
    rdbStoreConfig.SetReadConSize(rdbConfig.GetReadConSize());
    rdbStoreConfig.SetReadTime(rdbConfig.GetReadTime());
    rdbStoreConfig.SetDBType(rdbConfig.GetDBType());
    rdbStoreConfig.SetVisitorDir(rdbConfig.GetVisitorDir());
    rdbStoreConfig.SetScalarFunctions(rdbConfig.GetScalarFunctions());
    rdbStoreConfig.SetJournalMode(rdbConfig.GetJournalMode());

    rdbStoreConfig.SetModuleName(rdbConfig.GetModuleName());
    rdbStoreConfig.SetPluginLibs(rdbConfig.GetPluginLibs());
    rdbStoreConfig.SetHaMode(rdbConfig.GetHaMode());

    rdbStoreConfig.SetCryptoParam(rdbConfig.GetCryptoParam());
    rdbStoreConfig.SetLocalOnly(rdbConfig.IsLocalOnly());
    rdbStoreConfig.SetReplicaPath(rdbConfig.GetReplicaPath());
    return rdbStoreConfig;
}

int SqliteConnection::CheckDbNotExist(const RdbStoreConfig &config, const std::string &dbPath)
{
    bool isDbFileExist = access(dbPath.c_str(), F_OK) == 0;
    if (!isDbFileExist && !config.IsCreateNecessary()) {
        int savedErrno = errno;
        auto [blockedPath, msg] = SqliteUtils::DiagnoseAccessFailure(dbPath);
        LOG_ERROR(
            "db not exist, dbPath=%{public}s, errno=%{public}d, blockedPath=%{public}s, "
            "blockedPathLen=%{public}zu, %{public}s",
            SqliteUtils::Anonymous(dbPath).c_str(), savedErrno,
            SqliteUtils::Anonymous(blockedPath).c_str(), blockedPath.size(), msg.c_str());
        Reportor::ReportFault(
            RdbFaultDbFileEvent(RdbFaultType::FT_EX_FILE, E_DB_NOT_EXIST, config,
                "db not exist, errno=" + std::to_string(savedErrno) + ", blockedPath=" + blockedPath + ", " + msg));
        return E_DB_NOT_EXIST;
    }
    return E_OK;
}

int SqliteConnection::InnerOpen(const RdbStoreConfig &config)
{
    std::string dbPath;
    auto errCode = SqliteGlobalConfig::GetDbPath(config, dbPath);
    if (errCode != E_OK) {
        return errCode;
    }
    SetTokenizer(config);

    errCode = CheckDbNotExist(config, dbPath);
    if (errCode != E_OK) {
        return errCode;
    }
    isReadOnly_ = !isWriter_ || config.IsReadOnly();
    uint32_t openFileFlags = config.IsReadOnly() ? (SQLITE_OPEN_READONLY | SQLITE_OPEN_FULLMUTEX)
                                                 : (SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX);
    if (config.IsMemoryRdb()) {
        openFileFlags |= SQLITE_OPEN_URI;
    }
    errCode = OpenDatabase(dbPath, static_cast<int>(openFileFlags));
    if (errCode != E_OK) {
        Reportor::ReportFault(RdbFaultDbFileEvent(RdbFaultType::FT_OPEN, errCode, config, "", true));
        return errCode;
    }

    maxVariableNumber_ = sqlite3_limit(dbHandle_, SQLITE_LIMIT_VARIABLE_NUMBER, -1);

    errCode = Configure(config, dbPath);
    isConfigured_ = true;
    if (errCode != E_OK) {
        return errCode;
    }

    if (isWriter_) {
        CheckIntegrityOnOpen(config);
    }
    return E_OK;
}

void SqliteConnection::CheckIntegrityOnOpen(const RdbStoreConfig &config)
{
    ValueObject checkResult{ "ok" };
    auto index = static_cast<uint32_t>(config.GetIntegrityCheck());
    if (index >= static_cast<uint32_t>(sizeof(INTEGRITIES) / sizeof(INTEGRITIES[0]))) {
        return;
    }
    auto sql = INTEGRITIES[index];
    if (sql == nullptr) {
        return;
    }
    LOG_INFO("%{public}s : %{public}s, ", sql, SqliteUtils::Anonymous(config.GetName()).c_str());
    int errCode = E_OK;
    std::tie(errCode, checkResult) = ExecuteForValue(sql);
    if (config.IsAuditEnabled()) {
        RdbAuditLoggerManager::GetInstance().OnPragma(
            config.GetPath(), sql, errCode, static_cast<std::string>(checkResult));
    }
    if (errCode == E_OK && static_cast<std::string>(checkResult) != "ok") {
        LOG_ERROR("%{public}s integrity check result is %{public}s, sql:%{public}s",
            SqliteUtils::Anonymous(config.GetName()).c_str(), static_cast<std::string>(checkResult).c_str(),
            SqliteUtils::SqlAnonymous(sql).c_str());
        auto event = Reportor::Create(config, errCode,
            static_cast<std::string>(checkResult), true);
        event.subCaseDesc = RdbSubCase::NON_FIRST_PAGE;
        Reportor::ReportCorruptedOnce(event);
        if (config.IsAuditEnabled()) {
            RdbDbLoggerManager::GetInstance().RecordCorrupt(
                config.GetPath(), errCode, 0, static_cast<std::string>(checkResult));
        }
    }
}

int32_t SqliteConnection::OpenDatabase(const std::string &dbPath, int openFileFlags)
{
    const char *option = isSlave_ && isSupportBinlog_ ? "compressvfs" : nullptr;
    int errCode = sqlite3_open_v2(dbPath.c_str(), &dbHandle_, openFileFlags, option);
    if (errCode != SQLITE_OK) {
        LOG_ERROR("fail to open database errCode=%{public}d, dbPath=%{public}s, flags=%{public}d, errno=%{public}d",
            errCode, SqliteUtils::Anonymous(dbPath).c_str(), openFileFlags, errno);
        if (isSlave_ && errCode == SQLITE_WARNING &&
            sqlite3_extended_errcode(dbHandle_) == SQLITE_WARNING_NOTCOMPRESSDB) {
            LOG_WARN("slave db is not using compress");
            return E_SQLITE_CORRUPT;
        }
        if (errCode == SQLITE_CANTOPEN) {
            auto [blockedPath, diagMsg] = SqliteUtils::DiagnoseAccessFailure(dbPath);
            // stat the actual blocked segment; when a parent dir blocks access, stat(dbPath) would
            // return zeros (unreachable), so stat blockedPath instead (fall back to dbPath if none blocked)
            std::pair<int32_t, RdbDebugInfo> blockedInfo =
                blockedPath.empty() ? SqliteUtils::Stat(dbPath) : SqliteUtils::Stat(blockedPath);
            LOG_ERROR("fail to openDB, dbPath=%{public}s, errno=%{public}d, blockedPath=%{public}s, %{public}s, "
                "[%{public}d,%{public}d,%{public}o]",
                SqliteUtils::Anonymous(dbPath).c_str(), errno,
                SqliteUtils::Anonymous(blockedPath).c_str(), diagMsg.c_str(),
                blockedInfo.second.gid_, blockedInfo.second.uid_, blockedInfo.second.mode_);
            RdbFaultDbFileEvent faultEvent(RdbFaultType::FT_OPEN, E_SQLITE_CANTOPEN, config_,
                "failed to openDB errno[ " + std::to_string(errno) + "]," +
                    SqliteUtils::GetFileStatInfo(blockedInfo.second) +
                    "blockedPath=" + blockedPath + ", " + diagMsg +
                    ", parent dir modes:" + SqliteUtils::GetParentModes(dbPath) +
                    ", procUid:" + std::to_string(GetAppUid()) +
                    ", procGid:" + std::to_string(GetGid()) +
                    ", procUmask:" + std::to_string(SqliteUtils::GetProcUmask()), true);
            faultEvent.SetSubCaseDesc(RdbSubCase::FILE_PERMISSION);
            Reportor::ReportFault(faultEvent);
        }
#if !defined(WINDOWS_PLATFORM) && !defined(MAC_PLATFORM)
        auto const pos = dbPath.find_last_of("\\/");
        if (pos != std::string::npos) {
            std::string filepath = dbPath.substr(0, pos);
            if (access(filepath.c_str(), F_OK | W_OK) != 0) {
                LOG_ERROR("The path to the database file to be created is not valid, err = %{public}d", errno);
                return E_INVALID_FILE_PATH;
            }
        }
#endif
        if (errCode == SQLITE_NOTADB) {
            Reportor::ReportFault(RdbFaultDbFileEvent(RdbFaultType::FT_OPEN, E_SQLITE_NOT_DB, config_, "", true));
        }
        return SQLiteError::ErrNo(errCode);
    }
    return E_OK;
}

int SqliteConnection::SetCustomFunctions(const RdbStoreConfig &config)
{
    customScalarFunctions_ = config.GetScalarFunctions();
    for (auto &it : customScalarFunctions_) {
        int errCode = SetCustomScalarFunction(it.first, it.second.argc_, &it.second.function_);
        if (errCode != E_OK) {
            return errCode;
        }
    }
    return E_OK;
}

static void CustomScalarFunctionCallback(sqlite3_context *ctx, int argc, sqlite3_value **argv)
{
    if (ctx == nullptr || argv == nullptr) {
        LOG_ERROR("ctx or argv is nullptr.");
        return;
    }
    auto function = static_cast<ScalarFunction *>(sqlite3_user_data(ctx));
    if (function == nullptr) {
        LOG_ERROR("function is nullptr.");
        return;
    }

    std::vector<std::string> argsVector;
    for (int i = 0; i < argc; ++i) {
        auto arg = reinterpret_cast<const char *>(sqlite3_value_text(argv[i]));
        if (arg == nullptr) {
            LOG_ERROR("arg is nullptr, index is %{public}d, errno is %{public}d", i, errno);
            sqlite3_result_null(ctx);
            return;
        }
        argsVector.emplace_back(std::string(arg));
    }

    std::string result = (*function)(argsVector);
    if (result.empty()) {
        sqlite3_result_null(ctx);
        return;
    }
    sqlite3_result_text(ctx, result.c_str(), -1, SQLITE_TRANSIENT);
}

int SqliteConnection::SetCustomScalarFunction(const std::string &functionName, int argc, ScalarFunction *function)
{
    int err = sqlite3_create_function_v2(dbHandle_, functionName.c_str(), argc, SQLITE_UTF8, function,
        &CustomScalarFunctionCallback, nullptr, nullptr, nullptr);
    if (err != SQLITE_OK) {
        LOG_ERROR("SetCustomScalarFunction errCode is %{public}d, errno is %{public}d.", err, errno);
    }
    return err;
}

int SqliteConnection::Configure(const RdbStoreConfig &config, std::string &dbPath)
{
    Suspender suspender(Suspender::SQL_STATISTIC);
    // there is a read-only dependency
    if (!config.GetCollatorLocales().empty()) {
        ConfigLocale(config.GetCollatorLocales());
    }

    auto errCode = SetPersistWal(config);
    if (errCode != E_OK) {
        return errCode;
    }

    if (config.GetRoleType() == VISITOR) {
        return E_OK;
    }

    errCode = RegDefaultFunctions(dbHandle_);
    if (errCode != E_OK) {
        return errCode;
    }

    SetBusyTimeout(DEFAULT_BUSY_TIMEOUT_MS);

    LimitPermission(config, dbPath);

    SetDwrEnable(config);

    errCode = SetPageSize(config);
    if (errCode != E_OK) {
        return errCode;
    }

    errCode = SetEncrypt(config);
    if (errCode != E_OK) {
        return errCode;
    }

    errCode = SetJournalMode(config);
    if (errCode != E_OK) {
        return errCode;
    }

    // set the user version to the wal file;
    SetWalFile(config);

    errCode = SetAutoCheckpoint(config);
    if (errCode != E_OK) {
        return errCode;
    }

    errCode = SetCustomFunctions(config);
    if (errCode != E_OK) {
        return errCode;
    }
    RegisterHookIfNecessary();
    return LoadExtension(config, dbHandle_);
}

SqliteConnection::~SqliteConnection()
{
    if (backupId_ != TaskExecutor::INVALID_TASK_ID) {
        auto pool = TaskExecutor::GetInstance().GetExecutor();
        if (pool != nullptr) {
            pool->Remove(backupId_, true);
        }
    }
    if (dbHandle_ != nullptr) {
        int errCode = sqlite3_close_v2(dbHandle_);
        if (errCode != SQLITE_OK) {
            LOG_ERROR("could not close database err = %{public}d, errno = %{public}d", errCode, errno);
        }
    }
}

std::string SqliteConnection::GetLastErrorMsg() const
{
    return std::string(sqlite3_errmsg(dbHandle_));
}

int32_t SqliteConnection::VerifyAndRegisterHook(const RdbStoreConfig &config)
{
    if (!isWriter_ || config_.IsEqualRegisterInfo(config)) {
        return E_OK;
    }
    for (auto &eventInfo : onEventHandlers_) {
        if (config.GetRegisterInfo(eventInfo.Type) && !config_.GetRegisterInfo(eventInfo.Type)) {
            config_.SetRegisterInfo(eventInfo.Type, true);
            (this->*(eventInfo.handle))();
        }
    }
    return E_OK;
}

int32_t SqliteConnection::RegisterHookIfNecessary()
{
    if (!isWriter_) {
        return E_OK;
    }
    for (auto &eventInfo : onEventHandlers_) {
        if (config_.GetRegisterInfo(eventInfo.Type)) {
            (this->*(eventInfo.handle))();
        }
    }
    return E_OK;
}

int SqliteConnection::RegisterStoreObs()
{
    RegisterDbHook(dbHandle_);
    auto status = CreateDataChangeTempTrigger(dbHandle_);
    if (status != E_OK) {
        LOG_ERROR("CreateDataChangeTempTrigger failed. status %{public}d", status);
        return status;
    }
    return E_OK;
}

int SqliteConnection::RegisterClientObs()
{
    RegisterDbHook(dbHandle_);
    return E_OK;
}

int32_t SqliteConnection::CheckReplicaIntegrity(const RdbStoreConfig &config)
{
    std::shared_ptr<SqliteConnection> connection = std::make_shared<SqliteConnection>(config, true);
    if (connection == nullptr) {
        return E_ERROR;
    }
    RdbStoreConfig rdbSlaveStoreConfig = connection->GetSlaveRdbStoreConfig(config);
    if (access(rdbSlaveStoreConfig.GetPath().c_str(), F_OK) != 0) {
        return E_NOT_SUPPORT;
    }
    auto [ret, conn] = connection->CreateSlaveConnection(rdbSlaveStoreConfig, SlaveOpenPolicy::FORCE_OPEN);
    if (ret != E_OK) {
        return ret;
    }
    connection->slaveConnection_ = conn;
    if (SqliteUtils::IsSupportBinlog(config)) {
        SqliteConnection::ReplayBinlog(config.GetPath(), conn, config, false);
    }
    return connection->VerifySlaveIntegrity();
}

int SqliteConnection::CheckReplicaForRestore(const bool isForceRestore)
{
    return ExchangeVerify(true, isForceRestore);
}

std::pair<int, std::shared_ptr<Statement>> SqliteConnection::CreateStatement(
    const std::string &sql, std::shared_ptr<Connection> conn, const std::string &returningSql)
{
    return CreateStatementInner(sql, conn, dbHandle_, false, returningSql);
}

std::pair<int, std::shared_ptr<Statement>> SqliteConnection::CreateReplicaStatement(
    const std::string &sql, std::shared_ptr<Connection> conn, const std::string &returningSql)
{
    sqlite3 *db = dbHandle_;
    RdbStoreConfig rdbSlaveStoreConfig = GetSlaveRdbStoreConfig(config_);
    if (slaveConnection_ == nullptr && access(rdbSlaveStoreConfig.GetPath().c_str(), F_OK) == 0) {
        auto [errCode, slaveConn] = CreateSlaveConnection(rdbSlaveStoreConfig, SlaveOpenPolicy::FORCE_OPEN);
        if (errCode == E_OK) {
            slaveConnection_ = slaveConn;
            db = slaveConnection_->dbHandle_;
        }
        LOG_INFO("create slave conn ret=%{public}d, %{public}d", errCode, IsWriter());
    }
    return CreateStatementInner(sql, conn, db, true, returningSql);
}

std::pair<int, std::shared_ptr<Statement>> SqliteConnection::CreateStatementInner(const std::string &sql,
    std::shared_ptr<Connection> conn, sqlite3 *db, bool isFromReplica, const std::string &returningSql)
{
    std::shared_ptr<SqliteStatement> statement = std::make_shared<SqliteStatement>(&config_);
    if (sql == INTEGRITIES[1] && db != nullptr && mode_ == JournalMode::MODE_WAL) {
        sqlite3_db_release_memory(db);
    }
    int errCode = statement->Prepare(db, sql + returningSql);
    if (errCode != E_OK) {
        return { errCode, nullptr };
    }
    statement->conn_ = conn;
    if (!isFromReplica && slaveConnection_ && IsWriter() && !SqliteUtils::IsSupportBinlog(config_) &&
        !SqliteUtils::IsSlaveRestoring(config_.GetPath())) {
        auto slaveStmt = std::make_shared<SqliteStatement>();
        if (sql == INTEGRITIES[1] && dbHandle_ != nullptr && mode_ == JournalMode::MODE_WAL) {
            sqlite3_db_release_memory(dbHandle_);
        }
        slaveStmt->config_ = &slaveConnection_->config_;
        slaveStmt->conn_ = slaveConnection_;
        errCode = slaveStmt->Prepare(slaveConnection_->dbHandle_, sql);
        if (errCode != E_OK) {
            LOG_WARN("prepare slave stmt failed:%{public}d, app self can check the SQL", errCode);
            std::string msg = "slave prepare stmt failed, errCode:" + std::to_string(errCode) +
                ", errno:" + std::to_string(errno) + ", sql:" + SqliteUtils::SqlAnonymous(sql);
            Reportor::ReportSlaveInconsistent(config_, msg);
            SqliteUtils::SetSlaveInvalid(config_.GetPath(), SqliteUtils::SlaveInvalidReason::EXCHANGE_FAILED);
            return { E_OK, statement };
        }
        statement->slave_ = slaveStmt;
    }
    return { E_OK, statement };
}

bool SqliteConnection::IsWriter() const
{
    return isWriter_;
}

bool SqliteConnection::IsSlave_available() const
{
    if (!isWriter_ || config_.GetHaMode() == HAMode::SINGLE) {
        return false;
    }
    return slaveConnection_ != nullptr && !SqliteUtils::IsSlaveInvalid(config_.GetPath());
}

int SqliteConnection::SubscribeTableChanges(const Connection::Notifier &notifier)
{
#if !defined(WINDOWS_PLATFORM) && !defined(MAC_PLATFORM) && !defined(ANDROID_PLATFORM) && !defined(IOS_PLATFORM)
    if (!isWriter_ || notifier == nullptr) {
        return E_OK;
    }

    int32_t status = RegisterClientObserver(dbHandle_, [notifier](const ClientChangedData &clientData) {
        auto rdbChangedData = ConvertChangedData(clientData);
        notifier(rdbChangedData);
    });
    if (status != E_OK) {
        LOG_ERROR("RegisterClientObserver error, status:%{public}d", status);
    }
    RegisterDbHook(dbHandle_);
    config_.SetRegisterInfo(RegisterType::CLIENT_OBSERVER, true);
    return status;
#endif
    return E_OK;
}

int SqliteConnection::GetMaxVariable() const
{
    return maxVariableNumber_;
}

int32_t SqliteConnection::GetJournalMode()
{
    return (int32_t)mode_;
}

int32_t SqliteConnection::GetDBType() const
{
    return DB_SQLITE;
}

int SqliteConnection::SetPageSize(const RdbStoreConfig &config)
{
    if (isReadOnly_ || config.GetPageSize() == GlobalExpr::DB_PAGE_SIZE) {
        return E_OK;
    }

    int targetValue = config.GetPageSize();
    Suspender suspender(Suspender::SQL_LOG);
    auto [errCode, object] = ExecuteForValue("PRAGMA page_size");
    if (errCode != E_OK) {
        LOG_ERROR("SetPageSize fail to get page size : %{public}d", errCode);
        return errCode;
    }

    if (static_cast<int64_t>(object) == targetValue) {
        return E_OK;
    }

    errCode = ExecuteSql("PRAGMA page_size=" + std::to_string(targetValue));
    if (errCode != E_OK) {
        LOG_ERROR("SetPageSize fail to set page size : %{public}d", errCode);
    }
    return errCode;
}

int SqliteConnection::SetEncryptAgo(const RdbStoreConfig &config)
{
    return SetEncryptAgo(config.GetCryptoParam());
}

int SqliteConnection::SetEncryptAgo(const RdbStoreConfig::CryptoParam &cryptoParam)
{
    Suspender suspender(Suspender::SQL_LOG);
    if (!cryptoParam.IsValid()) {
        LOG_ERROR("Invalid crypto param: %{public}d, %{public}d, %{public}d, %{public}d, %{public}u",
            cryptoParam.iterNum, cryptoParam.encryptAlgo, cryptoParam.hmacAlgo, cryptoParam.kdfAlgo,
            cryptoParam.cryptoPageSize);
        return E_INVALID_ARGS;
    }

    if (cryptoParam.iterNum != NO_ITER) {
        auto errCode =
            ExecuteSql(std::string(GlobalExpr::CIPHER_ALGO_PREFIX) +
                       SqliteUtils::EncryptAlgoDescription(static_cast<EncryptAlgo>(cryptoParam.encryptAlgo)) +
                       std::string(GlobalExpr::ALGO_SUFFIX));
        if (errCode != E_OK) {
            LOG_ERROR("set cipher algo failed, err = %{public}d", errCode);
            return errCode;
        }

        errCode = ExecuteSql(std::string(GlobalExpr::CIPHER_KDF_ITER) + std::to_string(cryptoParam.iterNum));
        if (errCode != E_OK) {
            LOG_ERROR("set kdf iter number V1 failed, err = %{public}d", errCode);
            return errCode;
        }
    }

    auto errCode =
        ExecuteSql(std::string(GlobalExpr::CODEC_HMAC_ALGO_PREFIX) +
                   SqliteUtils::HmacAlgoDescription(cryptoParam.hmacAlgo) + std::string(GlobalExpr::ALGO_SUFFIX));
    if (errCode != E_OK) {
        LOG_ERROR("set codec hmac algo failed, err = %{public}d", errCode);
        return errCode;
    }

    errCode = ExecuteSql(std::string(GlobalExpr::CODEC_KDF_ALGO_PREFIX) +
                         SqliteUtils::KdfAlgoDescription(cryptoParam.kdfAlgo) + std::string(GlobalExpr::ALGO_SUFFIX));
    if (errCode != E_OK) {
        LOG_ERROR("set codec kdf algo failed, err = %{public}d", errCode);
        return errCode;
    }

    errCode = ExecuteSql(std::string(GlobalExpr::CODEC_PAGE_SIZE_PREFIX) + std::to_string(cryptoParam.cryptoPageSize));
    if (errCode != E_OK) {
        LOG_ERROR("set codec page size failed, err = %{public}d", errCode);
        return errCode;
    }

    errCode = ExecuteSql(GlobalExpr::CODEC_REKEY_HMAC_ALGO);
    if (errCode != E_OK) {
        LOG_ERROR("set rekey sha algo failed, err = %{public}d", errCode);
        return errCode;
    }
    return E_OK;
}

int SqliteConnection::ResetKey(const RdbStoreConfig &config)
{
    if (!IsWriter()) {
        return E_OK;
    }
    LOG_INFO(
        "name = %{public}s, iter = %{public}d", SqliteUtils::Anonymous(config.GetName()).c_str(), config.GetIter());
    std::vector<uint8_t> newKey = config.GetNewEncryptKey();
    int errCode = sqlite3_rekey(dbHandle_, static_cast<const void *>(newKey.data()), static_cast<int>(newKey.size()));
    newKey.assign(newKey.size(), 0);
    if (errCode != SQLITE_OK) {
        LOG_ERROR("ReKey failed, err = %{public}d, errno = %{public}d", errCode, errno);
        RdbSecurityManager::GetInstance().DelKeyFile(config.GetPath(), RdbKeyFile::PUB_KEY_FILE_NEW_KEY);
        return E_OK;
    }
    config.ChangeEncryptKey();
    return E_OK;
}

int SqliteConnection::Rekey(const RdbStoreConfig::CryptoParam &cryptoParam)
{
    std::vector<uint8_t> key;
    RdbPassword rdbPwd;
    int errCode = E_OK;
    if (cryptoParam.encryptKey_.empty()) {
        rdbPwd = RdbSecurityManager::GetInstance().GetRdbPassword(
            config_.GetPath(), RdbSecurityManager::PUB_KEY_FILE_NEW_KEY);
        key = std::vector<uint8_t>(rdbPwd.GetData(), rdbPwd.GetData() + rdbPwd.GetSize());
    } else {
        key = cryptoParam.encryptKey_;
    }
    if (key.empty()) {
        LOG_ERROR("key is empty");
        return E_ERROR;
    }
    errCode = ExecuteSql(std::string(GlobalExpr::REKEY_HMAC_ALGO) +
                         SqliteUtils::HmacAlgoDescription(config_.GetCryptoParam().hmacAlgo) +
                         std::string(GlobalExpr::ALGO_SUFFIX));
    if (errCode != E_OK) {
        key.assign(key.size(), 0);
        LOG_ERROR("set codec hmac algo failed, err = %{public}d", errCode);
        return errCode;
    }
    errCode = sqlite3_rekey(dbHandle_, static_cast<const void *>(key.data()), static_cast<int>(key.size()));
    if (errCode != SQLITE_OK) {
        key.assign(key.size(), 0);
        LOG_ERROR("ReKey failed, err = %{public}d, name = %{public}s", errCode,
            SqliteUtils::Anonymous(config_.GetName()).c_str());
        return SQLiteError::ErrNo(errCode);
    }
    errCode = SetEncryptAgo(cryptoParam);
    if (errCode != E_OK) {
        key.assign(key.size(), 0);
        LOG_ERROR("ReKey failed, err = %{public}d, name = %{public}s", errCode,
            SqliteUtils::Anonymous(config_.GetName()).c_str());
        return errCode;
    }
    if (cryptoParam.encryptKey_.empty()) {
        RdbSecurityManager::GetInstance().ChangeKeyFile(config_.GetPath());
    }
    key.assign(key.size(), 0);
    return E_OK;
}

CodecConfig SqliteConnection::CreateCodecConfig()
{
    CodecConfig config;
    config.pCipher = nullptr;
    config.pHmacAlgo = nullptr;
    config.pKdfAlgo = nullptr;
    config.pKey = nullptr;
    config.nKey = 0;
    config.kdfIter = DEFAULT_ITER_NUM;
    config.pageSize = 0;
    return config;
}

CodecConfig SqliteConnection::ConvertCryptoParamToCodecConfig(const RdbStoreConfig::CryptoParam &param)
{
    CodecConfig config = CreateCodecConfig();
    if (param.encryptAlgo >= EncryptAlgo::AES_256_GCM && param.encryptAlgo < EncryptAlgo::PLAIN_TEXT) {
        config.pCipher = ENCRYPT_ALGOS[param.encryptAlgo];
    }
    if (param.hmacAlgo >= HmacAlgo::SHA1 && param.hmacAlgo < HmacAlgo::HMAC_BUTT) {
        config.pHmacAlgo = HMAC_ALGOS[param.hmacAlgo];
    }
    if (param.kdfAlgo >= KdfAlgo::KDF_SHA1 && param.kdfAlgo < KdfAlgo::KDF_BUTT) {
        config.pKdfAlgo = KDF_ALGOS[param.kdfAlgo];
    }

    config.pKey = nullptr;
    if (param.encryptAlgo != EncryptAlgo::PLAIN_TEXT && !param.encryptKey_.empty()) {
        config.pKey = static_cast<const void *>(param.encryptKey_.data());
    }
    config.nKey = static_cast<int>(param.encryptKey_.size());
    if (param.iterNum != 0) {
        config.kdfIter = static_cast<int>(param.iterNum);
    }
    config.pageSize = static_cast<int>(param.cryptoPageSize);
    return config;
}

int RekeyToPlainText(
    const RdbStoreConfig &config, CodecRekeyConfig &rekeyConfig, const RdbStoreConfig::CryptoParam &cryptoParam)
{
    CodecConfig plainTextCfg = { NULL, NULL, NULL, NULL, 0, 0, static_cast<int>(cryptoParam.cryptoPageSize) };
    auto err = memcpy_s(&rekeyConfig.rekeyCfg, sizeof(rekeyConfig.rekeyCfg), &plainTextCfg, sizeof(plainTextCfg));
    if (err != 0) {
        LOG_ERROR("memcpy_s rekeyConfig.rekeyCfg failed, err = %{public}d", err);
        return E_ERROR;
    }

    int errCode = sqlite3_rekey_v3(&rekeyConfig);
    if (errCode != SQLITE_OK) {
        LOG_ERROR("ReKeyex to PlainText failed, err = %{public}d, name = %{public}s", errCode,
            SqliteUtils::Anonymous(config.GetName()).c_str());
        return SQLiteError::ErrNo(errCode);
    }
    RdbSecurityManager::GetInstance().DelAllKeyFiles(config.GetPath());
    config.SetEncryptStatus(false);
    return E_OK;
}

int PrepareGenerateKey(const RdbStoreConfig &config, const RdbStoreConfig::CryptoParam &cryptoParam)
{
    if (!config.IsCustomEncryptParam() && config.IsEncrypt()) {
        return E_OK;
    }
    auto oldKey = config.GetEncryptKey();
    bool oldEncryptStatus = config.IsEncrypt();
    config.ResetEncryptKey(cryptoParam.encryptKey_);
    config.SetEncryptStatus(true);

    int errCode = config.Initialize();
    if (errCode != E_OK) {
        config.ResetEncryptKey(oldKey);
        config.SetEncryptStatus(oldEncryptStatus);
        oldKey.assign(oldKey.size(), 0);
        return errCode;
    }
    oldKey.assign(oldKey.size(), 0);
    return E_OK;
}

int RekeyToEncrypt(
    const RdbStoreConfig &config, CodecRekeyConfig &rekeyConfig, const RdbStoreConfig::CryptoParam &cryptoParam)
{
    std::vector<uint8_t> key = cryptoParam.encryptKey_;
    if (key.empty()) {
        auto errCode = PrepareGenerateKey(config, cryptoParam);
        if (errCode != E_OK) {
            return errCode;
        }
        auto rdbPwd = RdbSecurityManager::GetInstance().GetRdbPassword(
            config.GetPath(), RdbSecurityManager::PUB_KEY_FILE_NEW_KEY);
        key = std::vector<uint8_t>(rdbPwd.GetData(), rdbPwd.GetData() + rdbPwd.GetSize());
    }
    if (key.empty()) {
        LOG_ERROR("key is empty, name = %{public}s", SqliteUtils::Anonymous(config.GetName()).c_str());
        return E_ERROR;
    }
    rekeyConfig.rekeyCfg.pKey = static_cast<const void *>(key.data());
    rekeyConfig.rekeyCfg.nKey = static_cast<int>(key.size());

    int errCode = sqlite3_rekey_v3(&rekeyConfig);
    if (errCode != SQLITE_OK) {
        key.assign(key.size(), 0);
        LOG_ERROR("Rekey failed, err = %{public}d, name = %{public}s", errCode,
            SqliteUtils::Anonymous(config.GetName()).c_str());
        return SQLiteError::ErrNo(errCode);
    }

    if (cryptoParam.encryptKey_.empty()) {
        RdbSecurityManager::GetInstance().ChangeKeyFile(config.GetPath());
    } else {
        RdbSecurityManager::GetInstance().DelAllKeyFiles(config.GetPath());
    }
    config.ResetEncryptKey(key);
    key.assign(key.size(), 0);
    return E_OK;
}

int SqliteConnection::RekeyEx(const RdbStoreConfig &config, const RdbStoreConfig::CryptoParam &cryptoParam)
{
    auto path = config.GetPath();
    const char *dbPath = path.c_str();
    auto param = config.GetCryptoParam();
    CodecRekeyConfig rekeyConfig;
    rekeyConfig.dbPath = dbPath;
    rekeyConfig.dbCfg = ConvertCryptoParamToCodecConfig(param);
    rekeyConfig.rekeyCfg = ConvertCryptoParamToCodecConfig(cryptoParam);
    if (cryptoParam.encryptAlgo == EncryptAlgo::PLAIN_TEXT) {
        return RekeyToPlainText(config, rekeyConfig, cryptoParam);
    }
    return RekeyToEncrypt(config, rekeyConfig, cryptoParam);
}

void SqliteConnection::SetDwrEnable(const RdbStoreConfig &config)
{
    if (config.IsEncrypt() || config.IsMemoryRdb()) {
        return;
    }
    auto errCode = ExecuteSql(GlobalExpr::PRAGMA_META_DOUBLE_WRITE);
    if (errCode == E_SQLITE_META_RECOVERED) {
        Reportor::ReportFault(RdbFaultDbFileEvent(RdbFaultType::FT_OPEN, errCode, config, "", true));
    } else if (errCode != E_OK) {
        LOG_ERROR("meta double failed %{public}d", errCode);
    }
}

int SqliteConnection::SetEncrypt(const RdbStoreConfig &config)
{
    if (!config.IsEncrypt()) {
        return E_OK;
    }
    if (config.IsMemoryRdb()) {
        return E_NOT_SUPPORT;
    }

    std::vector<uint8_t> key = config.GetEncryptKey();
    std::vector<uint8_t> newKey = config.GetNewEncryptKey();
    auto errCode = SetEncryptKey(key, config);
    key.assign(key.size(), 0);
    if (errCode != E_OK) {
        Reportor::ReportFault(RdbFaultDbFileEvent(RdbFaultType::FT_OPEN, E_SET_ENCRYPT_FAIL, config,
            "LOG:SetEncryptKey errcode=" + std::to_string(errCode) +
            ",iter=" + std::to_string(config.GetIter()), true));
        if (!newKey.empty()) {
            LOG_INFO("use new key, iter=%{public}d err=%{public}d errno=%{public}d name=%{public}s", config.GetIter(),
                errCode, errno, SqliteUtils::Anonymous(config.GetName()).c_str());
            errCode = SetEncryptKey(newKey, config);
            if (errCode != E_OK) {
                Reportor::ReportFault(RdbFaultDbFileEvent(RdbFaultType::FT_OPEN, E_SET_NEW_ENCRYPT_FAIL, config,
                    "LOG:new key SetEncryptKey errcode= " + std::to_string(errCode) +
                        ",iter=" + std::to_string(config.GetIter()),
                    true));
            }
        }
        newKey.assign(newKey.size(), 0);
        if (errCode != E_OK) {
            errCode = SetServiceKey(config, errCode);
            LOG_ERROR("fail, iter=%{public}d err=%{public}d errno=%{public}d name=%{public}s", config.GetIter(),
                errCode, errno, SqliteUtils::Anonymous(config.GetName()).c_str());
            if (errCode != E_OK) {
                bool sameKey = (key == config.GetEncryptKey()) || (newKey == config.GetEncryptKey());
                Reportor::ReportFault(RdbFaultDbFileEvent(RdbFaultType::FT_OPEN, E_SET_SERVICE_ENCRYPT_FAIL, config,
                    "LOG:service key SetEncryptKey errcode=" + std::to_string(errCode) +
                        ",iter=" + std::to_string(config.GetIter()) + ",samekey=" + std::to_string(sameKey),
                    true));
            }
            return errCode;
        }
        config.ChangeEncryptKey();
        newKey = {};
    }

    if (!newKey.empty()) {
        ResetKey(config);
    }
    newKey.assign(newKey.size(), 0);
    return E_OK;
}

int SqliteConnection::SetEncryptKey(const std::vector<uint8_t> &key, const RdbStoreConfig &config)
{
    if (key.empty()) {
        return E_INVALID_SECRET_KEY;
    }

    auto errCode = sqlite3_key(dbHandle_, static_cast<const void *>(key.data()), static_cast<int>(key.size()));
    if (errCode != SQLITE_OK) {
        return SQLiteError::ErrNo(errCode);
    }
    Suspender suspender(Suspender::SQL_LOG);
    errCode = SetEncryptAgo(config);
    if (errCode != E_OK) {
        return errCode;
    }

    if (IsWriter() || config.IsReadOnly()) {
        ValueObject version;
        std::tie(errCode, version) = ExecuteForValue(GlobalExpr::PRAGMA_VERSION);
        if (errCode != E_OK || version.GetType() == ValueObject::TYPE_NULL) {
            return errCode;
        }
        return E_OK;
    }
    return errCode;
}

int SqliteConnection::SetPersistWal(const RdbStoreConfig &config)
{
    if (config.IsMemoryRdb()) {
        return E_OK;
    }
    int opcode = 1;
    int errCode = sqlite3_file_control(dbHandle_, "main", SQLITE_FCNTL_PERSIST_WAL, &opcode);
    if (errCode != SQLITE_OK) {
        LOG_ERROR("failed.");
        return E_SET_PERSIST_WAL;
    }
    return E_OK;
}

int SqliteConnection::SetBusyTimeout(int timeout)
{
    auto errCode = sqlite3_busy_timeout(dbHandle_, timeout);
    if (errCode != SQLITE_OK) {
        LOG_ERROR("set buys timeout failed, errCode=%{public}d, errno=%{public}d", errCode, errno);
        return errCode;
    }
    return E_OK;
}

int SqliteConnection::RegDefaultFunctions(sqlite3 *dbHandle)
{
    if (dbHandle == nullptr) {
        return SQLITE_OK;
    }

    auto [funcs, funcCount] = SqliteFunctionRegistry::GetFunctions();

    for (size_t i = 0; i < funcCount; i++) {
        const SqliteFunction &func = funcs[i];
        int errCode = sqlite3_create_function_v2(dbHandle, func.name, func.numArgs, SQLITE_UTF8 | SQLITE_DETERMINISTIC,
            nullptr, func.function, nullptr, nullptr, nullptr);
        if (errCode != SQLITE_OK) {
            LOG_ERROR("register function %{public}s failed, errCode=0x%{public}x, errno=%{public}d", func.name,
                errCode, errno);
            return SQLiteError::ErrNo(errCode);
        }
    }
    return E_OK;
}

int SqliteConnection::SetJournalMode(const RdbStoreConfig &config)
{
    if (isReadOnly_ || config.IsMemoryRdb()) {
        return E_OK;
    }

    auto [errCode, object] = ExecuteForValue("PRAGMA journal_mode");
    if (errCode != E_OK) {
        LOG_ERROR("SetJournalMode fail to get journal mode : %{public}d, errno %{public}d", errCode, errno);
        Reportor::ReportFault(RdbFaultEvent(RdbFaultType::FT_OPEN, E_DFX_GET_JOURNAL_FAIL, config_.GetBundleName(),
            "PRAGMA journal_mode get fail: " + std::to_string(errCode) + "," + std::to_string(errno)));
        // errno: 28 No space left on device
        return (errCode == E_SQLITE_IOERR && sqlite3_system_errno(dbHandle_) == 28) ? E_SQLITE_IOERR_FULL : errCode;
    }

    if (config.GetJournalMode().compare(static_cast<std::string>(object)) == 0) {
        return E_OK;
    }

    std::string currentMode = SqliteUtils::StrToUpper(static_cast<std::string>(object));
    if (currentMode != config.GetJournalMode()) {
        auto [errorCode, journalMode] = ExecuteForValue("PRAGMA journal_mode=" + config.GetJournalMode());
        if (errorCode != E_OK) {
            LOG_ERROR("SqliteConnection SetJournalMode: fail to set journal mode err=%{public}d", errorCode);
            Reportor::ReportFault(RdbFaultEvent(RdbFaultType::FT_OPEN, E_DFX_SET_JOURNAL_FAIL, config_.GetBundleName(),
                "PRAGMA journal_mode set fail: " + std::to_string(errCode) + "," + std::to_string(errno) + "," +
                    config.GetJournalMode()));
            return errorCode;
        }

        if (SqliteUtils::StrToUpper(static_cast<std::string>(journalMode)) != config.GetJournalMode()) {
            LOG_ERROR("SqliteConnection SetJournalMode: result incorrect.");
            return E_EXECUTE_RESULT_INCORRECT;
        }
    }

    if (config.GetJournalMode() == "WAL") {
        errCode = SetWalSyncMode(config.GetSyncMode());
    }
    if (config.GetJournalMode() == "TRUNCATE") {
        mode_ = JournalMode::MODE_TRUNCATE;
    }
    return errCode;
}

int SqliteConnection::SetAutoCheckpoint(const RdbStoreConfig &config)
{
    if (isReadOnly_ || config.IsMemoryRdb()) {
        return E_OK;
    }

    int targetValue = SqliteGlobalConfig::GetWalAutoCheckpoint();
    auto [errCode, value] = ExecuteForValue("PRAGMA wal_autocheckpoint");
    if (errCode != E_OK) {
        LOG_ERROR("SqliteConnection SetAutoCheckpoint fail to get wal_autocheckpoint : %{public}d", errCode);
        return errCode;
    }

    if (static_cast<int64_t>(value) == targetValue) {
        return E_OK;
    }

    std::tie(errCode, value) = ExecuteForValue("PRAGMA wal_autocheckpoint=" + std::to_string(targetValue));
    if (errCode != E_OK) {
        LOG_ERROR("SqliteConnection SetAutoCheckpoint fail to set wal_autocheckpoint : %{public}d", errCode);
    }
    return errCode;
}

int SqliteConnection::SetTokenizer(const RdbStoreConfig &config)
{
    auto tokenizer = config.GetTokenizer();
    if (tokenizer == NONE_TOKENIZER || tokenizer == CUSTOM_TOKENIZER) {
        return E_OK;
    }
    if (tokenizer == ICU_TOKENIZER) {
        sqlite3_config(SQLITE_CONFIG_ENABLE_ICU, 1);
        return E_OK;
    }
    LOG_ERROR("fail to set Tokenizer: %{public}d", tokenizer);
    return E_INVALID_ARGS;
}

int SqliteConnection::SetWalFile(const RdbStoreConfig &config)
{
    if (!IsWriter()) {
        return E_OK;
    }
    Suspender suspender(Suspender::SQL_LOG);
    auto [errCode, version] = ExecuteForValue(GlobalExpr::PRAGMA_VERSION);
    if (errCode != E_OK) {
        return errCode;
    }
    return ExecuteSql(std::string(GlobalExpr::PRAGMA_VERSION) + "=?", { std::move(version) });
}

int SqliteConnection::SetWalSyncMode(const std::string &syncMode)
{
    std::string targetValue = SqliteGlobalConfig::GetSyncMode();
    if (syncMode.length() != 0) {
        targetValue = syncMode;
    }
    Suspender suspender(Suspender::SQL_LOG);
    auto [errCode, object] = ExecuteForValue("PRAGMA synchronous");
    if (errCode != E_OK) {
        LOG_ERROR("get wal sync mode fail, errCode:%{public}d", errCode);
        return errCode;
    }

    std::string walSyncMode = SqliteUtils::StrToUpper(static_cast<std::string>(object));
    if (walSyncMode == targetValue) {
        return E_OK;
    }

    errCode = ExecuteSql("PRAGMA synchronous=" + targetValue);
    if (errCode != E_OK) {
        LOG_ERROR("set wal sync mode fail, errCode:%{public}d", errCode);
    }
    return errCode;
}

int SqliteConnection::ExecuteSql(const std::string &sql, const std::vector<ValueObject> &bindArgs)
{
    auto [errCode, statement] = CreateStatement(sql, nullptr);
    if (statement == nullptr || errCode != E_OK) {
        return errCode;
    }
    return statement->Execute(bindArgs);
}

std::pair<int32_t, ValueObject> SqliteConnection::ExecuteForValue(
    const std::string &sql, const std::vector<ValueObject> &bindArgs)
{
    auto [errCode, statement] = CreateStatement(sql, nullptr);
    if (statement == nullptr || errCode != E_OK) {
        return { static_cast<int32_t>(errCode), ValueObject() };
    }

    ValueObject object;
    std::tie(errCode, object) = statement->ExecuteForValue(bindArgs);
    if (errCode != E_OK) {
        LOG_ERROR("execute sql failed, errCode:%{public}d, app self can check the SQL, args size:%{public}zu",
            SQLiteError::ErrNo(errCode), bindArgs.size());
    }
    return { errCode, object };
}

int SqliteConnection::ClearCache(bool isForceClear)
{
    if (dbHandle_ != nullptr && mode_ == JournalMode::MODE_WAL) {
        auto getUsedBytes = [dbHandle = dbHandle_]() -> int {
            int usedBytes = 0;
            int nEntry = 0;
            sqlite3_db_status(dbHandle, SQLITE_DBSTATUS_CACHE_USED, &usedBytes, &nEntry, 0);
            return usedBytes;
        };
        if (isForceClear || getUsedBytes() > config_.GetClearMemorySize()) {
            sqlite3_db_release_memory(dbHandle_);
        }
    }
    if (slaveConnection_) {
        int errCode = slaveConnection_->ClearCache(isForceClear);
        if (errCode != E_OK) {
            LOG_ERROR("slaveConnection clearCache failed:%{public}d", errCode);
        }
    }
    return E_OK;
}

void SqliteConnection::LimitPermission(const RdbStoreConfig &config, const std::string &dbPath) const
{
    if (config.IsMemoryRdb()) {
        return;
    }
    struct stat st = { 0 };
    if (stat(dbPath.c_str(), &st) == 0) {
        if ((st.st_mode & (S_IXUSR | S_IXGRP | S_IRWXO)) != 0) {
            int ret = chmod(dbPath.c_str(), st.st_mode & (S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP));
            if (ret != 0) {
                LOG_DEBUG("SqliteConnection LimitPermission chmod fail, err = %{public}d", errno);
            }
        }
    } else {
        LOG_ERROR("SqliteConnection LimitPermission stat fail, err = %{public}d", errno);
    }
}

int SqliteConnection::ConfigLocale(const std::string &localeStr)
{
    return RdbICUManager::GetInstance().ConfigLocale(dbHandle_, localeStr);
}

int32_t SqliteConnection::SetTokenizer(Tokenizer tokenizer)
{
    if (tokenizer != CUSTOM_TOKENIZER) {
        return E_OK;
    }
    int err = sqlite3_db_config(
        dbHandle_, SQLITE_DBCONFIG_ENABLE_LOAD_EXTENSION, SqliteUtils::ENABLE_LOAD_EXTENSION, nullptr);
    if (err != SQLITE_OK) {
        LOG_ERROR("enable failed, err=%{public}d, errno=%{public}d", err, errno);
        return SQLiteError::ErrNo(err);
    }
    err = sqlite3_load_extension(dbHandle_, "libcustomtokenizer.z.so", nullptr, nullptr);
    if (err != SQLITE_OK) {
        LOG_ERROR(
            "load error. err=%{public}d, errno=%{public}d, errmsg:%{public}s", err, errno, sqlite3_errmsg(dbHandle_));
    }
    int ret = sqlite3_db_config(
        dbHandle_, SQLITE_DBCONFIG_ENABLE_LOAD_EXTENSION, SqliteUtils::DISABLE_LOAD_EXTENSION, nullptr);
    if (ret != SQLITE_OK) {
        LOG_ERROR("disable failed, err=%{public}d, errno=%{public}d", err, errno);
    }
    return SQLiteError::ErrNo(err == SQLITE_OK ? ret : err);
}

int SqliteConnection::CleanDirtyData(const std::string &table, uint64_t cursor)
{
    uint64_t tmpCursor = cursor == UINT64_MAX ? 0 : cursor;
    auto status = DropLogicDeletedData(dbHandle_, table, tmpCursor);
    LOG_INFO("status:%{public}d, table:%{public}s, cursor:%{public}" PRIu64 "", status,
        SqliteUtils::Anonymous(table).c_str(), cursor);
    return SqliteUtils::ConvertDBStatusNative(status);
}

int SqliteConnection::TryCheckPoint(bool timeout)
{
    if (!isWriter_ || config_.IsMemoryRdb()) {
        return E_NOT_SUPPORT;
    }

    std::shared_ptr<Connection> autoCheck(slaveConnection_.get(), [this, timeout](Connection *conn) {
        if (conn != nullptr && backupId_ == TaskExecutor::INVALID_TASK_ID) {
            int rc = conn->TryCheckPoint(timeout);
            if (rc == E_SQLITE_CORRUPT) {
                RdbStoreConfig slaveConfig(slaveConnection_->config_.GetPath());
                DeleteCorruptSlave(slaveConfig.GetPath(), rc, "TryCheckPoint");
                LOG_ERROR("slave CheckPoint failed err:%{public}d, errno:%{public}d", rc, errno);
            }
        }
    });
    auto [walErr, walName] = GetWalName();
    if (walErr != E_OK) {
        return E_ERROR;
    }
    ssize_t size = SqliteUtils::GetFileSize(walName);
    if (size < 0) {
        LOG_ERROR("Invalid size for WAL:%{public}s size:%{public}zd", SqliteUtils::Anonymous(walName).c_str(), size);
        return E_ERROR;
    }

    if (size <= config_.GetStartCheckpointSize()) {
        return E_OK;
    }

    if (!timeout && size < config_.GetCheckpointSize()) {
        return E_INNER_WARNING;
    }

    (void)sqlite3_busy_timeout(dbHandle_, isSlave_ && isSupportBinlog_ ? 0 : CHECKPOINT_TIME);
    int errCode = sqlite3_wal_checkpoint_v2(dbHandle_, nullptr, SQLITE_CHECKPOINT_TRUNCATE, nullptr, nullptr);
    (void)sqlite3_busy_timeout(dbHandle_, DEFAULT_BUSY_TIMEOUT_MS);
    if (errCode != SQLITE_OK) {
        Reportor::ReportFault(RdbFaultDbFileEvent(RdbFaultType::FT_CP, E_CHECK_POINT_FAIL, config_,
            "LOG:cp fail, errcode=" + std::to_string(errCode), true));
        LOG_WARN("sqlite3_wal_checkpoint_v2 failed err:%{public}d,size:%{public}zd,wal:%{public}s.", errCode, size,
            SqliteUtils::Anonymous(walName).c_str());
        return SQLiteError::ErrNo(errCode);
    }
    return E_OK;
}

int SqliteConnection::LimitWalSize()
{
    if (!isConfigured_ || !isWriter_ || config_.IsMemoryRdb()) {
        return E_OK;
    }

    auto [walErr, walName] = GetWalName();
    if (walErr != E_OK) {
        return walErr;
    }
    ssize_t fileSize = SqliteUtils::GetFileSize(walName);
    if (fileSize < 0 || fileSize > config_.GetWalLimitSize()) {
        std::stringstream ss;
        ss << "The WAL file size exceeds the limit,name=" << SqliteUtils::Anonymous(walName).c_str()
           << ",file size=" << fileSize << ",limit size=" << config_.GetWalLimitSize();
        LOG_ERROR("%{public}s", ss.str().c_str());
        Reportor::ReportFault(RdbFaultDbFileEvent(RdbFaultType::FT_OPEN, E_WAL_SIZE_OVER_LIMIT, config_, ss.str()));
        return E_WAL_SIZE_OVER_LIMIT;
    }
    return E_OK;
}

int32_t SqliteConnection::Subscribe(const std::shared_ptr<DistributedDB::StoreObserver> &observer)
{
    if (!isWriter_ || observer == nullptr) {
        return E_OK;
    }
    int32_t errCode = RegisterStoreObserver(dbHandle_, observer);
    if (errCode != E_OK) {
        return errCode;
    }
    RegisterDbHook(dbHandle_);
    config_.SetRegisterInfo(RegisterType::STORE_OBSERVER, true);
    return E_OK;
}

int32_t SqliteConnection::Unsubscribe(const std::shared_ptr<DistributedDB::StoreObserver> &observer)
{
    if (!isWriter_ || observer == nullptr) {
        return E_OK;
    }
    int32_t errCode = UnregisterStoreObserver(dbHandle_, observer);
    if (errCode != 0) {
        return errCode;
    }
    return E_OK;
}

int32_t SqliteConnection::Backup(const std::string &databasePath, const std::vector<uint8_t> &destEncryptKey,
    bool isAsync, std::shared_ptr<SlaveStatus> slaveStatus, bool verifyDb)
{
    if (*slaveStatus == SlaveStatus::BACKING_UP) {
        LOG_INFO("backing up, return:%{public}s", SqliteUtils::Anonymous(config_.GetName()).c_str());
        return E_OK;
    }
    LOG_INFO(
        "begin backup to slave:%{public}s, isAsync:%{public}d", SqliteUtils::Anonymous(databasePath).c_str(), isAsync);
    if (!isAsync) {
        if (slaveConnection_ == nullptr) {
            RdbStoreConfig rdbSlaveStoreConfig = GetSlaveRdbStoreConfig(config_);
            auto [errCode, conn] = CreateSlaveConnection(rdbSlaveStoreConfig, SlaveOpenPolicy::FORCE_OPEN);
            if (errCode != E_OK) {
                return errCode;
            }
            slaveConnection_ = conn;
        }
        return ExchangeSlaverToMaster(false, verifyDb, slaveStatus);
    }

    if (backupId_ == TaskExecutor::INVALID_TASK_ID) {
        auto pool = TaskExecutor::GetInstance().GetExecutor();
        if (pool == nullptr) {
            LOG_WARN("task pool err when restore");
            return E_OK;
        }
        backupId_ = pool->Execute([this, slaveStatus]() {
            auto [err, conn] = InnerCreate(config_, true);
            if (err != E_OK) {
                return;
            }
            err = conn->ExchangeSlaverToMaster(false, true, slaveStatus);
            if (err != E_OK) {
                LOG_WARN("master backup to slave failed:%{public}d", err);
            }
            backupId_ = TaskExecutor::INVALID_TASK_ID;
        });
    }
    return E_OK;
}

int32_t SqliteConnection::Restore(
    const std::string &databasePath, const std::vector<uint8_t> &destEncryptKey,
    std::shared_ptr<SlaveStatus> slaveStatus, const bool isForceRestore)
{
    return ExchangeSlaverToMaster(true, true, slaveStatus, isForceRestore);
};

int SqliteConnection::LoadExtension(const RdbStoreConfig &config, sqlite3 *dbHandle)
{
    auto pluginLibs = config.GetPluginLibs();
    if (config.GetTokenizer() == CUSTOM_TOKENIZER) {
        pluginLibs.push_back("libcustomtokenizer.z.so");
    }
    if (pluginLibs.empty() || dbHandle == nullptr) {
        return E_OK;
    }
    if (pluginLibs.size() >
        SqliteUtils::MAX_LOAD_EXTENSION_COUNT + (config.GetTokenizer() == CUSTOM_TOKENIZER ? 1 : 0)) {
        LOG_ERROR("failed, size %{public}zu is too large", pluginLibs.size());
        return E_INVALID_ARGS;
    }
    int err = sqlite3_db_config(
        dbHandle, SQLITE_DBCONFIG_ENABLE_LOAD_EXTENSION, SqliteUtils::ENABLE_LOAD_EXTENSION, nullptr);
    if (err != SQLITE_OK) {
        LOG_ERROR("enable failed, err=%{public}d, errno=%{public}d", err, errno);
        return SQLiteError::ErrNo(err);
    }
    for (auto &path : pluginLibs) {
        if (path.empty()) {
            continue;
        }
        err = sqlite3_load_extension(dbHandle, path.c_str(), nullptr, nullptr);
        if (err != SQLITE_OK) {
            LOG_ERROR("load error. err=%{public}d, errno=%{public}d, errmsg:%{public}s, lib=%{public}s", err, errno,
                sqlite3_errmsg(dbHandle), SqliteUtils::Anonymous(path).c_str());
            if (access(path.c_str(), F_OK) != 0) {
                return E_INVALID_FILE_PATH;
            }
            break;
        }
    }
    int ret = sqlite3_db_config(
        dbHandle, SQLITE_DBCONFIG_ENABLE_LOAD_EXTENSION, SqliteUtils::DISABLE_LOAD_EXTENSION, nullptr);
    if (ret != SQLITE_OK) {
        LOG_ERROR("disable failed, err=%{public}d, errno=%{public}d", err, errno);
    }
    return SQLiteError::ErrNo(err == SQLITE_OK ? ret : err);
}