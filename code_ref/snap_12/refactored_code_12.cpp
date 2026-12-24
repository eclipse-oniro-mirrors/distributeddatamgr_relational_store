        if (errCode == SQLITE_BUSY || errCode == SQLITE_LOCKED) {
            retryCount++;
        } else {
            retryCount = 0;
        }

        if (retryCount > BACKUP_MAX_RETRY_COUNT) {
            sqlite3_backup_finish(pBackup);
            return SQLITE_ERROR;
        }

        auto now = std::chrono::steady_clock::now();
        auto elapsedTime = now - startTime;
        if (std::chrono::duration_cast<std::chrono::milliseconds>(elapsedTime).count() > BACKUP_MAX_TIME) {
            startTime = now;
            sqlite3_sleep(BACKUP_SLEEP_TIME);
        }
    } while (sqlite3_backup_pagecount(pBackup) != 0 &&
             (errCode == SQLITE_OK || errCode == SQLITE_BUSY || errCode == SQLITE_LOCKED));
    (void)sqlite3_backup_finish(pBackup);
    if (errCode != SQLITE_DONE) {
        LOG_ERROR("Backup failed! error:%{public}d.", errCode);
    }
    return errCode;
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
#define LOG_TAG "SqliteSharedResultSet"
#include "sqlite_shared_result_set.h"

#include <rdb_errno.h>

#include <cinttypes>
#include <cstdint>
#include <memory>
#include <mutex>
#include <tuple>

#include "logger.h"
#include "rdb_sql_statistic.h"
#include "rdb_sql_utils.h"
#include "result_set.h"
#include "share_block.h"
#include "sqlite_connection.h"
#include "sqlite_errno.h"
#include "sqlite_statement.h"
#include "sqlite_utils.h"

namespace OHOS {
namespace NativeRdb {
using namespace OHOS::Rdb;
using namespace std::chrono;
constexpr int64_t TIME_OUT = 1500;

SqliteSharedResultSet::SqliteSharedResultSet(
    Time start, Conn conn, std::string sql, const Values &args, const std::string &path)
    : AbsSharedResultSet(path), conn_(std::move(conn)), qrySql_(std::move(sql)), bindArgs_(args)
{
    if (conn_ == nullptr) {
        isClosed_ = true;
        return;
    }

    auto prepareBegin = steady_clock::now();
    auto [statement, errCode] = PrepareStep();
    if (errCode != E_OK) {
        LOG_ERROR("step resultset ret %{public}d", errCode);
        return;
    }
    statement_ = statement;
    auto countBegin = steady_clock::now();
    std::tie(lastErr_, rowCount_) = statement->Count();
    auto endTime = steady_clock::now();
    int64_t totalCost = duration_cast<milliseconds>(endTime - start).count();
    if (totalCost >= TIME_OUT) {
        int64_t acquireCost = duration_cast<milliseconds>(prepareBegin - start).count();
        int64_t prepareCost = duration_cast<milliseconds>(countBegin - prepareBegin).count();
        int64_t countCost = duration_cast<milliseconds>(endTime - countBegin).count();
        LOG_WARN("total[%{public}" PRId64 "]<%{public}" PRId64 ",%{public}" PRId64 ",%{public}" PRId64
                 "> rowCount[%{public}d] sql[%{public}s] path[%{public}s]",
            totalCost, acquireCost, prepareCost, countCost, rowCount_,
            SqliteUtils::SqlAnonymous(qrySql_).c_str(), SqliteUtils::Anonymous(path).c_str());
    }
}

std::pair<std::shared_ptr<Statement>, int> SqliteSharedResultSet::PrepareStep()
{
    std::lock_guard<decltype(globalMtx_)> lockGuard(globalMtx_);
    if (conn_ == nullptr) {
        LOG_ERROR("Already close.");
        lastErr_ = E_ALREADY_CLOSED;
        return { nullptr, E_ALREADY_CLOSED };
    }

    if (statement_ != nullptr) {
        return { statement_, E_OK };
    }

    auto type = SqliteUtils::GetSqlStatementType(qrySql_);
    if (type == SqliteUtils::STATEMENT_ERROR) {
        LOG_ERROR("invalid sql_ %{public}s, type: %{public}d", SqliteUtils::SqlAnonymous(qrySql_).c_str(), type);
        lastErr_ = E_INVALID_ARGS;
        return { nullptr, E_INVALID_ARGS };
    }

    auto [errCode, statement] = conn_->CreateStatement(qrySql_, conn_);
    if (statement == nullptr) {
        lastErr_ = errCode;
        lastErrMsg_ = conn_->GetLastErrorMsg();
        return { statement, errCode };
    }

    if (!statement->ReadOnly()) {
        LOG_ERROR("failed, %{public}s is not query sql!", SqliteUtils::SqlAnonymous(qrySql_).c_str());
        lastErr_ = E_NOT_SELECT;
        return { nullptr, E_NOT_SELECT };
    }

    errCode = statement->Bind(bindArgs_);
    if (errCode != E_OK) {
        LOG_ERROR("Bind arg faild! Ret is %{public}d", errCode);
        statement->Reset();
        statement = nullptr;
        lastErr_ = errCode;
        return { nullptr, errCode };
    }
    return { statement, E_OK };
}

SqliteSharedResultSet::~SqliteSharedResultSet() {}

std::pair<int, std::vector<std::string>> SqliteSharedResultSet::GetColumnNames()
{
    if (isClosed_) {
        LOG_ERROR("fail, result set has been closed, ret %{public}d, sql %{public}s",
            E_ALREADY_CLOSED, SqliteUtils::SqlAnonymous(qrySql_).c_str());
        return { E_ALREADY_CLOSED, {} };
    }

    auto [statement, errCode] = PrepareStep();
    if (statement == nullptr) {
        return { errCode, {} };
    }

    // Get the total number of columns
    auto columnCount = statement->GetColumnCount();
    std::vector<std::string> colNames;
    for (int i = 0; i < columnCount; i++) {
        auto [ret, name] = statement->GetColumnName(i);
        if (ret != E_OK) {
            return { ret, {} };
        }
        colNames.push_back(name);
    }

    return { E_OK, std::move(colNames) };
}

int SqliteSharedResultSet::Close()
{
    AbsSharedResultSet::Close();
    statement_ = nullptr;
    conn_ = nullptr;
    rowCount_ = NO_COUNT;
    auto qrySql = std::move(qrySql_);
    auto bindArgs = std::move(bindArgs_);
    return E_OK;
}

int SqliteSharedResultSet::OnGo(int oldPosition, int newPosition)
{
    if (isClosed_) {
        LOG_ERROR("fail, result set has been closed, ret %{public}d, sql %{public}s",
            E_ALREADY_CLOSED, SqliteUtils::SqlAnonymous(qrySql_).c_str());
        return E_ALREADY_CLOSED;
    }
    auto sharedBlock = GetBlock();
    if (sharedBlock == nullptr) {
        SetLastErrorMsg("Failed to go to row: shared block is null");
        return E_ERROR;
    }

    if ((uint32_t)newPosition < sharedBlock->GetStartPos() || (uint32_t)newPosition >= sharedBlock->GetLastPos() ||
        oldPosition == rowCount_) {
        auto errCode = FillBlock(newPosition);
        if (errCode == E_SQLITE_INTERRUPT) {
            LOG_WARN("resultSet interrupted, close it. err:%{public}d", errCode);
            Close();
            return errCode;
        }
        if (errCode == E_NO_MORE_ROWS && rowCount_ != Statement::INVALID_COUNT) {
            rowCount_ = sharedBlock->GetLastPos() > INT_MAX ? Statement::INVALID_COUNT
                                                            : static_cast<int>(sharedBlock->GetLastPos());
            rowPos_ = rowPos_ > rowCount_ ? rowCount_ : rowPos_;
            SetLastErrorMsg(BuildRowRangeCtx());
            errCode = E_ROW_OUT_RANGE;
        } else {
            SetLastErrorMsg(conn_->GetLastErrorMsg());
        }
        return errCode;
    }
    return E_OK;
}

/**
 * Calculate a proper start position to fill the block.
 */
int SqliteSharedResultSet::PickFillBlockStartPosition(int resultSetPosition, int blockCapacity) const
{
    return std::max(resultSetPosition - blockCapacity / PICK_POS, 0);
}

int SqliteSharedResultSet::FillBlock(int requiredPos)
{
    auto block = GetBlock();
    if (block == nullptr) {
        LOG_ERROR("FillSharedBlock GetBlock failed.");
        SetLastErrorMsg("Failed to fill shared block: shared block is null");
        return E_ERROR;
    }
    ClearBlock();
    int startPos = isOnlyFillBlock_ ? requiredPos : PickFillBlockStartPosition(requiredPos, blockCapacity_);
    auto errCode = ExecuteForSharedBlock(block.get(), startPos, requiredPos);
    if (errCode != E_OK) {
        return errCode;
    }
    blockCapacity_ = block->GetRowNum();
    if ((block->GetStartPos() == block->GetLastPos() && (uint32_t)rowCount_ != block->GetStartPos()) ||
        ((uint32_t)requiredPos < block->GetStartPos() || block->GetLastPos() <= (uint32_t)requiredPos) ||
        block->GetStartPos() > 0) {
        LOG_WARN("blockRowNum=%{public}d, requiredPos= %{public}d, startPos_= %{public}" PRIu32
                 ", lastPos_= %{public}" PRIu32 ", blockPos_= %{public}" PRIu32 ".",
            rowCount_, requiredPos, block->GetStartPos(), block->GetLastPos(), block->GetBlockPos());
    }
    return (uint32_t)requiredPos >= block->GetLastPos() ? E_NO_MORE_ROWS : E_OK;
}

void SqliteSharedResultSet::SetBlock(AppDataFwk::SharedBlock *block)
{
    AbsSharedResultSet::SetBlock(block);
    rowNum_ = NO_COUNT;
}

/**
 * If isOnlyFillResultSetBlockInput is true, use the input requiredPos to fill the block, otherwise pick the value
 * from requirePos and blockCapacity_.
 */
void SqliteSharedResultSet::SetFillBlockForwardOnly(bool isOnlyFillResultSetBlockInput)
{
    isOnlyFillBlock_ = isOnlyFillResultSetBlockInput;
}

void SqliteSharedResultSet::Finalize()
{
    Close();
}
/**
 * Executes a statement and populates the specified with a range of results.
 */
int32_t SqliteSharedResultSet::ExecuteForSharedBlock(AppDataFwk::SharedBlock *block, int start, int required)
{
    auto [statement, errCode] = PrepareStep();
    if (errCode != E_OK) {
        LOG_ERROR("PrepareStep error = %{public}d ", errCode);
        return errCode;
    }

    auto code = block->Clear();
    if (code != AppDataFwk::SharedBlock::SHARED_BLOCK_OK) {
        LOG_ERROR("Clear %{public}d.", code);
        SetLastErrorMsg("Failed to execute for shared block: clear failed");
        return E_ERROR;
    }

    SharedBlockInfo blockInfo(block);
    blockInfo.requiredPos = required;
    blockInfo.columnNum = statement->GetColumnCount();
    blockInfo.isCountAllRows = false;
    blockInfo.startPos = start;
    code = block->SetColumnNum(blockInfo.columnNum);
    if (code != AppDataFwk::SharedBlock::SHARED_BLOCK_OK) {
        LOG_ERROR("SetColumnNum %{public}d.", code);
        SetLastErrorMsg("Failed to execute for shared block: set column num failed");
        return E_ERROR;
    }
    std::lock_guard<decltype(globalMtx_)> lockGuard(globalMtx_);
    errCode = statement->FillBlockInfo(&blockInfo);
    if (errCode != E_OK) {
        LOG_ERROR("Fill shared block failed, ret is %{public}d", errCode);
        return errCode;
    }

    block->SetStartPos(blockInfo.startPos);
    block->SetBlockPos(required - blockInfo.startPos);
    block->SetLastPos(blockInfo.startPos + block->GetRowNum());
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

#ifndef NATIVE_RDB_SQLITE_CONNECTION_H
#define NATIVE_RDB_SQLITE_CONNECTION_H

#include <atomic>
#include <cstdint>
#include <list>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

#include "concurrent_map.h"
#include "connection.h"
#include "rdb_store_config.h"
#include "sqlite3sym.h"
#include "sqlite_statement.h"
#include "value_object.h"

typedef struct ClientChangedData ClientChangedData;
namespace OHOS {
namespace NativeRdb {
/**
 * @brief Use DataChangeCallback replace std::function<void(ClientChangedData &clientChangedData)>.
 */
using DataChangeCallback = std::function<void(ClientChangedData &clientChangedData)>;

class SqliteConnection : public Connection {
public:
    static std::pair<int32_t, std::shared_ptr<Connection>> Create(const RdbStoreConfig &config, bool isWrite);
    static int32_t Delete(const RdbStoreConfig &config);
    static int32_t Delete(const std::string &path);
    static int32_t Rename(const RdbStoreConfig &config, const std::string &tmpPath,
        const std::string &backupPath);
    static int32_t Repair(const RdbStoreConfig &config);
    static std::map<std::string, Info> Collect(const RdbStoreConfig &config);
    static std::vector<std::string> GetDbFiles(const RdbStoreConfig &config);
    static int32_t CheckReplicaIntegrity(const RdbStoreConfig &config);
    static int32_t ClientCleanUp();
    static int32_t OpenSSLCleanUp();
    static int32_t RekeyEx(const RdbStoreConfig &config, const RdbStoreConfig::CryptoParam &cryptoParam);
    SqliteConnection(const RdbStoreConfig &config, bool isWriteConnection, bool isSlave = false);
    ~SqliteConnection();
    int32_t VerifyAndRegisterHook(const RdbStoreConfig &config) override;
    void Interrupt() override;
    int TryCheckPoint(bool timeout) override;
    int LimitWalSize() override;
    int ConfigLocale(const std::string &localeStr) override;
    int32_t SetTokenizer(Tokenizer tokenizer) override;
    int CleanDirtyData(const std::string &table, uint64_t cursor) override;
    int ResetKey(const RdbStoreConfig &config) override;
    int32_t Rekey(const RdbStoreConfig::CryptoParam &cryptoParam) override;
    int32_t GetJournalMode() override;
    std::pair<int32_t, Stmt> CreateStatement(
        const std::string &sql, SConn conn, const std::string &returningSql = "") override;
    std::pair<int32_t, Stmt> CreateReplicaStatement(
        const std::string &sql, SConn conn, const std::string &returningSql = "") override;
    int CheckReplicaForRestore(const bool isForceRestore) override;
    bool IsWriter() const override;
    bool IsSlave_available() const override;
    int SubscribeTableChanges(const Notifier &notifier) override;
    int GetMaxVariable() const override;
    int32_t GetDBType() const override;
    int32_t ClearCache(bool isForceClear = false) override;
    int32_t Subscribe(const std::shared_ptr<DistributedDB::StoreObserver> &observer) override;
    int32_t Unsubscribe(const std::shared_ptr<DistributedDB::StoreObserver> &observer) override;
    int32_t Backup(const std::string &databasePath, const std::vector<uint8_t> &destEncryptKey, bool isAsync,
        std::shared_ptr<SlaveStatus> slaveStatus, bool verifyDb = true) override;
    int32_t Restore(const std::string &databasePath, const std::vector<uint8_t> &destEncryptKey,
        std::shared_ptr<SlaveStatus> slaveStatus, const bool isForceRestore) override;
    ExchangeStrategy GenerateExchangeStrategy(std::shared_ptr<SlaveStatus> status, bool isRelpay) override;
    int SetKnowledgeSchema(const DistributedRdb::RdbKnowledgeSchema &schema) override;
    int CleanDirtyLog(const std::string &table, uint64_t cursor) override;
    int ArchiveSyncedData(const std::string &table, uint64_t cursor) override;
    int DeleteSyncedData(const std::string &table, const std::vector<std::vector<PRIKey>> &keys) override;
    int32_t RegisterReplayCallback(const RdbStoreConfig &config, const ReplayCallBack &replayCallback) override;
    void ReplayBinlog(const RdbStoreConfig &config, bool chkBinlogCount = false) override;
    int SetMatrixFileInfo(const DistributedRdb::MatrixFileInfo &fileInfo) override;
    int UpdateTrackerMatrix(const DistributedRdb::RdbChangedData &rdbChangedData, bool isFull) override;
    std::pair<int, PrimaryAndReplicaInfo> GetPrimaryAndReplicaInfo(
        const std::vector<std::string> &tableNames) override;

protected:
    std::pair<int32_t, ValueObject> ExecuteForValue(
        const std::string &sql, const std::vector<ValueObject> &bindArgs = std::vector<ValueObject>());
    int ExecuteSql(const std::string &sql, const std::vector<ValueObject> &bindArgs = std::vector<ValueObject>());
    int RegisterAlgo(const std::string &clstAlgoName, ClusterAlgoFunc func) override;
    std::string GetLastErrorMsg() const override;
    static void CleanDonatedBinlogWithoutReplica(const std::string &dbPath);

private:
    template<typename T>
    static DistributedRdb::RdbChangedData ConvertChangedData(const T &clientData)
    {
        DistributedRdb::RdbChangedData rdbChangedData;
        for (auto &[key, val] : clientData.tableData) {
            if (val.isTrackedDataChange || val.isP2pSyncDataChange || val.isKnowledgeDataChange ||
                val.isCloudSyncDataChange) {
                rdbChangedData.tableData[key].isTrackedDataChange = val.isTrackedDataChange;
                rdbChangedData.tableData[key].isP2pSyncDataChange = val.isP2pSyncDataChange;
                rdbChangedData.tableData[key].isKnowledgeDataChange = val.isKnowledgeDataChange;
                rdbChangedData.tableData[key].isCloudSyncDataChange = val.isCloudSyncDataChange;
            }
        }
        return rdbChangedData;
    }
    struct Suffix {
        const char *suffix_ = nullptr;
        const char *debug_ = nullptr;
    };

    enum SlaveOpenPolicy : int32_t {
        FORCE_OPEN = 0,
        OPEN_IF_DB_VALID // DB exists and there are no -slaveFailure and -syncInterrupt files
    };

    int InnerOpen(const RdbStoreConfig &config);
    void CheckIntegrityOnOpen(const RdbStoreConfig &config);
    int CheckDbNotExist(const RdbStoreConfig &config, const std::string &dbPath);
    int Configure(const RdbStoreConfig &config, std::string &dbPath);
    int SetPageSize(const RdbStoreConfig &config);
    int SetEncrypt(const RdbStoreConfig &config);
    int SetEncryptKey(const std::vector<uint8_t> &key, const RdbStoreConfig &config);
    int SetServiceKey(const RdbStoreConfig &config, int32_t errCode);
    int SetEncryptAgo(const RdbStoreConfig &config);
    int SetJournalMode(const RdbStoreConfig &config);
    int SetEncryptAgo(const RdbStoreConfig::CryptoParam &cryptoParam);
    int SetAutoCheckpoint(const RdbStoreConfig &config);
    int SetWalFile(const RdbStoreConfig &config);
    int SetWalSyncMode(const std::string &syncMode);
    int SetTokenizer(const RdbStoreConfig &config);
    int SetBinlog();
    void LimitPermission(const RdbStoreConfig &config, const std::string &dbPath) const;

    int SetPersistWal(const RdbStoreConfig &config);
    int SetBusyTimeout(int timeout);
    void SetDwrEnable(const RdbStoreConfig &config);
    void SetIsSupportBinlog(bool isSupport);

    int RegDefaultFunctions(sqlite3 *dbHandle);
    int SetCustomFunctions(const RdbStoreConfig &config);
    int SetCustomScalarFunction(const std::string &functionName, int argc, ScalarFunction *function);
    int32_t UnsubscribeLocalDetail(
        const std::string &event, const std::shared_ptr<DistributedRdb::RdbStoreObserver> &observer);
    int32_t UnsubscribeLocalDetailAll(const std::string &event);
    int32_t OpenDatabase(const std::string &dbPath, int openFileFlags);
    int LoadExtension(const RdbStoreConfig &config, sqlite3 *dbHandle);
    RdbStoreConfig GetSlaveRdbStoreConfig(const RdbStoreConfig &rdbConfig);
    std::pair<int32_t, std::shared_ptr<SqliteConnection>> CreateSlaveConnection(
        const RdbStoreConfig &config, SlaveOpenPolicy slaveOpenPolicy);
    std::pair<int32_t, std::shared_ptr<SqliteConnection>> InnerOpenSlave(const RdbStoreConfig &config);
    int ExchangeSlaverToMaster(bool isRestore, bool verifyDb, std::shared_ptr<SlaveStatus> curStatus,
        const bool isForceRestore = false);
    int ExchangeVerify(bool isRestore, const bool isForceRestore = false);
    int SqliteBackupStep(bool isRestore, sqlite3_backup *pBackup, std::shared_ptr<SlaveStatus> curStatus);
    int SqliteBackupCheckpoint(bool isRestore, std::shared_ptr<SlaveStatus> curStatus);
    int SqliteNativeBackup(bool isRestore, std::shared_ptr<SlaveStatus> curStatus, bool isNeedSetAcl = false);
    int SqliteNativeCorruptedBackup(std::shared_ptr<SlaveStatus> curStatus);
    void ReleaseTempSlaveConnection();
    int VerifyOrCreateTempSlaveConnection(const bool isForceRestore = false);
    int VerifySlaveIntegrity(const bool isForceRestore = false);
    int ResetBinlog(bool isNeedSetAcl);
    bool IsDbVersionBelowSlave();
    int RegisterStoreObs();
    int RegisterClientObs();
    int RegisterHookIfNecessary();
    bool IsRowForSearch();
    std::pair<int, std::string> GetWalName();
    std::pair<int, RdbFileInfo> StatToFileInfo(const std::string &path);
    std::pair<int, TableInfo> CountTable(const std::string &table);
    int64_t QueryUserVersion();
    int CollectInitialFileInfo(PrimaryAndReplicaInfo &info);
    int TryReplayBinlog(PrimaryAndReplicaInfo &info, const std::shared_ptr<SqliteConnection> &slaveConn);
    int CheckpointDatabases(PrimaryAndReplicaInfo &info, const std::shared_ptr<SqliteConnection> &slaveConn);
    int RefreshSizesAfterCheckpoint(PrimaryAndReplicaInfo &info);
    int CollectVersionsAndTables(PrimaryAndReplicaInfo &info, const std::vector<std::string> &tableNames,
        const std::shared_ptr<SqliteConnection> &slaveConn);
    std::pair<int32_t, Stmt> CreateStatementInner(
        const std::string &sql, SConn conn, sqlite3 *db, bool isFromReplica, const std::string &returningSql = "");
    ExchangeStrategy CompareWithSlave(int64_t mCount, int64_t mIdxCount,
        const std::pair<int, ValueObject> &sCountRes, const std::pair<int, ValueObject> &sIdxCountRes);
    ExchangeStrategy ExchangeCompareInTrigger(bool isReplayed);
    ExchangeStrategy ExchangeCompareWithMainEmpty(bool isReplayed, const std::pair<int, ValueObject> &sCountRes);
    void DeleteCorruptSlave(const std::string &path, int errCode, const std::string &callerFunc);
    static std::pair<int32_t, std::shared_ptr<SqliteConnection>> InnerCreate(
        const RdbStoreConfig &config, bool isWrite, bool isReusableReplica = false);
    static int32_t InnerRepair(const RdbStoreConfig &config);
    static void BinlogOnErrFunc(void *pCtx, int errNo, char *errMsg, const char *dbPath);
    static void BinlogCloseHandle(sqlite3 *dbHandle);
    static int CheckPathExist(const std::string &dbPath);
    static int BinlogOpenHandle(const std::string &dbPath, sqlite3 *&dbHandle, bool isMemoryRdb);
    static void BinlogSetConfig(sqlite3 *dbHandle, Sqlite3BinlogMode binlogMode, const std::string &binlogDirPath,
        uint32_t maxFileSize);
    static void BinlogOnFullFunc(void *pCtx, unsigned short currentCount, const char *dbPath);
    static int ReplayBinlogSqlite(sqlite3 *dbFrom, sqlite3 *slaveDb, const RdbStoreConfig &config);
    static void ReplayBinlog(const std::string &dbPath, std::shared_ptr<SqliteConnection> slaveConn,
        const RdbStoreConfig &masterConfig, bool isNeedClean);
    static Connection::ReplayCallBack GetReplayCallback(const std::string &dbPath);
    /**
     * @brief The lifecycle of config must be shorter than that of param..
     */
    static CodecConfig ConvertCryptoParamToCodecConfig(const RdbStoreConfig::CryptoParam &param);
    static CodecConfig CreateCodecConfig();
    static Sqlite3BinlogMode GetBinlogMode(const RdbStoreConfig &config);
    static void MigrateDefaultReplica(const RdbStoreConfig &config);
    static bool MigrateBinlogFolder(const RdbStoreConfig &config);
    static bool MigrateReplicaFiles(const RdbStoreConfig &config);
    static void CheckpointReplicaBeforeMigration(const RdbStoreConfig &config, const std::string &replicaPath);
    static void GrantReplicaDirAcl(const RdbStoreConfig &config, const std::string &customReplica);
    static constexpr SqliteConnection::Suffix FILE_SUFFIXES[] = { { "", "DB" }, { "-shm", "SHM" }, { "-wal", "WAL" },
        { "-dwr", "DWR" }, { "-journal", "JOURNAL" }, { "-slaveFailure", nullptr }, { "-syncInterrupt", nullptr },
        { ".corruptedflg", nullptr }, { ".bothcorruptedflg", nullptr },
        { "-compare", nullptr }, { "-walcompress", nullptr },
        { "-journalcompress", nullptr }, { "-shmcompress", nullptr }, { "-lockcompress", nullptr } };
    static constexpr int CHECKPOINT_TIME = 500;
    static constexpr int DEFAULT_BUSY_TIMEOUT_MS = 2000;
    static constexpr int BACKUP_PAGES_PRE_STEP = 12800; // 1024 * 4 * 12800 == 50m
    static constexpr int BACKUP_ALL_STEP = -1;
    static constexpr int BACKUP_PRE_WAIT_TIME = 10;
    static constexpr int RESTORE_PRE_WAIT_TIME = 120;
    static constexpr int DEFAULT_ITER_NUM = 10000;
    static constexpr ssize_t SLAVE_WAL_SIZE_LIMIT = 2147483647;       // 2147483647 = 2g - 1
    static constexpr ssize_t SLAVE_INTEGRITY_CHECK_LIMIT = 524288000; // 524288000 == 1024 * 1024 * 500
    static constexpr unsigned short BINLOG_FILE_NUMS_LIMIT = 2;
    static constexpr uint32_t NO_ITER = 0;
    static constexpr uint32_t DB_INDEX = 0;
    static constexpr uint32_t WAL_INDEX = 2;
    static const int32_t regCreator_;
    static const int32_t regRepairer_;
    static const int32_t regDeleter_;
    static const int32_t regRenamer_;
    static const int32_t regCollector_;
    static const int32_t regGetDbFileser_;
    static const int32_t regReplicaChecker_;
    static const int32_t regDbClientCleaner_;
    static const int32_t regOpenSSLCleaner_;
    static const int32_t regRekeyExcuter_;
    static ConcurrentMap<uint64_t, ReplayCallBack> replayCallback_;
    using EventHandle = int (SqliteConnection::*)();
    struct HandleInfo {
        RegisterType Type;
        EventHandle handle;
    };
    static constexpr HandleInfo onEventHandlers_[RegisterType::OBSERVER_END] = {
        { RegisterType::STORE_OBSERVER, &SqliteConnection::RegisterStoreObs },
        { RegisterType::CLIENT_OBSERVER, &SqliteConnection::RegisterClientObs },
    };
    static constexpr const char *ENCRYPT_ALGOS[EncryptAlgo::PLAIN_TEXT] = { "aes-256-gcm", "aes-256-cbc" };
    static constexpr const char *HMAC_ALGOS[static_cast<int>(HmacAlgo::HMAC_BUTT)] = { "SHA1", "SHA256", "SHA512" };
    static constexpr const char *KDF_ALGOS[static_cast<int>(KdfAlgo::KDF_BUTT)] = { "KDF_SHA1", "KDF_SHA256",
        "KDF_SHA512" };

    std::atomic<uint64_t> backupId_;
    sqlite3 *dbHandle_;
    bool isWriter_;
    bool isReadOnly_;
    bool isConfigured_ = false;
    bool isSupportBinlog_ = false;
    bool isSlave_ = false;
    bool isReplay_ = false;
    JournalMode mode_ = JournalMode::MODE_WAL;
    int maxVariableNumber_;
    std::shared_ptr<SqliteConnection> slaveConnection_;
    std::map<std::string, ScalarFunctionInfo> customScalarFunctions_;
    const RdbStoreConfig config_;
    bool isReleaseTempSlaveConn_ = false;
};
} // namespace NativeRdb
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
#include "transaction.h"

namespace OHOS::NativeRdb {
std::pair<int32_t, std::shared_ptr<Transaction>> Transaction::Create(
    int32_t type, std::shared_ptr<Connection> connection, const std::string &path,
    bool auditEnabled)
{
    if (creator_ != nullptr) {
        return creator_(type, std::move(connection), path, auditEnabled);
    }
    return { E_ERROR, nullptr };
}

int32_t Transaction::RegisterCreator(Creator creator)
{
    creator_ = std::move(creator);
    return E_OK;
}

int32_t Transaction::Commit()
{
    return CommitWithDetail().code;
}

int32_t Transaction::Rollback()
{
    return RollbackWithDetail().code;
}

RdbErr Transaction::CommitWithDetail()
{
    return RdbErr{ E_NOT_SUPPORT };
}

RdbErr Transaction::RollbackWithDetail()
{
    return RdbErr{ E_NOT_SUPPORT };
}

std::pair<RdbErr, int64_t> Transaction::InsertWithDetail(
    const std::string &table, const Row &row, const InsertConfig &config)
{
    (void)table;
    (void)row;
    (void)config;
    return { RdbErr{ E_NOT_SUPPORT }, -1 };
}

std::pair<RdbErr, int64_t> Transaction::BatchInsertWithDetail(
    const std::string &table, const RefRows &rows)
{
    (void)table;
    (void)rows;
    return { RdbErr{ E_NOT_SUPPORT }, -1 };
}

std::pair<RdbErr, Results> Transaction::BatchInsertWithDetail(
    const std::string &table, const RefRows &rows, const BatchInsertConfig &config)
{
    (void)table;
    (void)rows;
    (void)config;
    return { RdbErr{ E_NOT_SUPPORT }, -1 };
}

std::pair<RdbErr, Results> Transaction::UpdateWithDetail(
    const Row &row, const AbsRdbPredicates &predicates, const UpdateConfig &config)
{
    (void)row;
    (void)predicates;
    (void)config;
    return { RdbErr{ E_NOT_SUPPORT }, -1 };
}

std::pair<RdbErr, Results> Transaction::DeleteWithDetail(
    const AbsRdbPredicates &predicates, const DeleteConfig &config)
{
    (void)predicates;
    (void)config;
    return { RdbErr{ E_NOT_SUPPORT }, -1 };
}

std::pair<RdbErr, ValueObject> Transaction::ExecuteWithDetail(
    const std::string &sql, const Values &args, const ExecuteConfig &config)
{
    (void)sql;
    (void)args;
    (void)config;
    return { RdbErr{ E_NOT_SUPPORT }, ValueObject() };
}

std::pair<int32_t, int64_t> Transaction::Insert(
    const std::string &table, const Row &row, Resolution resolution)
{
    InsertConfig config;
    config.resolution = resolution;
    return Insert(table, row, config);
}

std::pair<int32_t, int64_t> Transaction::BatchInsert(
    const std::string &table, const RefRows &rows, Resolution resolution)
{
    BatchInsertConfig config;
    config.resolution = resolution;
    auto [code, result] = BatchInsert(table, rows, config);
    return { code, result.changed };
}

std::pair<int32_t, Results> Transaction::BatchInsert(const std::string &table, const RefRows &rows,
    const ReturningConfig &config, Resolution resolution)
{
    BatchInsertConfig cfg;
    cfg.returning = config;
    cfg.resolution = resolution;
    return BatchInsert(table, rows, cfg);
}

std::pair<int, int> Transaction::Update(
    const std::string &table, const Row &row, const std::string &where, const Values &args, Resolution resolution)
{
    AbsRdbPredicates predicates(table);
    predicates.SetWhereClause(where);
    predicates.SetBindArgs(args);
    return Update(row, predicates, resolution);
}

std::pair<int32_t, int32_t> Transaction::Update(
    const Row &row, const AbsRdbPredicates &predicates, Resolution resolution)
{
    UpdateConfig cfg;
    cfg.resolution = resolution;
    auto [code, result] = Update(row, predicates, cfg);
    return { code, result.changed };
}

std::pair<int32_t, Results> Transaction::Update(const Row &row, const AbsRdbPredicates &predicates,
    const ReturningConfig &config, Resolution resolution)
{
    UpdateConfig cfg;
    cfg.returning = config;
    cfg.resolution = resolution;
    return Update(row, predicates, cfg);
}

std::pair<int32_t, int32_t> Transaction::Delete(
    const std::string &table, const std::string &whereClause, const Values &args)
{
    AbsRdbPredicates predicates(table);
    predicates.SetWhereClause(whereClause);
    predicates.SetBindArgs(args);
    return Delete(predicates);
}

std::pair<int32_t, int32_t> Transaction::Delete(const AbsRdbPredicates &predicates)
{
    auto [code, result] = Delete(predicates, ReturningConfig{});
    return { code, result.changed };
}

std::pair<int32_t, Results> Transaction::Delete(
    const AbsRdbPredicates &predicates, const ReturningConfig &config)
{
    // old calls new: the ReturningConfig overload delegates to the per-op config canonical entry.
    return Delete(predicates, DeleteConfig{0, config});
}

std::pair<int32_t, ValueObject> Transaction::Execute(const std::string &sql, const Values &args)
{
    // old calls new: the non-config overload delegates to the per-op config canonical entry.
    return Execute(sql, args, ExecuteConfig{});
}

std::pair<int32_t, Results> Transaction::ExecuteExt(const std::string &sql, const Values &args)
{
    // old calls new: the non-config overload delegates to the per-op config canonical entry.
    return ExecuteExt(sql, args, ExecuteConfig{});
}

std::shared_ptr<ResultSet> Transaction::QueryByStep(const std::string &sql, const Values &args, bool preCount)
{
    QueryOptions options{.preCount = preCount, .isGotoNextRowReturnLastError = false};
    return QueryByStep(sql, args, options);
}

std::shared_ptr<ResultSet> Transaction::QueryByStep(
    const AbsRdbPredicates &predicates, const Fields &columns, bool preCount)
{
    QueryOptions options{.preCount = preCount, .isGotoNextRowReturnLastError = false};
    return QueryByStep(predicates, columns, options);
}

std::shared_ptr<ResultSet> Transaction::QueryByStep(
    const std::string &sql, const Values &args, const QueryOptions &options)
{
    // old calls new: the non-config overload delegates to the per-op config canonical entry.
    return QueryByStep(sql, args, options, QueryConfig{});
}

std::shared_ptr<ResultSet> Transaction::QueryByStep(
    const AbsRdbPredicates &predicates, const Fields &columns, const QueryOptions &options)
{
    // old calls new: the non-config overload delegates to the per-op config canonical entry.
    return QueryByStep(predicates, columns, options, QueryConfig{});
}

std::pair<int32_t, int64_t> Transaction::Insert(
    const std::string &table, const Row &row, const InsertConfig &config)
{
    auto [err, rowId] = InsertWithDetail(table, row, config);
    return { err.code, rowId };
}

std::pair<int32_t, int64_t> Transaction::BatchInsert(const std::string &table, const RefRows &rows)
{
    auto [err, count] = BatchInsertWithDetail(table, rows);
    return { err.code, count };
}

std::pair<int32_t, Results> Transaction::BatchInsert(const std::string &table, const RefRows &rows,
    const BatchInsertConfig &config)
{
    auto [err, results] = BatchInsertWithDetail(table, rows, config);
    return { err.code, results };
}

std::pair<int32_t, Results> Transaction::Update(const Row &row, const AbsRdbPredicates &predicates,
    const UpdateConfig &config)
{
    auto [err, results] = UpdateWithDetail(row, predicates, config);
    return { err.code, results };
}

std::pair<int32_t, Results> Transaction::Delete(
    const AbsRdbPredicates &predicates, const DeleteConfig &config)
{
    auto [err, results] = DeleteWithDetail(predicates, config);
    return { err.code, results };
}

std::shared_ptr<ResultSet> Transaction::QueryByStep(const std::string &sql, const Values &args,
    const QueryOptions &options, const QueryConfig &config)
{
    return nullptr;
}

std::shared_ptr<ResultSet> Transaction::QueryByStep(
    const AbsRdbPredicates &predicates, const Fields &columns, const QueryOptions &options,
    const QueryConfig &config)
{
    return nullptr;
}

std::pair<int32_t, ValueObject> Transaction::Execute(
    const std::string &sql, const Values &args, const ExecuteConfig &config)
{
    auto [err, value] = ExecuteWithDetail(sql, args, config);
    return { err.code, value };
}

std::pair<int32_t, Results> Transaction::ExecuteExt(
    const std::string &sql, const Values &args, const ExecuteConfig &config)
{
    (void)sql;
    (void)args;
    (void)config;
    return { E_NOT_SUPPORT, -1 };
}
} // namespace OHOS::NativeRdb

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
#include "connection.h"

#include "rdb_common.h"
#include "rdb_errno.h"
#include "rdb_store_config.h"
namespace OHOS::NativeRdb {
static Connection::Creator g_creators[DB_BUTT] = { nullptr, nullptr };
static Connection::Repairer g_repairers[DB_BUTT] = { nullptr, nullptr };
static Connection::Deleter g_fileDeleter[DB_BUTT] = { nullptr, nullptr };
static Connection::Renamer g_renamers[DB_BUTT] = { nullptr, nullptr };
static Connection::Collector g_collectors[DB_BUTT] = { nullptr, nullptr };
static Connection::GetDbFileser g_getDbFileser[DB_BUTT] = { nullptr, nullptr };
static Connection::ReplicaChecker g_replicaCheckers[DB_BUTT] = { nullptr, nullptr };
static Connection::RekeyExcuter g_rekeyExcuters[DB_BUTT] = { nullptr, nullptr };
std::pair<int, std::shared_ptr<Connection>> Connection::Create(const RdbStoreConfig &config, bool isWriter)
{
    auto dbType = config.GetDBType();
    if (dbType < static_cast<int32_t>(DB_SQLITE) || dbType >= static_cast<int32_t>(DB_BUTT)) {
        return { E_INVALID_ARGS, nullptr };
    }

    auto creator = g_creators[dbType];
    if (creator == nullptr) {
        return { E_NOT_SUPPORT, nullptr };
    }

    return creator(config, isWriter);
}

int32_t Connection::Repair(const RdbStoreConfig &config)
{
    auto dbType = config.GetDBType();
    if (dbType < static_cast<int32_t>(DB_SQLITE) || dbType >= static_cast<int32_t>(DB_BUTT)) {
        return E_INVALID_ARGS;
    }

    auto repairer = g_repairers[dbType];
    if (repairer == nullptr) {
        return E_NOT_SUPPORT;
    }

    return repairer(config);
}

int32_t Connection::Delete(const RdbStoreConfig &config)
{
    auto dbType = config.GetDBType();
    if (dbType < static_cast<int32_t>(DB_SQLITE) || dbType >= static_cast<int32_t>(DB_BUTT)) {
        return E_INVALID_ARGS;
    }
    auto deleter = g_fileDeleter[dbType];
    if (deleter == nullptr) {
        return E_NOT_SUPPORT;
    }

    return deleter(config);
}

int32_t Connection::Rename(const RdbStoreConfig &config, const std::string &tmpPath,
    const std::string &backupPath)
{
    auto dbType = config.GetDBType();
    if (dbType < static_cast<int32_t>(DB_SQLITE) || dbType >= static_cast<int32_t>(DB_BUTT)) {
        return E_INVALID_ARGS;
    }
    auto renamer = g_renamers[dbType];
    if (renamer == nullptr) {
        return E_NOT_SUPPORT;
    }
    return renamer(config, tmpPath, backupPath);
}

std::map<std::string, Connection::Info> Connection::Collect(const RdbStoreConfig &config)
{
    auto dbType = config.GetDBType();
    if (dbType < static_cast<int32_t>(DB_SQLITE) || dbType >= static_cast<int32_t>(DB_BUTT)) {
        return {};
    }

    auto collector = g_collectors[dbType];
    if (collector == nullptr) {
        return {};
    }

    return collector(config);
}

std::vector<std::string> Connection::GetDbFiles(const RdbStoreConfig &config)
{
    auto dbType = config.GetDBType();
    if (dbType < static_cast<int32_t>(DB_SQLITE) || dbType >= static_cast<int32_t>(DB_BUTT)) {
        return {};
    }
    auto getDbFileser = g_getDbFileser[dbType];
    if (getDbFileser == nullptr) {
        return {};
    }

    return getDbFileser(config);
}

int32_t Connection::CheckReplicaIntegrity(const RdbStoreConfig &config)
{
    auto dbType = config.GetDBType();
    if (dbType < static_cast<int32_t>(DB_SQLITE) || dbType >= static_cast<int32_t>(DB_BUTT)) {
        return E_INVALID_ARGS;
    }
    auto replicaChecker = g_replicaCheckers[dbType];
    if (replicaChecker == nullptr) {
        return E_NOT_SUPPORT;
    }

    return replicaChecker(config);
}

int32_t Connection::RekeyEx(const RdbStoreConfig &config, const RdbStoreConfig::CryptoParam &cryptoParam)
{
    auto dbType = config.GetDBType();
    if (dbType < static_cast<int32_t>(DB_SQLITE) || dbType >= static_cast<int32_t>(DB_BUTT)) {
        return E_INVALID_ARGS;
    }

    auto rekeyExcuter = g_rekeyExcuters[dbType];
    if (rekeyExcuter == nullptr) {
        return E_NOT_SUPPORT;
    }

    return rekeyExcuter(config, cryptoParam);
}

int32_t Connection::RegisterCreator(int32_t dbType, Creator creator)
{
    if (dbType < static_cast<int32_t>(DB_SQLITE) || dbType >= static_cast<int32_t>(DB_BUTT)) {
        return E_INVALID_ARGS;
    }

    if (g_creators[dbType] != nullptr) {
        return E_OK;
    }

    g_creators[dbType] = creator;
    return E_OK;
}

int32_t Connection::RegisterRepairer(int32_t dbType, Repairer repairer)
{
    if (dbType < static_cast<int32_t>(DB_SQLITE) || dbType >= static_cast<int32_t>(DB_BUTT)) {
        return E_INVALID_ARGS;
    }

    if (g_repairers[dbType] != nullptr) {
        return E_OK;
    }

    g_repairers[dbType] = repairer;
    return E_OK;
}

int32_t Connection::RegisterDeleter(int32_t dbType, Deleter deleter)
{
    if (dbType < static_cast<int32_t>(DB_SQLITE) || dbType >= static_cast<int32_t>(DB_BUTT)) {
        return E_INVALID_ARGS;
    }

    if (g_fileDeleter[dbType] != nullptr) {
        return E_OK;
    }

    g_fileDeleter[dbType] = deleter;
    return E_OK;
}

int32_t Connection::RegisterRenamer(int32_t dbType, Renamer renamer)
{
    if (dbType < static_cast<int32_t>(DB_SQLITE) || dbType >= static_cast<int32_t>(DB_BUTT)) {
        return E_INVALID_ARGS;
    }
    if (g_renamers[dbType] != nullptr) {
        return E_OK;
    }
    g_renamers[dbType] = renamer;
    return E_OK;
}

int32_t Connection::RegisterCollector(int32_t dbType, Collector collector)
{
    if (dbType < static_cast<int32_t>(DB_SQLITE) || dbType >= static_cast<int32_t>(DB_BUTT)) {
        return E_INVALID_ARGS;
    }

    if (g_collectors[dbType] != nullptr) {
        return E_OK;
    }

    g_collectors[dbType] = collector;
    return E_OK;
}

int32_t Connection::RegisterGetDbFileser(int32_t dbType, GetDbFileser getDbFileser)
{
    if (dbType < static_cast<int32_t>(DB_SQLITE) || dbType >= static_cast<int32_t>(DB_BUTT)) {
        return E_INVALID_ARGS;
    }

    if (g_getDbFileser[dbType] != nullptr) {
        return E_OK;
    }

    g_getDbFileser[dbType] = getDbFileser;
    return E_OK;
}

int32_t Connection::RegisterReplicaChecker(int32_t dbType, ReplicaChecker replicaChecker)
{
    if (dbType < static_cast<int32_t>(DB_SQLITE) || dbType >= static_cast<int32_t>(DB_BUTT)) {
        return E_INVALID_ARGS;
    }

    if (g_replicaCheckers[dbType] != nullptr) {
        return E_OK;
    }

    g_replicaCheckers[dbType] = replicaChecker;
    return E_OK;
}

int32_t Connection::RegisterRekeyExcuter(int32_t dbType, RekeyExcuter rekeyExcuter)
{
    if (dbType < static_cast<int32_t>(DB_SQLITE) || dbType >= static_cast<int32_t>(DB_BUTT)) {
        return E_INVALID_ARGS;
    }

    if (g_rekeyExcuters[dbType] != nullptr) {
        return E_OK;
    }

    g_rekeyExcuters[dbType] = rekeyExcuter;
    return E_OK;
}

int Connection::SetId(int id)
{
    id_ = id;
    return id_;
}

int Connection::GetId() const
{
    return id_;
}

void Connection::SetIsRecyclable(bool isRecyclable)
{
    isRecyclable_ = isRecyclable;
}

bool Connection::IsRecyclable() const
{
    return isRecyclable_;
}

std::pair<int, PrimaryAndReplicaInfo> Connection::GetPrimaryAndReplicaInfo(const std::vector<std::string> &tableNames)
{
    return { E_NOT_SUPPORT, {} };
}
} // namespace OHOS::NativeRdb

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

// Fault-injection decorator of the store layer - the default store object
// returned by RdbStoreManager. Every override mirrors exactly the
// instrumentation the sink method used to carry (HITRACE, stat reporting,
// SQL statistics, perf statistics - moved here from rdb_store_impl.cpp so
// the implementation keeps only the functional core), then decides from the
// injector state whether to return E_SQLITE_CORRUPT, and otherwise calls

#include "rdb_store_decorator.h"

#include "rdb_errno.h"
#include "rdb_perfStat.h"
#include "rdb_result_set_decorator.h"
#include "rdb_sql_statistic.h"
#include "rdb_stat_reporter.h"
#include "rdb_trace.h"
#include "transaction_impl_decorator.h"

namespace OHOS {
namespace NativeRdb {
using DistributedRdb::PerfStat;
using DistributedRdb::SqlStatistic;

RdbStoreDecorator::RdbStoreDecorator(const RdbStoreConfig &config) : RdbStoreImpl(config), dbPath_(GetPath())
{
}

int32_t RdbStoreDecorator::Init(int version, RdbOpenCallback &openCallback, bool isNeedSetAcl, bool isSilentAccessible)
{
    // Create the per-store fault injector before the base Init: the
    // OnCreate/OnUpgrade callbacks may create transactions or queries on
    // this store, and their operations are part of the injection budget
    // too. Creation is idempotent and serialized - the manager can serve
    // this cache entry to a concurrent second opener while the first open
    // is still running, and both Init calls must end up sharing the one
    // injector (one config snapshot, one budget) instead of racing two
    // instances into the member. Init still runs outside the manager's
    // critical section (GetStoreFromCache's lock has been released by
    // then), so the config file read never happens inside it.
    RDB_FAULT_INJECT_CREATE(createOnce_, dbPath_, injector_);
    return RdbStoreImpl::Init(version, openCallback, isNeedSetAcl, isSilentAccessible);
}

std::pair<RdbErr, int64_t> RdbStoreDecorator::InsertWithDetail(
    const std::string &table, const Row &row, const InsertConfig &config)
{
    // Fault-injection mock: return the corruption error without touching the database.
    RDB_FAULT_INJECT_HIT(injector_, INSERT, "Insert", { RdbErr{ E_SQLITE_CORRUPT }, -1 })
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    RdbStatReporter reportStat(RDB_PERF, INSERT, GetConfig(), GetReportFunc());
    SqlStatistic sqlStatistic("", SqlStatistic::Step::STEP_TOTAL);
    PerfStat perfStat(dbPath_, "", PerfStat::Step::STEP_TOTAL);
    return RdbStoreImpl::InsertWithDetail(table, row, config);
}

std::pair<RdbErr, int64_t> RdbStoreDecorator::BatchInsertWithDetail(const std::string &table, const ValuesBuckets &rows)
{
    RDB_FAULT_INJECT_HIT(injector_, INSERT, "BatchInsert", { RdbErr{ E_SQLITE_CORRUPT }, -1 })
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    RdbStatReporter reportStat(RDB_PERF, BATCHINSERT, GetConfig(), GetReportFunc());
    SqlStatistic sqlStatistic("", SqlStatistic::Step::STEP_TOTAL);
    PerfStat perfStat(dbPath_, "", PerfStat::Step::STEP_TOTAL, 0, rows.RowSize());
    return RdbStoreImpl::BatchInsertWithDetail(table, rows);
}

std::pair<RdbErr, Results> RdbStoreDecorator::BatchInsertWithDetail(
    const std::string &table, const RefRows &rows, const BatchInsertConfig &config)
{
    RDB_FAULT_INJECT_HIT(injector_, INSERT, "BatchInsert", { RdbErr{ E_SQLITE_CORRUPT }, -1 })
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    RdbStatReporter reportStat(RDB_PERF, BATCHINSERT, GetConfig(), GetReportFunc());
    SqlStatistic sqlStatistic("", SqlStatistic::Step::STEP_TOTAL);
    PerfStat perfStat(dbPath_, "", PerfStat::Step::STEP_TOTAL, 0, rows.RowSize());
    return RdbStoreImpl::BatchInsertWithDetail(table, rows, config);
}

std::pair<RdbErr, Results> RdbStoreDecorator::UpdateWithDetail(
    const Row &row, const AbsRdbPredicates &predicates, const UpdateConfig &config)
{
    RDB_FAULT_INJECT_HIT(injector_, UPDATE, "Update", { RdbErr{ E_SQLITE_CORRUPT }, -1 })
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    RdbStatReporter reportStat(RDB_PERF, UPDATE, GetConfig(), GetReportFunc());
    SqlStatistic sqlStatistic("", SqlStatistic::Step::STEP_TOTAL);
    PerfStat perfStat(dbPath_, "", PerfStat::Step::STEP_TOTAL);
    return RdbStoreImpl::UpdateWithDetail(row, predicates, config);
}

std::pair<RdbErr, Results> RdbStoreDecorator::DeleteWithDetail(
    const AbsRdbPredicates &predicates, const DeleteConfig &config)
{
    RDB_FAULT_INJECT_HIT(injector_, DELETE, "Delete", { RdbErr{ E_SQLITE_CORRUPT }, -1 })
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    RdbStatReporter reportStat(RDB_PERF, DELETE, GetConfig(), GetReportFunc());
    SqlStatistic sqlStatistic("", SqlStatistic::Step::STEP_TOTAL);
    PerfStat perfStat(dbPath_, "", PerfStat::Step::STEP_TOTAL);
    return RdbStoreImpl::DeleteWithDetail(predicates, config);
}

std::shared_ptr<AbsSharedResultSet> RdbStoreDecorator::QuerySql(
    const std::string &sql, const Values &args, const QueryConfig &config)
{
    RDB_FAULT_INJECT_HIT(injector_, QUERY, "QuerySql", nullptr)
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    SqlStatistic sqlStatistic("", SqlStatistic::Step::STEP_TOTAL);
    PerfStat perfStat(dbPath_, "", PerfStat::Step::STEP_TOTAL);
    auto resultSet = RdbStoreImpl::QuerySql(sql, args, config);
    RDB_FAULT_INJECT_WRAP(resultSet, injector_, AbsSharedResultSet)
    return resultSet;
}

std::shared_ptr<ResultSet> RdbStoreDecorator::QueryByStep(
    const std::string &sql, const Values &args, const QueryOptions &options, const QueryConfig &config)
{
    RDB_FAULT_INJECT_HIT(injector_, QUERY, "QueryByStep", nullptr)
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    SqlStatistic sqlStatistic("", SqlStatistic::Step::STEP_TOTAL);
    PerfStat perfStat(dbPath_, "", PerfStat::Step::STEP_TOTAL);
    auto resultSet = RdbStoreImpl::QueryByStep(sql, args, options, config);
    RDB_FAULT_INJECT_WRAP(resultSet, injector_, ResultSet)
    return resultSet;
}

RdbErr RdbStoreDecorator::ExecuteSqlWithDetail(const std::string &sql, const Values &args)
{
    RDB_FAULT_INJECT_HIT(injector_, EXECUTE_SQL, "ExecuteSql", RdbErr{ E_SQLITE_CORRUPT })
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    RdbStatReporter reportStat(RDB_PERF, EXECUTESQL, GetConfig(), GetReportFunc());
    SqlStatistic sqlStatistic("", SqlStatistic::Step::STEP_TOTAL);
    PerfStat perfStat(dbPath_, "", PerfStat::Step::STEP_TOTAL);
    return RdbStoreImpl::ExecuteSqlWithDetail(sql, args);
}

std::pair<RdbErr, ValueObject> RdbStoreDecorator::ExecuteWithDetail(
    const std::string &sql, const Values &args, int64_t trxId, const ExecuteConfig &config)
{
    RDB_FAULT_INJECT_HIT(injector_, EXECUTE_SQL, "Execute", { RdbErr{ E_SQLITE_CORRUPT }, ValueObject() })
    RdbStatReporter reportStat(RDB_PERF, EXECUTE, GetConfig(), GetReportFunc());
    SqlStatistic sqlStatistic("", SqlStatistic::Step::STEP_TOTAL);
    PerfStat perfStat(dbPath_, "", PerfStat::Step::STEP_TOTAL);
    return RdbStoreImpl::ExecuteWithDetail(sql, args, trxId, config);
}

std::pair<int32_t, Results> RdbStoreDecorator::ExecuteExt(const std::string &sql, const Values &args)
{
    RDB_FAULT_INJECT_HIT(injector_, EXECUTE_SQL, "ExecuteExt", { E_SQLITE_CORRUPT, -1 })
    RdbStatReporter reportStat(RDB_PERF, EXECUTE, GetConfig(), GetReportFunc());
    SqlStatistic sqlStatistic("", SqlStatistic::Step::STEP_TOTAL);
    return RdbStoreImpl::ExecuteExt(sql, args);
}

int RdbStoreDecorator::ExecuteAndGetLong(int64_t &outValue, const std::string &sql, const Values &args)
{
    RDB_FAULT_INJECT_HIT(injector_, EXECUTE_SQL, "ExecuteAndGetLong", E_SQLITE_CORRUPT)
    return RdbStoreImpl::ExecuteAndGetLong(outValue, sql, args);
}

int RdbStoreDecorator::ExecuteAndGetString(std::string &outValue, const std::string &sql, const Values &args)
{
    RDB_FAULT_INJECT_HIT(injector_, EXECUTE_SQL, "ExecuteAndGetString", E_SQLITE_CORRUPT)
    return RdbStoreImpl::ExecuteAndGetString(outValue, sql, args);
}

int RdbStoreDecorator::ExecuteForLastInsertedRowId(int64_t &outValue, const std::string &sql, const Values &args)
{
    RDB_FAULT_INJECT_HIT(injector_, EXECUTE_SQL, "ExecuteForLastInsertedRowId", E_SQLITE_CORRUPT)
    return RdbStoreImpl::ExecuteForLastInsertedRowId(outValue, sql, args);
}

int RdbStoreDecorator::ExecuteForChangedRowCount(int64_t &outValue, const std::string &sql, const Values &args)
{
    RDB_FAULT_INJECT_HIT(injector_, EXECUTE_SQL, "ExecuteForChangedRowCount", E_SQLITE_CORRUPT)
    return RdbStoreImpl::ExecuteForChangedRowCount(outValue, sql, args);
}

int RdbStoreDecorator::Count(int64_t &outValue, const AbsRdbPredicates &predicates)
{
    RDB_FAULT_INJECT_HIT(injector_, QUERY, "Count", E_SQLITE_CORRUPT)
    return RdbStoreImpl::Count(outValue, predicates);
}

std::pair<RdbErr, std::shared_ptr<Transaction>> RdbStoreDecorator::CreateTransactionWithDetail(int32_t type)
{
    RDB_FAULT_INJECT_HIT(injector_, TRANSACTION, "CreateTransaction", { RdbErr{ E_SQLITE_CORRUPT }, nullptr })
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    PerfStat perfStat(dbPath_, "", PerfStat::Step::STEP_TOTAL);
    return RdbStoreImpl::CreateTransactionWithDetail(type);
}

std::pair<int32_t, std::shared_ptr<Transaction>> RdbStoreDecorator::CreateTransactionObj(
    int32_t type, std::shared_ptr<Connection> conn)
{
    // Fault-injection mock: construct the decorated transaction with the
    // store's fault-injection state so the budget is shared with the store.
    return TransactionImplDecorator::Create(type, std::move(conn), dbPath_, GetConfig().IsAuditEnabled(), injector_);
}

RdbErr RdbStoreDecorator::BeginTransactionWithDetail()
{
    RDB_FAULT_INJECT_HIT(injector_, TRANSACTION, "BeginTransaction", RdbErr{ E_SQLITE_CORRUPT })
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    RdbStatReporter reportStat(RDB_PERF, BEGINTRANSACTION, GetConfig(), GetReportFunc());
    return RdbStoreImpl::BeginTransactionWithDetail();
}

std::pair<RdbErr, int64_t> RdbStoreDecorator::BeginTransWithDetail()
{
    RDB_FAULT_INJECT_HIT(injector_, TRANSACTION, "BeginTrans", { RdbErr{ E_SQLITE_CORRUPT }, 0 })
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    return RdbStoreImpl::BeginTransWithDetail();
}

RdbErr RdbStoreDecorator::RollBackWithDetail()
{
    RDB_FAULT_INJECT_HIT(injector_, TRANSACTION, "RollBack", RdbErr{ E_SQLITE_CORRUPT })
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    RdbStatReporter reportStat(RDB_PERF, ROLLBACK, GetConfig(), GetReportFunc());
    return RdbStoreImpl::RollBackWithDetail();
}

RdbErr RdbStoreDecorator::RollBackWithDetail(int64_t trxId)
{
    RDB_FAULT_INJECT_HIT(injector_, TRANSACTION, "RollBack", RdbErr{ E_SQLITE_CORRUPT })
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    return RdbStoreImpl::RollBackWithDetail(trxId);
}

RdbErr RdbStoreDecorator::CommitWithDetail()
{
    RDB_FAULT_INJECT_HIT(injector_, TRANSACTION, "Commit", RdbErr{ E_SQLITE_CORRUPT })
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    RdbStatReporter reportStat(RDB_PERF, COMMIT, GetConfig(), GetReportFunc());
    return RdbStoreImpl::CommitWithDetail();
}

RdbErr RdbStoreDecorator::CommitWithDetail(int64_t trxId)
{
    RDB_FAULT_INJECT_HIT(injector_, TRANSACTION, "Commit", RdbErr{ E_SQLITE_CORRUPT })
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    return RdbStoreImpl::CommitWithDetail(trxId);
}

RdbErr RdbStoreDecorator::BackupWithDetail(
    const std::string &databasePath, const std::vector<uint8_t> &encryptKey, bool verifyDb)
{
    // Fault-injection mock: return the corruption error without touching the
    // database or backup files.
    RDB_FAULT_INJECT_METHOD(injector_, "Backup", RdbErr{ E_SQLITE_CORRUPT })
    return RdbStoreImpl::BackupWithDetail(databasePath, encryptKey, verifyDb);
}

RdbErr RdbStoreDecorator::RestoreWithDetail(const std::string &backupPath, const std::vector<uint8_t> &newKey)
{
    RDB_FAULT_INJECT_METHOD(injector_, "Restore", RdbErr{ E_SQLITE_CORRUPT })
    return RdbStoreImpl::RestoreWithDetail(backupPath, newKey);
}
int RdbStoreDecorator::ForceRestore(const std::string &backupPath, const std::vector<uint8_t> &newKey)
{
    RDB_FAULT_INJECT_METHOD(injector_, "ForceRestore", E_SQLITE_CORRUPT)
    return RdbStoreImpl::ForceRestore(backupPath, newKey);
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

#ifndef NATIVE_RDB_RDB_RESULT_SET_DECORATOR_H
#define NATIVE_RDB_RDB_RESULT_SET_DECORATOR_H

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "rdb_errno.h"
#include "rdb_fault_injector.h"
#include "result_set.h"

namespace OHOS {
namespace NativeRdb {

// Result-set decorator of the RDB fault-injection mock layer - one template
// for both result-set bases. Query methods wrap the result sets they return
// whenever the database path has an injection entry, so resultSetRead faults
// surface on the read interface callers actually use: instantiate with
// ResultSet for the step result sets and with AbsSharedResultSet for the
// SharedBlock-based family. A hit returns E_SQLITE_CORRUPT without
// delegating; otherwise the call delegates to the inner result set
// unchanged. The read family deliberately excludes Close (BR-8): closing
// must stay available so callers can release resources while fault
// injection is active. Internal helpers of the AbsSharedResultSet family
// (SetBlock/Finalize/...) are inherited and not intercepted.
template <typename Inner>
class RdbResultSetDecorator final : public Inner {
public:
    RdbResultSetDecorator(std::shared_ptr<Inner> inner, std::shared_ptr<RdbFaultInjector> injector)
        : innerHolder_(std::move(inner)), inner_(*innerHolder_), injector_(std::move(injector))
    {
    }
    ~RdbResultSetDecorator() override = default;

    int GetAllColumnNames(std::vector<std::string> &columnNames) override
    {
        RDB_FAULT_INJECT_HIT(injector_, RESULT_SET_READ, "GetAllColumnNames", E_SQLITE_CORRUPT)
        return inner_.GetAllColumnNames(columnNames);
    }

    std::pair<int, std::vector<std::string>> GetWholeColumnNames() override
    {
        RDB_FAULT_INJECT_HIT(injector_, RESULT_SET_READ, "GetWholeColumnNames", { E_SQLITE_CORRUPT, {} })
        return inner_.GetWholeColumnNames();
    }

    int GetColumnCount(int &count) override
    {
        RDB_FAULT_INJECT_HIT(injector_, RESULT_SET_READ, "GetColumnCount", E_SQLITE_CORRUPT)
        return inner_.GetColumnCount(count);
    }

    int GetColumnType(int columnIndex, ColumnType &columnType) override
    {
        RDB_FAULT_INJECT_HIT(injector_, RESULT_SET_READ, "GetColumnType", E_SQLITE_CORRUPT)
        return inner_.GetColumnType(columnIndex, columnType);
    }

    int GetColumnIndex(const std::string &columnName, int &columnIndex) override
    {
        RDB_FAULT_INJECT_HIT(injector_, RESULT_SET_READ, "GetColumnIndex", E_SQLITE_CORRUPT)
        return inner_.GetColumnIndex(columnName, columnIndex);
    }

    int GetColumnName(int columnIndex, std::string &columnName) override
    {
        RDB_FAULT_INJECT_HIT(injector_, RESULT_SET_READ, "GetColumnName", E_SQLITE_CORRUPT)
        return inner_.GetColumnName(columnIndex, columnName);
    }

    int GetRowCount(int &count) override
    {
        RDB_FAULT_INJECT_HIT(injector_, RESULT_SET_READ, "GetRowCount", E_SQLITE_CORRUPT)
        return inner_.GetRowCount(count);
    }

    int GetRowIndex(int &position) const override
    {
        RDB_FAULT_INJECT_HIT(injector_, RESULT_SET_READ, "GetRowIndex", E_SQLITE_CORRUPT)
        return inner_.GetRowIndex(position);
    }

    int GoTo(int offset) override
    {
        RDB_FAULT_INJECT_HIT(injector_, RESULT_SET_READ, "GoTo", E_SQLITE_CORRUPT)
        return inner_.GoTo(offset);
    }

    int GoToRow(int position) override
    {
        RDB_FAULT_INJECT_HIT(injector_, RESULT_SET_READ, "GoToRow", E_SQLITE_CORRUPT)
        return inner_.GoToRow(position);
    }

    int GoToFirstRow() override
    {
        RDB_FAULT_INJECT_HIT(injector_, RESULT_SET_READ, "GoToFirstRow", E_SQLITE_CORRUPT)
        return inner_.GoToFirstRow();
    }

    int GoToLastRow() override
    {
        RDB_FAULT_INJECT_HIT(injector_, RESULT_SET_READ, "GoToLastRow", E_SQLITE_CORRUPT)
        return inner_.GoToLastRow();
    }

    int GoToNextRow() override
    {
        RDB_FAULT_INJECT_HIT(injector_, RESULT_SET_READ, "GoToNextRow", E_SQLITE_CORRUPT)
        return inner_.GoToNextRow();
    }

    int GoToPreviousRow() override
    {
        RDB_FAULT_INJECT_HIT(injector_, RESULT_SET_READ, "GoToPreviousRow", E_SQLITE_CORRUPT)
        return inner_.GoToPreviousRow();
    }

    int IsEnded(bool &result) override
    {
        RDB_FAULT_INJECT_HIT(injector_, RESULT_SET_READ, "IsEnded", E_SQLITE_CORRUPT)
        return inner_.IsEnded(result);
    }

    int IsStarted(bool &result) const override
    {
        RDB_FAULT_INJECT_HIT(injector_, RESULT_SET_READ, "IsStarted", E_SQLITE_CORRUPT)
        return inner_.IsStarted(result);
    }

    int IsAtFirstRow(bool &result) const override
    {
        RDB_FAULT_INJECT_HIT(injector_, RESULT_SET_READ, "IsAtFirstRow", E_SQLITE_CORRUPT)
        return inner_.IsAtFirstRow(result);
    }

    int IsAtLastRow(bool &result) override
    {
        RDB_FAULT_INJECT_HIT(injector_, RESULT_SET_READ, "IsAtLastRow", E_SQLITE_CORRUPT)
        return inner_.IsAtLastRow(result);
    }

    int GetBlob(int columnIndex, std::vector<uint8_t> &blob) override
    {
        RDB_FAULT_INJECT_HIT(injector_, RESULT_SET_READ, "GetBlob", E_SQLITE_CORRUPT)
        return inner_.GetBlob(columnIndex, blob);
    }

    int GetString(int columnIndex, std::string &value) override
    {
        RDB_FAULT_INJECT_HIT(injector_, RESULT_SET_READ, "GetString", E_SQLITE_CORRUPT)
        return inner_.GetString(columnIndex, value);
    }

    int GetInt(int columnIndex, int &value) override
    {
        RDB_FAULT_INJECT_HIT(injector_, RESULT_SET_READ, "GetInt", E_SQLITE_CORRUPT)
        return inner_.GetInt(columnIndex, value);
    }

    int GetLong(int columnIndex, int64_t &value) override
    {
        RDB_FAULT_INJECT_HIT(injector_, RESULT_SET_READ, "GetLong", E_SQLITE_CORRUPT)
        return inner_.GetLong(columnIndex, value);
    }

    int GetDouble(int columnIndex, double &value) override
    {
        RDB_FAULT_INJECT_HIT(injector_, RESULT_SET_READ, "GetDouble", E_SQLITE_CORRUPT)
        return inner_.GetDouble(columnIndex, value);
    }

    int IsColumnNull(int columnIndex, bool &isNull) override
    {
        RDB_FAULT_INJECT_HIT(injector_, RESULT_SET_READ, "IsColumnNull", E_SQLITE_CORRUPT)
        return inner_.IsColumnNull(columnIndex, isNull);
    }

    bool IsClosed() const override
    {
        RDB_FAULT_INJECT_HIT(injector_, RESULT_SET_READ, "IsClosed", true)
        return inner_.IsClosed();
    }

    int Close() override
    {
        RDB_FAULT_INJECT_METHOD(injector_, "Close", E_SQLITE_CORRUPT)
        return inner_.Close();
    }

    int GetAsset(int32_t col, ValueObject::Asset &value) override
    {
        RDB_FAULT_INJECT_HIT(injector_, RESULT_SET_READ, "GetAsset", E_SQLITE_CORRUPT)
        return inner_.GetAsset(col, value);
    }

    int GetAssets(int32_t col, ValueObject::Assets &value) override
    {
        RDB_FAULT_INJECT_HIT(injector_, RESULT_SET_READ, "GetAssets", E_SQLITE_CORRUPT)
        return inner_.GetAssets(col, value);
    }

    int GetFloat32Array(int32_t index, ValueObject::FloatVector &vecs) override
    {
        RDB_FAULT_INJECT_HIT(injector_, RESULT_SET_READ, "GetFloat32Array", E_SQLITE_CORRUPT)
        return inner_.GetFloat32Array(index, vecs);
    }

    int Get(int32_t col, ValueObject &value) override
    {
        RDB_FAULT_INJECT_HIT(injector_, RESULT_SET_READ, "Get", E_SQLITE_CORRUPT)
        return inner_.Get(col, value);
    }

    int GetRow(RowEntity &rowEntity) override
    {
        RDB_FAULT_INJECT_HIT(injector_, RESULT_SET_READ, "GetRow", E_SQLITE_CORRUPT)
        return inner_.GetRow(rowEntity);
    }

    std::pair<int, std::vector<ValueObject>> GetRowData() override
    {
        RDB_FAULT_INJECT_HIT(injector_, RESULT_SET_READ, "GetRowData", { E_SQLITE_CORRUPT, {} })
        return inner_.GetRowData();
    }

    std::pair<int, std::vector<std::vector<ValueObject>>> GetRowsData(int32_t maxCount, int32_t position) override
    {
        RDB_FAULT_INJECT_HIT(injector_, RESULT_SET_READ, "GetRowsData", { E_SQLITE_CORRUPT, {} })
        return inner_.GetRowsData(maxCount, position);
    }

    int GetSize(int columnIndex, size_t &size) override
    {
        RDB_FAULT_INJECT_HIT(injector_, RESULT_SET_READ, "GetSize", E_SQLITE_CORRUPT)
        return inner_.GetSize(columnIndex, size);
    }

private:
    // The wrapped result set, holder plus reference following the
    // configHolder_/config_ convention in rdb_store_impl.h.
    std::shared_ptr<Inner> innerHolder_;
    Inner &inner_;
    // The store's fault injector (see rdb_fault_injector.h), consumed only
    // through the RDB_FAULT_INJECT_* macros.
    std::shared_ptr<RdbFaultInjector> injector_;
};

} // namespace NativeRdb
} // namespace OHOS

#endif // NATIVE_RDB_RDB_RESULT_SET_DECORATOR_H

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

#define LOG_TAG "RdbPerfStat"
#include "rdb_perfStat.h"

#include <thread>

#include "concurrent_map.h"
#include "logger.h"
#include "rdb_errno.h"
#include "rdb_platform.h"
#include "sqlite_utils.h"
#include "task_executor.h"
namespace OHOS::DistributedRdb {
using namespace OHOS::Rdb;
using namespace OHOS::NativeRdb;
using SqlExecInfo = SqlObserver::SqlExecutionInfo;
std::shared_mutex PerfStat::mutex_;
std::map<uint64_t, PerfStat::ThreadParam> PerfStat::threadParams_;
ConcurrentMap<std::string, std::set<std::shared_ptr<SqlObserver>>> PerfStat::observers_;
ConcurrentMap<uint64_t, std::shared_ptr<SqlExecInfo>> PerfStat::execInfos_;
bool PerfStat::enabled_ = false;
std::atomic_uint32_t PerfStat::seqId_ = 0;
int PerfStat::Subscribe(const std::string &storeId, std::shared_ptr<SqlObserver> observer)
{
    observers_.Compute(storeId, [observer](const auto &, auto &observers) {
        observers.insert(observer);
        enabled_ = true;
        return true;
    });
    return E_OK;
}

int PerfStat::Unsubscribe(const std::string &storeId, std::shared_ptr<SqlObserver> observer)
{
    observers_.ComputeIfPresent(storeId, [observer](const auto &key, auto &observers) {
        observers.erase(observer);
        return !observers.empty();
    });
    observers_.DoActionIfEmpty([]() {
        enabled_ = false;
        execInfos_.Clear();
        std::unique_lock<decltype(mutex_)> lock(mutex_);
        threadParams_.clear();
    });
    return E_OK;
}

uint32_t PerfStat::GenerateId()
{
    return ++seqId_;
}

PerfStat::PerfStat(const std::string &storeId, const std::string &sql, int32_t step, uint32_t seqId, size_t size)
{
    if (!enabled_ || IsPaused()) {
        return;
    }
    auto storeObservers = observers_.Find(storeId);
    if (!storeObservers.first) {
        return;
    }

    step_ = step;
    key_ = (seqId == 0) ? GetThreadId() : uint64_t(seqId);
    time_ = std::chrono::steady_clock::now();

    if (step == STEP_TOTAL || step == STEP_TRANS || step == STEP_TRANS_END) {
        execInfo_ = std::shared_ptr<SqlExecInfo>(new (std::nothrow) SqlExecInfo(), GetRelease(step, seqId, storeId));
        execInfos_.Insert(GetThreadId(), execInfo_);
    } else {
        auto it = execInfos_.Find(key_);
        if (it.first) {
            execInfo_ = it.second;
        }
    }

    if (execInfo_ == nullptr && seqId != 0) {
        auto it = execInfos_.Find(GetThreadId());
        execInfo_ = it.second;
    }

    if (step_ == STEP_TRANS_START && execInfo_ != nullptr) {
        execInfos_.Insert(seqId, execInfo_);
    }

    if ((step_ == STEP_TOTAL || step_ == STEP_TRANS) && size > 0) {
        SetSize(size);
    }

    if (step_ == STEP_PREPARE && !sql.empty() && execInfo_ != nullptr) {
        FormatSql(sql);
    }
}

PerfStat::~PerfStat()
{
    if (!enabled_ || IsPaused()) {
        return;
    }
    if (execInfo_ == nullptr) {
        return;
    }

    auto interval = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - time_);
    switch (step_) {
        case STEP_WAIT:
            execInfo_->waitTime_ += interval.count();
            break;
        case STEP_PREPARE:
            execInfo_->prepareTime_ += interval.count();
            break;
        case STEP_EXECUTE:
            execInfo_->executeTime_ += interval.count();
            break;
        case STEP_TOTAL:
            SetSize(0);
            [[fallthrough]];
        case STEP_TOTAL_RES:
            execInfo_->totalTime_ += interval.count();
            execInfos_.Erase(key_);
            break;
        case STEP_TRANS:
            execInfo_->totalTime_ += interval.count();
            execInfos_.Erase(GetThreadId());
            SetSize(0);
            break;
        case STEP_TRANS_END:
            execInfo_->totalTime_ += interval.count();
            execInfos_.Erase(GetThreadId());
            execInfo_ = nullptr;
            execInfos_.Erase(key_);
            break;
        default:
            execInfo_->totalTime_ += interval.count();
            break;
    }
}

PerfStat::Release PerfStat::GetRelease(int32_t step, uint32_t seqId, const std::string &storeId)
{
    switch (step) {
        case STEP_TRANS:
            [[fallthrough]];
        case STEP_TRANS_END:
            return [seqId](SqlExecInfo *execInfo) {
                Merge(seqId, execInfo);
            };
        default:
            return [seqId, storeId](SqlExecInfo *execInfo) {
                Notify(execInfo, storeId);
            };
    }
}

void PerfStat::Merge(uint32_t seqId, SqlExecInfo *execInfo)
{
    if (execInfo == nullptr) {
        return;
    }
    if (execInfo->sql_.empty()) {
        delete execInfo;
        return;
    }
    execInfos_.ComputeIfPresent(seqId, [execInfo](const auto &, std::shared_ptr<SqlExecInfo> info) {
        info->totalTime_ += execInfo->totalTime_;
        info->waitTime_ += execInfo->waitTime_;
        info->prepareTime_ += execInfo->prepareTime_;
        info->executeTime_ += execInfo->executeTime_;
        info->sql_.insert(info->sql_.end(), execInfo->sql_.begin(), execInfo->sql_.end());
        return true;
    });
    delete execInfo;
}

void PerfStat::Notify(SqlExecInfo *execInfo, const std::string &storeId)
{
    if (execInfo == nullptr) {
        return;
    }
    if (execInfo->sql_.empty()) {
        delete execInfo;
        return;
    }
    auto executor = TaskExecutor::GetInstance().GetExecutor();
    if (executor == nullptr) {
        delete execInfo;
        return;
    }
    executor->Execute([info = std::move(*execInfo), storeId]() {
        std::set<std::shared_ptr<SqlObserver>> sqlObservers;
        observers_.ComputeIfPresent(storeId, [&sqlObservers](const auto &, auto &observers) {
            sqlObservers = observers;
            return true;
        });
        for (auto &obs : sqlObservers) {
            if (obs != nullptr) {
                obs->OnStatistic(info);
            }
        }
    });
    delete execInfo;
}
void PerfStat::Pause(uint32_t seqId)
{
    std::unique_lock<decltype(mutex_)> lock(mutex_);
    threadParams_[GetThreadId()].suspenders_ = std::max(1, threadParams_[GetThreadId()].suspenders_ + 1);
}
void PerfStat::Resume(uint32_t seqId)
{
    std::unique_lock<decltype(mutex_)> lock(mutex_);
    threadParams_[GetThreadId()].suspenders_ = std::max(0, threadParams_[GetThreadId()].suspenders_ - 1);
}

void PerfStat::FormatSql(const std::string &sql)
{
    auto size = GetSize();
    if (size == 0) {
        execInfo_->sql_.emplace_back(sql);
        return;
    }
    if (size > 0 && execInfo_->sql_.size() > 0) {
        return;
    }
    size_t firstPos = sql.find("),(");
    if (firstPos != std::string::npos) {
        std::string newSql = sql.substr(0, firstPos + 1);
        newSql.append(",...,").append(std::to_string(size));
        execInfo_->sql_.emplace_back(std::move(newSql));
        return;
    }
    execInfo_->sql_.emplace_back(sql);
}

bool PerfStat::IsPaused()
{
    std::shared_lock<decltype(mutex_)> lock(mutex_);
    auto it = threadParams_.find(GetThreadId());
    return it != threadParams_.end() && it->second.suspenders_ > 0;
}

size_t PerfStat::GetSize()
{
    std::shared_lock<decltype(mutex_)> lock(mutex_);
    auto it = threadParams_.find(GetThreadId());
    return it != threadParams_.end() ? it->second.size_ : 0;
}