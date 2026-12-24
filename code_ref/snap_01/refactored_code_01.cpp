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
            SqliteUtils::Anonymous(config.GetName()).c_str(), SqliteUtils::Anonymous(attachName).c_str());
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

bool RdbStoreImpl::IsSlave_available() const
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
    return conn->IsSlave_available();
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