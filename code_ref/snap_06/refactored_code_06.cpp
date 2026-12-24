{
    (void)sql;
    (void)args;
    (void)trxId;
    (void)config;
    return { RdbErr{ E_NOT_SUPPORT }, ValueObject() };
}

std::pair<int32_t, Results> RdbStore::ExecuteExt(const std::string &sql, const Values &args)
{
    (void)sql;
    (void)args;
    return { E_NOT_SUPPORT, -1 };
}

int RdbStore::ExecuteAndGetLong(int64_t &outValue, const std::string &sql, const Values &args)
{
    auto [errCode, value] = Execute(sql, args);
    if (errCode == E_OK) {
        outValue = static_cast<int64_t>(value);
    }
    return errCode;
}

int RdbStore::ExecuteAndGetString(std::string &outValue, const std::string &sql, const Values &args)
{
    auto [errCode, value] = Execute(sql, args);
    if (errCode == E_OK) {
        outValue = static_cast<std::string>(value);
    }
    return errCode;
}

int RdbStore::ExecuteForLastInsertedRowId(int64_t &outValue, const std::string &sql, const Values &args)
{
    auto [errCode, value] = Execute(sql, args);
    if (errCode == E_OK) {
        (void)value.GetLong(outValue);
    }
    return errCode;
}

int RdbStore::ExecuteForChangedRowCount(int64_t &outValue, const std::string &sql, const Values &args)
{
    auto [errCode, value] = Execute(sql, args);
    if (errCode == E_OK) {
        (void)value.GetLong(outValue);
    }
    return errCode;
}

int RdbStore::Backup(const std::string &databasePath, const std::vector<uint8_t> &encryptKey)
{
    return Backup(databasePath, encryptKey, true);
}

int RdbStore::Backup(const std::string &databasePath, const std::vector<uint8_t> &encryptKey, bool verifyDb)
{
    return BackupWithDetail(databasePath, encryptKey, verifyDb).code;
}

RdbErr RdbStore::BackupWithDetail(
    const std::string &databasePath, const std::vector<uint8_t> &encryptKey, bool verifyDb)
{
    (void)verifyDb;
    (void)databasePath;
    (void)encryptKey;
    return RdbErr{ E_NOT_SUPPORT };
}

int RdbStore::Attach(const std::string &alias, const std::string &pathName, const std::vector<uint8_t> encryptKey)
{
    (void)alias;
    (void)pathName;
    (void)encryptKey;
    return E_OK;
}

int RdbStore::Count(int64_t &outValue, const AbsRdbPredicates &predicates)
{
    (void)outValue;
    (void)predicates;
    return E_NOT_SUPPORT;
}

std::pair<int32_t, std::shared_ptr<Transaction>> RdbStore::CreateTransaction(int32_t type)
{
    auto [err, transaction] = CreateTransactionWithDetail(type);
    return { err.code, transaction };
}

std::pair<RdbErr, std::shared_ptr<Transaction>> RdbStore::CreateTransactionWithDetail(int32_t type)
{
    (void)type;
    return { RdbErr{ E_NOT_SUPPORT }, nullptr };
}

int RdbStore::BeginTransaction()
{
    return BeginTransactionWithDetail().code;
}

RdbErr RdbStore::BeginTransactionWithDetail()
{
    return RdbErr{ E_NOT_SUPPORT };
}

std::pair<int, int64_t> RdbStore::BeginTrans()
{
    auto [err, trxId] = BeginTransWithDetail();
    return { err.code, trxId };
}

std::pair<RdbErr, int64_t> RdbStore::BeginTransWithDetail()
{
    return { RdbErr{ E_NOT_SUPPORT }, 0 };
}

int RdbStore::RollBack()
{
    return RollBackWithDetail().code;
}

RdbErr RdbStore::RollBackWithDetail()
{
    return RdbErr{ E_NOT_SUPPORT };
}

int RdbStore::RollBack(int64_t trxId)
{
    return RollBackWithDetail(trxId).code;
}

RdbErr RdbStore::RollBackWithDetail(int64_t trxId)
{
    (void)trxId;
    return RdbErr{ E_NOT_SUPPORT };
}

int RdbStore::Commit()
{
    return CommitWithDetail().code;
}

RdbErr RdbStore::CommitWithDetail()
{
    return RdbErr{ E_NOT_SUPPORT };
}

int RdbStore::Commit(int64_t trxId)
{
    return CommitWithDetail(trxId).code;
}

RdbErr RdbStore::CommitWithDetail(int64_t trxId)
{
    (void)trxId;
    return RdbErr{ E_NOT_SUPPORT };
}

int RdbStore::GetVersion(int &version)
{
    return GetVersionWithDetail(version).code;
}

RdbErr RdbStore::GetVersionWithDetail(int &version)
{
    (void)version;
    return RdbErr{ E_NOT_SUPPORT };
}

int RdbStore::SetVersion(int version)
{
    return SetVersionWithDetail(version).code;
}

RdbErr RdbStore::SetVersionWithDetail(int version)
{
    (void)version;
    return RdbErr{ E_NOT_SUPPORT };
}

bool RdbStore::IsInTransaction()
{
    return true;
}

std::string RdbStore::GetPath()
{
    return "";
}

bool RdbStore::IsHoldingConnection()
{
    return true;
}

bool RdbStore::IsOpen() const
{
    return true;
}

bool RdbStore::IsReadOnly() const
{
    return false;
}

bool RdbStore::IsMemoryRdb() const
{
    return false;
}

int RdbStore::Restore(const std::string &backupPath, const std::vector<uint8_t> &newKey)
{
    return RestoreWithDetail(backupPath, newKey).code;
}

RdbErr RdbStore::RestoreWithDetail(const std::string &backupPath, const std::vector<uint8_t> &newKey)
{
    (void)backupPath;
    (void)newKey;
    return RdbErr{ E_NOT_SUPPORT };
}

int RdbStore::ForceRestore(const std::string &backupPath, const std::vector<uint8_t> &newKey)
{
    (void)backupPath;
    (void)newKey;
    return E_NOT_SUPPORT;
}

int RdbStore::SetDistributedTables(
    const std::vector<std::string> &tables, int32_t type, const DistributedRdb::DistributedConfig &distributedConfig)
{
    return SetDistributedTablesWithDetail(tables, type, distributedConfig).code;
}

RdbErr RdbStore::SetDistributedTablesWithDetail(const std::vector<std::string> &tables, int32_t type,
    const DistributedRdb::DistributedConfig &distributedConfig)
{
    (void)tables;
    (void)type;
    (void)distributedConfig;
    return RdbErr{ E_NOT_SUPPORT };
}

int RdbStore::RetainDeviceData(const std::map<std::string, std::vector<std::string>> &retainDevices)
{
    return RetainDeviceDataWithDetail(retainDevices).code;
}

RdbErr RdbStore::RetainDeviceDataWithDetail(const std::map<std::string, std::vector<std::string>> &retainDevices)
{
    (void)retainDevices;
    return RdbErr{ E_NOT_SUPPORT };
}

int RdbStore::Rekey(const RdbStoreConfig::CryptoParam &cryptoParam)
{
    (void)cryptoParam;
    return E_NOT_SUPPORT;
}

int RdbStore::RekeyEx(const RdbStoreConfig::CryptoParam &cryptoParam)
{
    (void)cryptoParam;
    return E_NOT_SUPPORT;
}

int RdbStore::Release(const ReleaseOption &option)
{
    (void)option;
    return E_NOT_SUPPORT;
}

std::pair<int32_t, int32_t> RdbStore::UpdateDistributedInfo(
    const DistributedRdb::DistributedInfo &distributedInfo, const AbsRdbPredicates &predicates)
{
    auto [err, changed] = UpdateDistributedInfoWithDetail(distributedInfo, predicates);
    return { err.code, changed };
}

std::pair<RdbErr, int32_t> RdbStore::UpdateDistributedInfoWithDetail(
    const DistributedRdb::DistributedInfo &distributedInfo, const AbsRdbPredicates &predicates)
{
    (void)distributedInfo;
    (void)predicates;
    return { RdbErr{ E_NOT_SUPPORT }, 0 };
}

std::string RdbStore::ObtainDistributedTableName(const std::string &device, const std::string &table, int &errCode)
{
    errCode = E_NOT_SUPPORT;
    return table + "_" + device;
}

int RdbStore::SyncEx(const SyncOption &option, const AbsRdbPredicates &predicate, const AsyncBriefEx &callback)
{
    (void)option;
    (void)predicate;
    (void)callback;
    return 0;
}

int RdbStore::Sync(const SyncOption &option, const AbsRdbPredicates &predicate, const AsyncBrief &async)
{
    (void)option;
    (void)predicate;
    (void)async;
    return E_NOT_SUPPORT;
}

int RdbStore::Sync(const SyncOption &option, const std::vector<std::string> &tables, const AsyncDetail &async)
{
    (void)option;
    (void)tables;
    (void)async;
    return E_NOT_SUPPORT;
}

int RdbStore::Sync(const SyncOption &option, const AbsRdbPredicates &predicate, const AsyncDetail &async)
{
    (void)option;
    (void)predicate;
    (void)async;
    return E_NOT_SUPPORT;
}

int RdbStore::StopCloudSync()
{
    return E_NOT_SUPPORT;
}

int RdbStore::Subscribe(const SubscribeOption &option, std::shared_ptr<RdbStoreObserver> observer)
{
    (void)option;
    (void)observer;
    return E_NOT_SUPPORT;
}

int RdbStore::UnSubscribe(const SubscribeOption &option, std::shared_ptr<RdbStoreObserver> observer)
{
    (void)option;
    (void)observer;
    return E_NOT_SUPPORT;
}

int RdbStore::SubscribeObserver(const SubscribeOption &option, const std::shared_ptr<RdbStoreObserver> &observer)
{
    (void)option;
    (void)observer;
    return E_NOT_SUPPORT;
}

int RdbStore::UnsubscribeObserver(const SubscribeOption &option, const std::shared_ptr<RdbStoreObserver> &observer)
{
    (void)option;
    (void)observer;
    return E_NOT_SUPPORT;
}

int RdbStore::RegisterAutoSyncCallback(std::shared_ptr<DetailProgressObserver> observer)
{
    (void)observer;
    return E_NOT_SUPPORT;
}

int RdbStore::UnregisterAutoSyncCallback(std::shared_ptr<DetailProgressObserver> observer)
{
    (void)observer;
    return E_NOT_SUPPORT;
}

int RdbStore::Notify(const std::string &event)
{
    (void)event;
    return E_NOT_SUPPORT;
}

bool RdbStore::IsSlaveDiffFromMaster() const
{
    return false;
}

bool RdbStore::IsSlave_available() const
{
    return false;
}

int32_t RdbStore::GetDbType() const
{
    return DB_SQLITE;
}

std::pair<int32_t, uint32_t> RdbStore::LockCloudContainer()
{
    return { E_OK, 0 };
}

int32_t RdbStore::UnlockCloudContainer()
{
    return E_OK;
}

int RdbStore::InterruptBackup()
{
    return E_OK;
}

int32_t RdbStore::GetBackupStatus() const
{
    return SlaveStatus::UNDEFINED;
}

RdbStore::ModifyTime RdbStore::GetModifyTime(
    const std::string &table, const std::string &column, std::vector<PRIKey> &keys)
{
    (void)table;
    (void)column;
    (void)keys;
    return {};
}

int RdbStore::CleanDirtyData(const std::string &table, uint64_t cursor)
{
    return CleanDirtyDataWithDetail(table, cursor).code;
}

RdbErr RdbStore::CleanDirtyDataWithDetail(const std::string &table, uint64_t cursor)
{
    (void)table;
    (void)cursor;
    return RdbErr{ E_NOT_SUPPORT };
}

int RdbStore::CleanDeviceDirtyData(const std::string &table, uint64_t cursor)
{
    return CleanDeviceDirtyDataWithDetail(table, cursor).code;
}

RdbErr RdbStore::CleanDeviceDirtyDataWithDetail(const std::string &table, uint64_t cursor)
{
    (void)table;
    (void)cursor;
    return RdbErr{ E_NOT_SUPPORT };
}

int RdbStore::GetRebuilt(RebuiltType &rebuilt)
{
    (void)rebuilt;
    return E_NOT_SUPPORT;
}

std::pair<int32_t, int32_t> RdbStore::Attach(
    const RdbStoreConfig &config, const std::string &attachName, int32_t waitTime)
{
    auto [err, attached] = AttachWithDetail(config, attachName, waitTime);
    return { err.code, attached };
}

std::pair<RdbErr, int32_t> RdbStore::AttachWithDetail(
    const RdbStoreConfig &config, const std::string &attachName, int32_t waitTime)
{
    (void)config;
    (void)attachName;
    (void)waitTime;
    return { RdbErr{ E_NOT_SUPPORT }, 0 };
}

std::pair<int32_t, int32_t> RdbStore::Detach(const std::string &attachName, int32_t waitTime)
{
    auto [err, attached] = DetachWithDetail(attachName, waitTime);
    return { err.code, attached };
}

std::pair<RdbErr, int32_t> RdbStore::DetachWithDetail(const std::string &attachName, int32_t waitTime)
{
    (void)attachName;
    (void)waitTime;
    return { RdbErr{ E_NOT_SUPPORT }, 0 };
}

int RdbStore::ModifyLockStatus(const AbsRdbPredicates &predicates, bool isLock)
{
    return ModifyLockStatusWithDetail(predicates, isLock).code;
}

RdbErr RdbStore::ModifyLockStatusWithDetail(const AbsRdbPredicates &predicates, bool isLock)
{
    (void)predicates;
    (void)isLock;
    return RdbErr{ E_NOT_SUPPORT };
}

int RdbStore::SetSearchable(bool isSearchable)
{
    (void)isSearchable;
    return E_NOT_SUPPORT;
}
int RdbStore::RequestFullDataDonation(const std::vector<std::string> &tables)
{
    (void)tables;
    return E_NOT_SUPPORT;
}

std::string RdbStore::GetLogTableName(const std::string &tableName)
{
    return "naturalbase_rdb_aux_" + tableName + "_log";
}

int RdbStore::CleanDirtyLog([[gnu::unused]] const std::string &table, [[gnu::unused]] uint64_t cursor)
{
    return E_NOT_SUPPORT;
}

int RdbStore::ConfigLocale(const std::string &localeStr)
{
    (void)localeStr;
    return E_NOT_SUPPORT;
}

int32_t RdbStore::SetTokenizer(Tokenizer tokenizer)
{
    (void)tokenizer;
    return E_NOT_SUPPORT;
}

int RdbStore::InitKnowledgeSchema(const DistributedRdb::RdbKnowledgeSchema &schema)
{
    return E_NOT_SUPPORT;
}

int RdbStore::RegisterAlgo(const std::string &clstAlgoName, ClusterAlgoFunc func)
{
    (void)func;
    (void)clstAlgoName;
    return E_NOT_SUPPORT;
}

int RdbStore::ArchiveSyncedData(const std::string &table, uint64_t cursor)
{
    (void)table;
    (void)cursor;
    return E_NOT_SUPPORT;
}

int RdbStore::DeleteSyncedData(const std::string &table, const std::vector<std::vector<PRIKey>> &keys)
{
    (void)table;
    (void)keys;
    return E_NOT_SUPPORT;
}

int RdbStore::SetScreenState(ScreenLockState state)
{
    (void)state;
    return E_NOT_SUPPORT;
}

int RdbStore::SetDeviceHealthyState(DeviceHealthyState state)
{
    (void)state;
    return E_NOT_SUPPORT;
}

int RdbStore::AddPolicy(const std::string &policy)
{
    (void)policy;
    return E_NOT_SUPPORT;
}

int RdbStore::RemovePolicy(const std::string &policyName)
{
    (void)policyName;
    return E_NOT_SUPPORT;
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
#define LOG_TAG "RdbStoreConfig"
#include "rdb_store_config.h"

#include <mutex>
#include <sstream>

#include "logger.h"
#include "rdb_errno.h"
#include "rdb_security_manager.h"
#include "string_utils.h"
#include "sqlite_global_config.h"
#include "sqlite_utils.h"
#include "rdb_fault_hiview_reporter.h"

namespace OHOS::NativeRdb {
using namespace OHOS::Rdb;

RdbStoreConfig::RdbStoreConfig(const std::string &name, StorageMode storageMode, bool isReadOnly,
    const std::vector<uint8_t> &encryptKey, const std::string &journalMode, const std::string &syncMode,
    const std::string &databaseFileType, SecurityLevel securityLevel, bool isCreateNecessary, bool autoCheck,
    int journalSize, int pageSize)
    : readOnly_(isReadOnly), isCreateNecessary_(isCreateNecessary), autoCheck_(autoCheck), journalSize_(journalSize),
      pageSize_(pageSize), securityLevel_(securityLevel), storageMode_(storageMode), path_(name),
      journalMode_(journalMode), syncMode_(syncMode), databaseFileType(databaseFileType)
{
    name_ = StringUtils::ExtractFileName(name);
    cryptoParam_.encryptKey_ = encryptKey;
    walLimitSize_ = GlobalExpr::DB_WAL_DEFAULT_SIZE;
    checkpointSize_ = GlobalExpr::DB_WAL_WARNING_SIZE;
    startCheckpointSize_ = GlobalExpr::DB_WAL_SIZE_LIMIT_MIN;
    clearMemorySize_ = GlobalExpr::CLEAR_MEMORY_SIZE;
}

RdbStoreConfig::~RdbStoreConfig()
{
    ClearEncryptKey();
}

/**
 * Obtains the database name.
 */
std::string RdbStoreConfig::GetName() const
{
    return name_;
}

/**
 * Obtains the database path.
 */
std::string RdbStoreConfig::GetPath() const
{
    return path_;
}

/**
 * Obtains the storage mode.
 */
StorageMode RdbStoreConfig::GetStorageMode() const
{
    return storageMode_;
}

/**
 * Obtains the journal mode in this {@code StoreConfig} object.
 */
std::string RdbStoreConfig::GetJournalMode() const
{
    return journalMode_;
}

/**
 * Obtains the synchronization mode in this {@code StoreConfig} object.
 */
std::string RdbStoreConfig::GetSyncMode() const
{
    return syncMode_;
}

/**
 * Checks whether the database is read-only.
 */
bool RdbStoreConfig::IsReadOnly() const
{
    return readOnly_;
}

/**
 * Checks whether the database is memory.
 */
bool RdbStoreConfig::IsMemoryRdb() const
{
    return GetStorageMode() == StorageMode::MODE_MEMORY;
}

/**
 * Obtains the database file type in this {@code StoreConfig} object.
 */
std::string RdbStoreConfig::GetDatabaseFileType() const
{
    return databaseFileType;
}

void RdbStoreConfig::SetName(std::string name)
{
    this->name_ = std::move(name);
}

/**
 * Sets the journal mode  for the object.
 */
void RdbStoreConfig::SetJournalMode(JournalMode journalMode)
{
    this->journalMode_ = GetJournalModeValue(journalMode);
}

void RdbStoreConfig::SetJournalMode(const std::string &journalMode)
{
    this->journalMode_ = journalMode;
}

void RdbStoreConfig::SetDatabaseFileType(DatabaseFileType type)
{
    this->databaseFileType = GetDatabaseFileTypeValue(type);
}

/**
 * Sets the path  for the object.
 */
void RdbStoreConfig::SetPath(std::string path)
{
    this->path_ = std::move(path);
}

void RdbStoreConfig::SetStorageMode(StorageMode storageMode)
{
    this->storageMode_ = storageMode;
}

bool RdbStoreConfig::IsAutoCheck() const
{
    return autoCheck_;
}
void RdbStoreConfig::SetAutoCheck(bool autoCheck)
{
    this->autoCheck_ = autoCheck;
}
int RdbStoreConfig::GetJournalSize() const
{
    return journalSize_;
}
void RdbStoreConfig::SetJournalSize(int journalSize)
{
    this->journalSize_ = journalSize;
}
int RdbStoreConfig::GetPageSize() const
{
    return pageSize_;
}
void RdbStoreConfig::SetPageSize(int pageSize)
{
    this->pageSize_ = pageSize;
}
EncryptAlgo RdbStoreConfig::GetEncryptAlgo() const
{
    return static_cast<EncryptAlgo>(cryptoParam_.encryptAlgo);
}
void RdbStoreConfig::SetEncryptAlgo(EncryptAlgo encryptAlgo)
{
    this->cryptoParam_.encryptAlgo = static_cast<int32_t>(encryptAlgo);
}

void RdbStoreConfig::SetReadOnly(bool readOnly)
{
    this->readOnly_ = readOnly;
}

int RdbStoreConfig::SetDistributedType(DistributedType type)
{
    if (type != DistributedType::RDB_DEVICE_COLLABORATION) {
        LOG_ERROR("type is invalid.");
        return E_ERROR;
    }
    distributedType_ = type;
    return E_OK;
}

DistributedType RdbStoreConfig::GetDistributedType() const
{
    return distributedType_;
}

int RdbStoreConfig::SetBundleName(const std::string &bundleName)
{
    if (bundleName.empty()) {
        LOG_ERROR("bundleName is empty.");
        return E_ERROR;
    }
    bundleName_ = bundleName;
    return E_OK;
}

std::string RdbStoreConfig::GetBundleName() const
{
    return bundleName_;
}

void RdbStoreConfig::SetModuleName(const std::string &moduleName)
{
    moduleName_ = moduleName;
}

std::string RdbStoreConfig::GetModuleName() const
{
    return moduleName_;
}

void RdbStoreConfig::SetServiceName(const std::string &serviceName)
{
    SetBundleName(serviceName);
}

void RdbStoreConfig::SetArea(int32_t area)
{
    area_ = area + 1;
}

int32_t RdbStoreConfig::GetArea() const
{
    return area_;
}

std::string RdbStoreConfig::GetJournalModeValue(JournalMode journalMode)
{
    std::string value = "";

    switch (journalMode) {
        case JournalMode::MODE_DELETE:
            return "DELETE";
        case JournalMode::MODE_TRUNCATE:
            return "TRUNCATE";
        case JournalMode::MODE_PERSIST:
            return "PERSIST";
        case JournalMode::MODE_MEMORY:
            return "MEMORY";
        case JournalMode::MODE_WAL:
            return "WAL";
        case JournalMode::MODE_OFF:
            return "OFF";
        default:
            break;
    }
    return value;
}

std::string RdbStoreConfig::GetSyncModeValue(SyncMode syncMode)
{
    std::string value = "";
    switch (syncMode) {
        case SyncMode::MODE_OFF:
            return "MODE_OFF";
        case SyncMode::MODE_NORMAL:
            return "MODE_NORMAL";
        case SyncMode::MODE_FULL:
            return "MODE_FULL";
        case SyncMode::MODE_EXTRA:
            return "MODE_EXTRA";
        default:
            break;
    }

    return value;
}

std::string RdbStoreConfig::GetDatabaseFileTypeValue(DatabaseFileType databaseFileType)
{
    std::string value = "";
    switch (databaseFileType) {
        case DatabaseFileType::NORMAL:
            return "db";
        case DatabaseFileType::BACKUP:
            return "backup";
        case DatabaseFileType::CORRUPT:
            return "corrupt";
        default:
            break;
    }

    return value;
}

void RdbStoreConfig::SetSecurityLevel(SecurityLevel sl)
{
    securityLevel_ = sl;
}

SecurityLevel RdbStoreConfig::GetSecurityLevel() const
{
    return securityLevel_;
}

void RdbStoreConfig::SetEncryptStatus(const bool status)
{
    this->isEncrypt_ = status;
}

bool RdbStoreConfig::IsEncrypt() const
{
    if (cryptoParam_.encryptAlgo == EncryptAlgo::PLAIN_TEXT) {
        return false;
    }
    return isEncrypt_ || !cryptoParam_.encryptKey_.empty();
}

bool RdbStoreConfig::IsCreateNecessary() const
{
    return isCreateNecessary_;
}

void RdbStoreConfig::SetCreateNecessary(bool isCreateNecessary)
{
    isCreateNecessary_ = isCreateNecessary;
}

int RdbStoreConfig::GetReadConSize() const
{
    return readConSize_;
}

void RdbStoreConfig::SetReadConSize(int readConSize)
{
    readConSize_ = readConSize;
}

void RdbStoreConfig::SetEncryptKey(const std::vector<uint8_t> &encryptKey)
{
    cryptoParam_.encryptKey_.assign(cryptoParam_.encryptKey_.size(), 0);
    cryptoParam_.encryptKey_ = encryptKey;
}

void RdbStoreConfig::RestoreEncryptKey(const std::vector<uint8_t> &encryptKey) const
{
    RdbSecurityManager::GetInstance().RestoreKeyFile(GetPath(), encryptKey);
    cryptoParam_.encryptKey_.assign(cryptoParam_.encryptKey_.size(), 0);
    newEncryptKey_.assign(newEncryptKey_.size(), 0);
    cryptoParam_.encryptKey_ = encryptKey;
}

std::vector<uint8_t> RdbStoreConfig::GetEncryptKey() const
{
    return cryptoParam_.encryptKey_;
}

void RdbStoreConfig::ResetEncryptKey(const std::vector<uint8_t> &encryptKey) const
{
    cryptoParam_.encryptKey_.assign(cryptoParam_.encryptKey_.size(), 0);
    cryptoParam_.encryptKey_ = encryptKey;
}

void RdbStoreConfig::ChangeEncryptKey() const
{
    RdbSecurityManager::GetInstance().ChangeKeyFile(GetPath());
    if (newEncryptKey_.empty()) {
        return;
    }
    cryptoParam_.encryptKey_.assign(cryptoParam_.encryptKey_.size(), 0);
    cryptoParam_.encryptKey_.assign(newEncryptKey_.data(), newEncryptKey_.data() + newEncryptKey_.size());
    newEncryptKey_.assign(newEncryptKey_.size(), 0);
    newEncryptKey_.resize(0);
}

std::vector<uint8_t> RdbStoreConfig::GetNewEncryptKey() const
{
    return newEncryptKey_;
}

int32_t RdbStoreConfig::Initialize() const
{
    return GenerateEncryptedKey();
}

int32_t RdbStoreConfig::GenerateEncryptedKey() const
{
    if (!isEncrypt_ || !cryptoParam_.encryptKey_.empty() || cryptoParam_.encryptAlgo == EncryptAlgo::PLAIN_TEXT) {
        return E_OK;
    }

    auto name = bundleName_;
    if (name.empty()) {
        RdbFaultHiViewReporter::ReportFault(RdbFaultDbFileEvent(RdbFaultType::FT_OPEN, E_ROOT_KEY_FAULT, *this,
            "bundleName is not configured, fallback to path-based name"));
        name = std::string(path_).substr(0, path_.rfind("/") + 1);
    }
    using KeyFileType = RdbSecurityManager::KeyFileType;
    auto errCode = RdbSecurityManager::GetInstance().Init(name);
    if (errCode != E_OK) {
        RdbFaultHiViewReporter::ReportFault(RdbFaultDbFileEvent(RdbFaultType::FT_OPEN, E_ROOT_KEY_FAULT, *this,
            "gen root key fail ret=" + std::to_string(errCode)));
        LOG_ERROR("generate root encrypt key failed, bundleName_:%{public}s", bundleName_.c_str());
        return errCode;
    }
    auto rdbPwd = RdbSecurityManager::GetInstance().GetRdbPassword(path_, KeyFileType::PUB_KEY_FILE);
    if (rdbPwd.IsValid()) {
        cryptoParam_.encryptKey_ = std::vector<uint8_t>(rdbPwd.GetData(), rdbPwd.GetData() + rdbPwd.GetSize());
    }
    rdbPwd.Clear();
    if (RdbSecurityManager::GetInstance().IsKeyFileExists(path_, KeyFileType::PUB_KEY_FILE_NEW_KEY)) {
        auto rdbNewPwd = RdbSecurityManager::GetInstance().GetRdbPassword(path_, KeyFileType::PUB_KEY_FILE_NEW_KEY);
        if (rdbNewPwd.IsValid()) {
            newEncryptKey_ = std::vector<uint8_t>(rdbNewPwd.GetData(), rdbNewPwd.GetData() + rdbNewPwd.GetSize());
        }
        rdbPwd.Clear();
    }
    if (cryptoParam_.encryptKey_.empty() && newEncryptKey_.empty()) {
        LOG_WARN("key is inValid, bundleName_:%{public}s", bundleName_.c_str());
    }
    return E_OK;
}

void RdbStoreConfig::ClearEncryptKey()
{
    cryptoParam_.encryptKey_.assign(cryptoParam_.encryptKey_.size(), 0);
    newEncryptKey_.assign(newEncryptKey_.size(), 0);
}

void RdbStoreConfig::SetScalarFunction(const std::string &functionName, int argc, ScalarFunction function)
{
    customScalarFunctions_.try_emplace(functionName, ScalarFunctionInfo(function, argc));
}

void RdbStoreConfig::SetScalarFunctions(const std::map<std::string, ScalarFunctionInfo> functions)
{
    customScalarFunctions_ = functions;
}

std::map<std::string, ScalarFunctionInfo> RdbStoreConfig::GetScalarFunctions() const
{
    return customScalarFunctions_;
}

void RdbStoreConfig::SetDataGroupId(const std::string &DataGroupId)
{
    dataGroupId_ = DataGroupId;
}

std::string RdbStoreConfig::GetDataGroupId() const
{
    return dataGroupId_;
}

void RdbStoreConfig::SetAutoClean(bool isAutoClean)
{
    isAutoClean_ = isAutoClean;
}

bool RdbStoreConfig::GetAutoClean() const
{
    return isAutoClean_;
}

void RdbStoreConfig::SetAutoCleanDevice(bool isAutoCleanDevice)
{
    isAutoCleanDevice_ = isAutoCleanDevice;
}

bool RdbStoreConfig::GetAutoCleanDevice() const
{
    return isAutoCleanDevice_;
}

void RdbStoreConfig::SetIsVector(bool isVector)
{
    isVector_ = isVector;
    isVector ? SetDBType(DB_VECTOR) : SetDBType(DB_SQLITE);
}

bool RdbStoreConfig::IsVector() const
{
    return isVector_;
}

void RdbStoreConfig::SetCustomDir(const std::string &customDir)
{
    customDir_ = customDir;
}

std::string RdbStoreConfig::GetCustomDir() const
{
    return customDir_;
}

void RdbStoreConfig::SetVisitorDir(const std::string &visitorDir)
{
    visitorDir_ = visitorDir;
}

std::string RdbStoreConfig::GetVisitorDir() const
{
    return visitorDir_;
}

void RdbStoreConfig::SetServerPath(const std::string &serverPath)
{
    serverPath_ = serverPath;
}

std::string RdbStoreConfig::GetServerPath() const
{
    return serverPath_;
}

void RdbStoreConfig::SetReplicaPath(const std::string &replicaPath)
{
    replicaPath_ = replicaPath;
}

std::string RdbStoreConfig::GetReplicaPath() const
{
    return replicaPath_;
}

void RdbStoreConfig::SetBinlogFileSize(uint32_t size)
{
    binlogFileSize_ = size;
}

uint32_t RdbStoreConfig::GetBinlogFileSize() const
{
    return binlogFileSize_;
}

bool RdbStoreConfig::IsSearchable() const
{
    return isSearchable_;
}

void RdbStoreConfig::SetSearchable(bool isSearchable)
{
    isSearchable_ = isSearchable;
}

SilentAccessibleStatus RdbStoreConfig::GetSilentAccessibleStatus() const
{
    if (!isSilentAccessible_.has_value()) {
        return SilentAccessibleStatus::UNKNOWN;
    }
    return isSilentAccessible_.value() ? SilentAccessibleStatus::SUPPORT : SilentAccessibleStatus::NOSUPPORT;
}

void RdbStoreConfig::SetSilentAccessible(bool isSilentAccessible)
{
    isSilentAccessible_ = isSilentAccessible;
}

int RdbStoreConfig::GetWriteTime() const
{
    return writeTimeout_;
}

void RdbStoreConfig::SetWriteTime(int timeout)
{
    writeTimeout_ = std::max(MIN_TIMEOUT, std::min(MAX_TIMEOUT, timeout));
}

int RdbStoreConfig::GetTransactionTime() const
{
    return transactionTimeout_;
}

void RdbStoreConfig::SetTransactionTime(int timeout)
{
    transactionTimeout_ = std::max(MIN_TIMEOUT, std::min(MAX_TIMEOUT, timeout));
}

bool RdbStoreConfig::IsCustomEncryptParam() const
{
    return customEncryptParam_;
}

int RdbStoreConfig::GetReadTime() const
{
    return readTimeout_;
}

void RdbStoreConfig::SetReadTime(int timeout)
{
    readTimeout_ = std::max(MIN_TIMEOUT, std::min(MAX_TIMEOUT, timeout));
}

void RdbStoreConfig::SetRoleType(RoleType role)
{
    role_ = role;
}

uint32_t RdbStoreConfig::GetRoleType() const
{
    return role_;
}

void RdbStoreConfig::SetDBType(int32_t dbType)
{
    dbType_ = dbType;
}

int32_t RdbStoreConfig::GetDBType() const
{
    return dbType_;
}

void RdbStoreConfig::SetAllowRebuild(bool allowRebuild)
{
    this->allowRebuilt_ = allowRebuild;
}

bool RdbStoreConfig::GetAllowRebuild() const
{
    return allowRebuilt_;
}

bool RdbStoreConfig::IsLocalOnly() const
{
    return isLocalOnly_;
}

void RdbStoreConfig::SetLocalOnly(bool isLocalOnly)
{
    isLocalOnly_ = isLocalOnly;
}

bool RdbStoreConfig::IsAuditEnabled() const
{
    return isAuditEnabled_;
}

void RdbStoreConfig::SetAuditEnabled(bool isAuditEnabled)
{
    isAuditEnabled_ = isAuditEnabled;
}

bool RdbStoreConfig::IsDumpStackOnFileDeletionEnabled() const
{
    return dumpStackOnFileDeletion_;
}

void RdbStoreConfig::EnableDumpStackOnFileDeletion(bool enable)
{
    dumpStackOnFileDeletion_ = enable;
}

void RdbStoreConfig::SetIntegrityCheck(IntegrityCheck checkType)
{
    checkType_ = checkType;
}

IntegrityCheck RdbStoreConfig::GetIntegrityCheck() const
{
    return checkType_;
}

int32_t RdbStoreConfig::GetIter() const
{
    return cryptoParam_.iterNum;
}

void RdbStoreConfig::SetIter(int32_t iter) const
{
    cryptoParam_.iterNum = iter;
}

void RdbStoreConfig::SetPluginLibs(const std::vector<std::string> &pluginLibs)
{
    pluginLibs_ = pluginLibs;
}

std::vector<std::string> RdbStoreConfig::GetPluginLibs() const
{
    return pluginLibs_;
}

int32_t RdbStoreConfig::GetHaMode() const
{
    return haMode_;
}

void RdbStoreConfig::SetHaMode(int32_t haMode)
{
    haMode_ = haMode;
}

PromiseInfo RdbStoreConfig::GetPromiseInfo() const
{
    return promiseInfo_;
}

void RdbStoreConfig::SetPromiseInfo(PromiseInfo promiseInfo)
{
    promiseInfo_ = promiseInfo;
}

Tokenizer RdbStoreConfig::GetTokenizer() const
{
    return tokenizer_;
}

void RdbStoreConfig::SetTokenizer(Tokenizer tokenizer) const
{
    tokenizer_ = tokenizer;
}

ssize_t RdbStoreConfig::GetWalLimitSize() const
{
    return walLimitSize_;
}

void RdbStoreConfig::SetEnableSemanticIndex(bool enableSemanticIndex)
{
    enableSemanticIndex_ = enableSemanticIndex;
}

bool RdbStoreConfig::GetEnableSemanticIndex() const
{
    return enableSemanticIndex_;
}

void RdbStoreConfig::SetVersion(ConfigVersion version)
{
    version_ = version;
}

ConfigVersion RdbStoreConfig::GetVersion() const
{
    return version_;
}

void RdbStoreConfig::SetWalLimitSize(ssize_t size)
{
    if (size < GlobalExpr::DB_WAL_DEFAULT_SIZE) {
        size = GlobalExpr::DB_WAL_DEFAULT_SIZE;
    }
    if (size > GlobalExpr::DB_WAL_SIZE_LIMIT_MAX) {
        size = GlobalExpr::DB_WAL_SIZE_LIMIT_MAX;
    }
    walLimitSize_ = size;
    // '(size >> 1) + (size >> 2)' Size of the WAL file that does not checkpoint within 5 minutes when sqlite_busy
    checkpointSize_ = (size >> 1) + (size >> 2);
    if (startCheckpointSizeRaw_ > 0) {
        ssize_t userStartCheckpointSize = startCheckpointSizeRaw_;
        if (userStartCheckpointSize > checkpointSize_) {
            LOG_WARN("startCheckpointSize exceeds checkpointSize, clamped: %{public}zd", userStartCheckpointSize);
            userStartCheckpointSize = checkpointSize_;
        }
        startCheckpointSize_ = userStartCheckpointSize;
    } else {
        // '(size >> 5) + (size >> 7)' Size of the WAL file for starting checkpoint.
        startCheckpointSize_ = (size >> 5) + (size >> 7);
    }
}

int32_t RdbStoreConfig::GetClearMemorySize() const
{
    return clearMemorySize_;
}

void RdbStoreConfig::SetClearMemorySize(int32_t size)
{
    if (size < 0 || size > GlobalExpr::CLEAR_MEMORY_SIZE) {
        LOG_WARN("size is inValid, size:%{public}d", size);
        size = GlobalExpr::CLEAR_MEMORY_SIZE;
    }
    clearMemorySize_ = size;
}

std::string RdbStoreConfig::GetCollatorLocales() const
{
    return collatorLocales_.Get();
}

void RdbStoreConfig::SetCollatorLocales(const std::string &locales) const
{
    collatorLocales_.Set(locales);
}

ssize_t RdbStoreConfig::GetCheckpointSize() const
{
    return checkpointSize_;
}

ssize_t RdbStoreConfig::GetStartCheckpointSize() const
{
    return startCheckpointSize_;
}

int32_t RdbStoreConfig::GetSubUser() const
{
    return subUser_;
}

void RdbStoreConfig::SetSubUser(int32_t subUser)
{
    subUser_ = subUser;
}

void RdbStoreConfig::EnableRekey(bool enable)
{
    autoRekey_ = enable;
}

void RdbStoreConfig::SetEncryptStatus(const bool status) const
{
    this->isEncrypt_ = status;
}

int32_t RdbStoreConfig::GetEncryptionGranularity() const
{
    return encryptionGranularity_;
}

void RdbStoreConfig::SetEncryptionGranularity(EncryptedConfig encryptionGranularity)
{
    encryptionGranularity_ = static_cast<int32_t>(encryptionGranularity);
}

int32_t RdbStoreConfig::GetBaseSecurityLevel() const
{
    return baseSecurityLevel_;
}

void RdbStoreConfig::SetBaseSecurityLevel(BSecurityLevel baseSecurityLevel)
{
    baseSecurityLevel_ = static_cast<int32_t>(baseSecurityLevel);
}

bool RdbStoreConfig::IsAccessControl() const
{
    return accessControl_;
}

void RdbStoreConfig::SetAccessControl(bool accessControl)
{
    accessControl_ = accessControl;
}

void RdbStoreConfig::SetCryptoParam(const RdbStoreConfig::CryptoParam &cryptoParam) const
{
    cryptoParam_ = cryptoParam;
    if (cryptoParam.encryptAlgo == EncryptAlgo::PLAIN_TEXT) {
        cryptoParam_.encryptKey_ = {};
    }
    customEncryptParam_ = !cryptoParam_.encryptKey_.empty();
}

RdbStoreConfig::CryptoParam RdbStoreConfig::GetCryptoParam() const
{
    return cryptoParam_;
}

RdbStoreConfig::CryptoParam::CryptoParam() = default;

RdbStoreConfig::CryptoParam::~CryptoParam()
{
    encryptKey_.assign(encryptKey_.size(), 0);
}

bool RdbStoreConfig::CryptoParam::IsValid() const
{
    int32_t count = iterNum;
    if (count < 0) {
        return false;
    }

    if (encryptAlgo < AES_256_GCM || encryptAlgo > PLAIN_TEXT) {
        return false;
    }

    if (hmacAlgo < SHA1 || hmacAlgo > SHA512) {
        return false;
    }

    if (kdfAlgo < KDF_SHA1 || kdfAlgo > KDF_SHA512) {
        return false;
    }

    return (cryptoPageSize != 0) && ((cryptoPageSize & DB_INVALID_CRYPTO_PAGE_SIZE_MASK) == 0) &&
           (cryptoPageSize & (cryptoPageSize - 1)) == 0;
}

std::string RdbStoreConfig::ToString() const
{
    std::stringstream oss;
    oss << " bundleName:" << bundleName_ << ",";
    oss << " moduleName:" << moduleName_ << ",";
    oss << " dataGroupId:" << dataGroupId_ << ",";
    oss << " path:" << SqliteUtils::Anonymous(path_) << ",";
    oss << " storageMode:" << static_cast<int32_t>(storageMode_) << ",";
    oss << " journalMode:" << journalMode_ << ",";
    oss << " syncMode:" << syncMode_ << ",";
    oss << " databaseFileType:" << databaseFileType << ",";
    oss << " isEncrypt:" << IsEncrypt() << ",";
    oss << " accessControl:" << IsAccessControl() << ",";
    oss << " isSearchable:" << IsSearchable() << ",";
    oss << " readOnly_:" << readOnly_ << ",";
    oss << " securityLevel:" << static_cast<int32_t>(securityLevel_) << ",";
    oss << " journalSize:" << journalSize_ << ",";
    oss << " pageSize:" << pageSize_ << ",";
    oss << " dbType:" << dbType_ << ",";
    oss << " customDir:" << SqliteUtils::Anonymous(customDir_) << ",";
    oss << " haMode:" << haMode_ << ",";
    oss << " pluginLibs size:" << pluginLibs_.size() << ",";
    oss << " area:" << area_ << ",";
    oss << " serverPath:" << SqliteUtils::Anonymous(serverPath_) << ",";
    oss << " replicaPath:" << SqliteUtils::Anonymous(replicaPath_) << ",";
    oss << " binlogFileSize:" << binlogFileSize_ << ",";
    return oss.str();
}

std::string RdbStoreConfig::FormatCfg(const RdbStoreConfig &first, const RdbStoreConfig &second)
{
    std::stringstream oss;
    oss << " storageMode:" << static_cast<int32_t>(first.storageMode_) << "->"
        << static_cast<int32_t>(second.storageMode_) << ",";
    oss << " journalMode:" << first.journalMode_ << "->" << second.journalMode_ << ",";
    oss << " syncMode:" << first.syncMode_ << "->" << second.syncMode_ << ",";
    oss << " databaseFileType:" << first.databaseFileType << "->" << second.databaseFileType << ",";
    oss << " isEncrypt:" << first.IsEncrypt() << "->" << second.IsEncrypt() << ",";
    oss << " accessControl:" << first.IsAccessControl() << "->" << second.IsAccessControl() << ",";
    if (first.dbType_ == DB_VECTOR && second.dbType_ == DB_VECTOR) {
        oss << " encryptionGranularity:" << first.encryptionGranularity_ << "->" << second.encryptionGranularity_
            << ",";
        oss << " baseSecurityLevel:" << first.baseSecurityLevel_ << "->" << second.baseSecurityLevel_ << ",";
    }
    oss << " isSearchable:" << first.IsSearchable() << "->" << second.IsSearchable() << ",";
    oss << " readOnly_:" << first.readOnly_ << "->" << second.readOnly_ << ",";
    oss << " securityLevel:" << static_cast<int32_t>(first.securityLevel_) << "->"
        << static_cast<int32_t>(second.securityLevel_) << ",";
    oss << " journalSize:" << first.journalSize_ << "->" << second.journalSize_ << ",";
    oss << " pageSize:" << first.pageSize_ << "->" << second.pageSize_ << ",";
    oss << " dbType:" << first.dbType_ << "->" << second.dbType_ << ",";
    oss << " customDir:" << SqliteUtils::Anonymous(first.customDir_) << "->"
        << SqliteUtils::Anonymous(second.customDir_) << ",";
    oss << " haMode:" << first.haMode_ << "->" << second.haMode_ << ",";
    oss << " pluginLibs size:" << first.pluginLibs_.size() << "->" << second.pluginLibs_.size() << ",";
    oss << " area:" << first.area_ << "->" << second.area_ << ",";
    oss << " serverPath:" << SqliteUtils::Anonymous(first.serverPath_) << "->"
        << SqliteUtils::Anonymous(second.serverPath_) << ",";
    oss << " replicaPath:" << SqliteUtils::Anonymous(first.replicaPath_) << "->"
        << SqliteUtils::Anonymous(second.replicaPath_) << ",";
    oss << " binlogFileSize:" << first.binlogFileSize_ << "->" << second.binlogFileSize_ << ",";
    return oss.str();
}

void RdbStoreConfig::SetRegisterInfo(RegisterType type, bool state) const
{
    registerInfo_.Set(type, state);
}

bool RdbStoreConfig::GetRegisterInfo(RegisterType type) const
{
    return registerInfo_.Get(type);
}

bool RdbStoreConfig::IsEqualRegisterInfo(const RdbStoreConfig& config) const
{
    return registerInfo_ == config.registerInfo_;
}

void RdbStoreConfig::SetStartCheckpointSize(ssize_t size)
{
    if (size <= 0) {
        LOG_WARN("startCheckpointSize is invalid, size:%{public}zd", size);
        size = GlobalExpr::DB_WAL_SIZE_LIMIT_MIN;
    }
    startCheckpointSizeRaw_ = size;
    if (size > checkpointSize_) {
        LOG_WARN("startCheckpointSize exceeds checkpointSize, clamped: %{public}zd", size);
        size = checkpointSize_;
    }
    startCheckpointSize_ = size;
}
} // namespace OHOS::NativeRdb

/**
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
#define LOG_TAG "RdbSecurityManager"
#include "rdb_security_manager.h"

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <dlfcn.h>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

#include <string>
#include <tuple>
#include <utility>

#include "file_ex.h"
#include "hmac/rdb_hmac.h"
#include "logger.h"
#include "rdb_errno.h"
#include "rdb_platform.h"
#include "sqlite_utils.h"
#include "string_utils.h"
#include "rdb_fault_hiview_reporter.h"
#include "relational_store_crypt.h"

namespace OHOS {
namespace NativeRdb {
using namespace OHOS::Rdb;
using Reportor = RdbFaultHiViewReporter;
using Creator = std::shared_ptr<OHOS::NativeRdb::RDBCrypto> (*)(const std::vector<uint8_t> &rootKeyAlias);
using GenerateRandomNumFunc = std::vector<uint8_t> (*)(const uint32_t, RDBCryptoFault &);

RdbPassword::RdbPassword() = default;

RdbPassword::~RdbPassword()
{
    (void)Clear();
}

bool RdbPassword::operator==(const RdbPassword &input) const
{
    if (size_ != input.GetSize()) {
        return false;
    }
    return memcmp(data_, input.GetData(), size_) == 0;
}

bool RdbPassword::operator!=(const RdbPassword &input) const
{
    return !(*this == input);
}

size_t RdbPassword::GetSize() const
{
    return size_;
}

const uint8_t *RdbPassword::GetData() const
{
    return data_;
}

int RdbPassword::SetValue(const uint8_t *inputData, size_t inputSize)
{
    if (inputSize > MAX_PASSWORD_SIZE) {
        return E_ERROR;
    }
    if (inputSize != 0 && inputData == nullptr) {
        return E_ERROR;
    }

    if (inputSize != 0) {
        std::copy(inputData, inputData + inputSize, data_);
    }

    size_t filledSize = std::min(size_, MAX_PASSWORD_SIZE);
    if (inputSize < filledSize) {
        std::fill(data_ + inputSize, data_ + filledSize, UCHAR_MAX);
    }

    size_ = inputSize;
    return E_OK;
}

int RdbPassword::Clear()
{
    return SetValue(nullptr, 0);
}

bool RdbPassword::IsValid() const
{
    return size_ != 0;
}

RdbSecurityManager::RdbSecurityManager()
    : rootAlias_(std::vector<uint8_t>(RDB_ROOT_KEY_ALIAS, RDB_ROOT_KEY_ALIAS + strlen(RDB_ROOT_KEY_ALIAS))),
      handle_(nullptr)
{
}

void RdbSecurityManager::SetBundleName(const std::string &bundleName)
{
    std::lock_guard<std::mutex> lock(bundleNameMutex_);
    bundleNames_.insert(bundleName);
}

std::set<std::string> RdbSecurityManager::GetBundleNames()
{
    std::lock_guard<std::mutex> lock(bundleNameMutex_);
    return bundleNames_;
}

std::string RdbSecurityManager::GetBundleName()
{
    std::lock_guard<std::mutex> lock(bundleNameMutex_);
    if (bundleNames_.empty()) {
        return "";
    }
    std::string result;
    for (const auto& bundleName: bundleNames_) {
        if (!result.empty()) {
            result += " ";
        }
        result += bundleName;
    }
    return result;
}

RdbSecurityManager::~RdbSecurityManager()
{
    rdbCrypto_ = nullptr;
    if (handle_ != nullptr) {
        dlclose(handle_);
        handle_ = nullptr;
    }
}

std::vector<uint8_t> RdbSecurityManager::GenerateRandomNum(uint32_t len)
{
    auto handle = GetHandle();
    if (handle == nullptr) {
        return {};
    }
    auto generateRandomNum = reinterpret_cast<GenerateRandomNumFunc>(dlsym(handle, "GenerateRdbRandomNum"));
    if (generateRandomNum == nullptr) {
        LOG_ERROR("dlsym GenerateRandomNum failed(%{public}d)!", errno);
        return {};
    }
    RDBCryptoFault rdbFault;
    auto ret = generateRandomNum(len, rdbFault);
    ReportCryptFault(rdbFault.code, rdbFault.message);
    return ret;
}

bool RdbSecurityManager::SaveSecretKeyToFile(const std::string &keyFile, const std::vector<uint8_t> &workKey)
{
    LOG_INFO("begin keyFile%{public}s.", SqliteUtils::Anonymous(keyFile).c_str());

    std::vector<uint8_t> key = workKey.empty() ? GenerateRandomNum(RDB_KEY_SIZE) : workKey;
    if (key.empty()) {
        return false;
    }
    std::shared_ptr<const char> autoClean =
        std::shared_ptr<const char>("autoClean", [&key](const char *) mutable { key.assign(key.size(), 0); });
    auto [res, secretContent] = EncryptWorkKey(key);
    if (!res || secretContent.encrypt_.empty()) {
        Reportor::ReportFault(RdbFaultEvent(RdbFaultType::FT_OPEN, E_WORK_KEY_FAIL,
            GetBundleName() + "res:" + std::to_string(res), "key is empty"));
        LOG_ERROR("EncryptWorkKey failed, keyFile%{public}s", SqliteUtils::Anonymous(keyFile).c_str());
        return false;
    }
    return SaveSecretKeyToDisk(keyFile, secretContent);
}

std::vector<char> RdbSecurityManager::GenerateHMAC(std::vector<char> &data)
{
    auto [error, result] = GenerateHmacSha256(data, HMAC_SIZE);
    if (!error.empty()) {
        LOG_ERROR("GenerateHMAC failed:%{public}s", error.c_str());
        Reportor::ReportFault(RdbFaultEvent(RdbFaultType::FT_HMAC_FILE, E_DFX_HMAC_KEY_FAIL, GetBundleName(), error));
    }
    return std::move(result);
}

bool RdbSecurityManager::SaveSecretKeyToDisk(const std::string &keyPath, const RdbSecretContent &secretContent)
{
    LOG_INFO("begin keyPath:%{public}s.", SqliteUtils::Anonymous(keyPath).c_str());
    std::vector<char> payload;
    payload.push_back(secretContent.version);
    payload.insert(payload.end(), secretContent.nonce_.begin(), secretContent.nonce_.end());
    payload.insert(payload.end(), secretContent.encrypt_.begin(), secretContent.encrypt_.end());
    auto hmacKey = GenerateHMAC(payload);
    payload.insert(payload.end(), hmacKey.begin(), hmacKey.end());
    bool ret = false;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        auto fd = open(keyPath.c_str(), O_WRONLY | O_CREAT, S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP);
        if (fd >= 0) {
            uint64_t tag = fdsan_create_owner_tag(FDSAN_OWNER_TYPE_FILE, 0xD001650);
            fdsan_exchange_owner_tag(fd, 0, tag);
            fdsan_close_with_tag(fd, tag);
            ret = SaveBufferToFile(keyPath, payload);
        }
    }
    if (!ret) {
        Reportor::ReportFault(RdbFaultEvent(
            RdbFaultType::FT_EX_FILE, E_WORK_KEY_FAIL, GetBundleName(), "save fail errno=" + std::to_string(errno)));
        LOG_ERROR("Save key to file fail errno:%{public}d", errno);
    }
    return ret;
}

void RdbSecurityManager::ReportCryptFault(int32_t code, const std::string &message)
{
    if (message.empty()) {
        return;
    }
    Reportor::ReportFault(RdbFaultEvent(RdbFaultType::FT_EX_HUKS, code, GetBundleName(), message));
}

std::shared_ptr<RDBCrypto> RdbSecurityManager::GetDelegate()
{
    std::lock_guard<std::mutex> lock(cryptoMutex_);
    if (rdbCrypto_ != nullptr) {
        return rdbCrypto_;
    }
    rdbCrypto_ = CreateDelegate(rootAlias_);
    if (rdbCrypto_ == nullptr) {
        return nullptr;
    }
    RDBCryptoFault fault;
    auto ret = rdbCrypto_->Init(fault);
    if (ret != E_OK) {
        ReportCryptFault(fault.code, fault.message);
        rdbCrypto_ = nullptr;
        return nullptr;
    }
    return rdbCrypto_;
}

int32_t RdbSecurityManager::Init(const std::string &bundleName)
{
    auto rdbCrypto = GetDelegate();
    if (rdbCrypto == nullptr) {
        return E_ERROR;
    }
    if (!bundleName.empty()) {
        SetBundleName(bundleName);
    }
    LOG_INFO("bundleName:%{public}s", bundleName.c_str());
    return E_OK;
}

std::pair<bool, RdbSecretContent> RdbSecurityManager::EncryptWorkKey(const std::vector<uint8_t> &key)
{
    RdbSecretContent rdbSecretContent;
    auto rdbCrypto = GetDelegate();
    if (rdbCrypto == nullptr) {
        return { false, rdbSecretContent };
    }
    RDBCryptoParam param;
    param.KeyValue = key;
    param.nonce_ = GenerateRandomNum(RdbSecretContent::NONCE_VALUE_SIZE);
    if (param.nonce_.empty()) {
        return { false, rdbSecretContent };
    }
    RDBCryptoFault rdbFault;
    auto encryptKey = rdbCrypto->Encrypt(param, rdbFault);
    rdbSecretContent.nonce_ = std::move(param.nonce_);
    rdbSecretContent.encrypt_ = std::move(encryptKey);
    ReportCryptFault(rdbFault.code, rdbFault.message);
    return { true, rdbSecretContent };
}

std::vector<uint8_t> RdbSecurityManager::DecryptWorkKey(
    const std::vector<uint8_t> &key, const std::vector<uint8_t> &nonce)
{
    auto rdbCrypto = GetDelegate();
    if (rdbCrypto == nullptr) {
        return {};
    }
    RDBCryptoParam param;
    param.KeyValue = key;
    param.nonce_ = nonce;
    RDBCryptoFault rdbFault;
    std::vector<uint8_t> decryptKey = rdbCrypto->Decrypt(param, rdbFault);
    if (!decryptKey.empty()) {
        return decryptKey;
    }
    auto bundleNames = GetBundleNames();
    for (const auto &bundleName : bundleNames) {
        std::vector<uint8_t> rootKeyAlias =
            std::vector<uint8_t>(RDB_ROOT_KEY_ALIAS, RDB_ROOT_KEY_ALIAS + strlen(RDB_ROOT_KEY_ALIAS));
        rootKeyAlias.insert(rootKeyAlias.end(), bundleName.begin(), bundleName.end());
        auto rdbBundleCrypto = CreateDelegate(rootKeyAlias);
        if (rdbBundleCrypto == nullptr || (!rdbBundleCrypto->RootKeyExists())) {
            continue;
        }
        decryptKey = rdbBundleCrypto->Decrypt(param, rdbFault);
        if (!decryptKey.empty()) {
            return decryptKey;
        }
    }
    ReportCryptFault(rdbFault.code, rdbFault.message);
    return decryptKey;
}

bool RdbSecurityManager::CreateDir(const std::string &fileDir)
{
    constexpr mode_t DEFAULT_UMASK = 0002;
    if (access(fileDir.c_str(), F_OK) == 0) {
        return true;
    }
    umask(DEFAULT_UMASK);
    auto ret = MkDir(fileDir, (S_IRWXU | S_IRWXG | S_IROTH | S_IXOTH));
    if (ret != 0 && errno != EEXIST) {
        Reportor::ReportFault(RdbFaultEvent(RdbFaultType::FT_EX_FILE, E_WORK_KEY_FAIL,
            RdbSecurityManager::GetInstance().GetBundleName(),
            "mkdir err, ret=" + std::to_string(ret) + ",errno=" + std::to_string(errno) +
            ",fileDir=" + SqliteUtils::Anonymous(fileDir)));
        LOG_ERROR("mkdir error:%{public}d, area:%{public}s", errno, SqliteUtils::GetArea(fileDir).c_str());
        return false;
    }
    return true;
}

std::pair<bool, RdbSecretKeyData> RdbSecurityManager::LoadSecretKeyFromDiskV0(const std::string &keyPath)
{
    LOG_INFO("load secret key path:%{public}s.", SqliteUtils::Anonymous(keyPath).c_str());
    RdbSecretKeyData keyData;
    if (SqliteUtils::IsFileEmpty(keyPath)) {
        return { false, keyData };
    }
    std::vector<char> content;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!LoadBufferFromFile(keyPath, content)) {
            Reportor::ReportFault(RdbFaultEvent(RdbFaultType::FT_EX_FILE, E_WORK_KEY_DECRYPT_FAIL, GetBundleName(),
                "LoadBufferFromFile fail, errno=" + std::to_string(errno)));
            LOG_ERROR("LoadBufferFromFile failed:%{public}s.", SqliteUtils::Anonymous(keyPath).c_str());
            return { false, keyData };