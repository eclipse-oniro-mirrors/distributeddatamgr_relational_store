
int SqliteConnection::SetServiceKey(const RdbStoreConfig &config, int32_t errCode)
{
    DistributedRdb::RdbSyncerParam param;
    param.bundleName_ = config.GetBundleName();
    param.hapName_ = config.GetModuleName();
    param.storeName_ = config.GetName();
    param.customDir_ = config.GetCustomDir();
    param.area_ = config.GetArea();
    param.level_ = static_cast<int32_t>(config.GetSecurityLevel());
    param.type_ = config.GetDistributedType();
    param.isEncrypt_ = config.IsEncrypt();
    param.isAutoClean_ = config.GetAutoClean();
    param.isAutoCleanDevice_ = config.GetAutoCleanDevice();
    param.isSearchable_ = config.IsSearchable();
    param.haMode_ = config.GetHaMode();
    param.password_ = {};
    param.subUser_ = config.GetSubUser();
    param.isLocalOnly_ = config.IsLocalOnly();
    std::vector<std::vector<uint8_t>> keys;
    auto [svcErr, service] = DistributedRdb::RdbManager::GetInstance().GetRdbService(param);
    if (svcErr != E_OK || service == nullptr) {
        return errCode;
    }
    svcErr = service->GetPassword(param, keys);
    if (svcErr != RDB_OK) {
        return errCode;
    }

    for (const auto &key : keys) {
        errCode = SetEncryptKey(key, config);
        if (errCode == E_OK) {
            config.RestoreEncryptKey(key);
            break;
        }
    }
    for (auto &key : keys) {
        key.assign(key.size(), 0);
    }
    return errCode;
}

int SqliteConnection::ExchangeSlaverToMaster(bool isRestore, bool verifyDb, std::shared_ptr<SlaveStatus> curStatus,
    const bool isForceRestore)
{
    bool isNeedSetAcl = SqliteUtils::HasAccessAcl(config_.GetPath(), SERVICE_GID) ||
                        SqliteUtils::HasAccessAcl(SqliteUtils::GetSlavePath(config_), SERVICE_GID);
    *curStatus = SlaveStatus::BACKING_UP;
    int err = verifyDb ? ExchangeVerify(isRestore, isForceRestore) : E_OK;
    if (err != E_OK) {
        if (isRestore) {
            RdbStoreConfig slaveCfg(SqliteUtils::GetSlavePath(config_));
            std::string appendix = "slave corrupt on restore, errCode:" + std::to_string(err) +
                ", errno:" + std::to_string(errno);
            auto event = Reportor::Create(slaveCfg, E_DFX_SLAVE_CORRUPT, appendix, false, true);
            event.subCaseDesc = RdbSubCase::BOTH_FAIL;
            event.systemErrorNo = err;
            Reportor::ReportSlaveCorruptWithMasterCheck(event, config_,
                "master and slave both corrupt on restore");
        }
        ReleaseTempSlaveConnection();
        *curStatus = SlaveStatus::UNDEFINED;
        return err;
    }
    if (isRestore && verifyDb && isForceRestore) {
        (void)SqliteNativeCorruptedBackup(curStatus);
    }
    err = SqliteNativeBackup(isRestore, curStatus, isNeedSetAcl);
    if (err != E_OK) {
        ReleaseTempSlaveConnection();
        return err;
    }
    if (isRestore && isForceRestore) {
        SqliteUtils::SetSlaveValid(config_.GetPath());
    }
    if (!isRestore && SqliteUtils::IsSupportBinlog(config_) && config_.GetHaMode() != HAMode::SINGLE) {
        (void)ResetBinlog(isNeedSetAcl);
    }
    return E_OK;
}

int SqliteConnection::ResetBinlog(bool isNeedSetAcl)
{
    LOG_INFO("reset binlog start");
    sqlite3_db_config(dbHandle_, SQLITE_DBCONFIG_ENABLE_BINLOG, nullptr);
    SetBinlog();
    int err = SQLITE_OK;
    if (IsRowForSearch()) {
        err = sqlite3_clean_binlog(dbHandle_, BinlogFileCleanModeE::BINLOG_FILE_CLEAN_DONATED_MODE);
        if (err != SQLITE_OK) {
            LOG_WARN("clean donated data failed:%{public}d", err);
            std::string msg = "slave binlog clean donated failed, errCode:" +
                std::to_string(SQLiteError::ErrNo(err)) + ", errno:" + std::to_string(errno);
            Reportor::ReportSlaveInconsistent(config_, msg);
            return err;
        }
        err = sqlite3_reset_hwm_binlog(dbHandle_, BinlogReadModeE::BINLOG_REPLAY_MODE);
        if (err != SQLITE_OK) {
            LOG_WARN("reset hwm binlog failed:%{public}d", err);
            std::string msg = "slave binlog reset hwm failed, errCode:" +
                std::to_string(SQLiteError::ErrNo(err)) + ", errno:" + std::to_string(errno);
            Reportor::ReportSlaveInconsistent(config_, msg);
            return err;
        }
    } else {
        err = sqlite3_clean_binlog(dbHandle_, BinlogFileCleanModeE::BINLOG_FILE_CLEAN_ALL_MODE);
        if (err != SQLITE_OK) {
            LOG_ERROR("clean all data failed:%{public}d", err);
            sqlite3_db_config(dbHandle_, SQLITE_DBCONFIG_ENABLE_BINLOG, nullptr);
            std::string msg = "slave binlog clean failed, errCode:" +
                std::to_string(SQLiteError::ErrNo(err)) + ", errno:" + std::to_string(errno);
            Reportor::ReportSlaveInconsistent(config_, msg);
        }
    }
    if (isNeedSetAcl) {
        std::string binlogDir = SqliteUtils::GetBinlogFolderPath(config_);
        if (!SqliteUtils::SetDbDirGid(binlogDir, SERVICE_GID, true)) {
            LOG_ERROR("SetBinlog fail, bundleName is %{public}s, store is %{public}s.",
                config_.GetBundleName().c_str(), SqliteUtils::Anonymous(config_.GetName()).c_str());
        }
    }
    LOG_INFO("reset binlog finished, %{public}d", err);
    return err;
}

int SqliteConnection::SqliteBackupStep(bool isRestore, sqlite3_backup *pBackup, std::shared_ptr<SlaveStatus> curStatus)
{
    int sleepTime = BACKUP_PRE_WAIT_TIME;
    if (isRestore) {
        sleepTime = SqliteUtils::IsSlaveRestoring(config_.GetPath()) ? RESTORE_PRE_WAIT_TIME : 0;
    }
    int rc = SQLITE_OK;
    do {
        if (!isRestore && (*curStatus == SlaveStatus::BACKUP_INTERRUPT || *curStatus == SlaveStatus::DB_CLOSING)) {
            rc = E_CANCEL;
            break;
        }
        rc = sqlite3_backup_step(pBackup, BACKUP_PAGES_PRE_STEP);
        LOG_INFO("backup slave process cur/total:%{public}d/%{public}d, rs:%{public}d,isRestore:%{public}d,%{public}d",
            sqlite3_backup_pagecount(pBackup) - sqlite3_backup_remaining(pBackup), sqlite3_backup_pagecount(pBackup),
            rc, isRestore, sleepTime);
        if (sleepTime > 0) {
            sqlite3_sleep(sleepTime);
        }
    } while (sqlite3_backup_pagecount(pBackup) != 0 && (rc == SQLITE_OK || rc == SQLITE_BUSY || rc == SQLITE_LOCKED));
    (void)sqlite3_backup_finish(pBackup);
    return rc;
}

int SqliteConnection::SqliteNativeBackup(bool isRestore, std::shared_ptr<SlaveStatus> curStatus, bool isNeedSetAcl)
{
    sqlite3 *dbFrom = isRestore ? dbHandle_ : slaveConnection_->dbHandle_;
    sqlite3 *dbTo = isRestore ? slaveConnection_->dbHandle_ : dbHandle_;
    sqlite3_backup *pBackup = sqlite3_backup_init(dbFrom, "main", dbTo, "main");
    if (pBackup == nullptr) {
        LOG_WARN("slave backup init failed");
        *curStatus = SlaveStatus::UNDEFINED;
        return E_OK;
    }
    int rc = SqliteBackupStep(isRestore, pBackup, curStatus);
    if (isNeedSetAcl) {
        std::vector<std::string> dbFiles = Connection::GetDbFiles(config_);
        if (!SqliteUtils::SetDbFileGid(config_.GetPath(), dbFiles, SERVICE_GID)) {
            LOG_ERROR("SetDbFile fail when backup, bundleName is %{public}s, store is %{public}s.",
                config_.GetBundleName().c_str(), SqliteUtils::Anonymous(config_.GetName()).c_str());
        }
    }
    if (rc != SQLITE_DONE) {
        LOG_ERROR("backup slave err:%{public}d, isRestore:%{public}d", rc, isRestore);
        if (!isRestore) {
            RdbStoreConfig slaveConfig(slaveConnection_->config_.GetPath());
            if (rc != SQLITE_BUSY && rc != SQLITE_LOCKED) {
                DeleteCorruptSlave(slaveConfig.GetPath(), SQLiteError::ErrNo(rc), "SqliteNativeBackup");
            }
            *curStatus = SlaveStatus::BACKUP_INTERRUPT;
        }
        return rc == E_CANCEL ? E_CANCEL : SQLiteError::ErrNo(rc);
    }
    return SqliteBackupCheckpoint(isRestore, curStatus);
}

int SqliteConnection::SqliteNativeCorruptedBackup(std::shared_ptr<SlaveStatus> curStatus)
{
    LOG_INFO("[CorruptedBackup]native backup start");
    std::string backupPath = SqliteUtils::GetMasterBackupPath(config_.GetPath());
    if (access(backupPath.c_str(), F_OK) == 0) {
        LOG_INFO("[CorruptedBackup]backup exists, skip, %{public}s", SqliteUtils::Anonymous(backupPath).c_str());
        return E_OK;
    }
    RdbStoreConfig slaveCfg = GetSlaveRdbStoreConfig(config_);
    slaveCfg.SetPath(backupPath);
    slaveCfg.SetName(SqliteUtils::GetMasterBackupPath(config_.GetName()));

    auto [err, slaveConn] = CreateSlaveConnection(slaveCfg, SlaveOpenPolicy::FORCE_OPEN);
    if (err != E_OK) {
        return err;
    }

    sqlite3 *dbFrom = dbHandle_;
    sqlite3 *dbTo =  slaveConn->dbHandle_;
    sqlite3_backup *pBackup = sqlite3_backup_init(dbTo, "main", dbFrom, "main");
    if (pBackup == nullptr) {
        LOG_WARN("[CorruptedBackup]slave backup init failed");
        *curStatus = SlaveStatus::UNDEFINED;
        return E_OK;
    }

    int rc = SQLITE_OK;
    do {
        rc = sqlite3_backup_step(pBackup, BACKUP_ALL_STEP);
        LOG_INFO("[CorruptedBackup]backup slave process cur/total:%{public}d/%{public}d, rs:%{public}d,%{public}d",
            sqlite3_backup_pagecount(pBackup) - sqlite3_backup_remaining(pBackup), sqlite3_backup_pagecount(pBackup),
            rc, 0);
    } while (sqlite3_backup_pagecount(pBackup) != 0 && (rc == SQLITE_OK || rc == SQLITE_BUSY || rc == SQLITE_LOCKED));
    (void)sqlite3_backup_finish(pBackup);
    if (rc != SQLITE_DONE) {
        LOG_ERROR("[CorruptedBackup]backup slave err:%{public}d", rc);
        return SQLiteError::ErrNo(rc);
    }
    return E_OK;
}

void SqliteConnection::ReleaseTempSlaveConnection()
{
    if (isReleaseTempSlaveConn_) {
        slaveConnection_ = nullptr;
        isReleaseTempSlaveConn_ = false;
    }
}

ExchangeStrategy SqliteConnection::GenerateExchangeStrategy(std::shared_ptr<SlaveStatus> status, bool isRelpay)
{
    if (dbHandle_ == nullptr || slaveConnection_ == nullptr || slaveConnection_->dbHandle_ == nullptr ||
        config_.GetHaMode() == HAMode::SINGLE || *status == SlaveStatus::BACKING_UP) {
        return ExchangeStrategy::NOT_HANDLE;
    }
    // trigger mode only does restore, not backup
    if (config_.GetHaMode() == HAMode::MANUAL_TRIGGER) {
        return ExchangeCompareInTrigger(false);
    }
    if (*status == SlaveStatus::DB_CLOSING) {
        return ExchangeStrategy::NOT_HANDLE;
    }
    // Allow binlog replay in non-open-database scenarios.
    if (SqliteUtils::IsSupportBinlog(config_) && isRelpay) {
        SqliteConnection::ReplayBinlog(config_.GetPath(), slaveConnection_, config_, false);
    }
    auto sCountRes = slaveConnection_->ExecuteForValue(QUERY_TABLE_COUNT_SQL);
    auto sIdxCountRes = slaveConnection_->ExecuteForValue(QUERY_INDEX_COUNT_SQL);
    auto [mRet, mObj] = ExecuteForValue(QUERY_TABLE_COUNT_SQL);
    auto [mIdxRet, mIdxObj] = ExecuteForValue(QUERY_INDEX_COUNT_SQL);
    // The main database is corrupt; attempt to restore from the slave.
    if (mRet == E_SQLITE_CORRUPT || mIdxRet == E_SQLITE_CORRUPT) {
        LOG_WARN("main abnormal, err:%{public}d", mRet);
        return ExchangeStrategy::RESTORE;
    }
    // The previous backup was interrupted; back up again to recover.
    if (*status == SlaveStatus::BACKUP_INTERRUPT) {
        return ExchangeStrategy::BACKUP;
    }
    int64_t mCount = static_cast<int64_t>(mObj);
    int64_t mIdxCount = static_cast<int64_t>(mIdxObj);
    if (mCount == 0) {
        return ExchangeCompareWithMainEmpty(isRelpay, sCountRes);
    }

    // Decide whether to back up; defer the comparison to the async path.
    if (SqliteUtils::IsSupportBinlog(config_) && !isRelpay) {
        return ExchangeStrategy::PENDING_BACKUP;
    }
    return CompareWithSlave(mCount, mIdxCount, sCountRes, sIdxCountRes);
}

int SqliteConnection::SetKnowledgeSchema(const DistributedRdb::RdbKnowledgeSchema &schema)
{
    DistributedDB::DBStatus status = DistributedDB::DBStatus::OK;
    for (const auto &table : schema.tables) {
        DistributedDB::KnowledgeSourceSchema sourceSchema;
        sourceSchema.tableName = table.tableName;
        for (const auto &item : table.knowledgeFields) {
            sourceSchema.knowledgeColNames.insert(item.columnName);
        }
        sourceSchema.extendColNames = std::set<std::string>(table.referenceFields.begin(), table.referenceFields.end());

        std::set<std::string> fieldsNeedExist = { table.commonAttribute.timeAttribute.baseTimeField };
        fieldsNeedExist.insert(table.commonAttribute.timeAttribute.sourceFields.begin(),
            table.commonAttribute.timeAttribute.sourceFields.end());
        fieldsNeedExist.insert(table.commonAttribute.timeAttribute.extendFields.begin(),
            table.commonAttribute.timeAttribute.extendFields.end());

        fieldsNeedExist.insert(table.customKeyword.sourceFields.begin(), table.customKeyword.sourceFields.end());
        fieldsNeedExist.insert(table.customKeyword.extendFields.begin(), table.customKeyword.extendFields.end());
        fieldsNeedExist.erase("");

        sourceSchema.columnsToVerify = {
            { "processSequence", { table.processSequence.columnName } },
            { "fieldsNeedExist", fieldsNeedExist },
        };

        status = SetKnowledgeSourceSchema(dbHandle_, sourceSchema);
        if (status != DistributedDB::DBStatus::OK) {
            return SqliteUtils::ConvertDBStatusNative(status);
        }
    }
    return E_OK;
}

int SqliteConnection::CleanDirtyLog(const std::string &table, uint64_t cursor)
{
    if (table.empty()) {
        LOG_ERROR("table is empty");
        return E_INVALID_ARGS;
    }
    auto status = CleanDeletedData(dbHandle_, table, cursor);
    return status == DistributedDB::DBStatus::OK ? E_OK : E_ERROR;
}

int SqliteConnection::ArchiveSyncedData(const std::string &table, uint64_t cursor)
{
    if (table.empty()) {
        LOG_ERROR("table is empty");
        return E_INVALID_ARGS;
    }
    auto status = ::ArchiveSyncedData(dbHandle_, table, cursor);
    LOG_INFO("status:%{public}d, table:%{public}s, cursor:%{public}" PRIu64 "", status,
        SqliteUtils::Anonymous(table).c_str(), cursor);
    return SqliteUtils::ConvertDBStatusNative(status);
}

int SqliteConnection::DeleteSyncedData(const std::string &table,
    const std::vector<std::vector<PRIKey>> &keys)
{
    if (table.empty()) {
        LOG_ERROR("table is empty");
        return E_INVALID_ARGS;
    }
    // convert PRIKey to DistributedDB::Type for the distributed db interface
    std::vector<std::vector<DistributedDB::Type>> dbKeys;
    dbKeys.reserve(keys.size());
    for (const auto &keyRow : keys) {
        std::vector<DistributedDB::Type> dbKeyRow;
        dbKeyRow.reserve(keyRow.size());
        for (const auto &pk : keyRow) {
            if (std::holds_alternative<std::monostate>(pk)) {
                dbKeyRow.emplace_back(DistributedDB::Nil());
            } else if (std::holds_alternative<int64_t>(pk)) {
                dbKeyRow.emplace_back(std::get<int64_t>(pk));
            } else if (std::holds_alternative<double>(pk)) {
                dbKeyRow.emplace_back(std::get<double>(pk));
            } else if (std::holds_alternative<std::string>(pk)) {
                dbKeyRow.emplace_back(std::get<std::string>(pk));
            }
        }
        dbKeys.push_back(std::move(dbKeyRow));
    }
    auto status = ::DeleteSyncedData(dbHandle_, table, dbKeys);
    LOG_INFO("status:%{public}d, table:%{public}s, keys size:%{public}zu", status,
        SqliteUtils::Anonymous(table).c_str(), keys.size());
    return SqliteUtils::ConvertDBStatusNative(status);
}

int SqliteConnection::SetMatrixFileInfo(const DistributedRdb::MatrixFileInfo &fileInfo)
{
    DistributedDB::MatrixFileInfo info = {
        .matrixFilePath = fileInfo.matrixFilePath,
        .matrixTables = fileInfo.matrixTables,
        .fullSyncOffset = fileInfo.fullSyncOffset
    };
    auto status = SetTrackerMatrixInfo(dbHandle_, info);
    return SqliteUtils::ConvertDBStatusNative(status);
}

int SqliteConnection::UpdateTrackerMatrix(const DistributedRdb::RdbChangedData &changedData, bool isFull)
{
    std::vector<std::string> changedTables;
    for (const auto& pair : changedData.tableData) {
        if (pair.second.isTrackedDataChange) {
            changedTables.emplace_back(pair.first);
        }
    }
    DistributedDB::MatrixFileUpdateConfig fileConfig = {.isFullSync = isFull};
    auto status = UpdateMatrixFile(dbHandle_, changedTables, fileConfig);
    return SqliteUtils::ConvertDBStatusNative(status);
}

int32_t SqliteConnection::Repair(const RdbStoreConfig &config)
{
    if (config.GetReplicaPath().empty()) {
        return InnerRepair(config);
    }
    std::string defaultSlavePath = SqliteUtils::GetSlavePath(config.GetPath());
    std::string customSlavePath = SqliteUtils::GetSlavePath(config);
    if (defaultSlavePath != customSlavePath &&
        access(defaultSlavePath.c_str(), F_OK) == 0 && access(customSlavePath.c_str(), F_OK) != 0) {
        RdbStoreConfig defaultConfig = config;
        defaultConfig.SetReplicaPath("");
        int32_t errCode = InnerRepair(defaultConfig);
        if (errCode == E_OK) {
            return errCode;
        }
        LOG_WARN("repair by default replica failed:%{public}d, default replica:%{public}s, "
                 "replicaPath:%{public}s, continue by replicaPath, may end in rebuild",
            errCode, SqliteUtils::Anonymous(defaultSlavePath).c_str(),
            SqliteUtils::Anonymous(config.GetReplicaPath()).c_str());
    }
    return InnerRepair(config);
}

int32_t SqliteConnection::InnerRepair(const RdbStoreConfig &config)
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
    ret = connection->VerifySlaveIntegrity();
    if (ret != E_OK) {
        return ret;
    }
    (void)SqliteConnection::Delete(config.GetPath());
    ret = connection->InnerOpen(config);
    if (ret != E_OK) {
        LOG_ERROR("reopen db failed, err:%{public}d", ret);
        return ret;
    }
    connection->TryCheckPoint(true);
    std::shared_ptr<SlaveStatus> curStatus = std::make_shared<SlaveStatus>(SlaveStatus::UNDEFINED);
    ret = connection->ExchangeSlaverToMaster(true, false, curStatus);
    if (ret != E_OK) {
        auto slavePath = SqliteUtils::GetSlavePath(config);
        LOG_ERROR("repair failed, [%{public}s]->[%{public}s], err:%{public}d",
            SqliteUtils::Anonymous(slavePath).c_str(), SqliteUtils::Anonymous(config.GetName()).c_str(), ret);
    } else {
        LOG_INFO("repair main success:%{public}s", SqliteUtils::Anonymous(config.GetPath()).c_str());
    }
    return ret;
}

int SqliteConnection::ExchangeVerify(bool isRestore, const bool isForceRestore)
{
    if (isRestore) {
        SqliteConnection::ReplayBinlog(config_);
        int err = VerifySlaveIntegrity(isForceRestore);
        if (err != E_OK) {
            return err;
        }
        if (IsDbVersionBelowSlave()) {
            return E_OK;
        }
        if (isForceRestore) {
            return E_OK;
        }
        if (SqliteUtils::IsSlaveInvalid(config_.GetPath())) {
            LOG_ERROR("incomplete slave, %{public}s", SqliteUtils::Anonymous(config_.GetName()).c_str());
            return E_SQLITE_CORRUPT;
        }
        return E_OK;
    }
    if (slaveConnection_ == nullptr) {
        return E_ALREADY_CLOSED;
    }
    if (access(config_.GetPath().c_str(), F_OK) != 0) {
        LOG_WARN(
            "main no exist, isR:%{public}d, %{public}s", isRestore, SqliteUtils::Anonymous(config_.GetName()).c_str());
        return E_DB_NOT_EXIST;
    }
    auto [cRet, cObj] = ExecuteForValue(INTEGRITIES[1]); // 1 is quick_check
    if (cRet == E_OK && (static_cast<std::string>(cObj) != "ok")) {
        LOG_ERROR("main corrupt, cancel, %{public}s, ret:%{public}s, qRet:%{public}d",
            SqliteUtils::Anonymous(config_.GetName()).c_str(), static_cast<std::string>(cObj).c_str(), cRet);
        return E_SQLITE_CORRUPT;
    }
    SqliteUtils::SetSlaveInterrupted(config_.GetPath());
    return E_OK;
}

// Whether the replica is optional for the current store config: only
// MANUAL_TRIGGER + Searchable stores decouple binlog enablement from the
// replica; other HA modes or non-searchable stores keep the legacy behavior
// of aborting the replica path.
static bool IsReplicaOptional(const RdbStoreConfig &config)
{
    return config.GetHaMode() == HAMode::MANUAL_TRIGGER && config.IsSearchable() &&
        SqliteUtils::IsSupportBinlog(config);
}

bool SqliteConnection::MigrateBinlogFolder(const RdbStoreConfig &config)
{
    if (!SqliteUtils::NeedMigrateBinlog(config)) {
        return true;
    }
    std::string src = SqliteUtils::GetBinlogFolderPath(config.GetPath());
    std::string dst = SqliteUtils::GetBinlogFolderPath(config);
    if (access(dst.c_str(), F_OK) == 0) {
        size_t num = SqliteUtils::DeleteFolder(dst);
        LOG_WARN("migrate binlog, dst residue removed:%{public}zu", num);
    }
    if (rename(src.c_str(), dst.c_str()) == 0) {
        LOG_INFO("migrate binlog by rename, [%{public}s]->[%{public}s]", SqliteUtils::Anonymous(src).c_str(),
            SqliteUtils::Anonymous(dst).c_str());
        return true;
    }
    // The scene is kept on failure: the default-path binlog stays where it is, so the retry
    // condition survives and the failure remains diagnosable on disk.
    LOG_ERROR("migrate binlog rename failed, errno:%{public}d, [%{public}s]->[%{public}s]", errno,
        SqliteUtils::Anonymous(src).c_str(), SqliteUtils::Anonymous(dst).c_str());
    return false;
}

bool SqliteConnection::MigrateReplicaFiles(const RdbStoreConfig &config)
{
    if (!SqliteUtils::NeedMigrateReplica(config)) {
        return true;
    }
    std::string srcPath = SqliteUtils::GetSlavePath(config.GetPath());
    std::string dstPath = SqliteUtils::GetSlavePath(config);
    CheckpointReplicaBeforeMigration(config, srcPath);
    // Sidecars first and the db main file last: the db file is the idempotency key of the
    // retry decision, so any interruption or failure before its rename keeps the whole unit
    // re-drivable on the next open (an already-migrated sidecar is simply skipped then).
    for (const auto &suffix : FILE_SUFFIXES) {
        if (suffix.suffix_[0] == '\0') {
            continue;
        }
        std::string srcFile = srcPath + suffix.suffix_;
        std::string dstFile = dstPath + suffix.suffix_;
        if (access(srcFile.c_str(), F_OK) != 0) {
            continue;
        }
        if (!SqliteUtils::RenameFile(srcFile, dstFile)) {
            LOG_WARN("migrate replica sidecar failed, [%{public}s]->[%{public}s]",
                SqliteUtils::Anonymous(srcFile).c_str(), SqliteUtils::Anonymous(dstFile).c_str());
        }
    }
    if (!SqliteUtils::RenameFile(srcPath, dstPath)) {
        LOG_ERROR("migrate replica main file failed, [%{public}s]->[%{public}s]",
            SqliteUtils::Anonymous(srcPath).c_str(), SqliteUtils::Anonymous(dstPath).c_str());
        return false;
    }
    LOG_INFO("migrate replica main file, [%{public}s]->[%{public}s]", SqliteUtils::Anonymous(srcPath).c_str(),
        SqliteUtils::Anonymous(dstPath).c_str());
    return true;
}

void SqliteConnection::CheckpointReplicaBeforeMigration(const RdbStoreConfig &config, const std::string &replicaPath)
{
    const char *option = SqliteUtils::IsSupportBinlog(config) ? "compressvfs" : nullptr;
    sqlite3 *db = nullptr;
    int err = sqlite3_open_v2(replicaPath.c_str(), &db, SQLITE_OPEN_READWRITE | SQLITE_OPEN_FULLMUTEX, option);
    if (err != SQLITE_OK) {
        LOG_ERROR("migrate replica, checkpoint pre-open failed err:%{public}d, errno:%{public}d, [%{public}s]", err,
            errno, SqliteUtils::Anonymous(replicaPath).c_str());
        sqlite3_close_v2(db);
        return;
    }
    (void)sqlite3_busy_timeout(db, CHECKPOINT_TIME);
    err = sqlite3_wal_checkpoint_v2(db, nullptr, SQLITE_CHECKPOINT_TRUNCATE, nullptr, nullptr);
    if (err != SQLITE_OK) {
        LOG_WARN("migrate replica, checkpoint failed err:%{public}d, [%{public}s]", err,
            SqliteUtils::Anonymous(replicaPath).c_str());
    }
    sqlite3_close_v2(db);
}

// A rename keeps the file ACLs, but the default-ACL grant of the source dir stays behind; the
// replica dir needs the same access + default grant as SetFileGid applies in the normal open
// path, so the fresh sidecars created right after by the slave connection inherit the service
// gid and the service can traverse to the migrated binlog. Probed per the existing pattern:
// stores that never enabled distributed are not granted. Failure is non-fatal: the next
// SetDistributedTables re-grants via SetFileGid.
void SqliteConnection::GrantReplicaDirAcl(const RdbStoreConfig &config, const std::string &customReplica)
{
    if (!SqliteUtils::HasAccessAcl(config.GetPath(), SERVICE_GID) &&
        !SqliteUtils::HasAccessAcl(customReplica, SERVICE_GID)) {
        return;
    }
    std::string replicaDir = StringUtils::ExtractFilePath(customReplica);
    if (!SqliteUtils::SetDbDirGid(replicaDir, SERVICE_GID, true)) {
        LOG_WARN("migrate replica, grant replica dir acl failed, [%{public}s]",
            SqliteUtils::Anonymous(replicaDir).c_str());
    }
}

void SqliteConnection::MigrateDefaultReplica(const RdbStoreConfig &config)
{
    if (!SqliteUtils::NeedMigrateDefaultReplica(config)) {
        return;
    }
    if (!MigrateBinlogFolder(config)) {
        return;
    }
    if (!MigrateReplicaFiles(config)) {
        return;
    }
    GrantReplicaDirAcl(config, SqliteUtils::GetSlavePath(config));
}

std::pair<int32_t, std::shared_ptr<SqliteConnection>> SqliteConnection::InnerCreate(
    const RdbStoreConfig &config, bool isWrite, bool isReusableReplica)
{
    std::pair<int32_t, std::shared_ptr<SqliteConnection>> result = { E_ERROR, nullptr };
    auto &[errCode, conn] = result;
    std::shared_ptr<SqliteConnection> connection = std::make_shared<SqliteConnection>(config, isWrite);
    if (connection == nullptr) {
        LOG_ERROR("connection is nullptr.");
        return result;
    }

    errCode = connection->InnerOpen(config);
    if (errCode != E_OK) {
        return result;
    }
    conn = connection;
    if (isWrite && config.GetHaMode() != HAMode::SINGLE) {
        MigrateDefaultReplica(config);
        RdbStoreConfig slaveCfg = connection->GetSlaveRdbStoreConfig(config);
        auto [err, slaveConn] = connection->CreateSlaveConnection(slaveCfg, SlaveOpenPolicy::OPEN_IF_DB_VALID);
        if (err != E_OK) {
            if (!IsReplicaOptional(config)) {
                return result;
            }
        } else {
            conn->slaveConnection_ = slaveConn;
        }
        conn->SetBinlog();
        if (!SqliteUtils::IsSupportBinlog(config)) {
            auto binlogFolder = SqliteUtils::GetBinlogFolderPath(config);
            if (access(binlogFolder.c_str(), F_OK) == 0) {
                SqliteUtils::SetSlaveInvalid(config.GetPath(), SqliteUtils::SlaveInvalidReason::STALE_BINLOG);
                size_t num = SqliteUtils::DeleteFolder(binlogFolder);
                Delete(slaveCfg.GetPath());
                LOG_INFO("binlog files found, %{public}zu deleted", num);
            }
        }
    }
    return result;
}

int SqliteConnection::VerifySlaveIntegrity(const bool isForceRestore)
{
    int ret = VerifyOrCreateTempSlaveConnection(isForceRestore);
    if (ret != E_OK) {
        return ret;
    }

    RdbStoreConfig slaveCfg = GetSlaveRdbStoreConfig(config_);
    std::map<std::string, DebugInfo> bugInfo = Connection::Collect(slaveCfg);
    LOG_INFO(
        "%{public}s", SqliteUtils::FormatDebugInfoBrief(bugInfo, SqliteUtils::Anonymous(slaveCfg.GetName())).c_str());

    if (SqliteUtils::IsSlaveInterrupted(config_.GetPath())) {
        return E_SQLITE_CORRUPT;
    }
    Suspender suspender(Suspender::SQL_LOG);
    auto [err, obj] = slaveConnection_->ExecuteForValue(QUERY_TABLE_COUNT_SQL);
    auto val = std::get_if<int64_t>(&obj.value);
    if (err == E_SQLITE_CORRUPT || (val != nullptr && static_cast<int64_t>(*val) == 0L)) {
        LOG_ERROR("slave %{public}d", err);
        return E_SQLITE_CORRUPT;
    }

    int64_t mCount = 0L;
    if (dbHandle_ != nullptr) {
        std::tie(err, obj) = ExecuteForValue(QUERY_TABLE_COUNT_SQL);
        val = std::get_if<int64_t>(&obj.value);
        mCount = (val != nullptr) ? *val : 0L;
    }
    ssize_t slaveSize = 0;
    if (SqliteUtils::IsSupportBinlog(config_)) {
        slaveSize = SqliteUtils::GetDecompressedSize(slaveCfg.GetPath());
    }
    if (slaveSize == 0 && bugInfo.find(FILE_SUFFIXES[DB_INDEX].debug_) != bugInfo.end()) {
        slaveSize = bugInfo[FILE_SUFFIXES[DB_INDEX].debug_].size_;
    }
    if (slaveSize > SLAVE_INTEGRITY_CHECK_LIMIT && mCount == 0L) {
        return SqliteUtils::IsSlaveInvalid(config_.GetPath()) ? E_SQLITE_CORRUPT : E_OK;
    }

    std::tie(err, obj) = slaveConnection_->ExecuteForValue(INTEGRITIES[2]); // 2 is integrity_check
    if (err == E_OK && (static_cast<std::string>(obj) != "ok")) {
        std::string integrityRet = static_cast<std::string>(obj);
        LOG_ERROR("slave corrupt, ret:%{public}s, cRet:%{public}d, %{public}d", integrityRet.c_str(), err, errno);
        auto event = Reportor::Create(slaveCfg, E_DFX_SLAVE_CORRUPT, "Slave Check, integrityCheck:" + integrityRet +
            ", errCode:" + std::to_string(err) + ", errno:" + std::to_string(errno), false, true);
        event.subCaseDesc = RdbSubCase::BOTH_FAIL;
        Reportor::ReportSlaveCorruptWithMasterCheck(event, config_, "master and slave both corrupt");
        SqliteUtils::SetSlaveInvalid(config_.GetPath(), SqliteUtils::SlaveInvalidReason::VERIFY_FAILED);
        return E_SQLITE_CORRUPT;
    }
    return E_OK;
}

int SqliteConnection::VerifyOrCreateTempSlaveConnection(const bool isForceRestore)
{
    if (isForceRestore && slaveConnection_ == nullptr) {
        auto [err, slaveConn] = CreateSlaveConnection(GetSlaveRdbStoreConfig(config_),
            SlaveOpenPolicy::FORCE_OPEN);
        if (err != E_OK) {
            LOG_ERROR("slave %{public}d when verify integrity", err);
            return err;
        }
        if (slaveConnection_ == nullptr) {
            slaveConnection_ = slaveConn;
            isReleaseTempSlaveConn_ = true;
        }
    } else if (slaveConnection_ == nullptr) {
        return E_ALREADY_CLOSED;
    }
    return E_OK;
}

bool SqliteConnection::IsDbVersionBelowSlave()
{
    if (slaveConnection_ == nullptr) {
        return false;
    }
    Suspender suspender(Suspender::SQL_LOG);
    auto [cRet, cObj] = ExecuteForValue("SELECT COUNT(*) FROM sqlite_master WHERE type='table';");
    auto cVal = std::get_if<int64_t>(&cObj.value);
    if (cRet == E_SQLITE_CORRUPT || (cVal != nullptr && (static_cast<int64_t>(*cVal) == 0L))) {
        LOG_INFO("main empty, %{public}d, %{public}s", cRet, SqliteUtils::Anonymous(config_.GetName()).c_str());
        return true;
    }

    std::tie(cRet, cObj) = ExecuteForValue(GlobalExpr::PRAGMA_VERSION);
    cVal = std::get_if<int64_t>(&cObj.value);
    if (cVal == nullptr || static_cast<int64_t>(*cVal) == 0L) {
        std::tie(cRet, cObj) = slaveConnection_->ExecuteForValue(GlobalExpr::PRAGMA_VERSION);
        cVal = std::get_if<int64_t>(&cObj.value);
        if (cVal != nullptr && static_cast<int64_t>(*cVal) > 0L) {
            LOG_INFO("version, %{public}" PRId64, static_cast<int64_t>(*cVal));
            return true;
        }
    }
    return false;
}

void SqliteConnection::BinlogOnErrFunc(void *pCtx, int errNo, char *errMsg, const char *dbPath)
{
    if (dbPath == nullptr) {
        LOG_WARN("path is null");
        return;
    }
    std::string dbPathStr(dbPath);
    std::string errMsgStr = (errMsg == nullptr) ? "" : errMsg;
    LOG_WARN("binlog failed, mark invalid errNo:%{public}d, errMsg:%{public}s, path:%{public}s", errNo,
        errMsgStr.c_str(), SqliteUtils::Anonymous(dbPathStr).c_str());
    RdbStoreConfig cfg(dbPathStr);
    std::string appendix = "dbName:" + SqliteUtils::Anonymous(cfg.GetName()) + " " + errMsgStr;
    auto pool = TaskExecutor::GetInstance().GetExecutor();
    if (!SqliteUtils::IsBinlogRetryableLockError(errNo)) {
        SqliteUtils::SetSlaveInvalid(dbPathStr, SqliteUtils::MapBinlogErrToSlaveReason(errNo));
    }
    if (pool != nullptr) {
        pool->Execute([cfg, appendix]() {
            Reportor::ReportSlaveInconsistent(cfg, appendix, false);
        });
    }
}

int SqliteConnection::BinlogOpenHandle(const std::string &dbPath, sqlite3 *&dbHandle, bool isMemoryRdb)
{
    uint32_t openFileFlags = (SQLITE_OPEN_READWRITE | SQLITE_OPEN_FULLMUTEX);
    if (isMemoryRdb) {
        openFileFlags |= SQLITE_OPEN_URI;
    }
    sqlite3 *db = nullptr;
    int err = sqlite3_open_v2(dbPath.c_str(), &db, static_cast<int>(openFileFlags), nullptr);
    if (err != SQLITE_OK) {
        LOG_ERROR("open binlog handle error. rc=%{public}d, errno=%{public}d, p=%{public}s", err, errno,
            SqliteUtils::Anonymous(dbPath).c_str());
        sqlite3_close_v2(db);
        return E_INVALID_FILE_PATH;
    }
    dbHandle = db;
    return E_OK;
}

void SqliteConnection::BinlogCloseHandle(sqlite3 *dbHandle)
{
    if (dbHandle != nullptr) {
        int errCode = sqlite3_close_v2(dbHandle);
        if (errCode != SQLITE_OK) {
            LOG_ERROR("could not close binlog handle err = %{public}d, errno = %{public}d", errCode, errno);
        }
    }
}

int SqliteConnection::CheckPathExist(const std::string &dbPath)
{
    bool isDbFileExist = access(dbPath.c_str(), F_OK) == 0;
    if (!isDbFileExist) {
        LOG_ERROR("db %{public}s not exist errno is %{public}d", SqliteUtils::Anonymous(dbPath).c_str(), errno);
        return E_DB_NOT_EXIST;
    }
    return E_OK;
}

void SqliteConnection::BinlogSetConfig(sqlite3 *dbHandle, Sqlite3BinlogMode binlogMode,
    const std::string &binlogDirPath, uint32_t maxFileSize)
{
    Sqlite3BinlogConfig binLogConfig = {
        .mode = binlogMode,
        .fullCallbackThreshold = BINLOG_FILE_NUMS_LIMIT,
        .maxFileSize = maxFileSize,
        .xErrorCallback = &BinlogOnErrFunc,
        .xLogFullCallback = nullptr,
        .callbackCtx = nullptr,
        .binlogDirPath = binlogDirPath.empty() ? nullptr : binlogDirPath.c_str(),
    };

    int err = sqlite3_db_config(dbHandle, SQLITE_DBCONFIG_ENABLE_BINLOG, &binLogConfig);
    if (err != SQLITE_OK) {
        LOG_ERROR("set binlog config error. err=%{public}d, errno=%{public}d", err, errno);
    }
}

int SqliteConnection::RegisterReplayCallback(const RdbStoreConfig &config, const ReplayCallBack &replayCallback)
{
    struct stat fileStat;
    if (stat(config.GetPath().c_str(), &fileStat) != 0) {
        LOG_WARN("register repleay path invalid, %{public}s", SqliteUtils::Anonymous(config.GetPath()).c_str());
        return E_ERROR;
    }
    uint64_t inode = fileStat.st_ino;
    replayCallback_.Compute(inode, [&replayCallback](auto &ino, auto &callback) {
        if (replayCallback == nullptr) {
            return false;
        }
        callback = replayCallback;
        return true;
    });
    return E_OK;
}

Connection::ReplayCallBack SqliteConnection::GetReplayCallback(const std::string &dbPath)
{
    struct stat fileStat;
    if (stat(dbPath.c_str(), &fileStat) != 0) {
        LOG_WARN("get repleay path invalid, %{public}s", SqliteUtils::Anonymous(dbPath).c_str());
        return nullptr;
    }
    uint64_t inode = fileStat.st_ino;
    auto [found, callback] = replayCallback_.Find(inode);
    if (!found) {
        LOG_WARN("no replay callback for %{public}s", SqliteUtils::Anonymous(dbPath).c_str());
        return nullptr;
    }
    if (callback == nullptr) {
        LOG_WARN("replay callback expired for %{public}s", SqliteUtils::Anonymous(dbPath).c_str());
    }
    return callback;
}

void SqliteConnection::CleanDonatedBinlogWithoutReplica(const std::string &dbPath)
{
    if (dbPath.empty()) {
        LOG_WARN("dbPath is empty, skip donated clean.");
        return;
    }
    sqlite3 *dbHandle = nullptr;
    if (BinlogOpenHandle(dbPath, dbHandle, false) != E_OK) {
        LOG_WARN("open handle[%{public}s] failed, skip donated clean.", SqliteUtils::Anonymous(dbPath).c_str());
        return;
    }
    // Empty dir path keeps the default binlog location (main db sibling).
    BinlogSetConfig(dbHandle, Sqlite3BinlogMode::ROW_FOR_SEARCH, "", RdbStoreConfig::BINLOG_FILE_SIZE_DEFAULT);
    int err = sqlite3_clean_binlog(dbHandle, BinlogFileCleanModeE::BINLOG_FILE_CLEAN_DONATED_MODE);
    if (err != SQLITE_OK) {
        LOG_WARN("clean donated binlog[%{public}s] failed. err=%{public}d", SqliteUtils::Anonymous(dbPath).c_str(),
            err);
    } else {
        LOG_INFO("cleaned donated binlog[%{public}s] without replica.", SqliteUtils::Anonymous(dbPath).c_str());
    }
    BinlogCloseHandle(dbHandle);
}

void SqliteConnection::BinlogOnFullFunc(void *pCtx, unsigned short currentCount, const char *dbPath)
{
    if (dbPath == nullptr) {
        LOG_WARN("path is null");
        return;
    }
    if (SqliteUtils::IsSlaveInterrupted(dbPath)) {
        LOG_WARN("replica incomplete, skip binlog replay. count:%{public}" PRIu16, currentCount);
        return;
    }
    auto replayCallback = GetReplayCallback(dbPath);
    if (replayCallback != nullptr) {
        replayCallback();
    }
}

void SqliteConnection::Interrupt()
{
    sqlite3_interrupt(dbHandle_);
    if (slaveConnection_ != nullptr) {
        sqlite3_interrupt(slaveConnection_->dbHandle_);
    }
}

int SqliteConnection::SetBinlog()
{
    if (!SqliteUtils::IsSupportBinlog(config_)) {
        return E_OK;
    }
    const std::string &replicaPath = config_.GetReplicaPath();
    Sqlite3BinlogConfig binLogConfig = {
        .mode = GetBinlogMode(config_),
        .fullCallbackThreshold = BINLOG_FILE_NUMS_LIMIT,
        .maxFileSize = config_.GetBinlogFileSize(),
        .xErrorCallback = &BinlogOnErrFunc,
        .xLogFullCallback = &BinlogOnFullFunc,
        .callbackCtx = nullptr,
        .binlogDirPath = replicaPath.empty() ? nullptr : replicaPath.c_str(),
    };

    LOG_INFO("binlog: open %{public}s", SqliteUtils::Anonymous(config_.GetPath()).c_str());
    int err = sqlite3_db_config(dbHandle_, SQLITE_DBCONFIG_ENABLE_BINLOG, &binLogConfig);
    if (err != SQLITE_OK) {
        LOG_ERROR("set binlog error. err=%{public}d, errno=%{public}d", err, errno);
        return err;
    }
    return E_OK;
}

int SqliteConnection::ReplayBinlogSqlite(sqlite3 *dbFrom, sqlite3 *slaveDb, const RdbStoreConfig &config)
{
    auto startTime = std::chrono::steady_clock::now();
    auto errCode = SQLiteError::ErrNo(sqlite3_replay_binlog(dbFrom, slaveDb));
    auto endTime = std::chrono::steady_clock::now();
    int64_t replayTime = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime).count();
    if (replayTime >= BINLOG_REPLAY_REPORT_TIME) {
        Reportor::ReportFault(
            RdbFaultDbFileEvent(RdbFaultType::FT_SQLITE, E_DFX_REPLAY_TIMEOUT_FAIL, config, "binlog replay timeout"));
        LOG_WARN("binlog replay timeout, time=%{public}" PRId64 "ms, %{public}s", replayTime,
            SqliteUtils::Anonymous(config.GetPath()).c_str());
    }
    return errCode;
}

void SqliteConnection::ReplayBinlog(
    const std::string &dbPath, std::shared_ptr<SqliteConnection> slaveConn, const RdbStoreConfig &masterConfig,
    bool isNeedClean)
{
    auto errCode = SqliteConnection::CheckPathExist(dbPath);
    if (errCode != E_OK) {
        LOG_WARN("main db does not exist, %{public}d", errCode);
        return;
    }
    if (slaveConn == nullptr || slaveConn->dbHandle_ == nullptr) {
        LOG_WARN("backup db does not exist, %{public}d", slaveConn == nullptr);
        return;
    }
    if (slaveConn->config_.GetHaMode() == HAMode::MANUAL_TRIGGER) {
        size_t binlogFileCount = SqliteUtils::GetFileCount(SqliteUtils::GetBinlogFolderPath(masterConfig));
        if (binlogFileCount > BINLOG_FILE_REPLAY_LIMIT) {
            LOG_WARN("binlog file count over limit: %{public}s", SqliteUtils::Anonymous(dbPath).c_str());
            Reportor::ReportSlaveInconsistent(masterConfig, "slave binlog replay over limit, fileCount:" +
                std::to_string(binlogFileCount));
            SqliteUtils::SetSlaveInvalid(dbPath, SqliteUtils::SlaveInvalidReason::BINLOG_REPLAY_FAILED);
            return;
        }
    }
    sqlite3 *dbFrom = nullptr;
    errCode = SqliteConnection::BinlogOpenHandle(dbPath, dbFrom, false);
    if (errCode != E_OK) {
        return;
    }
    SqliteConnection::BinlogSetConfig(dbFrom, GetBinlogMode(slaveConn->config_), slaveConn->config_.GetReplicaPath(),
        slaveConn->config_.GetBinlogFileSize());
    errCode = SqliteConnection::ReplayBinlogSqlite(dbFrom, slaveConn->dbHandle_, slaveConn->config_);
    if (errCode != E_OK) {
        LOG_WARN("async replay err:%{public}d", errCode);
    } else if (isNeedClean) {
        errCode = SQLiteError::ErrNo(sqlite3_clean_binlog(dbFrom, BinlogFileCleanModeE::BINLOG_FILE_CLEAN_READ_MODE));
        LOG_INFO("clean finished, %{public}d, %{public}s", errCode, SqliteUtils::Anonymous(dbPath).c_str());
    }
    SqliteConnection::BinlogCloseHandle(dbFrom);
    return;
}

void SqliteConnection::ReplayBinlog(const RdbStoreConfig &config, bool chkBinlogCount)
{
    if (!SqliteUtils::IsSupportBinlog(config)) {
        return;
    }
    if (slaveConnection_ == nullptr) {
        if (chkBinlogCount) {
            CleanDonatedBinlogWithoutReplica(config.GetPath());
        }
        return;
    }
    if (SqliteConnection::CheckPathExist(config.GetPath()) != E_OK) {
        LOG_WARN("main db does not exist");
        return;
    }
    if (SqliteUtils::GetFileCount(SqliteUtils::GetBinlogFolderPath(config)) >= BINLOG_FILE_NOTIFY_LIMIT) {
        LOG_WARN("binlog files accumulated, notify all tables change for %{public}s",
            SqliteUtils::Anonymous(config.GetPath()).c_str());
        sqlite3_notify_data_change_binlog(dbHandle_, nullptr);
    }
    if (chkBinlogCount && slaveConnection_->config_.GetHaMode() == HAMode::MANUAL_TRIGGER) {
        size_t binlogFileCount = SqliteUtils::GetFileCount(SqliteUtils::GetBinlogFolderPath(config));
        if (binlogFileCount > BINLOG_FILE_REPLAY_LIMIT) {
            LOG_WARN("binlog file count over limit: %{public}s", SqliteUtils::Anonymous(config.GetPath()).c_str());
            Reportor::ReportSlaveInconsistent(config, "slave binlog over limit, fileCount:" +
                std::to_string(binlogFileCount));
            SqliteUtils::SetSlaveInvalid(config.GetPath(), SqliteUtils::SlaveInvalidReason::BINLOG_REPLAY_FAILED);
            return;
        }
    }
    int err = SqliteConnection::ReplayBinlogSqlite(dbHandle_, slaveConnection_->dbHandle_, config);
    // retry only for the binlog full callback path (chkBinlogCount == true), other callers do not retry.
    if (chkBinlogCount && (err == E_SQLITE_BUSY || err == E_SQLITE_LOCKED)) {
        LOG_WARN("binlog replay busy, wait and retry once. err:%{public}d, %{public}s", err,
            SqliteUtils::Anonymous(config.GetPath()).c_str());
        std::this_thread::sleep_for(std::chrono::milliseconds(BINLOG_REPLAY_RETRY_WAIT));
        if (!SqliteUtils::IsSlaveInterrupted(config.GetPath()) && slaveConnection_ != nullptr &&
            slaveConnection_->dbHandle_ != nullptr) {
            // replay failure may have closed the binlog handle, re-enable binlog before retrying.
            (void)sqlite3_db_config(dbHandle_, SQLITE_DBCONFIG_ENABLE_BINLOG, nullptr);
            if (SetBinlog() == E_OK) {
                err = SqliteConnection::ReplayBinlogSqlite(dbHandle_, slaveConnection_->dbHandle_, config);
            }
        }
    }
    if (err != E_OK) {
        LOG_WARN("replay err:%{public}d", err);
    } else {
        err = SQLiteError::ErrNo(sqlite3_clean_binlog(dbHandle_, BinlogFileCleanModeE::BINLOG_FILE_CLEAN_READ_MODE));
        LOG_INFO("clean finished, %{public}d, %{public}s", err, SqliteUtils::Anonymous(config.GetPath()).c_str());
    }
    return;
}

void SqliteConnection::SetIsSupportBinlog(bool isSupport)
{
    isSupportBinlog_ = isSupport;
}

int SqliteConnection::SqliteBackupCheckpoint(bool isRestore, std::shared_ptr<SlaveStatus> curStatus)
{
    int rc = isRestore ? TryCheckPoint(true) : slaveConnection_->TryCheckPoint(true);
    if (!isRestore && rc == E_SQLITE_CORRUPT) {
        RdbStoreConfig slaveConfig(slaveConnection_->config_.GetPath());
        DeleteCorruptSlave(slaveConfig.GetPath(), rc, "SqliteBackupCheckpoint");
        *curStatus = SlaveStatus::BACKUP_INTERRUPT;
        LOG_ERROR("CheckPoint failed, remove slave, err:%{public}d, isRestore:%{public}d", rc, isRestore);
        return rc;
    }
    if (rc != E_OK && config_.GetHaMode() == HAMode::MANUAL_TRIGGER) {
        if (!isRestore) {
            *curStatus = SlaveStatus::BACKUP_INTERRUPT;
        }
        LOG_WARN("CheckPoint failed err:%{public}d, isRestore:%{public}d", rc, isRestore);
        return E_OK;
    }
    *curStatus = SlaveStatus::BACKUP_FINISHED;
    SqliteUtils::SetSlaveValid(config_.GetPath());
    LOG_INFO("backup slave success, isRestore:%{public}d", isRestore);
    return E_OK;
}

ExchangeStrategy SqliteConnection::CompareWithSlave(int64_t mCount, int64_t mIdxCount,
    const std::pair<int, ValueObject> &sCountRes, const std::pair<int, ValueObject> &sIdxCountRes)
{
    const auto &[sRet, sObj] = sCountRes;
    const auto &[sInxRet, sInxObj] = sIdxCountRes;
    if (sRet == E_SQLITE_CORRUPT || sInxRet == E_SQLITE_CORRUPT) {
        LOG_WARN("slave db abnormal, need backup, err:%{public}d", sRet);
        return ExchangeStrategy::BACKUP;
    }
    int64_t sCount = static_cast<int64_t>(sObj);
    int64_t sIdxCount = static_cast<int64_t>(sInxObj);
    if ((mCount == sCount && mIdxCount == sIdxCount) && !SqliteUtils::IsSlaveInvalid(config_.GetPath())) {
        LOG_INFO("equal, main:%{public}" PRId64 ",slave:%{public}" PRId64, mCount, sCount);
        return ExchangeStrategy::NOT_HANDLE;
    }
    LOG_INFO("backup, main:[%{public}" PRId64 ",%{public}" PRId64 "], slave:[%{public}" PRId64 ",%{public}" PRId64 "]",
        mCount, mIdxCount, sCount, sIdxCount);
    return ExchangeStrategy::BACKUP;
}

void SqliteConnection::DeleteCorruptSlave(const std::string &path, int errCode, const std::string &callerFunc)
{
    LOG_WARN("slave corrupt, rebuild:%{public}s, handle:%{public}d", SqliteUtils::Anonymous(path).c_str(),
        dbHandle_ != nullptr);
    std::string msg = "delete corrupt slave, errCode:" + std::to_string(errCode) + ", func:" + callerFunc;
    Reportor::ReportSlaveInconsistent(config_, msg);
    if (IsRowForSearch()) {
        if (dbHandle_ != nullptr) {
            int err = sqlite3_clean_binlog(dbHandle_, BinlogFileCleanModeE::BINLOG_FILE_CLEAN_DONATED_MODE);
            if (err != SQLITE_OK) {
                LOG_WARN("clean donated failed:%{public}d", err);
            } else {
                err = sqlite3_reset_hwm_binlog(dbHandle_, BinlogReadModeE::BINLOG_REPLAY_MODE);
                LOG_INFO("reset hwm binlog:%{public}d", err);
            }
        }
        slaveConnection_ = nullptr;
        (void)Delete(path);
        SqliteUtils::SetSlaveInvalid(config_.GetPath(), SqliteUtils::SlaveInvalidReason::EXCHANGE_FAILED);
        return;
    }
    if (dbHandle_ != nullptr) {
        sqlite3_db_config(dbHandle_, SQLITE_DBCONFIG_ENABLE_BINLOG, nullptr);
    }
    slaveConnection_ = nullptr;
    (void)Delete(path);
    size_t num = SqliteUtils::DeleteFolder(SqliteUtils::GetBinlogFolderPath(config_), false);
    LOG_INFO("deleted %{public}zu binlog related items", num);
}

int SqliteConnection::RegisterAlgo(const std::string &clstAlgoName, ClusterAlgoFunc func)
{
    return E_NOT_SUPPORT;
}

int32_t SqliteConnection::ClientCleanUp()
{
    Clean(false);
    return E_OK;
}

int32_t SqliteConnection::OpenSSLCleanUp()
{
    Clean(true);
    return E_OK;
}

Sqlite3BinlogMode SqliteConnection::GetBinlogMode(const RdbStoreConfig &config)
{
    if (config.GetHaMode() == HAMode::MANUAL_TRIGGER && config.IsSearchable()) {
        return Sqlite3BinlogMode::ROW_FOR_SEARCH;
    }
    return Sqlite3BinlogMode::ROW;
}

ExchangeStrategy SqliteConnection::ExchangeCompareInTrigger(bool isReplayed)
{
    auto [sRet, sObj] = slaveConnection_->ExecuteForValue(QUERY_USER_TABLE_COUNT_SQL);
    // The slave database is corrupt; cannot restore from it.
    if (sRet == E_SQLITE_CORRUPT) {
        LOG_WARN("[trigger]slave db abnormal, not handle, err:%{public}d", sRet);
        return ExchangeStrategy::NOT_HANDLE;
    }
    auto [mRet, mObj] = ExecuteForValue(QUERY_USER_TABLE_COUNT_SQL);
    auto [mIdxRet, mIdxObj] = ExecuteForValue(QUERY_INDEX_COUNT_SQL);
    // The main database is corrupt; attempt to restore from the slave.
    if (mRet == E_SQLITE_CORRUPT || mIdxRet == E_SQLITE_CORRUPT) {
        LOG_WARN("[trigger]main abnormal, err:%{public}d", mRet);
        return ExchangeStrategy::RESTORE;
    }
    int64_t sCount = static_cast<int64_t>(sObj);
    int64_t mCount = static_cast<int64_t>(mObj);
    int64_t mIdxCount = static_cast<int64_t>(mIdxObj);
    // The main database is not empty; no restore is needed.
    if (mCount != 0) {
        return ExchangeStrategy::NOT_HANDLE;
    }
    // The main database is empty but the slave has data; attempt to restore.
    if (sCount > 0) {
        LOG_WARN("[trigger]main empty, main:[%{public}" PRId64 ",%{public}" PRId64 "], slave:"
            "%{public}" PRId64, mCount, mIdxCount, sCount);
        return ExchangeStrategy::RESTORE;
    }
    // Binlog has already been replayed; no further comparison is needed.
    if (isReplayed) {
        return ExchangeStrategy::NOT_HANDLE;
    }
    // Recovery scenario: both main and slave are empty but the binlog still has pending
    // entries; replay the binlog and re-compare to decide whether to restore.
    if (SqliteUtils::IsSupportBinlog(config_)) {
        SqliteConnection::ReplayBinlog(config_.GetPath(), slaveConnection_, config_, false);
        return ExchangeCompareInTrigger(true);
    }
    return ExchangeStrategy::NOT_HANDLE;
}

ExchangeStrategy SqliteConnection::ExchangeCompareWithMainEmpty(bool isReplayed,
    const std::pair<int, ValueObject> &sCountRes)
{
    // The main database is empty but the slave has data; attempt to restore.
    const auto &[scRet, scObj] = sCountRes;
    int64_t sCount = static_cast<int64_t>(scObj);
    if (scRet != E_SQLITE_CORRUPT && sCount > 0) {
        LOG_INFO("main empty, slave:%{public}" PRId64, sCount);
        return ExchangeStrategy::RESTORE;
    }
    // Both main and slave are empty and the binlog has already been replayed; nothing to do.
    if (isReplayed) {
        return ExchangeStrategy::NOT_HANDLE;
    }
    // Recovery scenario: both main and slave are empty but the binlog still has pending
    // entries; replay the binlog and re-compare to decide whether to restore
    // (skipped when async restore is in use, since the slave count stays stale until it finishes).
    if (SqliteUtils::IsSupportBinlog(config_) && !SqliteUtils::IsUseAsyncRestore(config_, config_.GetPath(),
        SqliteUtils::GetSlavePath(config_))) {
        SqliteConnection::ReplayBinlog(config_.GetPath(), slaveConnection_, config_, false);
        auto [sRet, sObj] = slaveConnection_->ExecuteForValue(QUERY_TABLE_COUNT_SQL);
        auto [mRet, mObj] = ExecuteForValue(QUERY_TABLE_COUNT_SQL);
        sCount = static_cast<int64_t>(sObj);
        int64_t mCount = static_cast<int64_t>(mObj);
        if (sRet != E_SQLITE_CORRUPT && mCount == 0 && sCount > 0) {
            LOG_INFO("main empty, slave:%{public}" PRId64, sCount);
            return ExchangeStrategy::RESTORE;
        }
    }
    return ExchangeStrategy::NOT_HANDLE;
}

bool SqliteConnection::IsRowForSearch()
{
    return GetBinlogMode(config_) == Sqlite3BinlogMode::ROW_FOR_SEARCH;
}

std::pair<int, std::string> SqliteConnection::GetWalName()
{
    if (dbHandle_ == nullptr) {
        LOG_ERROR("Failed to get database filename: dbHandle_ is null");
        return { E_ERROR, "" };
    }
    const char *dbFile = sqlite3_db_filename(dbHandle_, "main");
    if (dbFile == nullptr) {
        LOG_ERROR("Failed to get database filename");
        return { E_ERROR, "" };
    }
    const char *walFile = sqlite3_filename_wal(dbFile);
    if (walFile == nullptr) {
        LOG_ERROR("No WAL file for database");
        return { E_ERROR, "" };
    }
    return { E_OK, walFile };
}

std::pair<int, RdbFileInfo> SqliteConnection::StatToFileInfo(const std::string &path)
{
    RdbFileInfo fi{};
    auto [err, info] = SqliteUtils::Stat(path);
    if (err != E_OK) {
        return { err, fi };
    }
    fi.size = static_cast<int64_t>(info.size_);
    fi.ctime = info.ctime_.sec_ * SqliteUtils::MSEC_PER_SEC + info.ctime_.nsec_ / SqliteUtils::NSEC_PER_MSEC;
    fi.atime = info.atime_.sec_ * SqliteUtils::MSEC_PER_SEC + info.atime_.nsec_ / SqliteUtils::NSEC_PER_MSEC;
    fi.mtime = info.mtime_.sec_ * SqliteUtils::MSEC_PER_SEC + info.mtime_.nsec_ / SqliteUtils::NSEC_PER_MSEC;
    return { E_OK, fi };
}

std::pair<int, TableInfo> SqliteConnection::CountTable(const std::string &table)
{
    TableInfo ti{};
    size_t dot = table.find('.');
    std::string schema = (dot != std::string::npos) ? "\"" + table.substr(0, dot) + "\"." : "";
    std::string name = (dot != std::string::npos) ? table.substr(dot + 1) : table;

    // One statement: type check (EXISTS type='table') + row count via CASE.
    // Caller's IsValidTableName guarantees only [a-zA-Z0-9_] so no escaping needed.
    // -1 sentinel = not a regular table (view/index/missing).
    std::string sql = "SELECT CASE WHEN "
        "EXISTS(SELECT 1 FROM " + schema + "sqlite_master WHERE type='table' AND name=?) "
        "THEN (SELECT COUNT(*) FROM " + schema + "\"" + name + "\") ELSE -1 END";
    auto [err, obj] = ExecuteForValue(sql, { ValueObject(name) });
    if (err != E_OK) {
        // SQLite compiles all CASE subqueries at prepare time; a non-existent
        // table causes ExecuteForValue to fail. Set -1 sentinel so callers
        // see the same result as the ELSE branch would produce.
        ti.count = -1; // sentinel: not a regular table (view/index/missing)
        return { err, ti };
    }
    auto val = std::get_if<int64_t>(&obj.value);
    if (val == nullptr || *val < 0) {
        ti.count = -1; // sentinel: not a regular table (view/index/missing)
        return { E_ERROR, ti };
    }
    ti.count = *val;
    return { E_OK, ti };
}

int64_t SqliteConnection::QueryUserVersion()
{
    auto [err, obj] = ExecuteForValue("PRAGMA user_version");
    if (err != E_OK) {
        return 0;
    }
    auto val = std::get_if<int64_t>(&obj.value);
    return (val != nullptr) ? *val : 0;
}

int SqliteConnection::CollectInitialFileInfo(PrimaryAndReplicaInfo &info)
{
    std::string primaryDbPath = config_.GetPath();
    auto [primaryWalErr, primaryWalPath] = GetWalName();
    std::string replicaDbPath = SqliteUtils::GetSlavePath(config_);

    auto [dbErr, dbInfo] = StatToFileInfo(primaryDbPath);
    if (dbErr != E_OK) {
        LOG_ERROR("CollectInitialFileInfo: primary db stat failed, err: %{public}d", dbErr);
        return dbErr;
    }
    info.primaryInfo.dbInfo = dbInfo;

    auto [walErr, walInfo] = StatToFileInfo(primaryWalPath);
    if (walErr == E_OK) {
        info.primaryInfo.walInfo = walInfo;
    }

    auto [rDbErr, rDbInfo] = StatToFileInfo(replicaDbPath);
    if (rDbErr != E_OK) {
        LOG_ERROR("CollectInitialFileInfo: replica db stat failed, err: %{public}d", rDbErr);
        return rDbErr;
    }
    info.replicaInfo.dbInfo = rDbInfo;

    // Pure file stat: the replica WAL path is derived from the replica DB path
    // (path + "-wal", the same suffix sqlite3_filename_wal appends), so no
    // replica connection is needed for the initial collection. The connection
    // is created on demand only when SQL is executed against the slave
    // (binlog replay, checkpoint, version/table queries).
    auto [rWalErr, rWalInfo] = StatToFileInfo(replicaDbPath + "-wal");
    if (rWalErr == E_OK) {
        info.replicaInfo.walInfo = rWalInfo;
    }

    info.binlogInfo = SqliteUtils::CaptureBinlogInfo(config_);
    return E_OK;
}

int SqliteConnection::TryReplayBinlog(PrimaryAndReplicaInfo &info,
    const std::shared_ptr<SqliteConnection> &slaveConn)
{
    if (!SqliteUtils::IsSupportBinlog(config_) || dbHandle_ == nullptr ||
        slaveConn == nullptr || slaveConn->dbHandle_ == nullptr) {
        return E_OK;
    }
    if (!info.binlogInfo.exist) {
        return E_OK;
    }
    int replayErr = ReplayBinlogSqlite(dbHandle_, slaveConn->dbHandle_, config_);
    if (replayErr != E_OK) {
        LOG_ERROR("replay failed: %{public}s, err: %{public}d",
            SqliteUtils::Anonymous(config_.GetPath()).c_str(), replayErr);
        return replayErr;
    }
    return E_OK;
}

int SqliteConnection::CheckpointDatabases(PrimaryAndReplicaInfo &info,
    const std::shared_ptr<SqliteConnection> &slaveConn)
{
    if (dbHandle_ != nullptr && isWriter_) {
        int ckptErr = sqlite3_wal_checkpoint_v2(dbHandle_, nullptr, SQLITE_CHECKPOINT_TRUNCATE, nullptr, nullptr);
        if (ckptErr != SQLITE_OK) {
            LOG_ERROR("primary checkpoint failed err: %{public}d", ckptErr);
            return SQLiteError::ErrNo(ckptErr);
        }
    }
    if (slaveConn != nullptr && slaveConn->dbHandle_ != nullptr) {
        int ckptErr = sqlite3_wal_checkpoint_v2(slaveConn->dbHandle_, nullptr,
            SQLITE_CHECKPOINT_TRUNCATE, nullptr, nullptr);
        if (ckptErr != SQLITE_OK) {
            LOG_ERROR("replica checkpoint failed err: %{public}d", ckptErr);
            return SQLiteError::ErrNo(ckptErr);
        }
    }
    return E_OK;
}

int SqliteConnection::RefreshSizesAfterCheckpoint(PrimaryAndReplicaInfo &info)
{
    LOG_INFO("RefreshSizesAfterCheckpoint: before refresh, primaryDb.size=%{public}" PRId64
        ", primaryWal.size=%{public}" PRId64 ", replicaDb.size=%{public}" PRId64
        ", replicaWal.size=%{public}" PRId64,
        info.primaryInfo.dbInfo.size, info.primaryInfo.walInfo.size,
        info.replicaInfo.dbInfo.size, info.replicaInfo.walInfo.size);
    std::string primaryDbPath = config_.GetPath();
    auto [dbErr, dbInfo] = StatToFileInfo(primaryDbPath);
    if (dbErr != E_OK) {
        LOG_ERROR("RefreshSizesAfterCheckpoint: primary db stat failed, err: %{public}d", dbErr);
        return dbErr;
    }
    info.primaryInfo.dbInfo.size = dbInfo.size;

    std::string primaryWalPath = GetWalName().second;
    auto [walErr, walInfo] = StatToFileInfo(primaryWalPath);
    if (walErr == E_OK) {
        info.primaryInfo.walInfo.size = walInfo.size;
    }

    // Pure file stat: replica paths derived directly from the config (the WAL
    // path uses the same "-wal" suffix sqlite3_filename_wal appends), so this
    // step needs no replica connection.
    std::string replicaDbPath = SqliteUtils::GetSlavePath(config_);
    auto [rDbErr, rDbInfo] = StatToFileInfo(replicaDbPath);
    if (rDbErr != E_OK) {
        LOG_ERROR("RefreshSizesAfterCheckpoint: replica db stat failed, err: %{public}d", rDbErr);
        return rDbErr;
    }
    info.replicaInfo.dbInfo.size = rDbInfo.size;
    auto [rWalErr, rWalInfo] = StatToFileInfo(replicaDbPath + "-wal");
    if (rWalErr == E_OK) {
        info.replicaInfo.walInfo.size = rWalInfo.size;
    }

    LOG_INFO("RefreshSizesAfterCheckpoint: after refresh, primaryDb.size=%{public}" PRId64
        ", primaryWal.size=%{public}" PRId64 ", replicaDb.size=%{public}" PRId64
        ", replicaWal.size=%{public}" PRId64,
        info.primaryInfo.dbInfo.size, info.primaryInfo.walInfo.size,
        info.replicaInfo.dbInfo.size, info.replicaInfo.walInfo.size);
    return E_OK;
}

int SqliteConnection::CollectVersionsAndTables(PrimaryAndReplicaInfo &info,
    const std::vector<std::string> &tableNames, const std::shared_ptr<SqliteConnection> &slaveConn)
{
    info.primaryInfo.userVersion = QueryUserVersion();
    if (slaveConn != nullptr) {
        info.replicaInfo.userVersion = slaveConn->QueryUserVersion();
    }

    for (const auto &tableName : tableNames) {
        if (tableName.empty()) {
            continue;
        }
        if (!RdbSqlUtils::IsValidTableName(tableName)) {
            return E_INVALID_ARGS;
        }
        auto [pErr, pTable] = CountTable(tableName);
        info.primaryInfo.tables[tableName] = std::move(pTable);
        if (slaveConn != nullptr) {
            auto [rErr, rTable] = slaveConn->CountTable(tableName);
            info.replicaInfo.tables[tableName] = std::move(rTable);
        }
    }
    LOG_INFO("CollectVersionsAndTables: primaryUserVersion=%{public}" PRId64
        ", replicaUserVersion=%{public}" PRId64 ", tableCount=%{public}zu",
        info.primaryInfo.userVersion, info.replicaInfo.userVersion, info.primaryInfo.tables.size());
    for (const auto &entry : info.primaryInfo.tables) {
        auto replicaIt = info.replicaInfo.tables.find(entry.first);
        int64_t replicaCount = (replicaIt != info.replicaInfo.tables.end()) ? replicaIt->second.count : -1;
        LOG_INFO("CollectVersionsAndTables: table=%{public}s, primaryCount=%{public}" PRId64
            ", replicaCount=%{public}" PRId64,
            SqliteUtils::Anonymous(entry.first).c_str(), entry.second.count, replicaCount);
    }
    return E_OK;
}

std::pair<int, PrimaryAndReplicaInfo> SqliteConnection::GetPrimaryAndReplicaInfo(
    const std::vector<std::string> &tableNames)
{
    PrimaryAndReplicaInfo info{};

    int err = CollectInitialFileInfo(info);
    if (err != E_OK) {
        return { err, std::move(info) };
    }

    // The remaining steps execute against the slave handle (binlog replay,
    // replica checkpoint, replica version/table queries). Use the member
    // replica connection when present; otherwise create a temporary one —
    // scoped to this call, never stored in slaveConnection_, closed
    // automatically (RAII) on return.
    std::shared_ptr<SqliteConnection> slaveConn = slaveConnection_;
    if (slaveConn == nullptr) {
        RdbStoreConfig rdbSlaveStoreConfig = GetSlaveRdbStoreConfig(config_);
        auto [createErr, conn] = CreateSlaveConnection(rdbSlaveStoreConfig, SlaveOpenPolicy::FORCE_OPEN);
        if (createErr != E_OK || conn == nullptr) {
            LOG_ERROR("GetPrimaryAndReplicaInfo: create slave connection failed, err: %{public}d", createErr);
            return { createErr != E_OK ? createErr : E_ERROR, std::move(info) };
        }
        slaveConn = std::move(conn);
    }

    err = TryReplayBinlog(info, slaveConn);
    if (err != E_OK) {
        LOG_ERROR("GetPrimaryAndReplicaInfo: binlog replay failed, err: %{public}d", err);
        return { err, std::move(info) };
    }

    err = CheckpointDatabases(info, slaveConn);
    if (err != E_OK) {
        LOG_ERROR("GetPrimaryAndReplicaInfo: checkpoint failed, err: %{public}d", err);
        return { err, std::move(info) };
    }

    err = RefreshSizesAfterCheckpoint(info);
    if (err != E_OK) {
        LOG_ERROR("GetPrimaryAndReplicaInfo: refresh sizes failed, err: %{public}d", err);
        return { err, std::move(info) };
    }

    err = CollectVersionsAndTables(info, tableNames, slaveConn);
    return { err, std::move(info) };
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
#define LOG_TAG "SqliteUtils"
#include "sqlite_utils.h"

#include <dirent.h>
#include <fcntl.h>
#include <sqlite3sym.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <charconv>
#include <climits>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <unordered_map>
#if !defined(CROSS_PLATFORM)
#include <sqlite3.h>
#include "relational/relational_store_sqlite_ext.h"
#endif
#include <fstream>
#include <regex>
#include <string>
#include <sstream>
#include <iomanip>

#include "acl.h"
#include "hmfs_tag_util.h"
#include "logger.h"
#include "rdb_errno.h"
#include "rdb_file_system.h"
#include "rdb_platform.h"
#include "rdb_store_config.h"
#include "rdb_types.h"
#include "string_utils.h"
#include "rdb_time_utils.h"
#include "relational_store_client.h"
#include "rdb_fault_hiview_reporter.h"

namespace OHOS {
namespace NativeRdb {
using namespace OHOS::Rdb;
using namespace OHOS::DATABASE_UTILS;
using DBStatus = DistributedDB::DBStatus;
using RdbStatus = OHOS::DistributedRdb::RdbStatus;
using Reportor = RdbFaultHiViewReporter;
/* A continuous number must contain at least eight digits, because the employee ID has eight digits,
    and the mobile phone number has 11 digits. The UUID is longer */
constexpr int32_t CONTINUOUS_DIGITS_MINI_SIZE = 6;
constexpr int32_t FILE_PATH_MINI_SIZE = 6;
constexpr int32_t AREA_MINI_SIZE = 4;
constexpr int32_t AREA_OFFSET_SIZE = 5;
constexpr int32_t PRE_OFFSET_SIZE = 1;
constexpr int32_t DISPLAY_BYTE = 2;
constexpr int32_t PREFIX_LENGTH = 3;
constexpr int32_t FILE_MAX_SIZE = 20 * 1024;

constexpr int32_t HEAD_SIZE = 3;
constexpr int32_t END_SIZE = 3;
constexpr int32_t MIN_SIZE = HEAD_SIZE + END_SIZE + 3;
constexpr const char *REPLACE_CHAIN = "***";
constexpr const unsigned char MAX_PRINTABLE_BYTE = 0x7F;

constexpr SqliteUtils::SqlType SqliteUtils::SQL_TYPE_MAP[];
constexpr const char *SqliteUtils::ON_CONFLICT_CLAUSE[];
constexpr char const *DATABASE = "database";

static constexpr char UMASK_KEY[] = "Umask:";
static constexpr size_t UMASK_KEY_LEN = sizeof(UMASK_KEY) - 1;
static constexpr int OCTAL_BASE = 8;

const std::unordered_map<int32_t, int> SqliteUtils::STATUS_MAP = {
    { DBStatus::OK, E_OK },
    { DBStatus::BUSY, E_SQLITE_BUSY },
    { DBStatus::INVALID_ARGS, E_INVALID_ARGS },
    { DBStatus::INVALID_PASSWD_OR_CORRUPTED_DB, E_SQLITE_CORRUPT },
    { DBStatus::DB_ERROR, E_SQLITE_ERROR },
    { DBStatus::NOT_SUPPORT, E_NOT_SUPPORT_NEW }
};

int SqliteUtils::ConvertRdbStatusNative(int32_t status)
{
    switch (status) {
        case RdbStatus::RDB_OK:
            return E_OK;
        case RdbStatus::RDB_SQLITE_BUSY:
            return E_SQLITE_BUSY;
        case RdbStatus::RDB_INVALID_ARGS:
            return E_INVALID_ARGS;
        case RdbStatus::RDB_SQLITE_CORRUPT:
            return E_SQLITE_CORRUPT;
        case RdbStatus::RDB_SQLITE_ERROR:
            return E_SQLITE_ERROR;
        case RdbStatus::RDB_NOT_SUPPORT:
            return E_NOT_SUPPORT_NEW;
        case RdbStatus::RDB_DB_NOT_EXIST:
            return E_DB_NOT_EXIST;
        case RdbStatus::RDB_NON_SYSTEM_APP:
            return E_NON_SYSTEM_APP;
        default:
            break;
    }
    return E_ERROR;
}

int SqliteUtils::ConvertDBStatusNative(int32_t status)
{
    auto it = STATUS_MAP.find(status);
    if (it != STATUS_MAP.end()) {
        return it->second;
    }
    return E_ERROR;
}

bool SqliteUtils::HasPermit(const std::string &path, mode_t mode)
{
    struct stat fileStat;
    if (stat(path.c_str(), &fileStat) == 0) {
        if (S_ISDIR(fileStat.st_mode) && ((fileStat.st_mode & mode) == mode)) {
            return true;
        }
    }
    return false;
}

bool SqliteUtils::HasAccessAcl(const std::string &path, int32_t gid)
{
    struct stat fileStat;
    if (stat(path.c_str(), &fileStat) != 0) {
        return false;
    }
    Acl aclAccess(path, Acl::ACL_XATTR_ACCESS);
    if (aclAccess.HasAccessGroup(gid, Acl::R_RIGHT | Acl::W_RIGHT | Acl::E_RIGHT)) {
        return true;
    }
    return false;
}

bool SqliteUtils::HasDefaultAcl(const std::string &path, int32_t gid)
{
    struct stat fileStat;
    if (stat(path.c_str(), &fileStat) != 0) {
        return false;
    }
    Acl aclAccess(path, Acl::ACL_XATTR_DEFAULT);
    if (aclAccess.HasDefaultGroup(gid, Acl::R_RIGHT | Acl::W_RIGHT | Acl::E_RIGHT)) {
        return true;
    }
    return false;
}

bool SqliteUtils::SetDefaultGid(const std::string &path, int32_t gid)
{
    uint16_t mode = Acl::R_RIGHT | Acl::W_RIGHT | Acl::E_RIGHT;
    struct stat fileStat;
    if (stat(path.c_str(), &fileStat) != 0) {
        LOG_WARN("file is not exist. dir:%{public}s.", Anonymous(path).c_str());
        return false;
    }
    Acl aclAccess(path, Acl::ACL_XATTR_ACCESS);
    Acl aclDefault(path, Acl::ACL_XATTR_DEFAULT);
    if (aclAccess.HasAccessGroup(gid, mode) && aclDefault.HasDefaultGroup(gid, mode)) {
        return true;
    }
    if ((aclAccess.SetAccessGroup(gid, mode) != E_OK) || (aclDefault.SetDefaultGroup(gid, mode) != E_OK)) {
        return false;
    }
    auto entries = RdbFileSystem::GetEntries(path);
    for (const auto &entry : entries) {
        Acl aclAccess(entry, Acl::ACL_XATTR_ACCESS);
        if ((aclAccess.SetAccessGroup(gid, mode) != E_OK)) {
            return false;
        }
    }
    return true;
}

bool SqliteUtils::SetDbFileGid(const std::string &path, const std::vector<std::string> &files, int32_t gid)
{
    if (files.empty() || path.empty()) {
        return false;
    }
    struct stat fileStat;
    if (stat(path.c_str(), &fileStat) != 0) {
        LOG_WARN("file is not exist. dir:%{public}s.", Anonymous(path).c_str());
        return false;
    }
    bool ret = true;
    uint16_t mode = Acl::R_RIGHT | Acl::W_RIGHT | Acl::E_RIGHT;
    std::string dbDir = StringUtils::ExtractFilePath(path);
    for (const auto &file : files) {
        // Replica files may live in a custom replicaPath dir; such entries come in as
        // absolute paths and must not be re-joined onto the master dir.
        std::string dbPath = (!file.empty() && file.front() == '/') ? file : dbDir + file;
        struct stat fileStat;
        if (stat((dbPath).c_str(), &fileStat) != 0) {
            LOG_WARN("SetDbFileGid file is not exist. dir:%{public}s.", Anonymous(dbPath).c_str());
            continue;
        }
        Acl aclAccess(dbPath, Acl::ACL_XATTR_ACCESS);
        if (aclAccess.HasAccessGroup(gid, mode)) {
            continue;
        }
        if ((aclAccess.SetAccessGroup(gid, mode) != E_OK)) {
            ret = false;
        }
    }
    return ret;
}

bool SqliteUtils::SetDbDirGid(const std::string &path, int32_t gid, bool isDefault, const std::string &bundleName)
{
    std::string index = bundleName.empty() ? DATABASE : bundleName;
    if (path.empty()) {
        return false;
    }
    std::string realPath = RdbFileSystem::RealPath(path);
    if (realPath.empty()) {
        LOG_WARN("path is not exist, path is %{public}s", Anonymous(path).c_str());
        return false;
    }
    if (isDefault) {
        return SetDefaultGid(realPath, gid);
    }
    bool ret = true;
    uint16_t mode = bundleName.empty() ? Acl::R_RIGHT | Acl::W_RIGHT | Acl::E_RIGHT : Acl::R_RIGHT | Acl::E_RIGHT;
    std::string filePath = StringUtils::ExtractFilePath(realPath);
    std::string dbDir = "/";
    bool isSetAcl = false;
    size_t pos = realPath.find('/');
    while (pos != std::string::npos) {
        std::string directory = realPath.substr(0, pos);
        realPath = realPath.substr(pos + 1);
        pos = realPath.find('/');
        if (directory.empty()) {
            continue;
        }
        if (directory == index) {
            isSetAcl = true;
        }
        dbDir = dbDir + directory + "/";
        if (!isSetAcl) {
            continue;
        }
        if (HasPermit(dbDir, S_IXOTH) && (dbDir != filePath)) {
            continue;
        }
        Acl aclAccess(dbDir, Acl::ACL_XATTR_ACCESS);
        if (aclAccess.HasAccessGroup(gid, mode)) {
            continue;
        }
        if ((aclAccess.SetAccessGroup(gid, mode) != E_OK)) {
            ret = false;
        }
    }
    return ret;
}

constexpr const char *SQL_KEYWORD[] = { "ABORT", "ABS", "ACTION", "ADD", "AFTER", "ALIAS", "ALL", "ALTER", "ALWAYS",
    "AMBIGUOUS", "ANALYZE", "AND", "AS", "ASC", "ATTACH", "AUTOINCREMENT", "AVG", "BEFORE", "BEGIN", "BETWEEN", "BIG",
    "BIGINT", "BLOB", "BOOLEAN", "BY", "CASCADE", "CASE", "CAST", "CEIL", "CEILING", "CHARACTER", "CHECK", "CLOB",
    "COALESCE", "COLLATE", "COLUMN", "COMMIT", "CONCAT", "CONFLICT", "CONSTRAINT", "COUNT", "CREATE", "CROSS",
    "CURRENT", "CURRENT_DATE", "CURRENT_TIME", "CURRENT_TIMESTAMP", "DATABASE", "DATE", "DATETIME", "DECIMAL",
    "DEFAULT", "DEFERRABLE", "DEFERRED", "DELETE", "DESC", "DETACH", "DIGIT", "DISTINCT", "DO", "DOUBLE", "DROP", "E",
    "EACH", "ELSE", "END", "ESCAPE", "EXCEPT", "EXCLUDE", "EXCLUSIVE", "EXISTS", "EXP", "EXPLAIN", "EXPR", "FAIL",
    "FALSE", "FILENAME", "FILTER", "FIRST", "FLOAT", "FLOOR", "FOLLOWING", "FOR", "FOREIGN", "FROM", "FULL",
    "GENERATED", "GLOB", "GROUP", "GROUPS", "GROUP_CONCAT", "HAVING", "HEXDIGIT", "IF", "IFNULL", "IGNORE", "IMMEDIATE",
    "IN", "INDEX", "INDEXED", "INITIALLY", "INNER", "INSERT", "INSTEAD", "INSTR", "INT", "INT2", "INT8", "INTEGER",
    "INTERSECT", "INTO", "IS", "ISNULL", "JOIN", "JULIANDAY", "KEY", "LAST", "LEFT", "LENGTH", "LIKE", "LIMIT", "LN",
    "LOG", "LOWER", "LTRIM", "MATCH", "MATERIALIZED", "MAX", "MEDIUMINT", "MIN", "NAME", "NATIVE", "NATURAL", "NCHAR",
    "NEWLINE", "NO", "NOT", "NOTHING", "NOTNULL", "NULL", "NULLIF", "NULLS", "NUMERIC", "NVARCHAR", "OF", "OFFSET",
    "ON", "OR", "ORDER", "OTHERS", "OUTER", "OVER", "PARTITION", "PLAN", "POWER", "PRAGMA", "PRECEDING", "PRECISION",
    "PRIMARY", "QUERY", "RAISE", "RANDOM", "RANGE", "REAL", "RECURSIVE", "REFERENCES", "REGEXP", "REINDEX", "RELEASE",
    "RENAME", "REPLACE", "RESTRICT", "RETURNING", "RIGHT", "ROLLBACK", "ROUND", "ROW", "ROWID", "ROWS", "RTRIM",
    "SAVEPOINT", "SELECT", "SET", "SMALLINT", "SQRT", "STORED", "STRFTIME", "STRICT", "SUBSTR", "SUM", "TABLE", "TEMP",
    "TEMPORARY", "TEXT", "THEN", "TIES", "TIME", "TINYINT", "TO", "TOTAL", "TRANSACTION", "TRIGGER", "TRIM", "TRUE",
    "TYPEOF", "UNBOUNDED", "UNION", "UNIQUE", "UNSIGNED", "UPDATE", "UPPER", "USING", "VACUUM", "VALUES", "VARCHAR",
    "VARYING", "VIEW", "VIRTUAL", "WHEN", "WHERE", "WINDOW", "WITH", "WITHOUT" };

constexpr const char *WHILE_KEYWORDS[] = { "ABORTS", "ACQLOCK", "ALREADY", "AT", "BUSYLINE", "CHANGED", "CURLOCK",
    "DBREF", "DEL", "DUPLICATE", "ENABLE", "ERRNO", "ERROR", "FAILED", "FD", "FILE", "FILELOCK", "FRAMES", "F_RDLCK",
    "F_WRLCK", "GO", "HANDLELOCKS", "HAS", "IDX", "INCOMPLETE", "INPUT", "LEN", "LINE", "LITERAL", "LOCKCNT", "LOCKS",
    "MISUSE", "MONITOR", "NEAR", "NONE", "PID", "PROCESSLOCK", "QUOTED", "READ", "RECOVERED", "SCHEMA", "SHARED_FIRST",
    "SQLITE", "STATEMENT", "STRING", "SUCH", "SYNTAX", "TID", "TRX", "TYPE", "WAL", "WAL_DMS", "WARNING", "WRITE",
    "WRONG" };

constexpr int32_t WordCompare(const char *a, const char *b)
{
    while (*a && *b && (*a == *b)) {
        ++a;
        ++b;
    }
    return static_cast<unsigned char>(*a) - static_cast<unsigned char>(*b);
}

constexpr bool IsLexSorted(const char *const *keyword, size_t size)
{
    for (size_t i = 1; i < size; ++i) {
        if (WordCompare(keyword[i - 1], keyword[i]) >= 0) {
            return false;
        }
    }
    return true;
}

bool IsMatchKeyword(const char *const *keyword, size_t size, const char *str)
{
    auto it = std::lower_bound(
        keyword, keyword + size, str, [](const char *a, const char *b) { return WordCompare(a, b) < 0; });
    if (it != keyword + size && WordCompare(*it, str) == 0) {
        return true;
    }
    return false;
}

// ensure lexicographical order
static_assert(IsLexSorted(SQL_KEYWORD, sizeof(SQL_KEYWORD) / sizeof(char*)));
static_assert(IsLexSorted(WHILE_KEYWORDS, sizeof(WHILE_KEYWORDS) / sizeof(char*)));

static size_t SkipGaussPdAnnotation(const std::string &sql, size_t pos)
{
    if (sql[pos] != '[') {
        return pos;
    }
    auto end = sql.find(']', pos + 1);
    if (end == std::string::npos) {
        return pos;
    }
    auto next = std::find_if(sql.begin() + end + 1, sql.end(), [](unsigned char ch) {
        return !std::isspace(ch) && !std::iscntrl(ch);
    });
    return static_cast<size_t>(next - sql.begin());
}

int SqliteUtils::GetSqlStatementType(const std::string &sql, int32_t dbType)
{
    /* the sql string length less than 3 can not be any type sql */
    auto alnum = std::find_if(sql.begin(), sql.end(), [](int ch) { return !std::isspace(ch) && !std::iscntrl(ch); });
    if (alnum == sql.end()) {
        return STATEMENT_ERROR;
    }
    auto pos = static_cast<std::string::size_type>(alnum - sql.begin());
    if (dbType == DB_VECTOR) {
        pos = SkipGaussPdAnnotation(sql, pos);
    }
    /* 3 represents the number of prefix characters that need to be extracted and checked */
    if (pos + 3 >= sql.length()) {
        return STATEMENT_ERROR;
    }
    /* analyze the sql type through first 3 characters */
    std::string prefixSql = StrToUpper(sql.substr(pos, 3));
    SqlType type = { prefixSql.c_str(), STATEMENT_OTHER };
    auto comp = [](const SqlType &first, const SqlType &second) {
        return strcmp(first.sql, second.sql) < 0;
    };
    auto it = std::lower_bound(SQL_TYPE_MAP, SQL_TYPE_MAP + TYPE_SIZE, type, comp);
    if (it < SQL_TYPE_MAP + TYPE_SIZE && !comp(type, *it)) {
        return it->type;
    }
    return STATEMENT_OTHER;
}

std::string SqliteUtils::StrToUpper(const std::string &s)
{
    std::string str = s;
    std::transform(str.begin(), str.end(), str.begin(), [](unsigned char c) { return std::toupper(c); });
    return str;
}

std::string SqliteUtils::Replace(const std::string &src, const std::string &rep, const std::string &dst)
{
    if (src.empty() || rep.empty()) {
        return "";
    }
    auto res = src;
    size_t pos = 0;
    while ((pos = res.find(rep, pos)) != std::string::npos) {
        res.replace(pos, rep.length(), dst);
        pos += dst.length();
    }
    return res;
}

bool SqliteUtils::IsSupportSqlForExecute(int sqlType)
{
    return (sqlType == STATEMENT_DDL || sqlType == STATEMENT_INSERT || sqlType == STATEMENT_UPDATE ||
            sqlType == STATEMENT_PRAGMA);
}

bool SqliteUtils::IsSqlReadOnly(int sqlType)
{
    return (sqlType == STATEMENT_SELECT);
}

bool SqliteUtils::IsSpecial(int sqlType)
{
    if (sqlType == STATEMENT_BEGIN || sqlType == STATEMENT_COMMIT || sqlType == STATEMENT_ROLLBACK) {
        return true;
    }
    return false;
}

const char *SqliteUtils::GetConflictClause(int conflictResolution)
{
    if (conflictResolution < 0 || conflictResolution >= CONFLICT_CLAUSE_COUNT) {
        return nullptr;
    }
    return ON_CONFLICT_CLAUSE[conflictResolution];
}

bool SqliteUtils::DeleteFile(const std::string &filePath)
{
    // BR-4: clear the dump-stack tag (if any) before deleting, so legitimate deletions
    // through any lifecycle flow (delete/restore/rebuild/HA switchover/repair) never
    // trigger the call stack output (AC-2.1~2.5). GETFLAGS failures (non-HMFS file
    // systems) fall through silently and untagged files are skipped (EX-6).
    if (HmfsTagUtil::GetKeyFileFlag(filePath) == HmfsTagUtil::FLAG_SET) {
        (void)HmfsTagUtil::ClearKeyFileFlag(filePath);
    }
    auto ret = remove(filePath.c_str());
    if (ret == 0 || errno == ENOENT) {
        return true;
    }
    LOG_WARN("remove file failed errno %{public}d ret %{public}d %{public}s",
        errno, ret, Anonymous(filePath).c_str());
    return false;
}

bool SqliteUtils::RenameFile(const std::string &srcFile, const std::string &destFile)
{
    // BR-4: rename also triggers the HMFS dump-stack for tagged key files (the source
    // disappears from its monitored path and the destination is replaced), so tags must
    // be cleared before renaming. GETFLAGS failures (non-HMFS file systems) fall
    // through silently and untagged files are skipped (EX-6).
    if (HmfsTagUtil::GetKeyFileFlag(srcFile) == HmfsTagUtil::FLAG_SET) {
        (void)HmfsTagUtil::ClearKeyFileFlag(srcFile);
    }
    if (HmfsTagUtil::GetKeyFileFlag(destFile) == HmfsTagUtil::FLAG_SET) {
        (void)HmfsTagUtil::ClearKeyFileFlag(destFile);
    }
    auto ret = rename(srcFile.c_str(), destFile.c_str());
    if (ret != 0) {
        LOG_WARN("rename failed errno %{public}d ret %{public}d %{public}s -> %{public}s", errno, ret,
            SqliteUtils::Anonymous(srcFile).c_str(), SqliteUtils::Anonymous(destFile).c_str());
        return false;
    }
    return true;
}

bool SqliteUtils::DeleteFiles(const std::vector<std::string> &filePaths)
{
    for (auto &filePath : filePaths) {
        if (!DeleteFile(filePath)) {
            return false;
        }
    }
    return true;
}

bool SqliteUtils::CopyFile(const std::string &srcFile, const std::string &destFile)
{
    std::ifstream src(srcFile.c_str(), std::ios::binary);
    if (!src.is_open()) {
        LOG_WARN("open srcFile failed errno %{public}d %{public}s", errno, SqliteUtils::Anonymous(srcFile).c_str());
        return false;
    }
    std::ofstream dst(destFile.c_str(), std::ios::binary);
    if (!dst.is_open()) {
        src.close();