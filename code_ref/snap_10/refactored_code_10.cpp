    return statement_;
}

std::string StepResultSet::GetLastErrorMsg() const
{
    std::lock_guard<decltype(globalMtx_)> lockGuard(globalMtx_);
    if (!lastErrMsg_.empty()) {
        return std::move(lastErrMsg_);
    }
    if (conn_ != nullptr) {
        return conn_->GetLastErrorMsg();
    }
    return "";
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

#define LOG_TAG "TransDB"
#include "trans_db.h"

#include <cstdint>

#include "cache_result_set.h"
#include "logger.h"
#include "rdb_sql_statistic.h"
#include "rdb_trace.h"
#include "sqlite_sql_builder.h"
#include "sqlite_utils.h"
#include "step_result_set.h"
#if !defined(WINDOWS_PLATFORM) && !defined(MAC_PLATFORM) && !defined(ANDROID_PLATFORM) && !defined(IOS_PLATFORM)
#include "sqlite_shared_result_set.h"
#endif
namespace OHOS::NativeRdb {
using namespace OHOS::Rdb;
using namespace DistributedRdb;

TransDB::TransDB(std::shared_ptr<Connection> conn, const std::string &path) : conn_(conn), path_(path)
{
    dbType_ = conn->GetDBType();
    maxArgs_ = conn->GetMaxVariable();
}

std::pair<RdbErr, int64_t> TransDB::InsertWithDetail(
    const std::string &table, const Row &row, const InsertConfig &config)
{
    auto conflictClause = SqliteUtils::GetConflictClause(static_cast<int>(config.resolution));
    if (table.empty() || row.IsEmpty() || conflictClause == nullptr) {
        return { RdbErr{ E_INVALID_ARGS, "Invalid args: table is empty or row is empty" }, -1 };
    }

    std::string sql("INSERT");
    sql.append(conflictClause).append(" INTO ").append(table).append("(");
    std::vector<ValueObject> args;
    args.reserve(row.values_.size());
    const char *split = "";
    for (const auto &[key, val] : row.values_) {
        sql.append(split).append(key);
        if (val.GetType() == ValueObject::TYPE_ASSETS && config.resolution == ConflictResolution::ON_CONFLICT_REPLACE) {
            return { RdbErr{ E_INVALID_ARGS, "Invalid args: Assets values cannot use ON_CONFLICT_REPLACE" }, -1 };
        }
        SqliteSqlBuilder::UpdateAssetStatus(val, AssetValue::STATUS_INSERT);
        args.push_back(val); // columnValue
        split = ",";
    }

    sql.append(") VALUES (");
    if (!args.empty()) {
        sql.append(SqliteSqlBuilder::GetSqlArgs(args.size()));
    }

    sql.append(")");
    int64_t rowid = -1;
    auto [err, statement] = GetStatement(sql);
    if (statement == nullptr) {
        return { err, rowid };
    }
    int errCode = statement->Execute(args);
    if (errCode != E_OK) {
        err.code = errCode;
        err.msg = statement->GetLastErrorMsg();
        return { err, rowid };
    }
    rowid = statement->Changes() > 0 ? statement->LastInsertRowId() : -1;
    return { err, rowid };
}

std::pair<RdbErr, int64_t> TransDB::BatchInsertWithDetail(const std::string &table, const RefRows &rows)
{
    if (rows.RowSize() == 0) {
        return { RdbErr{ E_OK }, 0 };
    }

    auto batchInfo = SqliteSqlBuilder::GenerateSqls(table, rows, maxArgs_);
    if (table.empty() || batchInfo.empty()) {
        LOG_ERROR("empty,table=%{public}s,rows:%{public}zu,max:%{public}d.", SqliteUtils::Anonymous(table).c_str(),
            rows.RowSize(), maxArgs_);
        return { RdbErr{ E_INVALID_ARGS, "Invalid args: table is empty or batch sqls are empty" }, -1 };
    }

    for (const auto &[sql, batchArgs] : batchInfo) {
        auto [err, statement] = GetStatement(sql);
        if (statement == nullptr) {
            return { err, -1 };
        }
        for (const auto &args : batchArgs) {
            int errCode = statement->Execute(args);
            if (errCode == E_OK) {
                continue;
            }
            LOG_ERROR("failed(0x%{public}x) db:%{public}s table:%{public}s args:%{public}zu", errCode,
                SqliteUtils::Anonymous(path_).c_str(), SqliteUtils::Anonymous(table).c_str(), args.size());
            err.code = errCode;
            err.msg = statement->GetLastErrorMsg();
            return { err, -1 };
        }
    }
    return { RdbErr{ E_OK }, int64_t(rows.RowSize()) };
}

std::pair<RdbErr, Results> TransDB::BatchInsertWithDetail(const std::string &table, const RefRows &rows,
    const BatchInsertConfig &cfg)
{
    const ReturningConfig &config = cfg.returning;
    if (rows.RowSize() == 0) {
        return { RdbErr{ E_OK }, 0 };
    }

    auto sqlArgs = SqliteSqlBuilder::GenerateSqls(table, rows, maxArgs_, cfg.resolution);
    if (sqlArgs.size() != 1 || sqlArgs.front().second.size() != 1) {
        auto [fields, values] = rows.GetFieldsAndValues();
        LOG_ERROR("invalid args, table=%{public}s, rows:%{public}zu, fields:%{public}zu, max:%{public}d.",
            SqliteUtils::Anonymous(table).c_str(), rows.RowSize(), fields != nullptr ? fields->size() : 0, maxArgs_);
        return { RdbErr{ E_INVALID_ARGS, "Invalid args: table is empty or batch args are invalid" }, -1 };
    }
    auto &[sql, bindArgs] = sqlArgs.front();
    auto returningSql = SqliteSqlBuilder::GetReturningSql(config.columns);
    auto [err, statement] = GetStatement(sql, returningSql);
    if (statement == nullptr) {
        LOG_ERROR("statement is nullptr, errCode:0x%{public}x, args:%{public}zu, table:%{public}s.", err.code,
            bindArgs.size(), SqliteUtils::Anonymous(table).c_str());
        return { err, -1 };
    }
    auto args = std::ref(bindArgs.front());
    std::vector<ValuesBucket> values;
    int32_t errCode = E_OK;
    std::tie(errCode, values) = statement->ExecuteForRows(args, config.maxReturningCount);
    if (errCode != E_OK) {
        err.code = errCode;
        err.msg = statement->GetLastErrorMsg();
        LOG_ERROR("failed,errCode:%{public}d,table:%{public}s,args:%{public}zu,resolution:%{public}d.", errCode,
            SqliteUtils::Anonymous(table).c_str(), args.get().size(), static_cast<int32_t>(cfg.resolution));
    }
    auto [code, result] = GenerateResult(errCode, statement, std::move(values), true, config.defaultRowIndex);
    err.code = code;
    return { err, result };
}

std::pair<RdbErr, Results> TransDB::UpdateWithDetail(
    const Row &row, const AbsRdbPredicates &predicates, const UpdateConfig &cfg)
{
    const ReturningConfig &config = cfg.returning;
    auto clause = SqliteUtils::GetConflictClause(static_cast<int>(cfg.resolution));
    auto table = predicates.GetTableName();
    if (table.empty() || row.IsEmpty() || clause == nullptr) {
        return { RdbErr{ E_INVALID_ARGS, "Invalid args: table is empty or row is empty for update" }, 0 };
    }

    std::string sql("UPDATE");
    sql.append(clause).append(" ").append(table).append(" SET ");
    std::vector<ValueObject> totalArgs;
    auto args = predicates.GetBindArgs();
    totalArgs.reserve(row.values_.size() + args.size());
    const char *split = "";
    for (auto &[key, val] : row.values_) {
        sql.append(split);
        if (val.GetType() == ValueObject::TYPE_ASSETS) {
            sql.append(key).append("=merge_assets(").append(key).append(", ?)");
        } else if (val.GetType() == ValueObject::TYPE_ASSET) {
            sql.append(key).append("=merge_asset(").append(key).append(", ?)");
        } else {
            sql.append(key).append("=?");
        }
        totalArgs.push_back(val);
        split = ",";
    }
    auto where = predicates.GetWhereClause();
    if (!where.empty()) {
        sql.append(" WHERE ").append(where);
    }
    auto returningSql = SqliteSqlBuilder::GetReturningSql(config.columns);
    totalArgs.insert(totalArgs.end(), args.begin(), args.end());
    auto [err, statement] = GetStatement(sql, returningSql);
    if (err.code != E_OK) {
        return { err, -1 };
    }
    std::vector<ValuesBucket> values;
    int32_t errCode = E_OK;
    std::tie(errCode, values) = statement->ExecuteForRows(totalArgs, config.maxReturningCount);
    if (errCode != E_OK) {
        err = RdbErr{ errCode, statement->GetLastErrorMsg() };
        LOG_ERROR("failed,errCode:%{public}d,table:%{public}s,returningFields:%{public}zu,resolution:%{public}d.",
            errCode, SqliteUtils::Anonymous(table).c_str(), config.columns.size(),
            static_cast<int32_t>(cfg.resolution));
    }
    auto [code, result] = GenerateResult(errCode, statement, std::move(values), true, config.defaultRowIndex);
    err.code = code;
    return { err, result };
}

std::pair<RdbErr, Results> TransDB::DeleteWithDetail(
    const AbsRdbPredicates &predicates, const DeleteConfig &cfg)
{
    const ReturningConfig &config = cfg.returning;
    auto table = predicates.GetTableName();
    if (table.empty()) {
        return { RdbErr{ E_INVALID_ARGS, "Invalid args: table is empty for delete" }, -1 };
    }

    std::string sql;
    sql.append("DELETE FROM ").append(table);
    auto whereClause = predicates.GetWhereClause();
    if (!whereClause.empty()) {
        sql.append(" WHERE ").append(whereClause);
    }
    auto returningSql = SqliteSqlBuilder::GetReturningSql(config.columns);
    auto [err, statement] = GetStatement(sql, returningSql);
    if (err.code != E_OK || statement == nullptr) {
        if (err.code == E_OK) {
            err.code = E_ERROR;
        }
        return { err, -1 };
    }
    std::vector<ValuesBucket> values;
    int32_t errCode = E_OK;
    std::tie(errCode, values) = statement->ExecuteForRows(predicates.GetBindArgs(), config.maxReturningCount);
    if (errCode != E_OK) {
        err.code = errCode;
        err.msg = statement->GetLastErrorMsg();
        LOG_ERROR("failed,errCode:%{public}d,table:%{public}s,returningFields:%{public}zu.", errCode,
            SqliteUtils::Anonymous(table).c_str(), config.columns.size());
    }
    auto [code, result] = GenerateResult(errCode, statement, std::move(values), true, config.defaultRowIndex);
    err.code = code;
    return { err, result };
}

std::shared_ptr<AbsSharedResultSet> TransDB::QuerySql(
    const std::string &sql, const Values &args, const QueryConfig &config)
{
#if !defined(WINDOWS_PLATFORM) && !defined(MAC_PLATFORM) && !defined(ANDROID_PLATFORM) && !defined(IOS_PLATFORM)
    auto start = std::chrono::steady_clock::now();
    return std::make_shared<SqliteSharedResultSet>(start, conn_.lock(), sql, args, path_);
#else
    (void)sql;
    (void)args;
    return nullptr;
#endif
}

std::shared_ptr<ResultSet> TransDB::QueryByStep(
    const std::string &sql, const Values &args, const QueryOptions &options, const QueryConfig &config)
{
    auto conn = conn_.lock();
    auto start = std::chrono::steady_clock::now();
    return std::make_shared<StepResultSet>(start, conn, sql, args, options, true);
}

std::pair<RdbErr, ValueObject> TransDB::ExecuteWithDetail(
    const std::string &sql, const Values &args, int64_t trxId, const ExecuteConfig &config)
{
    (void)trxId;
    (void)config;

    ValueObject object;
    int sqlType = SqliteUtils::GetSqlStatementType(sql, dbType_);
    if (!SqliteUtils::IsSupportSqlForExecute(sqlType) && !SqliteUtils::IsSpecial(sqlType)) {
        LOG_ERROR("Not support the sql:app self can check the SQL, sqlType:%{public}d, sql:%{public}s",
            sqlType, SqliteUtils::SqlAnonymous(sql).c_str());
        return { RdbErr{ E_INVALID_ARGS, "Invalid args: this SQL type is not supported in transaction execute" },
            object };
    }

    auto [err, statement] = GetStatement(sql);
    if (err.code != E_OK) {
        return { err, object };
    }

    int errCode = statement->Execute(args);
    if (errCode != E_OK) {
        LOG_ERROR("failed,app self can check the SQL, error:0x%{public}x., sql:%{public}s",
            errCode, SqliteUtils::SqlAnonymous(sql).c_str());
        err.code = errCode;
        err.msg = statement->GetLastErrorMsg();
        return { err, object };
    }

    if (sqlType == SqliteUtils::STATEMENT_INSERT) {
        int64_t outValue = statement->Changes() > 0 ? statement->LastInsertRowId() : -1;
        return { err, ValueObject(outValue) };
    }

    if (sqlType == SqliteUtils::STATEMENT_UPDATE) {
        int outValue = statement->Changes();
        return { err, ValueObject(outValue) };
    }

    if (sqlType == SqliteUtils::STATEMENT_PRAGMA) {
        if (statement->GetColumnCount() == 1) {
            auto [code, value] = statement->GetColumn(0);
            err.code = code;
            return { err, value };
        }
    }

    if (sqlType == SqliteUtils::STATEMENT_DDL) {
        HandleSchemaDDL(statement);
    }
    return { err, object };
}

std::pair<int32_t, Results> TransDB::ExecuteExt(const std::string &sql, const Values &args)
{
    int sqlType = SqliteUtils::GetSqlStatementType(sql, dbType_);
    if (!SqliteUtils::IsSupportSqlForExecute(sqlType) && !SqliteUtils::IsSpecial(sqlType)) {
        LOG_ERROR("Not support the sql:app self can check the SQL");
        return { E_INVALID_ARGS, -1 };
    }
    auto [err, statement] = GetStatement(sql);
    if (err.code != E_OK || statement == nullptr) {
        return { err.code != E_OK ? err.code : E_ERROR, -1 };
    }
    std::vector<ValuesBucket> rows;
    std::tie(err.code, rows) = statement->ExecuteForRows(args, ReturningConfig::DEFAULT_RETURNING_COUNT);
    Results result;
    std::tie(err.code, result) = GenerateResult(err.code, statement, std::move(rows),
        sqlType == SqliteUtils::STATEMENT_INSERT || sqlType == SqliteUtils::STATEMENT_UPDATE);
    if (err.code != E_OK) {
        LOG_ERROR("failed,app self can check the SQL, error:0x%{public}x.", err.code);
        return { err.code, result };
    }
    if (sqlType == SqliteUtils::STATEMENT_DDL) {
        HandleSchemaDDL(statement);
    }
    return { err.code, result };
}

void TransDB::HandleSchemaDDL(std::shared_ptr<Statement> statement)
{
    if (statement == nullptr) {
        return;
    }
    statement->Reset();
    statement->Prepare("PRAGMA schema_version");
    auto [prepareErr, version] = statement->ExecuteForValue();
    if (vSchema_ < static_cast<int64_t>(version)) {
        LOG_INFO("db:%{public}s exe DDL schema<%{public}" PRIi64 "->%{public}" PRIi64 ">",
            SqliteUtils::Anonymous(path_).c_str(), vSchema_, static_cast<int64_t>(version));
        vSchema_ = version;
    }
}

int TransDB::GetVersion(int &version)
{
    return E_NOT_SUPPORT;
}

int TransDB::SetVersion(int version)
{
    return E_NOT_SUPPORT;
}

int TransDB::Sync(const SyncOption &option, const std::vector<std::string> &tables, const AsyncDetail &async)
{
    if (option.mode != TIME_FIRST || tables.empty()) {
        return E_INVALID_ARGS;
    }
    return RdbStore::Sync(option, tables, async);
}

std::pair<RdbErr, std::shared_ptr<Statement>> TransDB::GetStatement(
    const std::string &sql, const std::string &returningSql) const
{
    auto connection = conn_.lock();
    if (connection == nullptr) {
        return { RdbErr{ E_ALREADY_CLOSED }, nullptr };
    }
    auto result = connection->CreateStatement(sql, connection, returningSql);
    if (result.first != E_OK || result.second == nullptr) {
        return { RdbErr{ result.first != E_OK ? result.first : E_ERROR, connection->GetLastErrorMsg() }, nullptr };
    }
    return { RdbErr{ E_OK }, result.second };
}

std::pair<int32_t, Results> TransDB::GenerateResult(int32_t code, std::shared_ptr<Statement> statement,
    std::vector<ValuesBucket> &&returningValues, bool isDML, int32_t rowIndex)
{
    Results result{ -1 };
    if (statement == nullptr) {
        return { E_ALREADY_CLOSED, result };
    }
    // There are no data changes in other scenarios
    if (code == E_OK) {
        std::shared_ptr<ResultSet> resultSet =
            std::make_shared<CacheResultSet>(std::move(returningValues), rowIndex);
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

#define LOG_TAG "TransactionImpl"

#include "transaction_impl.h"

#include "logger.h"
#include "rdb_audit_logger.h"
#include "rdb_errno.h"
#include "rdb_store.h"
#include "rdb_trace.h"
#include "trans_db.h"
#include "rdb_perfStat.h"
#include "sqlite_utils.h"

using namespace OHOS::Rdb;
namespace OHOS::NativeRdb {
using PerfStat = DistributedRdb::PerfStat;

__attribute__((used))
const int32_t TransactionImpl::regCreator_ = Transaction::RegisterCreator(TransactionImpl::Create);

TransactionImpl::TransactionImpl(std::shared_ptr<Connection> connection, const std::string &path, bool auditEnabled)
    : path_(path), connection_(std::move(connection)), auditLoggerHolder_(RdbAuditLogger::Create(auditEnabled)),
      auditLogger_(*auditLoggerHolder_)
{
    seqId_ = PerfStat::GenerateId();
    PerfStat perfStat(path_, "", PerfStat::Step::STEP_TRANS_START, seqId_);
}

TransactionImpl::~TransactionImpl()
{
    // If the user does not commit the transaction, the next time using this connection to create the transaction will
    // fail. Here, we attempt to roll back during the transaction object decomposition to prevent this situation
    // from happening.
    PerfStat perfStat(path_, "", PerfStat::Step::STEP_TRANS_END, seqId_);
    if (connection_ == nullptr) {
        return;
    }
    Rollback();
}

std::pair<int32_t, std::shared_ptr<Transaction>> TransactionImpl::Create(
    int32_t type, std::shared_ptr<Connection> connection, const std::string &path, bool auditEnabled)
{
    auto trans = std::make_shared<TransactionImpl>(std::move(connection), path, auditEnabled);
    if (trans == nullptr) {
        return { E_ERROR, nullptr };
    }
    auto errorCode = trans->Begin(type);
    if (errorCode != E_OK) {
        LOG_ERROR("Transaction begin failed, errorCode=%{public}d", errorCode);
        return { errorCode, nullptr };
    }
    return { E_OK, trans };
}

std::unique_ptr<SqlTimeoutGuard> TransactionImpl::MakeGuard(int64_t timeoutMs)
{
    if (timeoutMs <= 0) {
        return nullptr;
    }
    auto conn = GetConnection();
    if (conn == nullptr) {
        return nullptr;
    }
    auto guard = std::make_unique<SqlTimeoutGuard>(timeoutMs);
    guard->SetConnection(conn);
    return guard;
}

std::string TransactionImpl::GetBeginSql(int32_t type)
{
    if (type < TransactionType::DEFERRED || type >= static_cast<int32_t>(TransactionType::TRANS_BUTT)) {
        LOG_ERROR("invalid type=%{public}d", type);
        return {};
    }
    return BEGIN_SQLS[type];
}

int32_t TransactionImpl::Begin(int32_t type)
{
    std::lock_guard lock(mutex_);
    store_ = std::make_shared<TransDB>(connection_, path_);
    if (store_ == nullptr) {
        return E_ERROR;
    }
    auto beginSql = GetBeginSql(type);
    if (beginSql.empty()) {
        CloseInner();
        return E_INVALID_ARGS;
    }
    auto [errorCode, statement] = connection_->CreateStatement(beginSql, connection_);
    if (errorCode != E_OK) {
        LOG_ERROR("create statement failed, errorCode=%{public}d", errorCode);
        CloseInner();
        return errorCode;
    }
    errorCode = statement->Execute(std::vector<ValueObject>{});
    if (errorCode != E_OK) {
        LOG_ERROR("statement execute failed, errorCode=%{public}d", errorCode);
        CloseInner();
        return errorCode;
    }
    auditLogger_.OnTransactionEvent(path_, "BEGIN", E_OK);
    return E_OK;
}

RdbErr TransactionImpl::CommitWithDetail()
{
    LOG_DEBUG("Commit start %{public}s}", SqliteUtils::Anonymous(path_).c_str());
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    std::lock_guard lock(mutex_);
    PerfStat perfStat(path_, "", PerfStat::Step::STEP_TRANS_END, seqId_);
    if (connection_ == nullptr) {
        LOG_ERROR("connection already closed");
        return RdbErr{ E_ALREADY_CLOSED };
    }
    RdbErr err;
    auto [errorCode, statement] = connection_->CreateStatement(COMMIT_SQL, connection_);
    if (errorCode != E_OK) {
        LOG_ERROR("create statement failed, errorCode=%{public}d", errorCode);
        err.code = errorCode;
        err.msg = connection_->GetLastErrorMsg();
        CloseInner(false);
        return err;
    }

    errorCode = statement->Execute(std::vector<ValueObject>{});
    if (errorCode != E_OK) {
        LOG_ERROR("statement execute failed, errorCode=%{public}d", errorCode);
        err.code = errorCode;
        err.msg = statement->GetLastErrorMsg();
        CloseInner(false);
        return err;
    }
    CloseInner();
    auditLogger_.OnTransactionEvent(path_, "COMMIT", E_OK);
    return RdbErr{ E_OK };
}

RdbErr TransactionImpl::RollbackWithDetail()
{
    LOG_DEBUG("Rollback start %{public}s}", SqliteUtils::Anonymous(path_).c_str());
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    std::lock_guard lock(mutex_);
    PerfStat perfStat(path_, "", PerfStat::Step::STEP_TRANS_END, seqId_);
    if (connection_ == nullptr) {
        LOG_ERROR("connection already closed");
        return RdbErr{ E_ALREADY_CLOSED };
    }
    RdbErr err;
    auto [errorCode, statement] = connection_->CreateStatement(ROLLBACK_SQL, connection_);
    if (errorCode != E_OK) {
        LOG_ERROR("create statement failed, errorCode=%{public}d", errorCode);
        err.code = errorCode;
        err.msg = connection_->GetLastErrorMsg();
        CloseInner(false);
        auditLogger_.OnTransactionEvent(path_, "ROLLBACK", errorCode);
        return err;
    }

    errorCode = statement->Execute(std::vector<ValueObject>{});
    if (errorCode != E_OK) {
        LOG_ERROR("statement execute failed, errorCode=%{public}d", errorCode);
        err.code = errorCode;
        err.msg = statement->GetLastErrorMsg();
        CloseInner(false);
        auditLogger_.OnTransactionEvent(path_, "ROLLBACK", errorCode);
        return err;
    }
    CloseInner();
    auditLogger_.OnTransactionEvent(path_, "ROLLBACK", E_OK);
    return err;
}

int32_t TransactionImpl::CloseInner(bool connRecycle)
{
    std::lock_guard lock(mutex_);
    store_ = nullptr;
    if (connection_ != nullptr) {
        connection_->SetIsRecyclable(connRecycle);
    }
    connection_ = nullptr;
    for (auto &resultSet : resultSets_) {
        auto sp = resultSet.lock();
        if (sp != nullptr) {
            sp->Close();
        }
    }
    return E_OK;
}

int32_t TransactionImpl::Close()
{
    return CloseInner();
}

std::shared_ptr<RdbStore> TransactionImpl::GetStore()
{
    std::lock_guard lock(mutex_);
    return store_;
}

std::shared_ptr<Connection> TransactionImpl::GetConnection()
{
    std::lock_guard lock(mutex_);
    return connection_;
}

std::pair<int32_t, int64_t> TransactionImpl::BatchInsert(const std::string &table, const Rows &rows)
{
    PerfStat perfStat(path_, "", PerfStat::Step::STEP_TRANS, seqId_, rows.size());
    auto store = GetStore();
    if (store == nullptr) {
        LOG_ERROR("transaction already close");
        return { E_ALREADY_CLOSED, -1 };
    }
    int64_t insertRows{};
    auto errorCode = store->BatchInsert(insertRows, table, rows);
    if (errorCode == E_OK) {
        AuditSql("BatchInsert", table, insertRows);
    }
    return { errorCode, insertRows };
}

void TransactionImpl::AddResultSet(std::weak_ptr<ResultSet> resultSet)
{
    std::lock_guard lock(mutex_);
    resultSets_.push_back(std::move(resultSet));
}

std::pair<RdbErr, int64_t> TransactionImpl::InsertWithDetail(
    const std::string &table, const Row &row, const InsertConfig &config)
{
    PerfStat perfStat(path_, "", PerfStat::Step::STEP_TRANS, seqId_);
    auto store = GetStore();
    if (store == nullptr) {
        LOG_ERROR("transaction already close");
        return { RdbErr{ E_ALREADY_CLOSED }, -1 };
    }
    auto guard = MakeGuard(config.timeoutMs);
    auto result = store->InsertWithDetail(table, row, config);
    if (result.first.code == E_SQLITE_INTERRUPT) {
        CloseInner(true);
    }
    if (result.first.code == E_OK && result.second > 0) {
        AuditSql("INSERT", table, 1);
    }
    return result;
}

std::pair<RdbErr, int64_t> TransactionImpl::BatchInsertWithDetail(const std::string &table, const RefRows &rows)
{
    PerfStat perfStat(path_, "", PerfStat::Step::STEP_TRANS, seqId_, rows.RowSize());
    auto store = GetStore();
    if (store == nullptr) {
        LOG_ERROR("transaction already close");
        return { RdbErr{ E_ALREADY_CLOSED }, -1 };
    }
    auto result = store->BatchInsertWithDetail(table, rows);
    if (result.first.code == E_OK) {
        AuditSql("BatchInsert", table, result.second);
    }
    return result;
}

std::pair<RdbErr, Results> TransactionImpl::BatchInsertWithDetail(
    const std::string &table, const RefRows &rows, const BatchInsertConfig &config)
{
    PerfStat perfStat(path_, "", PerfStat::Step::STEP_TRANS, seqId_, rows.RowSize());
    auto store = GetStore();
    if (store == nullptr) {
        LOG_ERROR("transaction already close");
        return { RdbErr{ E_ALREADY_CLOSED }, -1 };
    }
    auto guard = MakeGuard(config.timeoutMs);
    auto result = store->BatchInsertWithDetail(table, rows, config);
    if (result.first.code == E_SQLITE_INTERRUPT) {
        CloseInner(true);
    }
    if (result.first.code == E_OK && result.second.changed > 0) {
        AuditSql("BatchInsert", table, result.second.changed);
    }
    return result;
}

std::pair<RdbErr, Results> TransactionImpl::UpdateWithDetail(
    const Row &row, const AbsRdbPredicates &predicates, const UpdateConfig &config)
{
    PerfStat perfStat(path_, "", PerfStat::Step::STEP_TRANS, seqId_);
    auto store = GetStore();
    if (store == nullptr) {
        LOG_ERROR("transaction already close");
        return { RdbErr{ E_ALREADY_CLOSED }, -1 };
    }
    auto guard = MakeGuard(config.timeoutMs);
    auto result = store->UpdateWithDetail(row, predicates, config);
    if (result.first.code == E_SQLITE_INTERRUPT) {
        CloseInner(true);
    }
    if (result.first.code == E_OK) {
        AuditSql("UPDATE", predicates.GetTableName(), result.second.changed);
    }
    return result;
}

std::pair<RdbErr, Results> TransactionImpl::DeleteWithDetail(
    const AbsRdbPredicates &predicates, const DeleteConfig &config)
{
    PerfStat perfStat(path_, "", PerfStat::Step::STEP_TRANS, seqId_);
    auto store = GetStore();
    if (store == nullptr) {
        LOG_ERROR("transaction already close");
        return { RdbErr{ E_ALREADY_CLOSED }, -1 };
    }
    auto guard = MakeGuard(config.timeoutMs);
    auto result = store->DeleteWithDetail(predicates, config);
    if (result.first.code == E_SQLITE_INTERRUPT) {
        CloseInner(true);
    }
    if (result.first.code == E_OK) {
        AuditSql("DELETE", predicates.GetTableName(), result.second.changed);
    }
    return result;
}

void TransactionImpl::AuditSql(const std::string &op, const std::string &tbl, int64_t rows)
{
    auditLogger_.OnSqlAudit(path_, op, tbl, rows);
}

std::shared_ptr<ResultSet> TransactionImpl::QueryByStep(
    const std::string &sql, const Values &args, const QueryOptions &options, const QueryConfig &config)
{
    PerfStat perfStat(path_, "", PerfStat::Step::STEP_TRANS, seqId_);
    auto store = GetStore();
    if (store == nullptr) {
        LOG_ERROR("transaction already close");
        return nullptr;
    }
    auto guard = MakeGuard(config.timeoutMs);
    auto resultSet = store->QueryByStep(sql, args, options, config);
    if (resultSet != nullptr) {
        AddResultSet(resultSet);
    }
    return resultSet;
}

std::shared_ptr<ResultSet> TransactionImpl::QueryByStep(
    const AbsRdbPredicates &predicates, const Fields &columns, const QueryOptions &options, const QueryConfig &config)
{
    PerfStat perfStat(path_, "", PerfStat::Step::STEP_TRANS, seqId_);
    auto store = GetStore();
    if (store == nullptr) {
        LOG_ERROR("transaction already close");
        return nullptr;
    }
    auto guard = MakeGuard(config.timeoutMs);
    auto resultSet = store->QueryByStep(predicates, columns, options);
    if (resultSet != nullptr) {
        AddResultSet(resultSet);
    }
    return resultSet;
}

std::pair<RdbErr, ValueObject> TransactionImpl::ExecuteWithDetail(
    const std::string &sql, const Values &args, const ExecuteConfig &config)
{
    PerfStat perfStat(path_, "", PerfStat::Step::STEP_TRANS, seqId_);
    auto store = GetStore();
    if (store == nullptr) {
        LOG_ERROR("transaction already close");
        return { RdbErr{ E_ALREADY_CLOSED }, ValueObject() };
    }
    auto guard = MakeGuard(config.timeoutMs);
    auto result = store->ExecuteWithDetail(sql, args, 0, config);
    if (result.first.code == E_SQLITE_INTERRUPT) {
        CloseInner(true);
    }
    return result;
}

std::pair<int32_t, Results> TransactionImpl::ExecuteExt(
    const std::string &sql, const Values &args, const ExecuteConfig &config)
{
    auto store = GetStore();
    if (store == nullptr) {
        LOG_ERROR("transaction already close");
        return { E_ALREADY_CLOSED, -1 };
    }
    auto guard = MakeGuard(config.timeoutMs);
    auto result = store->ExecuteExt(sql, args);
    if (result.first == E_SQLITE_INTERRUPT) {
        CloseInner(true);
    }
    return result;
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
#define LOG_TAG "ValueObject"
#include "value_object.h"

#include <iostream>
#include <limits>
#include <sstream>

#include "logger.h"
#include "rdb_errno.h"
#include "sqlite_utils.h"

namespace OHOS {
namespace NativeRdb {
using namespace OHOS::Rdb;
ValueObject::ValueObject()
{
}

ValueObject::ValueObject(Type val) noexcept : value(std::move(val))
{
}

ValueObject::ValueObject(ValueObject &&val) noexcept
{
    if (this == &val) {
        return;
    }
    value = std::move(val.value);
}

ValueObject::ValueObject(const ValueObject &val)
{
    if (this == &val) {
        return;
    }
    value = val.value;
}

ValueObject::~ValueObject()
{
}

ValueObject::ValueObject(int val) : value(static_cast<int64_t>(val))
{
}

ValueObject::ValueObject(int64_t val) : value(val)
{
}

ValueObject::ValueObject(double val) : value(val)
{
}

ValueObject::ValueObject(bool val) : value(val)
{
}

ValueObject::ValueObject(std::string val) : value(std::move(val))
{
}

ValueObject::ValueObject(const char *val) : ValueObject(val ? std::string(val) : std::string())
{
    if (val == nullptr) {
        LOG_WARN("val is nullptr");
    }
}

ValueObject::ValueObject(const std::vector<uint8_t> &val) : value(val)
{
}

ValueObject::ValueObject(ValueObject::Asset val) : value(std::move(val))
{
}

ValueObject::ValueObject(ValueObject::Assets val) : value(std::move(val))
{
}

ValueObject::ValueObject(ValueObject::BigInt val) : value(std::move(val))
{
}

ValueObject::ValueObject(ValueObject::FloatVector val) : value(std::move(val))
{
}

ValueObject &ValueObject::operator=(ValueObject &&val) noexcept
{
    if (this == &val) {
        return *this;
    }
    value = std::move(val.value);
    return *this;
}

ValueObject &ValueObject::operator=(const ValueObject &val)
{
    if (this == &val) {
        return *this;
    }
    value = val.value;
    return *this;
}

ValueObjectType ValueObject::GetType() const
{
    return ValueObjectType(value.index());
}

int ValueObject::GetInt(int &val) const
{
    int64_t value = 0;
    auto ret = Get(value);
    val = value;
    return ret;
}

int ValueObject::GetLong(int64_t &val) const
{
    return Get(val);
}

int ValueObject::GetDouble(double &val) const
{
    return Get(val);
}

int ValueObject::GetBool(bool &val) const
{
    return Get(val);
}

int ValueObject::GetString(std::string &val) const
{
    if (Get(val) == E_OK) {
        return E_OK;
    }
    double ftmp;
    if (Get(ftmp) == E_OK) {
        val = std::to_string(ftmp);
        return E_OK;
    }

    int64_t itmp;
    if (Get(itmp) == E_OK) {
        val = std::to_string(itmp);
        return E_OK;
    }

    bool btmp;
    if (Get(btmp) == 0) {
        val = std::to_string(btmp);
        return E_OK;
    }
    return E_INVALID_OBJECT_TYPE;
}

int ValueObject::GetBlob(std::vector<uint8_t> &val) const
{
    return Get(val);
}

int ValueObject::GetAsset(Asset &val) const
{
    return Get(val);
}

int ValueObject::GetAssets(Assets &val) const
{
    return Get(val);
}

ValueObject::operator int() const
{
    return static_cast<int>(operator int64_t());
}

ValueObject::operator int64_t() const
{
    int64_t val = 0L;
    int type = static_cast<int>(value.index());
    if (type == ValueObject::TYPE_INT) {
        val = std::get<int64_t>(value);
    } else if (type == ValueObject::TYPE_DOUBLE) {
        val = int64_t(std::get<double>(value));
    } else if (type == ValueObject::TYPE_BOOL) {
        val = std::get<bool>(value);
    } else if (type == ValueObject::TYPE_STRING) {
        auto temp = std::get<std::string>(value);
        val = temp.empty() ? 0L : int64_t(strtoll(temp.c_str(), nullptr, 0));
    }
    return val;
}

ValueObject::operator double() const
{
    double val = 0.0L;
    size_t type = value.index();
    if (type == ValueObject::TYPE_INT) {
        val = double(std::get<int64_t>(value));
    } else if (type == ValueObject::TYPE_DOUBLE) {
        val = std::get<double>(value);
    } else if (type == ValueObject::TYPE_BOOL) {
        val = std::get<bool>(value);
    } else if (type == ValueObject::TYPE_STRING) {
        auto temp = std::get<std::string>(value);
        val = temp.empty() ? 0.0 : double(strtod(temp.c_str(), nullptr));
    }
    return val;
}

ValueObject::operator bool() const
{
    bool val = false;
    int type = value.index();
    if (type == ValueObject::TYPE_INT) {
        val = std::get<int64_t>(value) != 0;
    } else if (type == ValueObject::TYPE_DOUBLE) {
        val = static_cast<int64_t>(std::get<double>(value)) != 0;
    } else if (type == ValueObject::TYPE_BOOL) {
        val = std::get<bool>(value);
    } else if (type == ValueObject::TYPE_STRING) {
        auto temp = std::get<std::string>(value);
        val = (temp != "0");
    }
    return val;
}

static int32_t GetPrecision(double val)
{
    int max = std::numeric_limits<double>::max_digits10;
    int precision = 0;
    val = val - int64_t(val);
    for (int i = 0; i < max; ++i) {
        // Loop to multiply the decimal part of val by 10 until it is no longer a decimal
        val *= 10;
        if (int64_t(val) > 0) {
            precision = i + 1;
        }
        val -= int64_t(val);
    }
    return precision;
}

ValueObject::operator std::string() const
{
    std::string val;
    int type = static_cast<int>(value.index());
    if (type == ValueObject::TYPE_INT) {
        auto temp = std::get<int64_t>(value);
        val = std::to_string(temp);
    } else if (type == ValueObject::TYPE_BOOL) {
        val = std::get<bool>(value) ? "1" : "0";
    } else if (type == ValueObject::TYPE_DOUBLE) {
        double temp = std::get<double>(value);
        std::ostringstream os;
        os.setf(std::ios::fixed);
        os.precision(GetPrecision(temp));
        if (os << temp) {
            val = os.str();
        }
    } else if (type == ValueObject::TYPE_STRING) {
        val = std::get<std::string>(value);
    }
    return val;
}

ValueObject::operator Blob() const
{
    Blob val;
    int type = static_cast<int>(value.index());
    if (type == ValueObject::TYPE_BLOB) {
        val = std::get<std::vector<uint8_t>>(value);
    } else if (type == ValueObject::TYPE_STRING) {
        auto temp = std::get<std::string>(value);
        val.assign(temp.begin(), temp.end());
    }
    return val;
}

ValueObject::operator Asset() const
{
    auto val = std::get_if<Asset>(&value);
    if (val == nullptr) {
        return {};
    }
    return *val;
}

ValueObject::operator Assets() const
{
    auto val = std::get_if<Assets>(&value);
    if (val == nullptr) {
        return {};
    }
    return *val;
}

ValueObject::operator FloatVector() const
{
    auto val = std::get_if<FloatVector>(&value);
    if (val == nullptr) {
        return {};
    }
    return *val;
}

ValueObject::operator BigInt() const
{
    auto val = std::get_if<BigInt>(&value);
    if (val == nullptr) {
        return {};
    }
    return *val;
}

int ValueObject::GetVecs(FloatVector &val) const
{
    return Get(val);
}

template<class T>
int ValueObject::Get(T &output) const
{
    const T *v = std::get_if<T>(&value);
    if (v == nullptr) {
        return E_INVALID_OBJECT_TYPE;
    }
    output = static_cast<T>(*v);
    return E_OK;
}

bool ValueObject::operator<(const ValueObject &rhs) const
{
    if (GetType() != rhs.GetType()) {
        return GetType() < rhs.GetType();
    }

    bool result = true;
    switch (GetType()) {
        case TYPE_NULL:
            result = false;
            break;
        case TYPE_INT:
            result = int64_t(*this) < int64_t(rhs);
            break;
        case TYPE_DOUBLE:
            result = double(*this) < double(rhs);
            break;
        case TYPE_STRING:
            result = std::string(*this) < std::string(rhs);
            break;
        case TYPE_BOOL:
            result = bool(*this) < bool(rhs);
            break;
        case TYPE_BLOB:
            result = Blob(*this) < Blob(rhs);
            break;
        case TYPE_ASSET:
            result = Asset(*this) < Asset(rhs);
            break;
        case TYPE_ASSETS:
            result = Assets(*this) < Assets(rhs);
            break;
        case TYPE_VECS:
            result = FloatVector(*this) < FloatVector(rhs);
            break;
        case TYPE_BIGINT:
            result = BigInt(*this) < BigInt(rhs);
            break;
        default:
            break;
    }
    return result;
}

bool ValueObject::operator==(const ValueObject &rhs) const
{
    return !(rhs < *this || *this < rhs);
}

bool ValueObject::operator!=(const ValueObject &rhs) const
{
    return (rhs < *this || *this < rhs);
}
} // namespace NativeRdb
} // namespace OHOS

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

#define LOG_TAG "RdbSqlUtils"
#include "rdb_sql_utils.h"

#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <regex>

#include "acl.h"
#include "logger.h"
#include "rdb_errno.h"
#include "rdb_fault_hiview_reporter.h"
#include "rdb_platform.h"
#include "sqlite_sql_builder.h"
#include "sqlite_utils.h"

namespace OHOS {
using namespace Rdb;
namespace NativeRdb {
using namespace OHOS::DATABASE_UTILS;
const int32_t FIELDS_LIMIT = 4;
bool RdbSqlUtils::RenameFile(const std::string &srcFile, const std::string &destFile)
{
    return SqliteUtils::RenameFile(srcFile, destFile);
}

int RdbSqlUtils::CreateDirectory(const std::string &databaseDir)
{
    std::string tempDirectory = databaseDir;
    std::vector<std::string> directories;

    size_t pos = tempDirectory.find('/');
    while (pos != std::string::npos) {
        std::string directory = tempDirectory.substr(0, pos);
        directories.push_back(directory);
        tempDirectory = tempDirectory.substr(pos + 1);
        pos = tempDirectory.find('/');
    }
    directories.push_back(tempDirectory);

    std::string databaseDirectory;
    for (const std::string &directory : directories) {
        databaseDirectory = databaseDirectory + "/" + directory;
        if (access(databaseDirectory.c_str(), F_OK) != 0) {
            int ret = CreateSingleDirectory(databaseDirectory);
            if (ret != E_OK) {
                return ret;
            }
            // Set the default ACL attribute to the database root directory to ensure that files created by the server
            // also have permission to operate on the client side.
            Acl aclDefault(databaseDirectory, Acl::ACL_XATTR_DEFAULT);
            aclDefault.SetDefaultGroup(GetAppUid(), Acl::R_RIGHT | Acl::W_RIGHT);
        }
    }
    return E_OK;
}

int RdbSqlUtils::CreateSingleDirectory(const std::string &databaseDirectory)
{
    if (MkDir(databaseDirectory)) {
        if (errno == EEXIST) {
            return E_OK;
        }
        LOG_ERROR("failed to mkdir errno[%{public}d] %{public}s, parent dir modes: %{public}s", errno,
            SqliteUtils::Anonymous(databaseDirectory).c_str(),
            SqliteUtils::GetParentModes(databaseDirectory).c_str());
        RdbFaultHiViewReporter::ReportFault(RdbFaultEvent(RdbFaultType::FT_EX_FILE, E_CREATE_FOLDER_FAIL,
            RdbFaultType::BUNDLE_NAME_COMMON, "failed to mkdir errno[ " + std::to_string(errno) + "],"
            + databaseDirectory + "parent dir modes:" + SqliteUtils::GetParentModes(databaseDirectory)));
        return E_CREATE_FOLDER_FAIL;
    }
    return E_OK;
}

std::pair<std::string, int> RdbSqlUtils::GetCustomDatabasePath(
    const std::string &rootDir, const std::string &name, const std::string &customDir)
{
    std::string databasePath;
    databasePath.append(rootDir).append("/").append(customDir).append("/").append(name);

    struct stat fileStat;
    if (stat(databasePath.c_str(), &fileStat) != 0) {
        LOG_ERROR("File state error. path: %{public}s, errno: %{public}d",
            SqliteUtils::Anonymous(databasePath).c_str(), errno);
        return std::make_pair("", E_INVALID_FILE_PATH);
    }
    return std::make_pair(databasePath, E_OK);
}

/**
 * @brief get custom data base path.
 */
std::pair<std::string, int> RdbSqlUtils::GetDefaultDatabasePath(
    const std::string &baseDir, const std::string &name, const std::string &customDir)
{
    int errorCode = E_OK;
    if (customDir.empty()) {
        return std::make_pair(GetDefaultDatabasePath(baseDir, name, errorCode), errorCode);
    }

    std::string databaseDir;
    databaseDir.append(baseDir).append("/rdb/").append(customDir);

    errorCode = CreateDirectory(databaseDir);
    if (errorCode != E_OK) {
        LOG_ERROR("failed errno[%{public}d] baseDir : %{public}s name : %{public}s customDir : %{public}s", errno,
            SqliteUtils::Anonymous(baseDir).c_str(), SqliteUtils::Anonymous(name).c_str(),
            SqliteUtils::Anonymous(customDir).c_str());
    }
    return std::make_pair(databaseDir.append("/").append(name), errorCode);
}

/**
 * Get and Check default path.
 */
std::string RdbSqlUtils::GetDefaultDatabasePath(const std::string &baseDir, const std::string &name, int &errorCode)
{
    std::string databaseDir = baseDir + "/rdb";
    errorCode = CreateDirectory(databaseDir);
    if (errorCode != E_OK) {
        LOG_ERROR("failed errno[%{public}d] baseDir : %{public}s name : %{public}s", errno,
            SqliteUtils::Anonymous(baseDir).c_str(), SqliteUtils::Anonymous(name).c_str());
    }
    return databaseDir.append("/").append(name);
}

std::string RdbSqlUtils::GetDataBaseDirFromRealPath(
    const std::string &path, bool persist, const std::string &customDir, const std::string &name)
{
    if (!persist) {
        return path;
    }
    if (path.empty() || name.empty()) {
        return "";
    }
    size_t lastSlash = path.find_last_of('/');
    if (lastSlash == std::string::npos) {
        return "";
    }
    if (path.substr(lastSlash + 1) != name) {
        return "";
    }
    std::string dir = path.substr(0, lastSlash);

    if (!customDir.empty()) {
        std::string customSeg = "/" + customDir;
        size_t segLen = customSeg.length();
        if (dir.length() >= segLen && dir.substr(dir.length() - segLen) == customSeg) {
            dir = dir.substr(0, dir.length() - segLen);
        } else {
            return "";
        }
    }
    const std::string rdbSeg = "/rdb";
    size_t rdbLen = rdbSeg.length();
    if (dir.length() < rdbLen || dir.substr(dir.length() - rdbLen) != rdbSeg) {
        return "";
    }
    return dir.substr(0, dir.length() - rdbLen);
}

std::string RdbSqlUtils::BuildQueryString(const AbsRdbPredicates &predicates, const std::vector<std::string> &columns)
{
    return SqliteSqlBuilder::BuildQueryString(predicates, columns);
}

std::pair<int, SqlInfo> RdbSqlUtils::GetInsertSqlInfo(const std::string &table, const Row &row, Resolution resolution)
{
    SqlInfo sqlInfo;
    if (table.empty()) {
        return std::make_pair(E_EMPTY_TABLE_NAME, sqlInfo);
    }

    if (row.IsEmpty()) {
        return std::make_pair(E_EMPTY_VALUES_BUCKET, sqlInfo);
    }

    auto conflictClause = SqliteUtils::GetConflictClause(static_cast<int>(resolution));
    if (conflictClause == nullptr) {
        return std::make_pair(E_INVALID_CONFLICT_FLAG, sqlInfo);
    }
    std::string sql;
    sql.append("INSERT").append(conflictClause).append(" INTO ").append(table).append("(");
    size_t bindArgsSize = row.values_.size();
    std::vector<ValueObject> bindArgs;
    bindArgs.reserve(bindArgsSize);
    const char *split = "";
    for (const auto &[key, val] : row.values_) {
        sql.append(split).append(key);
        if (val.GetType() == ValueObject::TYPE_ASSETS && resolution == ConflictResolution::ON_CONFLICT_REPLACE) {
            return std::make_pair(E_INVALID_ARGS, sqlInfo);
        }
        SqliteSqlBuilder::UpdateAssetStatus(val, AssetValue::STATUS_INSERT);
        bindArgs.push_back(val); // columnValue
        split = ",";
    }

    sql.append(") VALUES (");
    if (bindArgsSize > 0) {
        sql.append(SqliteSqlBuilder::GetSqlArgs(bindArgsSize));
    }

    sql.append(")");
    sqlInfo.sql = std::move(sql);
    sqlInfo.args = std::move(bindArgs);
    return std::make_pair(E_OK, sqlInfo);
}

std::pair<int, SqlInfo> RdbSqlUtils::GetUpdateSqlInfo(
    const AbsRdbPredicates &predicates, const Row &row, Resolution resolution)
{
    SqlInfo sqlInfo;
    auto table = predicates.GetTableName();
    auto args = predicates.GetBindArgs();
    auto where = predicates.GetWhereClause();
    if (table.empty()) {
        return std::make_pair(E_EMPTY_TABLE_NAME, sqlInfo);
    }

    if (row.IsEmpty()) {
        return std::make_pair(E_EMPTY_VALUES_BUCKET, sqlInfo);
    }

    auto clause = SqliteUtils::GetConflictClause(static_cast<int>(resolution));
    if (clause == nullptr) {
        return std::make_pair(E_INVALID_CONFLICT_FLAG, sqlInfo);
    }
    std::string sql;
    sql.append("UPDATE").append(clause).append(" ").append(table).append(" SET ");
    std::vector<ValueObject> tmpBindArgs;
    size_t tmpBindSize = row.values_.size() + args.size();
    tmpBindArgs.reserve(tmpBindSize);
    const char *split = "";
    for (auto &[key, val] : row.values_) {
        sql.append(split);
        if (val.GetType() == ValueObject::TYPE_ASSETS) {
            sql.append(key).append("=merge_assets(").append(key).append(", ?)"); // columnName
        } else if (val.GetType() == ValueObject::TYPE_ASSET) {
            sql.append(key).append("=merge_asset(").append(key).append(", ?)"); // columnName
        } else {
            sql.append(key).append("=?"); // columnName
        }
        tmpBindArgs.push_back(val); // columnValue
        split = ",";
    }
    if (!where.empty()) {
        sql.append(" WHERE ").append(where);
    }
    tmpBindArgs.insert(tmpBindArgs.end(), args.begin(), args.end());

    sqlInfo.sql = std::move(sql);
    sqlInfo.args = std::move(tmpBindArgs);
    return std::make_pair(E_OK, sqlInfo);
}

std::pair<int, SqlInfo> RdbSqlUtils::GetDeleteSqlInfo(const AbsRdbPredicates &predicates)
{
    SqlInfo sqlInfo;
    auto table = predicates.GetTableName();
    auto where = predicates.GetWhereClause();
    if (table.empty()) {
        return std::make_pair(E_EMPTY_TABLE_NAME, sqlInfo);
    }
    std::string sql;
    sql.append("DELETE FROM ").append(table);
    if (!where.empty()) {
        sql.append(" WHERE ").append(where);
    }
    sqlInfo.sql = std::move(sql);
    sqlInfo.args = predicates.GetBindArgs();
    return std::make_pair(E_OK, sqlInfo);
}

std::pair<int, SqlInfo> RdbSqlUtils::GetQuerySqlInfo(const AbsRdbPredicates &predicates, const Fields &columns)
{
    SqlInfo sqlInfo;
    std::string sql = SqliteSqlBuilder::BuildQueryString(predicates, columns);
    sqlInfo.sql = std::move(sql);
    sqlInfo.args = predicates.GetBindArgs();
    return std::make_pair(E_OK, sqlInfo);
}

bool RdbSqlUtils::IsValidTableName(const std::string &tableName)
{
    if (tableName.empty()) {
        return false;
    }
    std::regex validName("^[a-zA-Z][a-zA-Z0-9_]*(\\.[a-zA-Z][a-zA-Z0-9_]*)?$");
    return std::regex_match(tableName, validName);
}

bool RdbSqlUtils::IsValidFields(const std::vector<std::string> &fields)
{
    if (fields.size() <= 0 || fields.size() > FIELDS_LIMIT) {
        return false;
    }
    std::regex pattern("[\\*, ]");
    for (const auto& field : fields) {
        if (std::regex_search(field, pattern)) {
            return false;
        }
    }
    return true;
}

std::string RdbSqlUtils::Trim(const std::string &str)
{
    auto start = str.find_first_not_of(" \t\n\r\f\v");
    if (start == std::string::npos) {
        return "";
    }
    auto end = str.find_last_not_of(" \t\n\r\f\v");
    return str.substr(start, end - start + 1);
}

std::vector<std::string> RdbSqlUtils::BatchTrim(const std::vector<std::string> &value)
{
    std::vector<std::string> res;
    for (auto str : value) {
        res.push_back(Trim(str));
    }
    return res;
}

bool RdbSqlUtils::IsValidReturningMaxCount(int32_t maxCount)
{
    if (maxCount <= 0 || maxCount > ReturningConfig::MAX_RETURNING_COUNT) {
        LOG_ERROR("illegal maxCount %{public}d.", maxCount);
        return false;
    }
    return true;
}

bool RdbSqlUtils::HasDuplicateAssets(const ValueObject &value)
{
    auto *assets = std::get_if<ValueObject::Assets>(&value.value);
    if (assets == nullptr) {
        return false;
    }
    std::set<std::string> names;
    auto item = assets->begin();
    while (item != assets->end()) {
        if (!names.insert(item->name).second) {
            LOG_ERROR("Duplicate assets! name = %{public}.6s", item->name.c_str());
            return true;
        }
        item++;
    }
    return false;
}

bool RdbSqlUtils::HasDuplicateAssets(const std::vector<ValueObject> &values)
{
    for (auto &val : values) {
        if (HasDuplicateAssets(val)) {
            return true;
        }
    }
    return false;
}

bool RdbSqlUtils::HasDuplicateAssets(const ValuesBucket &value)
{
    for (auto &[key, val] : value.values_) {
        if (HasDuplicateAssets(val)) {
            return true;
        }
    }
    return false;
}

bool RdbSqlUtils::HasDuplicateAssets(const ValuesBuckets &values)
{
    const auto &[fields, vals] = values.GetFieldsAndValues();
    for (const auto &valueObject : *vals) {
        if (HasDuplicateAssets(valueObject)) {
            return true;
        }
    }
    return false;
}
} // namespace NativeRdb
} // namespace OHOS
/*
 * Copyright (c) 2021-2025 Huawei Device Co., Ltd.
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
#define LOG_TAG "ShareBlock"
#include "share_block.h"

#include <unistd.h>

#include <algorithm>

#include "abs_shared_block.h"
#include "logger.h"
#include "shared_block.h"
#include "shared_block_serializer_info.h"
#include "sqlite_errno.h"
#include "sqlite_utils.h"
#include "string_utils.h"
#include "value_object.h"

namespace OHOS {
namespace NativeRdb {
using namespace OHOS::Rdb;

const unsigned int SLEEP_TIME = 1000;
// move to the highest 32 bits of 64 bits number
const int PRINT_RETRY_TIMES = 10;

int SeriAddRow(void *pCtx, int addedRows)
{
    auto *serializer = static_cast<SharedBlockSerializerInfo *>(pCtx);
    return serializer->AddRow(addedRows);
}

int SeriReset(void *pCtx, int startPos)
{
    auto *serializer = static_cast<SharedBlockSerializerInfo *>(pCtx);
    return serializer->Reset(startPos);
}

int SeriFinish(void *pCtx, int addedRows, int totalRows)
{
    auto *serializer = static_cast<SharedBlockSerializerInfo *>(pCtx);
    return serializer->Finish(addedRows, totalRows);
}

int SeriPutString(void *pCtx, int addedRows, int column, const char *text, int size)
{
    auto *serializer = static_cast<SharedBlockSerializerInfo *>(pCtx);
    return serializer->PutString(addedRows, column, text, size);
}

int SeriPutLong(void *pCtx, int addedRows, int column, sqlite3_int64 value)
{
    auto *serializer = static_cast<SharedBlockSerializerInfo *>(pCtx);
    return serializer->PutLong(addedRows, column, value);
}

int SeriPutDouble(void *pCtx, int addedRows, int column, double value)
{
    auto *serializer = static_cast<SharedBlockSerializerInfo *>(pCtx);
    return serializer->PutDouble(addedRows, column, value);
}

int SeriPutBlob(void *pCtx, int addedRows, int column, const void *blob, int len)
{
    auto *serializer = static_cast<SharedBlockSerializerInfo *>(pCtx);
    return serializer->PutBlob(addedRows, column, blob, len);
}

int SeriPutNull(void *pCtx, int addedRows, int column)
{
    auto *serializer = static_cast<SharedBlockSerializerInfo *>(pCtx);
    return serializer->PutNull(addedRows, column);
}

int SeriPutOther(void *pCtx, int addedRows, int column)
{
    auto *serializer = static_cast<SharedBlockSerializerInfo *>(pCtx);
    return serializer->PutOther(addedRows, column);
}

int FillSharedBlockOpt(SharedBlockInfo *info, sqlite3_stmt *stmt, int retryTime)
{
    SharedBlockSerializerInfo serializer(info->sharedBlock, stmt, info->columnNum, info->startPos);
    Sqlite3SharedBlockMethods sqliteBlock =
        (info->sharedBlock != nullptr)
            ? Sqlite3SharedBlockMethods{ 1, &serializer, info->isCountAllRows, info->startPos, info->requiredPos,
                  SeriAddRow, SeriReset, SeriFinish, SeriPutString, SeriPutLong, SeriPutDouble, SeriPutBlob,
                  SeriPutNull, SeriPutOther }
            : Sqlite3SharedBlockMethods{ 1, &serializer, true, 0, 0, DefAddRow, DefReset, DefFinish, DefPutString,
                  DefPutLong, DefPutDouble, DefPutBlob, DefPutNull, DefPutOther };

    auto db = sqlite3_db_handle(stmt);
    int cfgErr = sqlite3_db_config(db, SQLITE_DBCONFIG_SET_SHAREDBLOCK, stmt, &sqliteBlock);
    if (cfgErr != SQLITE_OK) {
        LOG_ERROR("set sqlite shared block methods error. err=%{public}d, errno=%{public}d", cfgErr, errno);
        return SQLiteError::ErrNo(cfgErr);
    }
    int retryCount = 0;
    int errCode = SQLITE_OK;
    while (true) {
        errCode = sqlite3_step(stmt);
        if (errCode == SQLITE_LOCKED || errCode == SQLITE_BUSY) {
            LOG_WARN("Database locked, retrying errCode=%{public}d, errno=%{public}d retryCount=%{public}d", errCode,
                errno, retryCount);
            if (retryCount < retryTime) {
                usleep(SLEEP_TIME);
                retryCount++;
                continue;
            }
        }
        break;
    }
    info->totalRows = serializer.GetTotalRows();
    info->startPos = serializer.GetStartPos();
    info->addedRows = serializer.GetAddedRows();
    info->isFull = serializer.IsFull();

    if (errCode == SQLITE_DONE || errCode == SQLITE_ROW) {
        errCode = SQLITE_OK;
    }

    cfgErr = sqlite3_db_config(db, SQLITE_DBCONFIG_SET_SHAREDBLOCK, stmt, nullptr);
    if (cfgErr != SQLITE_OK || errCode != SQLITE_OK || retryCount > PRINT_RETRY_TIMES) {
        LOG_ERROR("failed, cfgErr=%{public}d errCode=%{public}d retry=%{public}d", cfgErr, errCode, retryCount);
    }
    return SQLiteError::ErrNo(errCode);
}

int FillSharedBlock(SharedBlockInfo *info, sqlite3_stmt *stmt, int retryTime)
{
    int retryCount = 0;
    info->totalRows = info->addedRows = 0;
    bool isFull = false;
    bool hasException = false;
    auto fillRow = info->sharedBlock == nullptr ? DefFillRow : FillRow;
    while (!hasException && (!isFull || info->isCountAllRows)) {
        int err = sqlite3_step(stmt);
        if (err == SQLITE_ROW) {
            retryCount = 0;
            info->totalRows += 1;
            if (info->startPos >= info->totalRows || isFull) {
                continue;
            }
            fillRow(info, stmt);
            isFull = info->isFull;
            hasException = info->hasException;
        } else if (err == SQLITE_DONE) {
            LOG_WARN("Processed all rows.");
            break;
        } else if (err == SQLITE_LOCKED || err == SQLITE_BUSY) {
            LOG_WARN("Database locked, retrying");
            if (retryCount >= retryTime) {
                LOG_ERROR("Bailing on database busy retry.");
                hasException = true;
                return E_DATABASE_BUSY;
            } else {
                usleep(SLEEP_TIME);
                retryCount++;
            }
        } else {
            hasException = true;
            return SQLiteError::ErrNo(err);
        }
    }
    return E_OK;
}

void FillRow(SharedBlockInfo *info, sqlite3_stmt *stmt)
{
    FillOneRowResult fillOneRowResult =
        FillOneRow(info->sharedBlock, stmt, info->columnNum, info->startPos, info->addedRows);
    if (fillOneRowResult == SHARED_BLOCK_IS_FULL && info->addedRows &&
        info->startPos + info->addedRows <= info->requiredPos) {
        info->sharedBlock->Clear();
        info->sharedBlock->SetColumnNum(info->columnNum);
        info->startPos += info->addedRows;
        info->addedRows = 0;
        fillOneRowResult = FillOneRow(info->sharedBlock, stmt, info->columnNum, info->startPos, info->addedRows);
    }

    if (fillOneRowResult == FILL_ONE_ROW_SUCESS) {
        info->addedRows += 1;
    } else if (fillOneRowResult == SHARED_BLOCK_IS_FULL) {
        info->isFull = true;
    } else {
        info->hasException = true;
    }
}

FillOneRowResult FillOneRow(
    AppDataFwk::AbsSharedBlock *sharedBlock, sqlite3_stmt *statement, int numColumns, int startPos, int addedRows)
{
    int status = sharedBlock->AllocRow();
    if (status != AppDataFwk::SharedBlock::SHARED_BLOCK_OK) {
        LOG_ERROR("Failed allocating fieldDir at startPos %{public}d row %{public}d, error=%{public}d", startPos,
            addedRows, status);
        return SHARED_BLOCK_IS_FULL;
    }

    FillOneRowResult result = FILL_ONE_ROW_SUCESS;
    for (int i = 0; i < numColumns; i++) {
        int type = sqlite3_column_type(statement, i);
        if (type == SQLITE_TEXT) {
            // TEXT data
            result = FillOneRowOfString(sharedBlock, statement, startPos, addedRows, i);
        } else if (type == SQLITE_INTEGER) {
            // INTEGER data
            result = FillOneRowOfLong(sharedBlock, statement, startPos, addedRows, i);
        } else if (type == SQLITE_FLOAT) {
            // FLOAT data
            result = FillOneRowOfFloat(sharedBlock, statement, startPos, addedRows, i);
        } else if (type == SQLITE_BLOB) {
            // BLOB data
            result = FillOneRowOfBlob(sharedBlock, statement, startPos, addedRows, i);
        } else if (type == SQLITE_NULL) {
            // NULL field
            result = FillOneRowOfNull(sharedBlock, statement, startPos, addedRows, i);
        } else {
            // Unknown data
            LOG_ERROR("Unknown column type when filling database shared block.");
            result = FILL_ONE_ROW_FAIL;
            break;
        }

        if (result == SHARED_BLOCK_IS_FULL) {
            break;
        }
    }

    // Free the last row if if was not successfully copied.
    if (result != FILL_ONE_ROW_SUCESS) {
        sharedBlock->FreeLastRow();
    }
    return result;
}

FillOneRowResult FillOneRowOfString(
    AppDataFwk::AbsSharedBlock *sharedBlock, sqlite3_stmt *statement, int startPos, int addedRows, int pos)
{
    const char *text = reinterpret_cast<const char *>(sqlite3_column_text(statement, pos));
    if (text == nullptr) {
        LOG_ERROR("Text is null.");
        return SHARED_BLOCK_IS_FULL;
    }

    auto sizeIncludingNull = sqlite3_column_bytes(statement, pos) + 1;
    int status = sharedBlock->PutString(addedRows, pos, text, sizeIncludingNull);
    if (status != AppDataFwk::SharedBlock::SHARED_BLOCK_OK) {
        LOG_ERROR("Failed allocating %{public}d bytes for text at %{public}d,%{public}d, error=%{public}d",
            sizeIncludingNull, startPos + addedRows, pos, status);
        return SHARED_BLOCK_IS_FULL;
    }

    return FILL_ONE_ROW_SUCESS;
}

FillOneRowResult FillOneRowOfLong(
    AppDataFwk::AbsSharedBlock *sharedBlock, sqlite3_stmt *statement, int startPos, int addedRows, int pos)
{
    (void) startPos;
    int64_t value = sqlite3_column_int64(statement, pos);
    int status = sharedBlock->PutLong(addedRows, pos, value);
    if (status != AppDataFwk::SharedBlock::SHARED_BLOCK_OK) {
        LOG_ERROR("Failed allocating space for a long in column %{public}d, error=%{public}d", pos, status);
        return SHARED_BLOCK_IS_FULL;
    }

    return FILL_ONE_ROW_SUCESS;
}

FillOneRowResult FillOneRowOfFloat(
    AppDataFwk::AbsSharedBlock *sharedBlock, sqlite3_stmt *statement, int startPos, int addedRows, int pos)
{
    (void) startPos;
    double value = sqlite3_column_double(statement, pos);
    int status = sharedBlock->PutDouble(addedRows, pos, value);
    if (status != AppDataFwk::SharedBlock::SHARED_BLOCK_OK) {
        LOG_ERROR("Failed allocating space for a double in column %{public}d, error=%{public}d", pos, status);
        return SHARED_BLOCK_IS_FULL;
    }

    return FILL_ONE_ROW_SUCESS;
}

FillOneRowResult FillOneRowOfBlob(
    AppDataFwk::AbsSharedBlock *sharedBlock, sqlite3_stmt *statement, int startPos, int addedRows, int pos)
{
    auto action = &AppDataFwk::AbsSharedBlock::PutBlob;
    auto *declType = sqlite3_column_decltype(statement, pos);
    if (declType != nullptr) {
        auto type = StringUtils::TruncateAfterFirstParen(SqliteUtils::StrToUpper(declType));
        action = (type == ValueObject::DeclType<ValueObject::Asset>())         ? &AppDataFwk::AbsSharedBlock::PutAsset
                : (type == ValueObject::DeclType<ValueObject::Assets>())      ? &AppDataFwk::AbsSharedBlock::PutAssets
                : (type == ValueObject::DeclType<ValueObject::FloatVector>()) ? &AppDataFwk::AbsSharedBlock::PutFloats
                : (type == ValueObject::DeclType<ValueObject::BigInt>())      ? &AppDataFwk::AbsSharedBlock::PutBigInt
                                                                               : &AppDataFwk::AbsSharedBlock::PutBlob;
    }

    const void *blob = sqlite3_column_blob(statement, pos);
    auto size = sqlite3_column_bytes(statement, pos);
    int status = (sharedBlock->*action)(addedRows, pos, blob, size);
    if (status != AppDataFwk::SharedBlock::SHARED_BLOCK_OK) {
        LOG_ERROR("Failed allocating %{public}d bytes for blob at %{public}d,%{public}d, error=%{public}d", size,
            startPos + addedRows, pos, status);
        return SHARED_BLOCK_IS_FULL;
    }

    return FILL_ONE_ROW_SUCESS;
}

FillOneRowResult FillOneRowOfNull(
    AppDataFwk::AbsSharedBlock *sharedBlock, sqlite3_stmt *statement, int startPos, int addedRows, int pos)
{
    (void) startPos;
    int status = sharedBlock->PutNull(addedRows, pos);
    if (status != AppDataFwk::SharedBlock::SHARED_BLOCK_OK) {
        LOG_ERROR("Failed allocating space for a null in column %{public}d, error=%{public}d", pos, status);
        return SHARED_BLOCK_IS_FULL;
    }
    return FILL_ONE_ROW_SUCESS;
}