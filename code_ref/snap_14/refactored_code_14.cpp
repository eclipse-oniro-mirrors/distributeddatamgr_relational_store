    if (path.empty() || path.front() != '/') {
        LOG_ERROR("invalid path, bundleName:%{public}s, role:%{public}d, %{public}s",
            config.GetBundleName().c_str(), config.GetRoleType(), SqliteUtils::Anonymous(path).c_str());
        return E_INVALID_FILE_PATH;
    }
    dbPath = std::move(path);
    return E_OK;
}

std::string SqliteGlobalConfig::GetLastCorruptionMsg()
{
    std::lock_guard<std::mutex> lockGuard(g_corruptionMutex);
    std::string msg = g_lastCorruptionMsg;
    g_lastCorruptionMsg = "";
    return msg;
}

int SqliteGlobalConfig::EnableIOGuard()
{
    int rc = sqlite3_config(SQLITE_CONFIG_IO_GUARD, 1);
    if (rc != SQLITE_OK) {
        LOG_ERROR("EnableIOGuard failed to configure sqlite, rc=%{public}d", rc);
        return E_ERROR;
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

#ifndef NATIVE_RDB_SQLITE_CONNECTION_POOL_H
#define NATIVE_RDB_SQLITE_CONNECTION_POOL_H

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <iostream>
#include <iterator>
#include <list>
#include <memory>
#include <mutex>
#include <sstream>
#include <stack>
#include <vector>

#include "base_transaction.h"
#include "connection.h"
#include "delay_actuator.h"
#include "rdb_common.h"
#include "rdb_store_config.h"

namespace OHOS {
class ExecutorPool;
namespace NativeRdb {
class TmpFileGuard {
public:
    explicit TmpFileGuard(const std::string &path);
    ~TmpFileGuard();

private:
    std::string path_;
};
class ConnectionPool : public std::enable_shared_from_this<ConnectionPool> {
public:
    enum ConnType:uint32_t {
        READ = 1,
        WRITE = 2,
        TRANS = 4,
        TEMP = 8
    };
    using SharedConn = std::shared_ptr<Connection>;
    using SharedConns = std::vector<SharedConn>;
    static constexpr std::chrono::milliseconds INVALID_TIME = std::chrono::milliseconds(0);
    static constexpr int32_t START_NODE_ID = -1;
    static std::shared_ptr<ConnectionPool> Create(
        std::shared_ptr<RdbStoreConfig> configHolder, const RdbStoreConfig &config, int &errCode);
    ~ConnectionPool();
    static std::pair<RebuiltType, std::shared_ptr<ConnectionPool>> HandleDataCorruption(
        std::shared_ptr<RdbStoreConfig> configHolder, const RdbStoreConfig &storeConfig, int &errCode);
    std::pair<int32_t, std::shared_ptr<Connection>> CreateTransConn(bool limited = true);
    SharedConn AcquireConnection(bool isReadOnly, std::chrono::milliseconds ms = INVALID_TIME);
    SharedConn Acquire(bool isReadOnly, std::chrono::milliseconds ms = INVALID_TIME);
    // this interface is only provided for resultSet
    SharedConn AcquireRef(bool isReadOnly, std::chrono::milliseconds ms = INVALID_TIME);
    std::pair<SharedConn, SharedConns> AcquireAll(std::chrono::milliseconds ms);
    std::pair<int32_t, SharedConn> DisableWal();
    int32_t EnableWal();
    int32_t Dump(bool isWriter, const char *header);

    int32_t SetTokenizer(Tokenizer tokenizer);
    int RestartConns();
    int ReopenConns();
    int ConfigLocale(const std::string &localeStr);
    int ChangeDbFileForRestore(const std::string &newPath, const std::string &backupPath,
        const std::vector<uint8_t> &newKey, std::shared_ptr<SlaveStatus> slaveStatus,
        const bool isForceRestore = false);
    int Rekey(const RdbStoreConfig::CryptoParam &cryptoParam);
    std::stack<BaseTransaction> &GetTransactionStack();
    std::mutex &GetTransactionStackMutex();
    int AcquireTransaction();
    void ReleaseTransaction();
    void CloseAllConnections();
    bool IsInTransaction();
    void SetInTransaction(bool isInTransaction);

    void Interrupt(uint32_t type);
    std::pair<int32_t, SharedConn> CreateConn(bool isWriter, const RdbStoreConfig &config);
    // Disables the transaction container (blocks new transaction connection creation) and
    // waits up to timeout for all in-flight transaction connections to be returned.
    // On success returns {E_OK, heldConns}; caller must keep heldConns alive until backup
    // finishes, then call EnableTrans(). To force-destroy the held conns, set each conn
    // non-recyclable via SetIsRecyclable(false) before destructing heldConns.
    // On timeout returns {E_DATABASE_BUSY, {}}; the container has been auto-re-enabled.
    std::pair<int32_t, SharedConns> AcquireAndDisableTrans(std::chrono::milliseconds timeout);
    // Re-enables the transaction container. Pair with AcquireAndDisableTrans.
    void EnableTrans();
    SharedConn AcquireById(bool isReadOnly, int32_t id);

private:
    struct ConnNode {
        bool using_ = false;
        int32_t tid_ = 0;
        int32_t id_ = 0;
        std::chrono::steady_clock::time_point time_ = std::chrono::steady_clock::now();
        const std::shared_ptr<Connection> connect_;

        explicit ConnNode(std::shared_ptr<Connection> conn);
        std::shared_ptr<Connection> GetConnect();
        int64_t GetUsingTime() const;
        bool IsWriter() const;
        int32_t Unused(int32_t count, bool timeout);
        bool IsRecyclable();
    };

    struct Container {
        using Creator = std::function<std::pair<int32_t, std::shared_ptr<Connection>>()>;
        static constexpr int32_t MAX_RIGHT = 0x4FFFFFFF;
        static constexpr int32_t MIN_TRANS_ID = 10000;
        bool disable_ = true;
        bool extending_ = false;
        int max_ = 0;
        int total_ = 0;
        int count_ = 0;
        int32_t left_ = 0;
        int32_t right_ = 0;
        std::chrono::seconds timeout_;
        std::list<std::shared_ptr<ConnNode>> nodes_;
        std::list<std::weak_ptr<ConnNode>> details_;
        std::mutex mutex_;
        std::condition_variable cond_;
        Creator creator_ = nullptr;
        std::pair<int32_t, std::shared_ptr<ConnNode>> Initialize(
            Creator creator, int32_t max, int32_t timeout, bool disable, bool acquire = false);
        int32_t ConfigLocale(const std::string &locale);
        int32_t SetTokenizer(Tokenizer tokenizer);
        std::pair<int, std::shared_ptr<ConnNode>> Acquire(std::chrono::milliseconds milliS);
        std::pair<bool, std::list<std::shared_ptr<ConnNode>>> AcquireAll(std::chrono::milliseconds milliS);
        void InitMembers(Creator creator, int32_t max, int32_t timeout, bool disable);
        int Interrupt();

        void Disable();
        void Enable();
        int32_t Release(std::shared_ptr<ConnNode> node);
        int32_t ReleaseTrans(std::shared_ptr<ConnNode> node);
        int32_t Clear();
        bool IsFull();
        bool Empty();
        int32_t Dump(const char *header, int32_t count);
        int32_t ClearUnusedTrans(std::shared_ptr<ConnectionPool> pool);
        std::shared_ptr<ConnNode> AcquireById(int32_t id);
        std::pair<int32_t, std::shared_ptr<ConnNode>> Create(bool isWriter, const RdbStoreConfig &config);

    private:
        int32_t ExtendNode();
        int32_t ExtendNode(std::unique_lock<std::mutex> &lock);
        int32_t AcquireNode(std::unique_lock<std::mutex> &lock,
            std::chrono::milliseconds interval);
        int32_t AddNode(int32_t errCode, std::shared_ptr<Connection> connection);
        void WaitForExtension(std::unique_lock<std::mutex> &lock);
        int32_t RelDetails(std::shared_ptr<ConnNode> node);
    };

    std::pair<int32_t, SharedConns> AcquireContainer(Container &container, std::chrono::milliseconds remain);

    explicit ConnectionPool(std::shared_ptr<RdbStoreConfig> configHolder, const RdbStoreConfig &storeConfig);
    std::pair<int32_t, std::shared_ptr<Connection>> Init(bool isAttach = false, bool needWriter = false);
    int32_t GetMaxReaders(const RdbStoreConfig &config);
    std::shared_ptr<Connection> Convert2AutoConn(std::shared_ptr<ConnNode> node, bool isTrans = false);
    void ReleaseNode(std::shared_ptr<ConnNode> node, bool reuse = true);
    int RestoreByDbSqliteType(const std::string &newPath, const std::string &backupPath,
        std::shared_ptr<SlaveStatus> slaveStatus, const bool isForceRestore);
    int PrepareRestoreRetry(int32_t retryTimes, std::shared_ptr<SlaveStatus> slaveStatus);
    int RestoreMasterDb(const std::string &newPath, const std::string &backupPath);
    int ValidateAndPruneDb(const std::string &sourcePath);
    bool TryRestoreByRename(const std::string &backupPath, const std::string &newPath);
    int RestoreByCopy(const std::string &newPath, const std::string &backupPath);
    int ReopenRestoredDb();
    static void CleanRestoreTempFile(const std::string &dbPath);
    bool CheckIntegrity(const std::string &dbPath);
    void DelayClearTrans();
    void ClearCache();

    static constexpr uint32_t CHECK_POINT_INTERVAL = 5; // 5 min
    static constexpr int LIMITATION = 1024;
    static constexpr uint32_t ITER_V1 = 5000;
    static constexpr uint32_t ITERS_COUNT = 2;
    static constexpr uint32_t MAX_TRANS = 4;
    static constexpr std::chrono::steady_clock::duration TRANS_CLEAR_INTERVAL = std::chrono::seconds(150);
    static constexpr uint32_t FIRST_DELAY_INTERVAL = ActuatorBase::INVALID_INTERVAL;
    static constexpr uint32_t MIN_EXECUTE_INTERVAL = ActuatorBase::INVALID_INTERVAL;
    static constexpr uint32_t MAX_EXECUTE_INTERVAL = 30000; // 30000ms
    std::shared_ptr<DelayActuator> clearActuator_;
    std::shared_ptr<RdbStoreConfig> configHolder_;
    const RdbStoreConfig &config_;
    RdbStoreConfig attachConfig_;
    Container writers_;
    Container readers_;
    Container trans_;
    Container temps_;
    int32_t maxReader_ = 0;

    std::stack<BaseTransaction> transactionStack_;
    std::mutex transactionStackMutex_;
    std::condition_variable transCondition_;
    std::mutex transMutex_;
    bool transactionUsed_;
    bool isAttach_ = false;
    std::atomic<bool> isInTransaction_ = false;
    std::atomic<bool> transEnable_ = true;
    std::atomic<uint32_t> transCount_ = 0;
    std::atomic<std::chrono::steady_clock::time_point> failedTime_;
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
#define LOG_TAG "RdbHelper"
#include "rdb_helper.h"

#include "global_resource.h"
#include "corrupted_handle_manager.h"
#include "logger.h"
#include "rdb_audit_logger_manager.h"
#include "rdb_db_info_manager.h"
#include "rdb_db_logger_manager.h"
#include "rdb_time_utils.h"
#include "task_executor.h"
#include "rdb_errno.h"
#include "rdb_fault_hiview_reporter.h"
#include "rdb_security_manager.h"
#include "rdb_store_manager.h"
#include "rdb_trace.h"
#include "sqlite_global_config.h"
#include "sqlite_utils.h"
#include "unistd.h"
#if !defined(WINDOWS_PLATFORM) && !defined(MAC_PLATFORM) && !defined(ANDROID_PLATFORM) && !defined(IOS_PLATFORM)
#include "security_policy.h"
#endif
#include "rdb_fault_hiview_reporter.h"

namespace OHOS {
namespace NativeRdb {
using namespace OHOS::Rdb;
using Reportor = RdbFaultHiViewReporter;

std::shared_ptr<RdbStore> RdbHelper::GetRdbStore(
    const RdbStoreConfig &config, int version, RdbOpenCallback &openCallback, int &errCode)
{
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    SqliteGlobalConfig::InitSqliteGlobalConfig();
    CorruptedHandleManager::GetInstance().PauseCallback();
    auto rdb = RdbStoreManager::GetInstance().GetRdbStore(config, errCode, version, openCallback);
    CorruptedHandleManager::GetInstance().ResumeCallback();
    if (errCode == E_SQLITE_CORRUPT) {
        CorruptedHandleManager::GetInstance().HandleCorrupt(config);
    }
    if (errCode != E_OK) {
        Reportor::ReportFault(RdbFaultDbFileEvent(RdbFaultType::FT_OPEN, errCode, config,
            SqliteUtils::FormatDebugInfoBrief(Connection::Collect(config), SqliteUtils::Anonymous(config.GetName())),
            true));
    }

    return rdb;
}

void RdbHelper::ClearCache()
{
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    RdbStoreManager::GetInstance().Clear();
}

bool RdbHelper::Init()
{
    LOG_INFO("Init start");
    RdbStoreManager::GetInstance().Init();
    return true;
}

bool RdbHelper::Destroy(const DestroyOption &option)
{
    LOG_INFO("Destroy resource start");
    bool ret = RdbStoreManager::GetInstance().Destroy();
    if (option.cleanICU && GlobalResource::CleanUp(GlobalResource::ICU) != E_OK) {
        LOG_WARN("CleanUp ICU failed");
        ret = false;
    }
    if (option.cleanOpenSSL && GlobalResource::CleanUp(GlobalResource::OPEN_SSL) != E_OK) {
        LOG_WARN("CleanUp OPEN_SSL failed");
        ret = false;
    }
    if (GlobalResource::CleanUp(GlobalResource::DB_CLIENT) != E_OK) {
        LOG_WARN("CleanUp DB_CLIENT failed");
        ret = false;
    }
    if (GlobalResource::CleanUp(GlobalResource::OBS) != E_OK) {
        LOG_WARN("CleanUp OBS failed");
        ret = false;
    }
    if (GlobalResource::CleanUp(GlobalResource::IPC) != E_OK) {
        LOG_WARN("CleanUp IPC failed");
        ret = false;
    }
    return ret;
}

std::string RdbHelper::GetSelfBundleName()
{
    return RdbStoreManager::GetInstance().GetSelfBundleName();
}

int RdbHelper::EnableIOGuard()
{
    return SqliteGlobalConfig::EnableIOGuard();
}

int RdbHelper::DeleteRdbStore(const std::string &dbFileName, bool shouldClose)
{
    RdbStoreConfig config(dbFileName);
    config.SetDBType(DB_SQLITE);
    int errCode = DeleteRdbStore(config, shouldClose);

    config.SetStorageMode(StorageMode::MODE_MEMORY);
    errCode = DeleteRdbStore(config, shouldClose) == E_OK ? errCode : E_REMOVE_FILE;

    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_VECTOR);
    errCode = DeleteRdbStore(config, shouldClose) == E_OK ? errCode : E_REMOVE_FILE;
    return errCode;
}

int RdbHelper::DeleteRdbStore(const RdbStoreConfig &config, bool shouldClose)
{
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    std::string dbFile;
    auto errCode = SqliteGlobalConfig::GetDbPath(config, dbFile);
    if (errCode != E_OK || dbFile.empty()) {
        return E_INVALID_FILE_PATH;
    }
    if (config.IsMemoryRdb()) {
        RdbStoreManager::GetInstance().Remove(dbFile, shouldClose);
        LOG_INFO("Remove memory store, dbType:%{public}d, path %{public}s", config.GetDBType(),
            SqliteUtils::Anonymous(dbFile).c_str());
        return E_OK;
    }
    if (access(dbFile.c_str(), F_OK) == 0) {
        RdbStoreManager::GetInstance().Delete(config, shouldClose);
    }
    if (config.IsAuditEnabled()) {
        // Collect info before delete to capture the state before removal.
        DeleteInfo del;
        del.files = RdbDbInfoManager::GetInstance().CollectDbFileInfo(dbFile);
        del.callerInfo = RdbDbInfoManager::GetInstance().CollectCaller();
        del.time = RdbTimeUtils::GetCurSysTimeWithMs();
        auto executor = TaskExecutor::GetInstance().GetExecutor();
        if (executor != nullptr) {
            executor->Execute([dbFile, del]() {
                RdbDbLoggerManager::GetInstance().WriteDeleteSync(dbFile, del);
            });
        }
    }
    Reportor::ReportFault(RdbFaultDbFileEvent(RdbFaultType::FT_CURD,
        E_DFX_DELETE_RDB_STORE,
        config,
        "deleteRdbStore:" +
            SqliteUtils::FormatDebugInfoBrief(Connection::Collect(config), SqliteUtils::Anonymous(config.GetName())),
        false));
    Reportor::ReportRestore(Reportor::Create(config, E_OK, "RestoreType:Delete", false));
    Connection::Delete(config);
    RdbSecurityManager::GetInstance().DelAllKeyFiles(dbFile);
    LOG_INFO("Delete rdb store, dbType:%{public}d, path %{public}s", config.GetDBType(),
        SqliteUtils::Anonymous(dbFile).c_str());
    return E_OK;
}

int RdbHelper::ClearStoreCache(const RdbStoreConfig &config)
{
    std::string dbFile;
    auto errCode = SqliteGlobalConfig::GetDbPath(config, dbFile);
    if (errCode != E_OK || dbFile.empty()) {
        return E_INVALID_FILE_PATH;
    }
    RdbStoreManager::GetInstance().Remove(dbFile, false);
    LOG_INFO("Clear store cache, dbType:%{public}d, path %{public}s", config.GetDBType(),
        SqliteUtils::Anonymous(dbFile).c_str());
    return E_OK;
}

std::shared_ptr<RdbStore> RdbHelper::GetRdb(const RdbStoreConfig &config)
{
    return RdbStoreManager::GetInstance().GetRdb(config);
}

bool RdbHelper::IsSupportArkDataDb()
{
#ifdef ARKDATA_DB_CORE_IS_EXISTS
    return true;
#else
    return false;
#endif
}

bool RdbHelper::IsSupportedTokenizer(Tokenizer tokenizer)
{
    if (tokenizer >= TOKENIZER_END) {
        return false;
    }
    if (tokenizer == CUSTOM_TOKENIZER) {
#if !defined(CROSS_PLATFORM) && defined(ARKDATA_DATABASE_CORE_ENABLE)
        return true;
#else
        LOG_WARN("CUSTOM_TOKENIZER not support this platform.");
        return false;
#endif
    }
    return true;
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
#define LOG_TAG "KnowledgeSchemaHelper"
#include "knowledge_schema_helper.h"

#ifndef CROSS_PLATFORM
#include <dlfcn.h>
#endif
#include <fstream>
#include <sstream>
#include "logger.h"
#include "rdb_errno.h"
#include "rdb_fault_hiview_reporter.h"
#include "sqlite_utils.h"
#include "task_executor.h"

namespace OHOS::NativeRdb {
using namespace OHOS::Rdb;

static constexpr int AIP_MODULE_ID = 13;
constexpr ErrCode AIP_ERR_OFFSET = ErrCodeOffset(SUBSYS_DISTRIBUTEDDATAMNG, AIP_MODULE_ID);
constexpr int32_t KNOWLEDGE_BASE_ERROR_CODE_OFFSET{ 20000 };
constexpr ErrCode KNOWLEDGE_BASE_FAIL = AIP_ERR_OFFSET + KNOWLEDGE_BASE_ERROR_CODE_OFFSET;
constexpr ErrCode KNOWLEDGE_SCHEMA_NOT_VALID = KNOWLEDGE_BASE_FAIL + 1;

KnowledgeSchemaHelper::~KnowledgeSchemaHelper()
{
    std::unique_lock<std::shared_mutex> writeLock(libMutex_);
    if (schemaManager_ != nullptr) {
        schemaManager_->StopTask(dbName_);
        delete schemaManager_;
        schemaManager_ = nullptr;
    }
#ifndef CROSS_PLATFORM
    if (dlHandle_ != nullptr) {
        dlclose(dlHandle_);
        dlHandle_ = nullptr;
    }
#endif
}

void KnowledgeSchemaHelper::Init(const RdbStoreConfig &config, const DistributedRdb::RdbKnowledgeSchema &schema)
{
    LoadKnowledgeLib();
    if (!IsLoadLib()) {
        LOG_WARN("skip init by miss lib");
        return;
    }
    std::unique_lock<std::shared_mutex> writeLock(libMutex_);
    if (schemaManager_ == nullptr) {
        LOG_WARN("skip init by miss manager");
        return;
    }
    schemaManager_->Init(config, schema);
    bundleName_ = config.GetBundleName();
    dbName_ = config.GetName();
    inited_ = true;
}

std::pair<int, DistributedRdb::RdbKnowledgeSchema> KnowledgeSchemaHelper::GetRdbKnowledgeSchema(
    const std::string &dbName)
{
    std::pair<int, DistributedRdb::RdbKnowledgeSchema> res;
    auto &[errCode, schema] = res;
    LoadKnowledgeLib();
    if (!IsLoadLib()) {
        LOG_WARN("skip get donate data by miss lib");
        errCode = E_ERROR;
        return res;
    }
    std::shared_lock<std::shared_mutex> readLock(libMutex_);
    if (schemaManager_ == nullptr) {
        LOG_WARN("skip get donate data by miss manager");
        errCode = E_ERROR;
        return res;
    }
    errCode = E_OK;
    auto kSchema = schemaManager_->GetRdbKnowledgeSchema(dbName);
    if (kSchema == nullptr) {
        LOG_WARN("unable to get knowledge schema.");
        RdbFaultHiViewReporter::ReportRAGFault("Parse knowledge schema failed", "ParseRdbKnowledgeSchema", bundleName_,
            KNOWLEDGE_BASE_FAIL, KNOWLEDGE_SCHEMA_NOT_VALID);
        errCode = E_ERROR;
        return res;
    }
    schema = *kSchema;
    return res;
}

void KnowledgeSchemaHelper::DonateKnowledgeData(const DistributedRdb::RdbChangedData &rdbChangedData)
{
    if (!inited_) {
        LOG_WARN("knowledge schema helper not init.");
        return;
    }
    LoadKnowledgeLib();
    if (!IsLoadLib()) {
        LOG_WARN("skip donate data by miss lib");
        return;
    }
    auto executor = TaskExecutor::GetInstance().GetExecutor();
    if (executor == nullptr) {
        LOG_WARN("skip donate data by miss pool");
        return;
    }
    std::shared_lock<std::shared_mutex> readLock(libMutex_);
    if (schemaManager_ == nullptr) {
        LOG_WARN("skip donate data by miss manager");
        return;
    }
    std::weak_ptr<KnowledgeSchemaHelper> helper = shared_from_this();
    executor->Execute([helper, rdbChangedData]() {
        auto realHelper = helper.lock();
        if (realHelper == nullptr) {
            LOG_WARN("knowledge helper is null");
            return;
        }
        realHelper->StartTask(rdbChangedData);
    });
}

void KnowledgeSchemaHelper::LoadKnowledgeLib()
{
#ifndef CROSS_PLATFORM
    std::unique_lock<std::shared_mutex> writeLock(libMutex_);
    if (dlHandle_ != nullptr) {
        return;
    }
    auto handle = dlopen("libaip_knowledge_processor.z.so", RTLD_LAZY);
    if (handle != nullptr) {
        LoadKnowledgeSchemaManager(handle);
        dlHandle_ = handle;
    } else {
        LOG_WARN("unable to load lib, errno: %{public}d, %{public}s", errno, dlerror());
    }
#endif
}

void KnowledgeSchemaHelper::LoadKnowledgeSchemaManager(void *handle)
{
#ifndef CROSS_PLATFORM
    typedef DistributedRdb::IKnowledgeSchemaManager* (*CreateKnowledgeSchemaManager)();
    auto creator = (CreateKnowledgeSchemaManager)(dlsym(handle, "CreateKnowledgeSchemaManager"));
    if (creator == nullptr) {
        LOG_WARN("unable to load creator, errno: %{public}d, %{public}s", errno, dlerror());
        return;
    }
    schemaManager_ = creator();
    if (schemaManager_ != nullptr) {
        LOG_INFO("load creator success");
    } else {
        LOG_WARN("load creator failed with oom");
    }
#endif
}

bool KnowledgeSchemaHelper::IsLoadLib() const
{
#ifndef CROSS_PLATFORM
    std::shared_lock<std::shared_mutex> readLock(libMutex_);
    return dlHandle_ != nullptr;
#else
    return false;
#endif
}

void KnowledgeSchemaHelper::StartTask(const DistributedRdb::RdbChangedData &rdbChangedData)
{
    DistributedRdb::IKnowledgeSchemaManager *manager = nullptr;
    {
        std::shared_lock<std::shared_mutex> readLock(libMutex_);
        if (schemaManager_ == nullptr) {
            LOG_WARN("skip execute donate data by miss manager");
            return;
        }
        manager = schemaManager_;
    }
    manager->StartTask(dbName_, rdbChangedData);
}

void KnowledgeSchemaHelper::Close()
{
    std::unique_lock<std::shared_mutex> writeLock(libMutex_);
    if (schemaManager_ != nullptr) {
        schemaManager_->StopTask(dbName_);
    }
}
}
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

#ifndef NATIVE_RDB_RDB_SECURITY_MANAGER_H
#define NATIVE_RDB_RDB_SECURITY_MANAGER_H

#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include <atomic>
#include <climits>
#include <memory>
#include <mutex>
#include <random>
#include <set>
#include <unordered_map>
#include <shared_mutex>
#include <string>
#include <vector>

namespace OHOS::NativeRdb {
class RDBCrypto;
struct RdbSecretKeyData {
    static constexpr uint8_t CURRENT_VERSION = 2;
    uint8_t version = CURRENT_VERSION;
    time_t timeValue{};
    std::vector<uint8_t> secretKey{};
    RdbSecretKeyData() = default;
    ~RdbSecretKeyData()
    {
        version = 0;
        timeValue = time_t();
        secretKey.assign(secretKey.size(), 0);
    }
};
struct RdbSecretContent {
    static constexpr uint32_t MAGIC_NUMBER = 0x6B6B6B6B;
    static constexpr uint32_t NONCE_VALUE_SIZE = 12;
    static constexpr uint8_t CURRENT_VERSION = 2;
    uint32_t magicNum = MAGIC_NUMBER;
    uint8_t version = CURRENT_VERSION;
    std::vector<uint8_t> nonce_{};
    std::vector<uint8_t> encrypt_{};
    RdbSecretContent() = default;
    ~RdbSecretContent()
    {
        nonce_.assign(nonce_.size(), 0);
        encrypt_.assign(encrypt_.size(), 0);
    }
};

class RdbPassword final {
public:
    RdbPassword();
    ~RdbPassword();

    bool operator==(const RdbPassword &input) const;
    bool operator!=(const RdbPassword &input) const;

    size_t GetSize() const;
    const uint8_t *GetData() const;
    int SetValue(const uint8_t *inputData, size_t inputSize);
    int Clear();
    bool IsValid() const;

private:
    static constexpr size_t MAX_PASSWORD_SIZE = 128;
    uint8_t data_[MAX_PASSWORD_SIZE] = { UCHAR_MAX };
    size_t size_ = 0;
};

class RdbSecurityManager {
public:
    enum HksErrCode {
        HKS_SUCCESS = 0,
        HKS_FAILURE = -1,
        HKS_ERROR_NOT_EXIST = -13,
    };

    enum KeyFileType : int32_t {
        PUB_KEY_FILE = 0,
        PUB_KEY_FILE_NEW_KEY,
        PUB_KEY_FILE_BUTT
    };

    class KeyFiles {
    public:
        KeyFiles(const std::string &dbPath, bool openFile = true);
        ~KeyFiles();
        const std::string &GetKeyFile(KeyFileType type);
        int32_t InitKeyPath();
        int32_t DestroyLock();
        int32_t Lock(bool isBlock = true);
        int32_t Unlock();

    private:
        bool InitLockPath();
        int32_t lockFd_ = -1;
        std::string lock_;
        std::string keys_[PUB_KEY_FILE_BUTT];
    };
    static RdbSecurityManager &GetInstance();
    int32_t Init(const std::string &bundleName);

    RdbPassword GetRdbPassword(const std::string &dbPath, KeyFileType keyFileType);
    void DelAllKeyFiles(const std::string &dbPath);
    void DelKeyFile(const std::string &dbPath, KeyFileType keyFileType);
    void ChangeKeyFile(const std::string &dbPath);
    int32_t RestoreKeyFile(const std::string &dbPath, const std::vector<uint8_t> &key);
    bool IsKeyFileExists(const std::string &dbPath, KeyFileType keyFileType);

private:
    RdbSecurityManager();
    ~RdbSecurityManager();

    void* GetHandle();
    void SetBundleName(const std::string &bundleName);
    std::set<std::string> GetBundleNames();
    std::shared_ptr<RDBCrypto> GetDelegate();
    void UpgradeKey(const std::string &keyPath, const std::string &dbPath, KeyFileType keyFileType);
    std::vector<char> GenerateHMAC(std::vector<char> &data);
    std::pair<bool, RdbSecretKeyData> LoadSecretKeyFromDiskV0(const std::string &keyPath);
    std::pair<bool, RdbSecretKeyData> LoadSecretKeyFromDiskV1(const std::string &keyPath);
    std::pair<bool, RdbSecretContent> UnpackV0(const std::vector<char> &content);
    std::pair<bool, RdbSecretContent> UnpackV1(const std::vector<char> &content);
    std::pair<bool, RdbSecretKeyData> DecryptV0(const RdbSecretContent &content);
    std::pair<bool, RdbSecretKeyData> DecryptV1(const RdbSecretContent &content);
    std::pair<bool, RdbSecretContent> EncryptWorkKey(const std::vector<uint8_t> &key);
    std::vector<uint8_t> DecryptWorkKey(const std::vector<uint8_t> &key, const std::vector<uint8_t> &nonce);
    void ReportCryptFault(int32_t code, const std::string &message);
    static bool CreateDir(const std::string &fileDir);
    std::vector<uint8_t> GenerateRandomNum(uint32_t len);
    std::shared_ptr<RDBCrypto> CreateDelegate(const std::vector<uint8_t> &rootKeyAlias);
    bool SaveSecretKeyToFile(const std::string &keyFile, const std::vector<uint8_t> &workKey = {});
    bool SaveSecretKeyToDisk(const std::string &keyPath, const RdbSecretContent &secretContent);
    std::string GetBundleName();
    RdbPassword LoadSecretKeyFromFile(const std::string &keyPath);
    std::pair<bool, RdbSecretKeyData> LoadSecretKeyFromDisk(const std::string &keyPath);
    std::pair<bool, RdbSecretContent> Unpack(const std::vector<char> &content);
    std::pair<bool, RdbSecretKeyData> Decrypt(const RdbSecretContent &content);
    using LoadKeyHandler = std::pair<bool, RdbSecretKeyData> (RdbSecurityManager::*)(const std::string &keyPath);
    static constexpr LoadKeyHandler LOAD_KEY_HANDLERS[PUB_KEY_FILE_BUTT] = {
        &RdbSecurityManager::LoadSecretKeyFromDiskV0,
        &RdbSecurityManager::LoadSecretKeyFromDiskV1
    };

    static constexpr const char *PUB_KEY_SUFFIXES[] = {
        ".pub_key_v2",
        ".pub_key_v2.new",
    };
    static constexpr const char *OLD_PUB_KEY_SUFFIXES[] = {
        ".pub_key",
        ".pub_key_v1",
    };
    static constexpr const char *OLD_PUB_NEW_KEY_SUFFIXES[] = {
        ".pub_key.new",
        ".pub_key.new",
    };
    static constexpr char const *SUFFIX_KEY_LOCK = ".key_lock";
    static constexpr const char *RDB_HKS_BLOB_TYPE_NONCE = "Z5s0Bo571Koq";
    static constexpr const char *RDB_ROOT_KEY_ALIAS = "DistributedDataRdb";
    static constexpr uint8_t AEAD_LEN = 16;
    static constexpr uint32_t RDB_KEY_SIZE = 32;
    static constexpr uint32_t UPGRADE_TIMES = 2;
    static constexpr uint32_t HEX_FIELD_WIDTH = 2;
    static constexpr uint8_t VERSION_V0 = 1;
    static constexpr uint8_t VERSION_V1 = 2;
    static constexpr uint8_t HMAC_SIZE = 8;

    const std::vector<uint8_t> rootAlias_;
    std::mutex mutex_;
    std::mutex cryptoMutex_;
    std::shared_ptr<RDBCrypto> rdbCrypto_;
    std::mutex bundleNameMutex_;
    std::set<std::string> bundleNames_;
    std::mutex handleMutex_;
    void *handle_;
};

} // namespace OHOS::NativeRdb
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

#ifndef NATIVE_RDB_RDB_FAULT_INJECTOR_H
#define NATIVE_RDB_RDB_FAULT_INJECTOR_H

#include <atomic>
#include <memory>
#include <mutex>
#include <random>
#include <string>
#include <unordered_map>

#include "rdb_visibility.h"

namespace OHOS {
namespace NativeRdb {

// Operation families, matching the keys of the "operations" object in
// rdb_fault_inject_config.json one by one.
enum class RdbFaultOp {
    INSERT,
    UPDATE,
    DELETE,
    QUERY,
    EXECUTE_SQL,
    TRANSACTION,
    RESULT_SET_READ,
};

// Per-database verdict object deciding "inject or not" for the RDB
// fault-injection mock layer. It never fabricates error codes itself: a hit
// only tells the call site to return E_SQLITE_CORRUPT. One instance is
// bound to one database path and reads rdb_fault_inject_config.json once at
// construction. Root/debug builds compile the implementation
// (rdb_fault_injector.cpp) together with the rdb sources into
// libnative_rdb.z.so; this class is that implementation's plain interface
// and carries no build-variant shape of its own - the decorators hold it as
// a shared_ptr but reach every verdict only through the RDB_FAULT_INJECT_*
// macros below (plus CreateOnce for the per-store instance), and user
// builds reference it nowhere (the macros expand to nothing there, so no
// injector implementation is compiled and no injector object is ever
// created). The config file is parsed only through
// Serializable::Unmarshal (see rdb_fault_injector.cpp), and budget
// consumption happens under the per-entry lock so a missed probability
// sample does not consume budget.
class API_EXPORT RdbFaultInjector {
public:
    // Reads rdb_fault_inject_config.json from the database directory and
    // keeps the parsed snapshot for the bound path. A missing file or
    // invalid content leaves the injector unconfigured (verdicts all miss).
    explicit RdbFaultInjector(const std::string &dbPath);
    ~RdbFaultInjector() = default;

    // Serialized idempotent creation for one caller-held member. The store
    // manager serves a cache entry to a concurrent second opener while the
    // first open may still be running, and both Init calls must end up
    // sharing one injector (one config snapshot, one budget) instead of
    // racing two instances into the member. The scope of that sharing is
    // the member alone: creation is never keyed by path and never cached
    // across holders - every store (every database path) gets its own
    // instance. Serialization is per-store via the caller's once_flag (no
    // global lock): only concurrent opens of the same store block each
    // other, and calls after the first are a fast path. Reached only
    // through RDB_FAULT_INJECT_CREATE.
    static void CreateOnce(std::once_flag &flag, const std::string &dbPath, std::shared_ptr<RdbFaultInjector> &holder);

    // Combined verdict for hook sites: the per-method entry first, then the
    // operation family. Returns true when the call site should inject.
    bool Hit(const std::string &methodName, RdbFaultOp op);

    // Operation-family verdict; a hit consumes budget and emits the
    // distinguishable log (TAG: RDB_FAULT_INJECT, rate-limited).
    bool Check(RdbFaultOp op);

    // Per-method verdict (targets a single method by name, e.g. "Backup").
    bool CheckMethod(const std::string &methodName);

    // Open-path consuming verdict (a hit consumes budget): the store
    // manager refuses the open with E_SQLITE_CORRUPT.
    bool ConsumeOpen();

    // Whether any injection entry exists for the bound path (the snapshot
    // is fixed at construction). Query methods use it to decide whether to
    // wrap returned result sets; unconfigured databases are never wrapped.
    bool HasEntry() const;

private:
    RdbFaultInjector(const RdbFaultInjector &) = delete;
    RdbFaultInjector &operator=(const RdbFaultInjector &) = delete;

    struct InjectConfig {
        int64_t count = -1;    // -1 = unlimited; 0 = never inject
        int probability = 100; // 0-100, default 100 (always)
        std::atomic<int64_t> remaining{ 0 };
        std::mutex mutex;
        std::mt19937 rng{ std::random_device{}() };
    };

    struct PathEntry {
        std::shared_ptr<InjectConfig> openConfig;
        std::unordered_map<int, std::shared_ptr<InjectConfig>> opConfigs;
        std::unordered_map<std::string, std::shared_ptr<InjectConfig>> methodConfigs;

        bool IsEmpty() const
        {
            return openConfig == nullptr && opConfigs.empty() && methodConfigs.empty();
        }
    };

    // Parsed per-database config lives in rdb_fault_injector.cpp; the
    // Apply* helpers translate its fields into the runtime entry.
    void ApplyOpen(int64_t count, int32_t probability, PathEntry &entry) const;
    void ApplyOperation(const std::string &key, int64_t count, int32_t probability, PathEntry &entry) const;
    void ApplyMethod(const std::string &name, int64_t count, int32_t probability, PathEntry &entry) const;

    static bool TryConsume(InjectConfig &cfg);
    std::shared_ptr<PathEntry> LoadEntry() const;

    std::string dbPath_;
    // Immutable after construction: the ctor publishes it before the
    // instance is shared with any caller thread; verdict paths only read it.
    std::shared_ptr<PathEntry> entry_;
    bool enabled_ = false;
};
// The decorator-facing fault-injection surface; inj is the caller's
// std::shared_ptr<RdbFaultInjector>. RDB_FAULT_INJECT_CREATE brings the
// per-store instance to life at the start of the store's Init (idempotent
// and serialized, see RdbFaultInjector::CreateOnce);
// RDB_FAULT_INJECT_HIT decides by the per-method entry first, then the
// operation family; RDB_FAULT_INJECT_METHOD decides by the per-method entry
// only, for cleanup or file-level methods that belong to no operation
// family; RDB_FAULT_INJECT_WRAP re-seats a query result set with its
// decorated counterpart when the database has an injection entry (the
// expansion uses RdbResultSetDecorator, so the expansion site must include
// rdb_result_set_decorator.h). A null injector reads as a miss, never an
// error. Root builds expand the verdicts; user builds compile everything
// out, so call sites reference no injector symbols, the result-set
// decorator template is never instantiated and the shipped artifact carries
// no mock behavior at all. New injection points must use these macros -
// never call the injector verdict methods directly.
#ifdef RDB_FAULT_INJECTION_ENABLE
#define RDB_FAULT_INJECT_CREATE(flag, dbPath, inj) \
    RdbFaultInjector::CreateOnce(flag, dbPath, inj)
#define RDB_FAULT_INJECT_HIT(inj, op, name, ...) \
    if ((inj) != nullptr && (inj)->Hit(name, RdbFaultOp::op)) { \
        return __VA_ARGS__; \
    }
#define RDB_FAULT_INJECT_METHOD(inj, name, ret) \
    if ((inj) != nullptr && (inj)->CheckMethod(name)) { \
        return ret; \
    }
#define RDB_FAULT_INJECT_WRAP(resultSet, inj, Inner) \
    if ((resultSet) != nullptr && (inj) != nullptr && (inj)->HasEntry()) { \
        (resultSet) = std::make_shared<RdbResultSetDecorator<Inner>>((resultSet), (inj)); \
    }
#else
#define RDB_FAULT_INJECT_CREATE(flag, dbPath, inj)
#define RDB_FAULT_INJECT_HIT(inj, op, name, ...)
#define RDB_FAULT_INJECT_METHOD(inj, name, ret)
#define RDB_FAULT_INJECT_WRAP(resultSet, inj, Inner)
#endif

} // namespace NativeRdb
} // namespace OHOS

#endif // NATIVE_RDB_RDB_FAULT_INJECTOR_H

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
#define LOG_TAG "SilentProxy"
#include "silent_proxy.h"

#include <algorithm>
#include <fstream>
#include <vector>

#include "logger.h"
#include "rdb_errno.h"
#include "rdb_fault_hiview_reporter.h"
#include "rdb_manager.h"
#include "rdb_service.h"
#include "sqlite_utils.h"

namespace OHOS {
using Rdb::LogLabel;
namespace NativeRdb {
static constexpr const char *SILENT_CONF_PATH = "/system/etc/silent/conf/silentproxy_config.json";
static constexpr uint32_t BUCKET_MAX_SIZE = 4;

bool SilentProxys::Marshal(Serializable::json &node) const
{
    SetValue(node[GET_NAME(silentProxys)], silentProxys);
    return true;
}

bool SilentProxys::Unmarshal(const Serializable::json &node)
{
    GetValue(node, GET_NAME(silentProxys), silentProxys);
    return true;
}

bool SilentProxy::Marshal(Serializable::json &node) const
{
    SetValue(node[GET_NAME(bundleName)], bundleName);
    SetValue(node[GET_NAME(storeNames)], storeNames);
    return true;
}

bool SilentProxy::Unmarshal(const Serializable::json &node)
{
    GetValue(node, GET_NAME(bundleName), bundleName);
    GetValue(node, GET_NAME(storeNames)], storeNames);
    return true;
}

SilentProxyManager::SilentProxyManager(const std::string &configPath) : silentCache_(BUCKET_MAX_SIZE)
{
    configPath_ = configPath.empty() ? SILENT_CONF_PATH : configPath;
}

std::pair<int32_t, bool> SilentProxyManager::IsSupportSilentFromProxy(
    const std::string &bundleName, const std::string &storeName)
{
    std::string key = bundleName + "proxy";
    std::set<std::string> cacheConfig;
    std::string dbName = SqliteUtils::RemoveSuffix(storeName);

    if (silentCache_.Get(key, cacheConfig)) {
        return { E_OK, cacheConfig.count(dbName) != 0 };
    }

    std::lock_guard<std::mutex> lock(mutex_);

    if (silentCache_.Get(key, cacheConfig)) {
        return { E_OK, cacheConfig.count(dbName) != 0 };
    }

    SilentProxys silentProxys;
    std::ifstream fin(configPath_);
    if (!fin.is_open()) {
        LOG_ERROR("Failed to open silent json file");
        return { E_ERROR, false };
    }
    std::string line;
    std::string jsonStr;
    while (std::getline(fin, line)) {
        jsonStr += line;
    }
    if (!silentProxys.Unmarshall(jsonStr)) {
        LOG_ERROR("Failed to unmarshal silent json file");
        fin.close();
        return { E_ERROR, false };
    }
    fin.close();
    for (auto &silentProxy : silentProxys.silentProxys) {
        if (silentProxy.bundleName != bundleName) {
            continue;
        }
        cacheConfig.insert(silentProxy.storeNames.begin(), silentProxy.storeNames.end());
        break;
    }

    silentCache_.Set(key, cacheConfig);
    return { E_OK, cacheConfig.count(dbName) != 0 };
}

std::pair<int32_t, bool> SilentProxyManager::IsSupportSilentFromService(
    const std::string &bundleName, const std::string &storeName)
{
    std::string key = bundleName + "service";
    std::set<std::string> cacheConfig;
    std::string dbName = SqliteUtils::RemoveSuffix(storeName);

    if (silentCache_.Get(key, cacheConfig)) {
        return { E_OK, cacheConfig.count(dbName) != 0 };
    }

    std::lock_guard<std::mutex> lock(mutex_);

    if (silentCache_.Get(key, cacheConfig)) {
        return { E_OK, cacheConfig.count(dbName) != 0 };
    }

    DistributedRdb::RdbSyncerParam param;
    param.bundleName_ = bundleName;
    param.storeName_ = storeName;

    auto [err, service] = DistributedRdb::RdbManager::GetInstance().GetRdbService(param);
    if (err == E_NOT_SUPPORT) {
        silentCache_.Set(key, cacheConfig);
        return { err, false };
    }
    if (err != E_OK || service == nullptr) {
        LOG_ERROR("GetRdbService failed, err is %{public}d.", err);
        return { err, false };
    }
    auto [errCode, stores] = service->GetSilentAccessStores(param);
    if (errCode == DistributedRdb::RDB_PERMISSION_DENIED) {
        silentCache_.Set(key, cacheConfig);
        return { E_ERROR, false };
    }
    if (errCode != DistributedRdb::RDB_OK) {
        return { E_ERROR, false };
    }
    std::string dbNames;
    for (auto &store : stores) {
        cacheConfig.insert(store);
        dbNames += store + ",";
    }
    bool ret = cacheConfig.count(dbName) != 0;
    if (ret) {
        RdbFaultHiViewReporter::ReportFault(
            RdbFaultEvent(RdbFaultType::FT_CURD, E_DFX_SILENT_PROXY_QUERY, bundleName, dbNames));
    }
    silentCache_.Set(key, cacheConfig);
    return { E_OK, ret };
}

std::pair<int32_t, bool> SilentProxyManager::IsSupportSilent(
    const std::string &bundleName, const std::string &storeName)
{
    auto [err, flag] = IsSupportSilentFromProxy(bundleName, storeName);
    if (err == E_OK && flag == true) {
        return { err, flag };
    }
    return IsSupportSilentFromService(bundleName, storeName);
}

void SilentProxyManager::ClearCache()
{
    silentCache_.ResetCapacity(0);
    silentCache_.ResetCapacity(BUCKET_MAX_SIZE);
}
} // namespace NativeRdb
} // namespace OHOS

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

#ifndef RDB_DB_INFO_RECORD_H
#define RDB_DB_INFO_RECORD_H

#include <cstdint>
#include <string>
#include <vector>

#include "serializable.h"

namespace OHOS {
namespace NativeRdb {
/*
 * Diagnostic record types for RDB open/delete/restore/backup/rebuild.
 * Each struct subclasses OHOS::Serializable and serializes to the db-adjacent
 * "<dbPath>.rdbdfx.json" file (see RdbDbInfoManager). JSON_NOEXCEPTION is
 * already defined by serializable.h, so json operations never throw.
 *
 * Declarations only here; Marshal/Unmarshal/IsEmpty/NowMs are defined in
 * rdb_db_info_record.cpp.
 */

struct PermissionInfo : public Serializable {
    std::string mode; // st_mode in octal, e.g. "644"
    std::string acl;   // getfacl-style text from Acl::Dump(), "" if none
    bool Marshal(json &obj) const override;
    bool Unmarshal(const json &obj) override;
};

struct TimeInfo : public Serializable {
    std::string ctime; // "YYYY-MM-DD HH:MM:SS"
    std::string atime;
    std::string mtime;
    bool Marshal(json &obj) const override;
    bool Unmarshal(const json &obj) override;
};

struct FileInfo : public Serializable {
    int64_t node = 0; // inode
    int64_t size = 0; // bytes
    PermissionInfo permission;
    TimeInfo time;
    bool Marshal(json &obj) const override;
    bool Unmarshal(const json &obj) override;
};

// Group of file info for db / wal / shm / parent directory.
struct DbFileInfo : public Serializable {
    FileInfo db;
    FileInfo wal;
    FileInfo shm;
    FileInfo parent; // parent directory of the db file (UGO + ACL permissions)
    bool Marshal(json &obj) const override;
    bool Unmarshal(const json &obj) override;
    bool IsEmpty() const;
};

struct CallerInfo : public Serializable {
    int32_t pid = 0;
    int32_t tid = 0;
    uint32_t uid = 0;
    uint32_t gid = 0;
    bool Marshal(json &obj) const override;
    bool Unmarshal(const json &obj) override;
};

struct BinlogInfo : public Serializable {
    bool exist = false;
    uint32_t fileCount = 0;
    int64_t totalSize = 0;
    bool Marshal(json &obj) const override;
    bool Unmarshal(const json &obj) override;
};

struct KeyInfo : public Serializable {
    FileInfo pubKey;
    FileInfo pubKeyNew;
    bool Marshal(json &obj) const override;
    bool Unmarshal(const json &obj) override;
};

struct ConfigInfo : public Serializable {
    std::string name; // anonymized db name
    bool Marshal(json &obj) const override;
    bool Unmarshal(const json &obj) override;
};

// I/O error record (audit.json block 2). Overwritten on each IO error.
struct IoErrorInfo : public Serializable {
    std::string op; // "execute" or "execute_for_rows"
    int32_t rc = 0;
    int32_t osErrno = 0;
    CallerInfo callerInfo;
    std::string time;
    bool Marshal(json &obj) const override;
    bool Unmarshal(const json &obj) override;
};

// Database corruption record (audit.json block 5). Overwritten on each
// corruption event (integrity check failure, SQLITE_CORRUPT, SQLITE_NOTADB).
struct CorruptInfo : public Serializable {
    int32_t rc = 0;
    int32_t osErrno = 0;
    std::string detail;
    DbFileInfo files;
    CallerInfo callerInfo;
    std::string time;
    bool Marshal(json &obj) const override;
    bool Unmarshal(const json &obj) override;
};

// Database deletion metadata (audit.json block 3). Overwritten on each delete.
struct DeleteInfo : public Serializable {
    DbFileInfo files;
    CallerInfo callerInfo;
    std::string time;
    bool Marshal(json &obj) const override;
    bool Unmarshal(const json &obj) override;
};

// Written only on successful open (no errCode field).
struct LastOpenDbInfo : public Serializable {
    DbFileInfo main;
    DbFileInfo replica;
    BinlogInfo binlog;
    ConfigInfo config;
    KeyInfo key;
    std::string time; // human-readable "YYYY-MM-DD HH:MM:SS.mmm"
    CallerInfo callerInfo;
    int32_t integrityResult = 0;
    bool created = false;
    bool keyPresent = false;
    bool Marshal(json &obj) const override;
    bool Unmarshal(const json &obj) override;
};

struct DbInfoChange : public Serializable {
    DbFileInfo before;
    DbFileInfo after;
    std::vector<std::string> changedFields;
    std::string time;
    CallerInfo callerInfo;
    bool Marshal(json &obj) const override;
    bool Unmarshal(const json &obj) override;
};

// Top-level record persisted to "{auditDir}/{el}{dbName}audit.json".
// Five overwrite blocks: lastOpen / ioError / dbDelete / inodeChange / corrupt.
// Each block keeps only the latest entry (overwrite, not append).
struct RdbDbInfoRecord : public Serializable {
    LastOpenDbInfo lastOpen;     // block 1: last successful open
    IoErrorInfo ioError;         // block 2: I/O error
    DeleteInfo dbDelete;         // block 3: delete metadata (file info, inode)
    DbInfoChange inodeChange;    // block 4: inode change before/after on open
    CorruptInfo corrupt;         // block 5: database corruption
    bool Marshal(json &obj) const override;
    bool Unmarshal(const json &obj) override;
};

// Compute changed-field name list ("main.db.node", "main.wal.size", ...) between
// two DbFileInfo snapshots. Empty if identical.
std::vector<std::string> DiffDbFileInfo(const std::string &prefix, const DbFileInfo &before, const DbFileInfo &after);
} // namespace NativeRdb
} // namespace OHOS
#endif // RDB_DB_INFO_RECORD_H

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
#ifndef DISTRIBUTEDDATAMGR_RDB_DFX_ERRNO_H
#define DISTRIBUTEDDATAMGR_RDB_DFX_ERRNO_H
#include <errors.h>
namespace OHOS {
namespace NativeRdb {

/**
* @brief The base code of the exception dfx error code, base value is 0x1A28000.
*/
constexpr int E_DFX_BASE = ErrCodeOffset(SUBSYS_DISTRIBUTEDDATAMNG, 2) + 0x8000;

/**
 * @brief Database db err message is not create.
 */
static constexpr int E_DFX_IS_NOT_CREATE = (E_DFX_BASE + 0x1);

/**
 * @brief Database db err message is delete.
 */
static constexpr int E_DFX_IS_DELETE = (E_DFX_BASE + 0x2);

/**
 * @brief Database db err message is rename.
 */
static constexpr int E_DFX_IS_RENAME = (E_DFX_BASE + 0x3);

/**
 * @brief Database db err message is not exist.
 */
static constexpr int E_DFX_IS_NOT_EXIST = (E_DFX_BASE + 0x4);

/**
 * @brief Only use for dfx, sqlite error log.
 */
static constexpr int E_DFX_SQLITE_LOG = (E_DFX_BASE + 0x5);

/**
 * @brief Only use for dfx, batch insert args size too big.
 */
static constexpr int E_DFX_BATCH_INSERT_ARGS_SIZE = (E_DFX_BASE + 0x6);

/**
 * @brief Only use for dfx, get journal mode fail.
 */
static constexpr int E_DFX_GET_JOURNAL_FAIL = (E_DFX_BASE + 0x7);

/**
 * @brief Only use for dfx, set journal mode fail.
 */
static constexpr int E_DFX_SET_JOURNAL_FAIL = (E_DFX_BASE + 0x8);

/**
 * @brief Only use for dfx, print dump info.
 */
static constexpr int E_DFX_DUMP_INFO = (E_DFX_BASE + 0x9);

/**
 * @brief Only use for dfx, print group id info.
 */
static constexpr int E_DFX_GROUPID_INFO = (E_DFX_BASE + 0xA);

/**
 * @brief Only use for dfx, print dump huks gen random failed.
 */
static constexpr int E_DFX_HUKS_GEN_RANDOM_FAIL = (E_DFX_BASE + 0xB);

/**
 * @brief Only use for dfx, print key upgrade failed.
 */
static constexpr int E_DFX_UPGRADE_KEY_FAIL = (E_DFX_BASE + 0xC);

/**
 * @brief Only use for dfx, print key file hmac failed.
 */
static constexpr int E_DFX_HMAC_KEY_FAIL = (E_DFX_BASE + 0xD);

/**
 * @brief Only use for dfx, print binlog replay timeout.
 */
static constexpr int E_DFX_REPLAY_TIMEOUT_FAIL = (E_DFX_BASE + 0xE);
/**
 * @brief Only use for dfx, print visitor database verify.
 */
static constexpr int E_DFX_VISITOR_VERIFY_FAULT = (E_DFX_BASE + 0xF);

/**
 * @brief Only use for dfx, string size exceed 8MB.
 */
static constexpr int E_DFX_STRING_SIZE_EXCEED_LIMIT = (E_DFX_BASE + 0x10);

/**
 * @brief Only use for dfx, valueobject valueless_by_exception.
 */
static constexpr int E_DFX_VALUELESS_BY_EXCEPTION = (E_DFX_BASE + 0x11);

/**
 * @brief Only use for dfx, valueobject type index out of range.
 */
static constexpr int E_DFX_TYPE_INDEX_OUT_OF_RANGE = (E_DFX_BASE + 0x12);

/**
 * @brief Only use for dfx, silent proxy query success.
 */
static constexpr int E_DFX_SILENT_PROXY_QUERY = (E_DFX_BASE + 0x13);

/**
 * @brief Only use for dfx, interface is used.
 */
static constexpr int E_DFX_INTERFACE_USED = (E_DFX_BASE + 0x14);

/**
 * @brief Only use for dfx, the interface of retainning device data is used.
 */
static constexpr int E_DFX_RETAIN_DEVICE_DATA = (E_DFX_BASE + 0x15);

/**
 * @brief Only use for dfx, the interface of updating distributed info is used.
 */
static constexpr int E_DFX_UPDATE_DISTRIBUTED_INFO = (E_DFX_BASE + 0x16);

/**
 * @brief Only use for dfx, database is rebuilt due to corruption.
 */
static constexpr int E_DFX_REBUILD = (E_DFX_BASE + 0x17);

/**
 * @brief Only use for dfx, delete rdb store.
 */
static constexpr int E_DFX_DELETE_RDB_STORE = (E_DFX_BASE + 0x18);

/**
 * @brief Only use for dfx, waiting for async AfterOpen timed out.
 */
static constexpr int E_DFX_WAIT_AFTER_OPEN_TIMEOUT = (E_DFX_BASE + 0x19);

/**
 * @brief Only use for dfx, slave corrupt (open/restore distinguished by appendix).
 */
static constexpr int E_DFX_SLAVE_CORRUPT = (E_DFX_BASE + 0x1A);

/**
 * @brief Only use for dfx, master and slave table or index count inconsistent.
 */
static constexpr int E_DFX_MASTER_SLAVE_INCONSISTENT = (E_DFX_BASE + 0x1B);

/**
 * @brief Only use for dfx, master and slave both corrupt confirmed by corruptedflg marker.
 */
static constexpr int E_DFX_MASTER_SLAVE_BOTH_CORRUPT = (E_DFX_BASE + 0x1C);

/**
 * @brief Only use for dfx, restore failed.
 */
static constexpr int E_DFX_RESTORE_FAILED = (E_DFX_BASE + 0x1D);
} // namespace NativeRdb
} // namespace OHOS

#endif // DISTRIBUTEDDATAMGR_RDB_DFX_ERRNO_H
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

// Fault-injection decorator of the transaction implementation. Every
// override applies the injection verdict at the entry (before HITRACE and
// the parent instrumentation) and otherwise calls the parent implementation,
// which keeps the per-call instrumentation and the internal TransDB facade.

#include "transaction_impl_decorator.h"

#include "logger.h"
#include "rdb_errno.h"
#include "rdb_trace.h"
#include "rdb_result_set_decorator.h"

using namespace OHOS::Rdb;

namespace OHOS {
namespace NativeRdb {

TransactionImplDecorator::TransactionImplDecorator(std::shared_ptr<Connection> connection,
    const std::string &path, bool auditEnabled, std::shared_ptr<RdbFaultInjector> injector)
    : TransactionImpl(std::move(connection), path, auditEnabled), injector_(std::move(injector))
{
}

std::pair<int32_t, std::shared_ptr<Transaction>> TransactionImplDecorator::Create(int32_t type,
    std::shared_ptr<Connection> connection, const std::string &path, bool auditEnabled,
    std::shared_ptr<RdbFaultInjector> injector)
{
    // Fault-injection mock: the decorator is the transaction object of a
    // decorated store; it behaves exactly like the plain implementation
    // when the injector is inactive.
    auto trans = std::make_shared<TransactionImplDecorator>(
        std::move(connection), path, auditEnabled, std::move(injector));
    if (trans == nullptr) {
        return { E_ERROR, nullptr };
    }
    auto errorCode = trans->Begin(type);
    if (errorCode != E_OK) {
        LOG_ERROR("Transaction begin failed, errorCode:%{public}d", errorCode);
        return { errorCode, nullptr };
    }
    return { E_OK, trans };
}

RdbErr TransactionImplDecorator::CommitWithDetail()
{
    RDB_FAULT_INJECT_METHOD(injector_, "Commit", RdbErr{ E_SQLITE_CORRUPT })
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    return TransactionImpl::CommitWithDetail();
}

RdbErr TransactionImplDecorator::RollbackWithDetail()
{
    RDB_FAULT_INJECT_METHOD(injector_, "Rollback", RdbErr{ E_SQLITE_CORRUPT })
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    return TransactionImpl::RollbackWithDetail();
}

int32_t TransactionImplDecorator::Close()
{
    RDB_FAULT_INJECT_METHOD(injector_, "Close", E_SQLITE_CORRUPT)
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    return TransactionImpl::Close();
}

std::pair<RdbErr, int64_t> TransactionImplDecorator::InsertWithDetail(
    const std::string &table, const Row &row, const InsertConfig &config)
{
    RDB_FAULT_INJECT_HIT(injector_, INSERT, "Insert", { RdbErr{ E_SQLITE_CORRUPT }, -1 })
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    return TransactionImpl::InsertWithDetail(table, row, config);
}

std::pair<int32_t, int64_t> TransactionImplDecorator::BatchInsert(
    const std::string &table, const Rows &rows)
{
    RDB_FAULT_INJECT_HIT(injector_, INSERT, "BatchInsert", { E_SQLITE_CORRUPT, -1 })
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    return TransactionImpl::BatchInsert(table, rows);
}

std::pair<RdbErr, int64_t> TransactionImplDecorator::BatchInsertWithDetail(
    const std::string &table, const RefRows &rows)
{
    RDB_FAULT_INJECT_HIT(injector_, INSERT, "BatchInsert", { RdbErr{ E_SQLITE_CORRUPT }, -1 })
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    return TransactionImpl::BatchInsertWithDetail(table, rows);
}

std::pair<RdbErr, Results> TransactionImplDecorator::BatchInsertWithDetail(
    const std::string &table, const RefRows &rows, const BatchInsertConfig &config)
{
    RDB_FAULT_INJECT_HIT(injector_, INSERT, "BatchInsert", { RdbErr{ E_SQLITE_CORRUPT }, {} })
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    return TransactionImpl::BatchInsertWithDetail(table, rows, config);
}

std::pair<RdbErr, Results> TransactionImplDecorator::UpdateWithDetail(
    const Row &row, const AbsRdbPredicates &predicates, const UpdateConfig &config)
{
    RDB_FAULT_INJECT_HIT(injector_, UPDATE, "Update", { RdbErr{ E_SQLITE_CORRUPT }, {} })
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    return TransactionImpl::UpdateWithDetail(row, predicates, config);
}

std::pair<RdbErr, Results> TransactionImplDecorator::DeleteWithDetail(
    const AbsRdbPredicates &predicates, const DeleteConfig &config)
{
    RDB_FAULT_INJECT_HIT(injector_, DELETE, "Delete", { RdbErr{ E_SQLITE_CORRUPT }, {} })
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    return TransactionImpl::DeleteWithDetail(predicates, config);
}

std::shared_ptr<ResultSet> TransactionImplDecorator::QueryByStep(const std::string &sql, const Values &args,
    const QueryOptions &options, const QueryConfig &config)
{
    RDB_FAULT_INJECT_HIT(injector_, QUERY, "QueryByStep", nullptr)
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    return WrapIfConfigured(TransactionImpl::QueryByStep(sql, args, options, config));
}

std::shared_ptr<ResultSet> TransactionImplDecorator::QueryByStep(const AbsRdbPredicates &predicates,
    const Fields &columns, const QueryOptions &options, const QueryConfig &config)
{
    RDB_FAULT_INJECT_HIT(injector_, QUERY, "QueryByStep", nullptr)
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    return WrapIfConfigured(TransactionImpl::QueryByStep(predicates, columns, options, config));
}

std::pair<int32_t, Results> TransactionImplDecorator::ExecuteExt(
    const std::string &sql, const Values &args, const ExecuteConfig &config)
{
    RDB_FAULT_INJECT_HIT(injector_, EXECUTE_SQL, "ExecuteExt", { E_SQLITE_CORRUPT, {} })
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    return TransactionImpl::ExecuteExt(sql, args, config);
}

std::pair<RdbErr, ValueObject> TransactionImplDecorator::ExecuteWithDetail(
    const std::string &sql, const Values &args, const ExecuteConfig &config)
{
    RDB_FAULT_INJECT_HIT(injector_, EXECUTE_SQL, "Execute", { RdbErr{ E_SQLITE_CORRUPT }, {} })
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    return TransactionImpl::ExecuteWithDetail(sql, args, config);
}

std::shared_ptr<ResultSet> TransactionImplDecorator::WrapIfConfigured(
    std::shared_ptr<ResultSet> resultSet) const
{
    RDB_FAULT_INJECT_WRAP(resultSet, injector_, ResultSet)
    return resultSet;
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

#ifndef DISTRIBUTEDDATAMGR_RDB_FAULT_HIVIEW_REPORTER_H
#define DISTRIBUTEDDATAMGR_RDB_FAULT_HIVIEW_REPORTER_H

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include <atomic>
#include <ctime>
#include <string>

#include "connection.h"
#include "rdb_store_config.h"
#include "rdb_types.h"
#include "rdb_dfx_errno.h"
#include "rdb_visibility.h"
namespace OHOS::NativeRdb {
using DebugInfo = OHOS::DistributedRdb::RdbDebugInfo;
using DfxInfo = OHOS::DistributedRdb::RdbDfxInfo;
struct RdbCorruptedEvent {
    std::string bundleName;
    std::string moduleName;
    std::string storeType;
    std::string storeName;
    uint32_t securityLevel;
    uint32_t pathArea;
    uint32_t encryptStatus;
    uint32_t integrityCheck;
    uint32_t errorCode;
    int32_t systemErrorNo;
    std::string subCaseDesc;
    std::string appendix;
    time_t errorOccurTime;
    std::string path;
    std::map<std::string, DebugInfo> debugInfos;
    DfxInfo dfxInfo;
};

struct RdbFaultCode {
    int nativeCode;
    std::atomic<uint8_t> faultCounter;
};

struct RdbSubCase {
    static constexpr const char *FIRST_PAGE = "FirstPage";
    static constexpr const char *NON_FIRST_PAGE = "NonFirstPage";
    static constexpr const char *INODE_MISMATCH = "InodeMismatch";
    static constexpr const char *FILE_PERMISSION = "FilePermission";
    static constexpr const char *BOTH_FAIL = "MasterSlaveBothFail";
    static constexpr const char *INCONSISTENT = "MasterSlaveInconsistent";
};

// Fault Type Define
struct RdbFaultType {
    static constexpr const char *FT_OPEN = "OPEN_DB";
    static constexpr const char *FT_CURD = "CURD_DB";
    static constexpr const char *FT_EX_FILE = "EX_FILE";
    static constexpr const char *FT_EX_HUKS = "EX_HUKS";
    static constexpr const char *FT_CP = "CHECK_POINT";
    static constexpr const char *FT_SQLITE = "SQLITE";
    static constexpr const char *FT_WAL_OVER_LIMIT = "WAL_OVER_LIMIT";
    static constexpr const char *FT_HMAC_FILE = "HMAC_FILE";
    static constexpr const char *FT_BACKUP = "BACKUP_BUSY";
    static constexpr const char *VISITOR_FAULT = "VISITOR_FAULT";
    static constexpr const char *BUNDLE_NAME_COMMON = "common";
    static constexpr const char *INTERFACE_USED = "INTERFACE_USED";
};

class RdbFaultEvent {
public:
    API_EXPORT RdbFaultEvent(const std::string &faultType, int32_t errorCode, const std::string &bundleName,
        const std::string &custLog);

    std::string GetBundleName() const { return bundleName_; };
    std::string GetFaultType() const { return faultType_; }
    int32_t GetErrCode() const { return errorCode_; }
    std::string GetLogInfo() const { return custLog_; };
    std::string GetSubCaseDesc() const { return subCaseDesc_; }
    void SetSubCaseDesc(const std::string &subCase) { subCaseDesc_ = subCase; }
    virtual void Report() const;
    API_EXPORT virtual ~RdbFaultEvent();

protected:
    void SetBundleName(const std::string &name) { bundleName_ = name; };

private:
    std::string bundleName_;
    std::string faultType_;
    std::string custLog_;
    std::string subCaseDesc_;
    int32_t errorCode_;
};

class RdbFaultDbFileEvent : public RdbFaultEvent {
public:
    API_EXPORT RdbFaultDbFileEvent(const std::string &faultType, int32_t errorCode, const RdbStoreConfig &config,
        const std::string &custLog = "", bool printDbInfo = false);

    virtual void Report() const override;
    API_EXPORT virtual ~RdbFaultDbFileEvent();

private:
    std::string BuildLogInfo() const;
    std::string BuildConfigLog() const;

    const RdbStoreConfig &config_;
    bool printDbInfo_;
};

class RdbFaultHiViewReporter {
public:
    using Collector =  int32_t (*)(const RdbStoreConfig &config, std::map<std::string,
        DistributedRdb::RdbDebugInfo>&, DistributedRdb::RdbDfxInfo&);
    static RdbCorruptedEvent Create(const RdbStoreConfig &config, int32_t errCode, const std::string &appendix = "",
        bool needSyncParaFromSrv = true, bool skipDfxInfo = false);
    static bool RegCollector(Collector collector);
    static void ReportCorrupted(const RdbCorruptedEvent &eventInfo);
    static void ReportCorruptedOnce(const RdbCorruptedEvent &eventInfo);
    static void ReportSlaveCorruptWithMasterCheck(const RdbCorruptedEvent &slaveEvent,
        const RdbStoreConfig &masterConfig, const std::string &bothAppendix);
    static void ReportSlaveInconsistent(const RdbStoreConfig &config, const std::string &msg,
        bool isChkInvalid = true);
    static RdbCorruptedEvent CreateSlaveEvent(const RdbStoreConfig &config, int32_t errCode,
        const char *subCase, const std::string &msg);
    API_EXPORT static void ReportFault(const RdbFaultEvent &faultEvent);
    static void ReportRestore(const RdbCorruptedEvent &eventInfo, bool repair = true);
    static bool IsReportCorruptedFault(const std::string &dbPath);
    static bool IsCorruptedFlagExist(const std::string &dbPath);
    static bool IsBothCorruptFlagExist(const std::string &dbPath);
    static std::string GetBundleName(const std::string &bundleName);
    static void ReportRAGFault(const std::string &errMsg, const std::string &functionName,
        const std::string &bundleName, const int faultType, const int errCode);

private:
    static void WriteEvent(const char *eventName, const RdbCorruptedEvent &eventInfo);
    static void Update(std::map<std::string, DebugInfo> &localInfos, const std::map<std::string, DebugInfo> &infos);
    static void CreateCorruptedFlag(const std::string &dbPath);
    static void DeleteCorruptedFlag(const std::string &dbPath);
    static void CreateBothCorruptFlag(const std::string &dbPath);
    static void DeleteBothCorruptFlag(const std::string &dbPath);
    static bool IsReportFault(int32_t errCode);
    static std::atomic<uint8_t> *GetFaultCounter(int32_t errCode);
    static void CollectDfxInfo(const RdbStoreConfig &config, DfxInfo &dfxInfo);
    static void ApplyInodeSubCase(RdbCorruptedEvent &eventInfo);
    static Collector collector_;
    static RdbFaultCode faultCounters_[];
    static std::atomic<bool> memCorruptReportedFlg_;
};
} // namespace OHOS::NativeRdb
#endif // DISTRIBUTEDDATAMGR_RDB_FAULT_HIVIEW_REPORTER_H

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

#define LOG_TAG "HmfsTagUtil"
#include "hmfs_tag_util.h"

#include <fcntl.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <cerrno>
#include <cstdint>
#include <string>

#include "file_ex.h"
#include "logger.h"
#include "securec.h"
#include "sqlite_utils.h"

namespace OHOS {
namespace NativeRdb {
using namespace OHOS::Rdb;
namespace {
constexpr unsigned long HMFS_IOCTL_MAGIC = 0xF5;

// Mirrors the HMFS kernel uapi contract: fd is the fd of the file's parent directory;
// filename is the file name within that directory (at most 255 bytes); flags is reserved
// and must be 0 when CLEARFLAGS is invoked, and is the output of GETFLAGS
// (1 means the tag is set).
struct HmfsKeyFileArgs {
    char filename[256];
    uint32_t flags;
};

constexpr unsigned long HMFS_IOC_KEY_FILE_GETFLAGS = _IOWR(HMFS_IOCTL_MAGIC, 73, HmfsKeyFileArgs);
constexpr unsigned long HMFS_IOC_KEY_FILE_CLEARFLAGS = _IOW(HMFS_IOCTL_MAGIC, 74, HmfsKeyFileArgs);
} // namespace

int HmfsTagUtil::ExecuteIoctl(int dirFd, unsigned long cmd, const std::string &fileName, uint32_t *outFlags)
{
    if (!IsValidFileName(fileName)) {
        LOG_WARN(
            "invalid file name for hmfs key file ioctl, name %{public}s", SqliteUtils::Anonymous(fileName).c_str());
        return -EINVAL;
    }
    HmfsKeyFileArgs args = { { 0 }, 0 };
    if (strcpy_s(args.filename, sizeof(args.filename), fileName.c_str()) != EOK) {
        LOG_WARN("copy file name failed, name %{public}s", SqliteUtils::Anonymous(fileName).c_str());
        return -EINVAL;