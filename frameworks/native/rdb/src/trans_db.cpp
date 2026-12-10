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
    if (err.code != E_OK || statement == nullptr) {
        if (err.code == E_OK) {
            err.code = E_ERROR;
        }
        return { err, -1 };
    }
    std::vector<ValuesBucket> values;
    int32_t errCode = E_OK;
    std::tie(errCode, values) = statement->ExecuteForRows(totalArgs, config.maxReturningCount);
    if (errCode != E_OK) {
        err.code = errCode;
        err.msg = statement->GetLastErrorMsg();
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