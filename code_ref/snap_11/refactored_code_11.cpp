bool ResetStatement(SharedBlockInfo *info, sqlite3_stmt *stmt)
{
    sqlite3_reset(stmt);
    if (info->startPos > info->totalRows) {
        LOG_ERROR("startPos %{public}d > actual rows %{public}d", info->startPos, info->totalRows);
    }

    if ((info->isFull && info->totalRows > 0 && info->addedRows == 0) && info->sharedBlock != nullptr) {
        LOG_WARN("over 2MB[%{public}d, %{public}d]", info->totalRows, info->addedRows);
        return false;
    }
    return true;
}

int DefAddRow(void *pCtx, int addedRows)
{
    return SQLITE_FULL;
}

int DefReset(void *pCtx, int startPos)
{
    return SQLITE_OK;
}

int DefFinish(void *pCtx, int addedRows, int totalRows)
{
    auto *serializer = static_cast<SharedBlockSerializerInfo *>(pCtx);
    return serializer->Finish(addedRows, totalRows);
}

int DefPutString(void *pCtx, int addedRows, int column, const char *text, int size)
{
    return SQLITE_FULL;
}

int DefPutLong(void *pCtx, int addedRows, int column, sqlite3_int64 value)
{
    return SQLITE_FULL;
}

int DefPutDouble(void *pCtx, int addedRows, int column, double value)
{
    return SQLITE_FULL;
}

int DefPutBlob(void *pCtx, int addedRows, int column, const void *blob, int len)
{
    return SQLITE_FULL;
}

int DefPutNull(void *pCtx, int addedRows, int column)
{
    return SQLITE_FULL;
}

int DefPutOther(void *pCtx, int addedRows, int column)
{
    return SQLITE_FULL;
}

void DefFillRow(SharedBlockInfo *info, sqlite3_stmt *stmt)
{
    info->isFull = true;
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
#define LOG_TAG "RDB_FAULT_INJECT"

#include "rdb_fault_injector.h"

#include <atomic>
#include <fstream>
#include <map>
#include <memory>
#include <mutex>
#include <random>
#include <string>
#include <unordered_map>

#include "logger.h"
#include "serializable.h"
#include "sqlite_utils.h"
#include "string_utils.h"

namespace OHOS {
using Rdb::LogLabel;
namespace NativeRdb {

namespace {
// Probability is a 0-100 percentage: 100 means "always inject".
constexpr int32_t PROBABILITY_MAX_PERCENT = 100;
// Length of the "file:" URI prefix used by in-memory database paths.
constexpr size_t FILE_URI_PREFIX_LEN = 5;
} // namespace

// Schema of rdb_fault_inject_config.json, parsed only through
// Serializable::Unmarshal; the injector logic never touches json objects.

// count/probability budget of one entry. Absent or null fields keep the
// defaults (-1 = unlimited, 100 = always); present but non-integer or
// out-of-range values reject the whole entry.
struct InjectParams final : public Serializable {
    int64_t count = -1;
    int32_t probability = 100;

    bool Marshal(Serializable::json &node) const override
    {
        SetValue(node[GET_NAME(count)], count);
        SetValue(node[GET_NAME(probability)], probability);
        return true;
    }

    // Absent, null, non-integer or non-object fields keep the member
    // defaults (GET_NAME ties each key to its member); the final check
    // rejects out-of-range integers so typos surface at load.
    bool Unmarshal(const Serializable::json &node) override
    {
        GetValue(node, GET_NAME(count), count);
        GetValue(node, GET_NAME(probability), probability);
        return count >= -1 && probability >= 0 && probability <= PROBABILITY_MAX_PERCENT;
    }
};

// Per-database entry: the open budget plus operation/method budgets keyed
// by name. Invalid pieces are dropped during unmarshalling; the database
// itself is skipped when its node is not an object.
struct FaultDbEntry final : public Serializable {
    bool openValid = false;
    InjectParams open{};
    std::map<std::string, InjectParams> operations{};
    std::map<std::string, InjectParams> methods{};

    bool Marshal(Serializable::json &node) const override
    {
        return true;
    }

    bool Unmarshal(const Serializable::json &node) override
    {
        openValid = GetValue(node, GET_NAME(open), open);
        GetValue(node, GET_NAME(operations), operations);
        GetValue(node, GET_NAME(methods), methods);
        return true;
    }
};

// Whole config file: databases keyed by name; unknown top-level fields
// are tolerated (forward compatibility).
struct FaultConfig final : public Serializable {
    std::map<std::string, FaultDbEntry> databases{};

    bool Marshal(Serializable::json &node) const override
    {
        return true;
    }

    bool Unmarshal(const Serializable::json &node) override
    {
        GetValue(node, GET_NAME(databases), databases);
        return true;
    }
};

namespace {
constexpr const char *FAULT_CONFIG_NAME = "rdb_fault_inject_config.json";
// Rate limit for distinguishable hit logs: one line per HIT_LOG_INTERVAL
// hits (the first hit always logs).
constexpr int64_t HIT_LOG_INTERVAL = 100;

// In-memory database URIs look like "file:name?mode=memory&cache=shared"
// (generated by SqliteGlobalConfig::GetSharedMemoryDbPath) and carry no
// directory semantics: strip the prefix and query once at construction so
// the bound path is a plain name whose config file resolves CWD-relative.
std::string NormalizeDbPath(const std::string &dbPath)
{
    if (dbPath.rfind("file:", 0) != 0) {
        return dbPath;
    }
    auto path = dbPath.substr(FILE_URI_PREFIX_LEN);
    auto query = path.find('?');
    return query == std::string::npos ? path : path.substr(0, query);
}

std::atomic<int64_t> g_hitLogSeq = { 0 };

void LogHit(const std::string &dbPath, const std::string &what)
{
    int64_t seq = g_hitLogSeq.fetch_add(1, std::memory_order_relaxed);
    if (seq % HIT_LOG_INTERVAL != 0) {
        return;
    }
    LOG_WARN("fault inject hit db[%{public}s] what[%{public}s] seq[%{public}lld]",
        SqliteUtils::Anonymous(dbPath).c_str(), what.c_str(), static_cast<long long>(seq));
}

int OpKeyToEnum(const std::string &key)
{
    if (key == "insert") {
        return static_cast<int>(RdbFaultOp::INSERT);
    }
    if (key == "update") {
        return static_cast<int>(RdbFaultOp::UPDATE);
    }
    if (key == "delete") {
        return static_cast<int>(RdbFaultOp::DELETE);
    }
    if (key == "query") {
        return static_cast<int>(RdbFaultOp::QUERY);
    }
    if (key == "executeSql") {
        return static_cast<int>(RdbFaultOp::EXECUTE_SQL);
    }
    if (key == "transaction") {
        return static_cast<int>(RdbFaultOp::TRANSACTION);
    }
    if (key == "resultSetRead") {
        return static_cast<int>(RdbFaultOp::RESULT_SET_READ);
    }
    return -1;
}

// Cleanup/commit methods: after injection, convergence of transactions and
// result sets relies on caller rollback or destruction.
void WarnCleanupLike(const std::string &name)
{
    static const char *cleanupMethods[] = { "Commit", "Rollback", "Close", "Release" };
    for (auto *cleanupName : cleanupMethods) {
        if (name == cleanupName) {
            LOG_WARN("cleanup-like method [%{public}s] injected; convergence depends on "
                     "caller rollback/destruction",
                name.c_str());
            return;
        }
    }
}

// Reads and unmarshals the config file; false means "treat as not
// configured" (missing file or invalid content).
bool ReadConfigFile(const std::string &path, FaultConfig &config)
{
    std::ifstream fin(path, std::ios::in | std::ios::ate);
    if (!fin.is_open()) {
        return false; // no config file: empty snapshot
    }
    // Hard cap on the config file size: the file is root-controlled debug
    // input, but a runaway test artifact should not stall the open path.
    constexpr std::streamsize MAX_CONFIG_SIZE = 1024 * 1024; // 1 MB
    if (fin.tellg() > MAX_CONFIG_SIZE) {
        LOG_WARN("rdb_fault_inject_config.json too large, treated as no config");
        return false;
    }
    fin.seekg(0, std::ios::beg);
    std::string line;
    std::string content;
    while (std::getline(fin, line)) {
        content += line;
    }
    fin.close();
    if (!config.Unmarshall(content)) {
        LOG_WARN("invalid rdb_fault_inject_config.json, treated as no config");
        return false;
    }
    return true;
}
} // namespace

RdbFaultInjector::RdbFaultInjector(const std::string &dbPath) : dbPath_(NormalizeDbPath(dbPath))
{
    entry_ = LoadEntry();
    enabled_ = entry_ != nullptr && !entry_->IsEmpty();
}

void RdbFaultInjector::CreateOnce(std::once_flag &flag, const std::string &dbPath,
                                  std::shared_ptr<RdbFaultInjector> &holder)
{
    // Per-store once_flag (no global lock): concurrent opens of one store share the
    // single injector behind the member instead of racing two instances into it.
    // Only same-store opens serialize - unrelated stores never block each other.
    // Creation runs from the store's Init, outside the store manager's critical
    // section, so the config file read never happens inside it.
    std::call_once(flag, [&]() {
        if (holder == nullptr) {
            holder = std::make_shared<RdbFaultInjector>(dbPath);
        }
    });
}

bool RdbFaultInjector::Hit(const std::string &methodName, RdbFaultOp op)
{
    return CheckMethod(methodName) || Check(op);
}

bool RdbFaultInjector::TryConsume(InjectConfig &cfg)
{
    std::lock_guard<std::mutex> lock(cfg.mutex);
    if (cfg.count == 0) {
        return false; // explicit 0 = never inject
    }
    if (cfg.count > 0 && cfg.remaining.load() <= 0) {
        return false; // budget exhausted
    }
    if (cfg.probability <= 0) {
        return false;
    }
    std::uniform_int_distribution<int> dist(0, PROBABILITY_MAX_PERCENT - 1);
    if (dist(cfg.rng) >= cfg.probability) {
        return false; // probability missed: no budget consumed
    }
    if (cfg.count > 0) {
        cfg.remaining.fetch_sub(1);
    }
    return true;
}

std::shared_ptr<RdbFaultInjector::PathEntry> RdbFaultInjector::LoadEntry() const
{
    auto entry = std::make_shared<PathEntry>();
    FaultConfig config;
    if (!ReadConfigFile(StringUtils::ExtractFilePath(dbPath_) + FAULT_CONFIG_NAME, config)) {
        return entry; // no config or invalid content: empty snapshot
    }
    auto dbIt = config.databases.find(StringUtils::ExtractFileName(dbPath_));
    if (dbIt == config.databases.end()) {
        return entry; // database not listed: unaffected
    }
    if (dbIt->second.openValid) {
        ApplyOpen(dbIt->second.open.count, dbIt->second.open.probability, *entry);
    }
    for (const auto &item : dbIt->second.operations) {
        ApplyOperation(item.first, item.second.count, item.second.probability, *entry);
    }
    for (const auto &item : dbIt->second.methods) {
        ApplyMethod(item.first, item.second.count, item.second.probability, *entry);
    }
    return entry;
}

void RdbFaultInjector::ApplyOpen(int64_t count, int32_t probability, PathEntry &entry) const
{
    auto cfg = std::make_shared<InjectConfig>();
    cfg->count = count;
    cfg->probability = probability;
    cfg->remaining.store(count);
    entry.openConfig = cfg;
}

void RdbFaultInjector::ApplyOperation(
    const std::string &key, int64_t count, int32_t probability, PathEntry &entry) const
{
    int op = OpKeyToEnum(key);
    if (op < 0) {
        LOG_WARN("unknown operation key [%{public}s], ignored", key.c_str());
        return;
    }
    auto cfg = std::make_shared<InjectConfig>();
    cfg->count = count;
    cfg->probability = probability;
    cfg->remaining.store(count);
    entry.opConfigs[op] = cfg;
}

void RdbFaultInjector::ApplyMethod(const std::string &name, int64_t count, int32_t probability, PathEntry &entry) const
{
    WarnCleanupLike(name);
    auto cfg = std::make_shared<InjectConfig>();
    cfg->count = count;
    cfg->probability = probability;
    cfg->remaining.store(count);
    entry.methodConfigs[name] = cfg;
}

bool RdbFaultInjector::Check(RdbFaultOp op)
{
    if (!enabled_ || entry_ == nullptr) {
        return false; // hot-path fast gate: one read when unconfigured
    }
    auto cfgIt = entry_->opConfigs.find(static_cast<int>(op));
    if (cfgIt == entry_->opConfigs.end() || cfgIt->second == nullptr) {
        return false;
    }
    if (TryConsume(*cfgIt->second)) {
        LogHit(dbPath_, "op:" + std::to_string(static_cast<int>(op)));
        return true;
    }
    return false;
}

bool RdbFaultInjector::CheckMethod(const std::string &methodName)
{
    if (!enabled_ || entry_ == nullptr) {
        return false;
    }
    auto cfgIt = entry_->methodConfigs.find(methodName);
    if (cfgIt == entry_->methodConfigs.end() || cfgIt->second == nullptr) {
        return false;
    }
    if (TryConsume(*cfgIt->second)) {
        LogHit(dbPath_, "method:" + methodName);
        return true;
    }
    return false;
}

bool RdbFaultInjector::HasEntry() const
{
    return enabled_ && entry_ != nullptr && !entry_->IsEmpty();
}

bool RdbFaultInjector::ConsumeOpen()
{
    if (!enabled_ || entry_ == nullptr || entry_->openConfig == nullptr) {
        return false;
    }
    if (TryConsume(*entry_->openConfig)) {
        LogHit(dbPath_, "open");
        return true;
    }
    return false;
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
#define LOG_TAG "SqliteSqlBuilder"
#include "sqlite_sql_builder.h"

#include <list>

#include "logger.h"
#include "rdb_errno.h"
#include "rdb_trace.h"
#include "sqlite_utils.h"
#include "string_utils.h"
#include "traits.h"
namespace OHOS {
namespace NativeRdb {
using namespace OHOS::Rdb;
std::vector<std::string> g_onConflictClause = {
    "", " OR ROLLBACK", " OR ABORT", " OR FAIL", " OR IGNORE", " OR REPLACE"
};
ValueObject SqliteSqlBuilder::nullObject_;
std::reference_wrapper<ValueObject> SqliteSqlBuilder::nullRef_ = SqliteSqlBuilder::nullObject_;

SqliteSqlBuilder::SqliteSqlBuilder() {}
SqliteSqlBuilder::~SqliteSqlBuilder() {}

/**
 * Build a query SQL string using the given condition for SQLite.
 */
int SqliteSqlBuilder::BuildQueryString(bool distinct, const std::string &table, const std::string &joinClause,
    const std::vector<std::string> &columns, const std::string &whereClause, const std::string &groupBy,
    const std::string &indexName, const std::string &orderBy, int limit, int offset, std::string &outSql)
{
    if (table.empty()) {
        return E_EMPTY_TABLE_NAME;
    }
    outSql = GetSelectClause(columns, distinct, "*");
    AppendClause(outSql, " FROM ", table);
    AppendClause(outSql, " INDEXED BY ", indexName);
    AppendClause(outSql, " ", joinClause);
    AppendClause(outSql, " WHERE ", whereClause);
    AppendClause(outSql, " GROUP BY ", groupBy);
    AppendClause(outSql, " ORDER BY ", orderBy);
    AppendLimitAndOffset(outSql, limit, offset);
    return E_OK;
}

std::string SqliteSqlBuilder::BuildClauseFromPredicates(const AbsRdbPredicates &predicates)
{
    std::string sqlString;
    AppendClause(sqlString, " INDEXED BY ", predicates.GetIndex());
    AppendClause(sqlString, " ", predicates.GetJoinClause());
    AppendClause(sqlString, " WHERE ", predicates.GetWhereClause());
    AppendClause(sqlString, " GROUP BY ", predicates.GetGroup());
    AppendClause(sqlString, " HAVING ", predicates.GetHaving());
    AppendClause(sqlString, " ORDER BY ", predicates.GetOrder());
    AppendLimitAndOffset(sqlString, predicates.GetLimit(), predicates.GetOffset());

    return sqlString;
}

void SqliteSqlBuilder::AppendClause(
    std::string &builder, const std::string &name, const std::string &clause, const std::string &table)
{
    if (clause.empty()) {
        return;
    }
    builder.append(name);
    if (!table.empty()) {
        builder.append(table).append(".");
    }
    builder.append(clause);
}

/**
 * Add the names that are non-null in columns to s, separating them with commas.
 */
void SqliteSqlBuilder::AppendColumns(
    std::string &builder, const std::vector<std::string> &columns, const std::string &table)
{
    for (size_t i = 0; i < columns.size(); i++) {
        const auto &col = columns[i];
        if (col.empty()) {
            continue;
        }
        if (i > 0 && !(columns[i - 1].empty())) {
            builder.append(", ");
        }
        if (!table.empty()) {
            builder.append(table).append(".");
        }
        builder.append(col);
    }
    if (table.empty()) {
        builder += ' ';
    }
}

void SqliteSqlBuilder::AppendLimitAndOffset(std::string &builder, int limit, int offset)
{
    std::string limitStr = (limit == AbsPredicates::INIT_LIMIT_VALUE) ? "" : std::to_string(limit);
    std::string offsetStr = (offset == AbsPredicates::INIT_OFFSET_VALUE) ? "" : std::to_string(offset);
    AppendClause(builder, " LIMIT ", limitStr);
    AppendClause(builder, " OFFSET ", offsetStr);
}

std::string SqliteSqlBuilder::GetSelectClause(
    const std::vector<std::string> &columns, bool IsDistinct, const std::string &ast, const std::string &table)
{
    std::string sql;
    sql.append("SELECT ");
    if (IsDistinct) {
        sql.append("DISTINCT ");
    }
    if (!columns.empty()) {
        AppendColumns(sql, columns, table);
    } else {
        sql.append(table + ast);
    }
    return sql;
}

std::string SqliteSqlBuilder::BuildQueryString(
    const AbsRdbPredicates &predicates, const std::vector<std::string> &columns)
{
    if (predicates.GetTableName().empty()) {
        return "";
    }

    std::string sqlStr = GetSelectClause(columns, predicates.IsDistinct(), "*");
    AppendClause(sqlStr, " FROM ", predicates.GetTableName());
    sqlStr.append(BuildClauseFromPredicates(predicates));
    return sqlStr;
}

std::string SqliteSqlBuilder::BuildCountString(const AbsRdbPredicates &predicates)
{
    std::string tableName = predicates.GetTableName();
    return "SELECT COUNT(*) FROM " + tableName + BuildClauseFromPredicates(predicates);
}

std::string SqliteSqlBuilder::BuildCursorQueryString(const AbsRdbPredicates &predicates,
    const std::vector<std::string> &columns, const std::string &logTable, const std::pair<bool, bool> &queryStatus)
{
    std::string table = predicates.GetTableName();
    auto logName = logTable;
    if (table.empty() || logName.empty()) {
        return "";
    }
    std::string sql = GetSelectClause(columns, predicates.IsDistinct(), ".*", table);
    logName += ".";
    if (queryStatus.first) {
        std::string field = SqliteUtils::Replace(DistributedRdb::Field::SHARING_RESOURCE_FIELD, SqliteUtils::REP, "");
        sql = SqliteUtils::Replace(sql, table + "." + DistributedRdb::Field::SHARING_RESOURCE_FIELD,
            logName + SHARING_RESOURCE + " AS " + field);
    }
    if (queryStatus.second) {
        sql.append(", " + logTable + ".cursor");
        sql.append(", CASE WHEN ").append(logTable).append(".")
            .append("flag & 0x8 = 0x8 THEN true ELSE false END AS deleted_flag");
        sql.append(", CASE WHEN ").append(logTable).append(".");
        sql.append("flag & 0x808 = 0x808 THEN 3 WHEN ").append(logTable).append(".flag & 0x800 = 0x800 THEN 1 WHEN ")
            .append(logTable).append(".flag & 0x8 = 0x8 THEN 2 ELSE 0 END AS data_status");
    }
    sql.append(" FROM ").append(table);
    AppendClause(sql, " INDEXED BY ", predicates.GetIndex());
    sql.append(" INNER JOIN ").append(logTable).append(" ON ").append(table)
        .append(".ROWID = ").append(logTable).append(".data_key");
    
    AppendClause(sql, " WHERE ", SqliteUtils::Replace(predicates.GetWhereClause(), SqliteUtils::REP, logName));
    AppendClause(sql, " GROUP BY ", predicates.GetGroup(), table);
    AppendClause(sql, " HAVING ", SqliteUtils::Replace(predicates.GetHaving(), SqliteUtils::REP, logName));
    AppendClause(sql, " ORDER BY ", SqliteUtils::Replace(predicates.GetOrder(), SqliteUtils::REP, logName));
    AppendLimitAndOffset(sql, predicates.GetLimit(), predicates.GetOffset());
    return sql;
}

std::string SqliteSqlBuilder::BuildUpdateLogString(const AbsRdbPredicates &predicates, const std::string &logTable,
    const DistributedRdb::DistributedInfo &distributedInfo)
{
    std::string table = predicates.GetTableName();
    std::string sql;
    sql.append("UPDATE ").append(logTable).append(" SET ");
    if (distributedInfo.flag.has_value()) {
        std::string flagSql = distributedInfo.flag == DistributedRdb::DistributedOrigin::ORI_LOCAL ? "flag=flag|0x2"
                                                                                                   : "flag=flag&~0x2";
        sql.append(flagSql);
    }
    if (distributedInfo.oriDevice.has_value()) {
        if (distributedInfo.flag.has_value()) {
            sql.append(", ");
        }
        if (distributedInfo.oriDevice->empty()) {
            sql.append("ori_device= ?");
        } else {
            sql.append("ori_device=calc_hash(?, 0)");
        }
    }
    std::string alias = table + RDBLOG;
    sql.append(" WHERE data_key IN (SELECT " + table + ".rowid FROM " + table);
    sql.append(" INNER JOIN ");
    sql.append("(SELECT data_key AS " + alias + "data_key, flag AS " + alias + "flag, ori_device AS " +
                       alias + "ori_device FROM " + logTable + ")");
    sql.append(" AS log_data ON " + table + ".rowid = log_data." + alias + "data_key");
    AppendClause(sql, " WHERE ", SqliteUtils::Replace(predicates.GetWhereClause(), SqliteUtils::REP, alias));
    sql.append(")");
    return sql;
}

std::string SqliteSqlBuilder::BuildLockRowQueryString(
    const AbsRdbPredicates &predicates, const std::vector<std::string> &columns, const std::string &logTable)
{
    std::string table = predicates.GetTableName();
    auto logName = logTable;
    if (table.empty() || logName.empty()) {
        return "";
    }
    std::string sql = GetSelectClause(columns, predicates.IsDistinct(), ".*", table);
    sql.append(" FROM ").append(table);
    AppendClause(sql, " INDEXED BY ", predicates.GetIndex());
    sql.append(" INNER JOIN ").append(logName).append(" ON ");
    logName += ".";
    sql.append(table).append(".ROWID = ").append(logName).append("data_key");
    auto whereClause = predicates.GetWhereClause();
    if (whereClause.empty()) {
        sql.append(" WHERE ").append(logName).append("status = 2 OR ").append(logName).append("status = 3 ");
    } else {
        AppendClause(sql, " WHERE ", SqliteUtils::Replace(whereClause, SqliteUtils::REP, logName));
    }
    AppendClause(sql, " GROUP BY ", predicates.GetGroup(), table);
    AppendClause(sql, " HAVING ", SqliteUtils::Replace(predicates.GetHaving(), SqliteUtils::REP, logName));
    AppendClause(sql, " ORDER BY ", SqliteUtils::Replace(predicates.GetOrder(), SqliteUtils::REP, logName));
    AppendLimitAndOffset(sql, predicates.GetLimit(), predicates.GetOffset());
    return sql;
}

std::string SqliteSqlBuilder::GetSqlArgs(size_t size)
{
    std::string args((size << 1) - 1, '?');
    for (size_t i = 1; i < size; ++i) {
        args[(i << 1) - 1] = ',';
    }
    return args;
}

SqliteSqlBuilder::BatchRefSqls SqliteSqlBuilder::GenerateSqls(
    const std::string &table, const ValuesBuckets &buckets, int limit, ConflictResolution resolution)
{
    auto [fields, values] = buckets.GetFieldsAndValues();
    auto columnSize = fields->size();
    auto rowSize = buckets.RowSize();
    std::vector<std::reference_wrapper<ValueObject>> args(columnSize * rowSize, nullRef_);
    std::string sql = "INSERT" + g_onConflictClause[static_cast<int32_t>(resolution)] + " INTO " + table + " (";
    size_t columnIndex = 0;
    for (auto &field : *fields) {
        for (size_t row = 0; row < rowSize; ++row) {
            auto [errorCode, value] = buckets.Get(row, std::ref(field));
            if (errorCode != E_OK) {
                continue;
            }
            SqliteSqlBuilder::UpdateAssetStatus(value.get(), AssetValue::STATUS_INSERT);
            args[columnIndex + row * columnSize] = value;
        }
        columnIndex++;
        sql.append(field).append(",");
    }
    sql.pop_back();
    sql.append(") VALUES ");
    return SqliteSqlBuilder::MakeExecuteSqls(sql, args, columnSize, limit);
}

SqliteSqlBuilder::BatchRefSqls SqliteSqlBuilder::MakeExecuteSqls(
    const std::string &sql, const std::vector<RefValue> &args, int fieldSize, int limit)
{
    if (fieldSize == 0) {
        return BatchRefSqls();
    }
    size_t rowNumbers = args.size() / static_cast<size_t>(fieldSize);
    size_t maxRowNumbersOneTimes = static_cast<size_t>(limit / fieldSize);
    if (maxRowNumbersOneTimes == 0) {
        return BatchRefSqls();
    }
    size_t executeTimes = rowNumbers / maxRowNumbersOneTimes;
    size_t remainingRows = rowNumbers % maxRowNumbersOneTimes;
    std::string singleRowSqlArgs = "(" + SqliteSqlBuilder::GetSqlArgs(fieldSize) + ")";
    auto appendAgsSql = [&singleRowSqlArgs, &sql](size_t rowNumber) {
        std::string sqlStr = sql;
        for (size_t i = 0; i < rowNumber; ++i) {
            sqlStr.append(singleRowSqlArgs).append(",");
        }
        sqlStr.pop_back();
        return sqlStr;
    };
    std::string executeSql;
    BatchRefSqls executeSqls;
    auto start = args.begin();
    if (executeTimes != 0) {
        executeSql = appendAgsSql(maxRowNumbersOneTimes);
        std::vector<std::vector<RefValue>> sqlArgs;
        size_t maxVariableNumbers = maxRowNumbersOneTimes * static_cast<size_t>(fieldSize);
        for (size_t i = 0; i < executeTimes; ++i) {
            std::vector<RefValue> bindValueArgs(start, start + maxVariableNumbers);
            sqlArgs.emplace_back(std::move(bindValueArgs));
            start += maxVariableNumbers;
        }
        executeSqls.emplace_back(std::make_pair(executeSql, std::move(sqlArgs)));
    }

    if (remainingRows != 0) {
        executeSql = appendAgsSql(remainingRows);
        std::vector<std::vector<RefValue>> sqlArgs(1, std::vector<RefValue>(start, args.end()));
        executeSqls.emplace_back(std::make_pair(executeSql, std::move(sqlArgs)));
    }
    return executeSqls;
}

void SqliteSqlBuilder::UpdateAssetStatus(const ValueObject &val, int32_t status)
{
    if (val.GetType() == ValueObject::TYPE_ASSET) {
        auto *asset = Traits::get_if<ValueObject::Asset>(&val.value);
        if (asset != nullptr) {
            asset->status = static_cast<AssetValue::Status>(status);
        }
    }
    if (val.GetType() == ValueObject::TYPE_ASSETS) {
        auto *assets = Traits::get_if<ValueObject::Assets>(&val.value);
        if (assets != nullptr) {
            for (auto &asset : *assets) {
                asset.status = static_cast<AssetValue::Status>(status);
            }
        }
    }
}

std::string SqliteSqlBuilder::GetReturningSql(const std::vector<std::string> &fields)
{
    if (fields.empty()) {
        return "";
    }
    std::string sql = " returning ";
    for (const auto &field : fields) {
        sql.append(field).append(",");
    }
    sql.pop_back();
    return sql;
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
#define LOG_TAG "AbsSharedResultSet"
#include "abs_shared_result_set.h"

#include <securec.h>

#include <algorithm>
#include <codecvt>
#include <iostream>
#include <sstream>
#include <string>

#include "logger.h"
#include "raw_data_parser.h"
#include "rdb_errno.h"
#include "rdb_trace.h"
#include "shared_block.h"

namespace OHOS {
namespace NativeRdb {
using namespace OHOS::Rdb;
using SharedBlock = AppDataFwk::SharedBlock;

AbsSharedResultSet::AbsSharedResultSet(std::string name)
    : AbsResultSet(true), sharedBlock_(nullptr), sharedBlockName_(std::move(name))
{
}

AbsSharedResultSet::AbsSharedResultSet()
{
}

AbsSharedResultSet::~AbsSharedResultSet()
{
    ClosedBlock();
}

int AbsSharedResultSet::GetRowCount(int &count)
{
    return AbsResultSet::GetRowCount(count);
}

int32_t AbsSharedResultSet::OnGo(int oldRowIndex, int newRowIndex)
{
    return E_OK;
}

/**
 * Get current shared block
 */
std::shared_ptr<SharedBlock> AbsSharedResultSet::GetBlock()
{
    std::lock_guard<decltype(globalMtx_)> lockGuard(globalMtx_);
    if (sharedBlock_ != nullptr || isClosed_ || lowMem_) {
        return sharedBlock_;
    }
    SharedBlock *block = nullptr;
    auto errcode = SharedBlock::Create(sharedBlockName_, DEFAULT_BLOCK_SIZE, block);
    if (errcode != SharedBlock::SHARED_BLOCK_OK) {
        lowMem_ = true;
        return nullptr;
    }
    sharedBlock_ = std::shared_ptr<SharedBlock>(block);
    return sharedBlock_;
}

int AbsSharedResultSet::GetColumnType(int columnIndex, ColumnType &columnType)
{
    auto block = GetBlock();
    int errorCode = CheckState(columnIndex);
    if (errorCode != E_OK) {
        return errorCode;
    }
    SharedBlock::CellUnit *cellUnit = block->GetCellUnit(block->GetBlockPos(), (uint32_t)columnIndex);
    if (!cellUnit) {
        LOG_ERROR("AbsSharedResultSet::GetColumnType cellUnit is null!");
        SetLastErrorMsg("Failed to get column type: cell unit is null");
        return E_ERROR;
    }
    columnType = (ColumnType)cellUnit->type;
    return E_OK;
}

int AbsSharedResultSet::UpdateBlockPos(int position, int rowCnt)
{
    auto block = GetBlock();
    auto ret = OnGo(rowPos_, position);
    if (ret == E_OK) {
        uint32_t startPos = block->GetStartPos();
        uint32_t blockPos = block->GetBlockPos();
        if (static_cast<uint32_t>(position) != startPos + blockPos) {
            block->SetBlockPos(position - startPos);
        }
    }
    return ret;
}

int AbsSharedResultSet::GoToRow(int position)
{
    if (isClosed_) {
        return E_ALREADY_CLOSED;
    }

    int rowCnt = 0;
    auto ret = GetRowCount(rowCnt);
    if (ret != E_OK) {
        LOG_ERROR("GetRowCount ret is %{public}d, rowCount is %{public}d", ret, rowCnt);
        return ret;
    }

    if (position >= rowCnt || position < 0) {
        rowPos_ = (position >= rowCnt && rowCnt != 0) ? rowCnt : rowPos_;
        LOG_DEBUG("position[%{public}d] rowCnt[%{public}d] rowPos[%{public}d]!", position, rowCnt, rowPos_);
        SetLastErrorMsg(BuildRowRangeCtx());
        return E_ROW_OUT_RANGE;
    }

    if (position == rowPos_) {
        return E_OK;
    }

    ret = UpdateBlockPos(position, rowCnt);
    if (ret == E_OK) {
        rowPos_ = position;
    }
    return ret;
}

int AbsSharedResultSet::GetString(int columnIndex, std::string &value)
{
    return AbsResultSet::GetString(columnIndex, value);
}

int AbsSharedResultSet::Get(int32_t col, ValueObject &value)
{
    auto block = GetBlock();
    int errorCode = CheckState(col);
    if (errorCode != E_OK || block == nullptr) {
        return errorCode;
    }

    auto *cellUnit = block->GetCellUnit(block->GetBlockPos(), col);
    if (cellUnit == nullptr) {
        LOG_ERROR("cellUnit is null, col is %{public}d!", col);
        SetLastErrorMsg("Failed to get value from result set: cell unit is null");
        return E_ERROR;
    }
    switch (cellUnit->type) {
        case SharedBlock::CELL_UNIT_TYPE_NULL:
            break;
        case SharedBlock::CELL_UNIT_TYPE_INTEGER:
            value = cellUnit->cell.longValue;
            break;
        case SharedBlock::CELL_UNIT_TYPE_FLOAT:
            value = cellUnit->cell.doubleValue;
            break;
        case SharedBlock::CELL_UNIT_TYPE_STRING:
            value = cellUnit->GetString(block.get());
            break;
        case SharedBlock::CELL_UNIT_TYPE_BLOB:
            value = cellUnit->GetBlob(block.get());
            break;
        default:
            return GetCustomerValue(col, value, block.get());
    }
    return E_OK;
}

int AbsSharedResultSet::GetSize(int columnIndex, size_t &size)
{
    size = 0;
    auto block = GetBlock();
    int errorCode = CheckState(columnIndex);
    if (errorCode != E_OK) {
        return errorCode;
    }

    auto *cellUnit = block->GetCellUnit(GetBlock()->GetBlockPos(), columnIndex);
    if (cellUnit == nullptr) {
        LOG_ERROR("cellUnit is null!");
        SetLastErrorMsg("Failed to get size: cell unit is null");
        return E_ERROR;
    }

    int type = cellUnit->type;
    if (type == SharedBlock::CELL_UNIT_TYPE_STRING
        || type == SharedBlock::CELL_UNIT_TYPE_BLOB
        || type == SharedBlock::CELL_UNIT_TYPE_NULL) {
        size = cellUnit->cell.stringOrBlobValue.size;
        return E_OK;
    }

    return E_INVALID_OBJECT_TYPE;
}

int AbsSharedResultSet::Close()
{
    if (!isClosed_) {
        AbsResultSet::Close();
        ClosedBlock();
        auto name = std::move(sharedBlockName_);
    }
    return E_OK;
}

/**
 * Allocates a new shared block to an {@link AbsSharedResultSet}
 */
void AbsSharedResultSet::SetBlock(SharedBlock *block)
{
    std::lock_guard<decltype(globalMtx_)> lockGuard(globalMtx_);
    if (sharedBlock_.get() != block) {
        sharedBlock_ = std::shared_ptr<SharedBlock>(block);
    }
}

/**
 * Checks whether an {@code AbsSharedResultSet} object contains shared blocks
 */
bool AbsSharedResultSet::HasBlock()
{
    return GetBlock() != nullptr;
}

/**
 * Closes a shared block that is not empty in this {@code AbsSharedResultSet} object
 */
void AbsSharedResultSet::ClosedBlock()
{
    std::lock_guard<decltype(globalMtx_)> lockGuard(globalMtx_);
    sharedBlock_ = nullptr;
}

void AbsSharedResultSet::ClearBlock()
{
    auto block = GetBlock();
    if (block != nullptr) {
        block->Clear();
    }
}

void AbsSharedResultSet::Finalize()
{
    Close();
}

int AbsSharedResultSet::GetCustomerValue(int index, ValueObject &value, SharedBlock *block)
{
    auto *cellUnit = block->GetCellUnit(block->GetBlockPos(), index);
    if (cellUnit == nullptr) {
        LOG_ERROR("cellUnit is null, col is %{public}d!", index);
        SetLastErrorMsg("Failed to get customer value: cell unit is null");
        return E_ERROR;
    }

    size_t size = cellUnit->cell.stringOrBlobValue.size;
    auto data = cellUnit->GetRawData(block);
    switch (cellUnit->type) {
        case SharedBlock::CELL_UNIT_TYPE_ASSET: {
            ValueObject::Asset asset;
            RawDataParser::ParserRawData(data, size, asset);
            value = std::move(asset);
            break;
        }
        case SharedBlock::CELL_UNIT_TYPE_ASSETS: {
            ValueObject::Assets assets;
            RawDataParser::ParserRawData(data, size, assets);
            value = std::move(assets);
            break;
        }
        case SharedBlock::CELL_UNIT_TYPE_FLOATS: {
            ValueObject::FloatVector floats;
            RawDataParser::ParserRawData(data, size, floats);
            value = std::move(floats);
            break;
        }
        case SharedBlock::CELL_UNIT_TYPE_BIGINT: {
            ValueObject::BigInt bigInt;
            RawDataParser::ParserRawData(data, size, bigInt);
            value = std::move(bigInt);
            break;
        }
        default:
            LOG_ERROR("Invalid type is %{public}d, col is %{public}d!", cellUnit->type, index);
            return E_INVALID_OBJECT_TYPE;
    }
    return E_OK;
}

/**
 * Check current status
 */
int AbsSharedResultSet::CheckState(int columnIndex)
{
    if (isClosed_) {
        return E_ALREADY_CLOSED;
    }
    if (GetBlock() == nullptr) {
        LOG_ERROR("SharedBlock is null!");
        SetLastErrorMsg("Failed to check result set state: shared block is null");
        return E_ERROR;
    }
    int count = 0;
    GetRowCount(count);
    if (rowPos_ < 0 || rowPos_ >= count) {
        SetLastErrorMsg(BuildRowRangeCtx());
        return E_ROW_OUT_RANGE;
    }

    GetColumnCount(count);
    if (columnIndex >= count || columnIndex < 0) {
        SetLastErrorMsg("The columnIndex: " + std::to_string(columnIndex) + " is out of range");
        return E_COLUMN_OUT_RANGE;
    }

    return E_OK;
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

#define LOG_TAG "RdbDbInfoRecord"
#include "rdb_db_info_record.h"

#include <utility>
#include <vector>

namespace OHOS {
namespace NativeRdb {
bool PermissionInfo::Marshal(json &obj) const
{
    SetValue(obj[GET_NAME(mode)], mode);
    SetValue(obj[GET_NAME(acl)], acl);
    return true;
}

bool PermissionInfo::Unmarshal(const json &obj)
{
    GetValue(obj, GET_NAME(mode), mode);
    GetValue(obj, GET_NAME(acl), acl);
    return true;
}

bool TimeInfo::Marshal(json &obj) const
{
    SetValue(obj[GET_NAME(ctime)], ctime);
    SetValue(obj[GET_NAME(atime)], atime);
    SetValue(obj[GET_NAME(mtime)], mtime);
    return true;
}

bool TimeInfo::Unmarshal(const json &obj)
{
    GetValue(obj, GET_NAME(ctime), ctime);
    GetValue(obj, GET_NAME(atime), atime);
    GetValue(obj, GET_NAME(mtime), mtime);
    return true;
}

bool FileInfo::Marshal(json &obj) const
{
    SetValue(obj[GET_NAME(node)], node);
    SetValue(obj[GET_NAME(size)], size);
    SetValue(obj[GET_NAME(permission)], permission);
    SetValue(obj[GET_NAME(time)], time);
    return true;
}

bool FileInfo::Unmarshal(const json &obj)
{
    GetValue(obj, GET_NAME(node), node);
    GetValue(obj, GET_NAME(size), size);
    GetValue(obj, GET_NAME(permission), permission);
    GetValue(obj, GET_NAME(time), time);
    return true;
}

bool DbFileInfo::Marshal(json &obj) const
{
    SetValue(obj[GET_NAME(db)], db);
    SetValue(obj[GET_NAME(wal)], wal);
    SetValue(obj[GET_NAME(shm)], shm);
    SetValue(obj[GET_NAME(parent)], parent);
    return true;
}

bool DbFileInfo::Unmarshal(const json &obj)
{
    GetValue(obj, GET_NAME(db), db);
    GetValue(obj, GET_NAME(wal), wal);
    GetValue(obj, GET_NAME(shm), shm);
    GetValue(obj, GET_NAME(parent), parent);
    return true;
}

bool DbFileInfo::IsEmpty() const
{
    return db.node == 0 && wal.node == 0 && shm.node == 0;
}

bool CallerInfo::Marshal(json &obj) const
{
    SetValue(obj[GET_NAME(pid)], pid);
    SetValue(obj[GET_NAME(tid)], tid);
    SetValue(obj[GET_NAME(uid)], uid);
    SetValue(obj[GET_NAME(gid)], gid);
    return true;
}

bool CallerInfo::Unmarshal(const json &obj)
{
    GetValue(obj, GET_NAME(pid), pid);
    GetValue(obj, GET_NAME(tid), tid);
    GetValue(obj, GET_NAME(uid), uid);
    GetValue(obj, GET_NAME(gid)), gid;
    return true;
}

bool BinlogInfo::Marshal(json &obj) const
{
    SetValue(obj[GET_NAME(exist)], exist);
    SetValue(obj[GET_NAME(fileCount)], fileCount);
    SetValue(obj[GET_NAME(totalSize)], totalSize);
    return true;
}

bool BinlogInfo::Unmarshal(const json &obj)
{
    GetValue(obj, GET_NAME(exist), exist);
    GetValue(obj, GET_NAME(fileCount), fileCount);
    GetValue(obj, GET_NAME(totalSize), totalSize);
    return true;
}

bool KeyInfo::Marshal(json &obj) const
{
    SetValue(obj[GET_NAME(pubKey)], pubKey);
    SetValue(obj[GET_NAME(pubKeyNew)], pubKeyNew);
    return true;
}

bool KeyInfo::Unmarshal(const json &obj)
{
    GetValue(obj, GET_NAME(pubKey), pubKey);
    GetValue(obj, GET_NAME(pubKeyNew), pubKeyNew);
    return true;
}

bool ConfigInfo::Marshal(json &obj) const
{
    SetValue(obj[GET_NAME(name)], name);
    return true;
}

bool ConfigInfo::Unmarshal(const json &obj)
{
    GetValue(obj, GET_NAME(name), name);
    return true;
}

bool LastOpenDbInfo::Marshal(json &obj) const
{
    SetValue(obj[GET_NAME(main)], main);
    SetValue(obj[GET_NAME(replica)], replica);
    SetValue(obj[GET_NAME(binlog)], binlog);
    SetValue(obj[GET_NAME(config)], config);
    SetValue(obj[GET_NAME(key)], key);
    SetValue(obj[GET_NAME(time)], time);
    SetValue(obj[GET_NAME(callerInfo)], callerInfo);
    SetValue(obj[GET_NAME(integrityResult)], integrityResult);
    SetValue(obj[GET_NAME(created)], created);
    SetValue(obj[GET_NAME(keyPresent)], keyPresent);
    return true;
}

bool LastOpenDbInfo::Unmarshal(const json &obj)
{
    GetValue(obj, GET_NAME(main), main);
    GetValue(obj, GET_NAME(replica), replica);
    GetValue(obj, GET_NAME(binlog), binlog);
    GetValue(obj, GET_NAME(config), config);
    GetValue(obj, GET_NAME(key), key);
    GetValue(obj, GET_NAME(time), time);
    GetValue(obj, GET_NAME(callerInfo), callerInfo);
    GetValue(obj, GET_NAME(integrityResult), integrityResult);
    GetValue(obj, GET_NAME(created), created);
    GetValue(obj, GET_NAME(keyPresent), keyPresent);
    return true;
}

bool DbInfoChange::Marshal(json &obj) const
{
    SetValue(obj[GET_NAME(before)], before);
    SetValue(obj[GET_NAME(after)], after);
    SetValue(obj[GET_NAME(changedFields)], changedFields);
    SetValue(obj[GET_NAME(time)], time);
    SetValue(obj[GET_NAME(callerInfo)], callerInfo);
    return true;
}

bool DbInfoChange::Unmarshal(const json &obj)
{
    GetValue(obj, GET_NAME(before), before);
    GetValue(obj, GET_NAME(after), after);
    GetValue(obj, GET_NAME(changedFields), changedFields);
    GetValue(obj, GET_NAME(time), time);
    GetValue(obj, GET_NAME(callerInfo), callerInfo);
    return true;
}

bool IoErrorInfo::Marshal(json &obj) const
{
    SetValue(obj[GET_NAME(op)], op);
    SetValue(obj[GET_NAME(rc)], rc);
    SetValue(obj[GET_NAME(osErrno)], osErrno);
    SetValue(obj[GET_NAME(callerInfo)], callerInfo);
    SetValue(obj[GET_NAME(time)], time);
    return true;
}

bool IoErrorInfo::Unmarshal(const json &obj)
{
    GetValue(obj, GET_NAME(op), op);
    GetValue(obj, GET_NAME(rc), rc);
    GetValue(obj, GET_NAME(osErrno), osErrno);
    GetValue(obj, GET_NAME(callerInfo), callerInfo);
    GetValue(obj, GET_NAME(time), time);
    return true;
}

bool CorruptInfo::Marshal(json &obj) const
{
    SetValue(obj[GET_NAME(rc)], rc);
    SetValue(obj[GET_NAME(osErrno)], osErrno);
    SetValue(obj[GET_NAME(detail)], detail);
    SetValue(obj[GET_NAME(files)], files);
    SetValue(obj[GET_NAME(callerInfo)], callerInfo);
    SetValue(obj[GET_NAME(time)], time);
    return true;
}

bool CorruptInfo::Unmarshal(const json &obj)
{
    GetValue(obj, GET_NAME(rc), rc);
    GetValue(obj, GET_NAME(osErrno), osErrno);
    GetValue(obj, GET_NAME(detail), detail);
    GetValue(obj, GET_NAME(files)], files);
    GetValue(obj, GET_NAME(callerInfo), callerInfo);
    GetValue(obj, GET_NAME(time), time);
    return true;
}

bool DeleteInfo::Marshal(json &obj) const
{
    SetValue(obj[GET_NAME(files)], files);
    SetValue(obj[GET_NAME(callerInfo)], callerInfo);
    SetValue(obj[GET_NAME(time)], time);
    return true;
}

bool DeleteInfo::Unmarshal(const json &obj)
{
    GetValue(obj, GET_NAME(files), files);
    GetValue(obj, GET_NAME(callerInfo), callerInfo);
    GetValue(obj, GET_NAME(time), time);
    return true;
}

bool RdbDbInfoRecord::Marshal(json &obj) const
{
    SetValue(obj[GET_NAME(lastOpen)], lastOpen);
    SetValue(obj[GET_NAME(ioError)], ioError);
    SetValue(obj[GET_NAME(dbDelete)], dbDelete);
    SetValue(obj[GET_NAME(inodeChange)], inodeChange);
    SetValue(obj[GET_NAME(corrupt)], corrupt);
    return true;
}

bool RdbDbInfoRecord::Unmarshal(const json &obj)
{
    GetValue(obj, GET_NAME(lastOpen), lastOpen);
    GetValue(obj, GET_NAME(ioError), ioError);
    GetValue(obj, GET_NAME(dbDelete), dbDelete);
    GetValue(obj, GET_NAME(inodeChange), inodeChange);
    GetValue(obj, GET_NAME(corrupt), corrupt);
    return true;
}

static void DiffFileInfo(const std::string &prefix, const FileInfo &a, const FileInfo &b, std::vector<std::string> &out)
{
    if (a.node != b.node) {
        out.push_back(prefix + ".node");
    }
    if (a.permission.mode != b.permission.mode) {
        out.push_back(prefix + ".mode:" + a.permission.mode + "->" + b.permission.mode);
    }
}

std::vector<std::string> DiffDbFileInfo(const std::string &prefix, const DbFileInfo &before, const DbFileInfo &after)
{
    std::vector<std::string> out;
    DiffFileInfo(prefix + ".db", before.db, after.db, out);
    DiffFileInfo(prefix + ".wal", before.wal, after.wal, out);
    DiffFileInfo(prefix + ".shm", before.shm, after.shm, out);
    DiffFileInfo(prefix + ".parent", before.parent, after.parent, out);
    return out;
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

#include "raw_data_parser.h"

#include <chrono>

#include "multi_platform_endian.h"

namespace OHOS::NativeRdb {
size_t RawDataParser::ParserRawData(const uint8_t *data, size_t length, Asset &asset)
{
    size_t used = 0;
    uint16_t size = 0;

    if (sizeof(ASSET_MAGIC) > length - used) {
        return 0;
    }
    std::vector<uint8_t> alignData;
    alignData.assign(data, data + sizeof(ASSET_MAGIC));
    used += sizeof(ASSET_MAGIC);
    auto hostMagicWord = Endian::LeToH(*(reinterpret_cast<decltype(&ASSET_MAGIC)>(alignData.data())));
    if (hostMagicWord != ASSET_MAGIC) {
        return 0;
    }

    if (sizeof(size) > length - used) {
        return 0;
    }
    alignData.assign(data + used, data + used + sizeof(size));
    used += sizeof(size);
    size = Endian::LeToH(*(reinterpret_cast<decltype(&size)>(alignData.data())));
    if (size > length - used) {
        return 0;
    }
    auto rawData = std::string(reinterpret_cast<const char *>(&data[used]), size);
    InnerAsset innerAsset = InnerAsset(asset);
    if (!innerAsset.Unmarshall(rawData)) {
        return 0;
    }
    used += size;
    return used;
}

size_t RawDataParser::ParserRawData(const uint8_t *data, size_t length, Assets &assets)
{
    size_t used = 0;
    uint16_t num = 0;

    if (sizeof(ASSETS_MAGIC) > length - used) {
        return 0;
    }
    std::vector<uint8_t> alignData;
    alignData.assign(data, data + sizeof(ASSETS_MAGIC));
    used += sizeof(ASSETS_MAGIC);
    auto hostMagicWord = Endian::LeToH(*(reinterpret_cast<decltype(&ASSETS_MAGIC)>(alignData.data())));
    if (hostMagicWord != ASSETS_MAGIC) {
        return 0;
    }

    if (sizeof(num) > length - used) {
        return 0;
    }
    alignData.assign(data, data + sizeof(num));
    num = Endian::LeToH(*(reinterpret_cast<decltype(&num)>(alignData.data())));
    used += sizeof(num);
    uint16_t count = 0;
    while (used < length && count < num) {
        Asset asset;
        auto dataLen = ParserRawData(&data[used], length - used, asset);
        if (dataLen == 0) {
            break;
        }
        used += dataLen;
        assets.push_back(std::move(asset));
        count++;
    }
    return used;
}

std::vector<uint8_t> RawDataParser::PackageRawData(const Asset &asset)
{
    std::vector<uint8_t> rawData;
    InnerAsset innerAsset(const_cast<Asset &>(asset));
    auto data = Serializable::Marshall(innerAsset);
    uint16_t size = Endian::HToLe((uint16_t)data.length());
    auto leMagic = Endian::HToLe(ASSET_MAGIC);
    auto magicU8 = reinterpret_cast<uint8_t *>(const_cast<uint32_t *>(&leMagic));
    rawData.insert(rawData.end(), magicU8, magicU8 + sizeof(ASSET_MAGIC));
    rawData.insert(
        rawData.end(), reinterpret_cast<uint8_t *>(&size), reinterpret_cast<uint8_t *>(&size) + sizeof(size));
    rawData.insert(rawData.end(), data.begin(), data.end());
    return rawData;
}

std::vector<uint8_t> RawDataParser::PackageRawData(const Assets &assets)
{
    std::vector<uint8_t> rawData;
    uint16_t num = uint16_t(assets.size());
    auto leMagic = Endian::HToLe(ASSETS_MAGIC);
    auto magicU8 = reinterpret_cast<uint8_t *>(const_cast<uint32_t *>(&leMagic));
    rawData.insert(rawData.end(), magicU8, magicU8 + sizeof(ASSETS_MAGIC));
    rawData.insert(rawData.end(), reinterpret_cast<uint8_t *>(&num), reinterpret_cast<uint8_t *>(&num) + sizeof(num));
    for (auto &asset : assets) {
        auto data = PackageRawData(asset);
        rawData.insert(rawData.end(), data.begin(), data.end());
    }
    return rawData;
}

size_t RawDataParser::ParserRawData(const uint8_t *data, size_t length, std::map<std::string, Asset> &assets)
{
    Assets res;
    auto used = ParserRawData(data, length, res);
    auto it = res.begin();
    while (it != res.end()) {
        assets.insert({ it->name, *it });
        it++;
    }
    return used;
}

size_t RawDataParser::ParserRawData(const uint8_t *data, size_t length, BigInteger &bigint)
{
    size_t used = 0;
    if (sizeof(BIG_INT) > length - used) {
        return 0;
    }
    std::vector<uint8_t> copiedData;
    const uint8_t *alignData = data;
    if ((reinterpret_cast<uintptr_t>(data) & (sizeof(uintptr_t) - 1)) != 0) {
        copiedData.assign(data, data + length);
        alignData = copiedData.data();
    }
    auto magic = Endian::LeToH(*(reinterpret_cast<decltype(&BIG_INT)>(alignData)));
    used += sizeof(BIG_INT);
    if (magic != BIG_INT) {
        return 0;
    }

    if (sizeof(uint32_t) > length - used) {
        return 0;
    }

    uint32_t sign = Endian::LeToH(*(reinterpret_cast<const uint32_t *>(alignData + used)));
    used += sizeof(uint32_t);

    if (sizeof(uint64_t) > length - used) {
        return 0;
    }
    uint64_t count = Endian::LeToH(*(reinterpret_cast<const uint64_t *>(alignData + used)));
    used += sizeof(uint64_t);

    if (count > (length - used) / sizeof(uint64_t)) {
        return 0;
    }
    const uint64_t *temp = (reinterpret_cast<const uint64_t *>(alignData + used));
    std::vector<uint64_t> trueFrom(temp, temp + count);
    used += sizeof(uint64_t) * count;
    for (size_t i = 0; i < trueFrom.size(); ++i) {
        trueFrom[i] = Endian::LeToH(trueFrom[i]);
    }
    bigint = BigInteger(static_cast<int32_t>(sign), std::move(trueFrom));
    return used;
}

size_t RawDataParser::ParserRawData(const uint8_t *data, size_t length, RawDataParser::Floats &floats)
{
    size_t used = 0;
    if (sizeof(FLOUT32_ARRAY) > length - used) {
        return 0;
    }
    std::vector<uint8_t> copiedData;
    const uint8_t *alignData = data;
    if ((reinterpret_cast<uintptr_t>(data) & (sizeof(uintptr_t) - 1)) != 0) {
        copiedData.assign(data, data + length);
        alignData = copiedData.data();
    }
    auto magic = Endian::LeToH(*(reinterpret_cast<decltype(&FLOUT32_ARRAY)>(alignData)));
    used += sizeof(FLOUT32_ARRAY);
    if (magic != FLOUT32_ARRAY) {
        return 0;
    }

    if (sizeof(uint32_t) > length - used) {
        return 0;
    }

    uint32_t count = Endian::LeToH(*(reinterpret_cast<const uint32_t *>(alignData + used)));
    used += sizeof(uint32_t);

    if (count > (length - used) / sizeof(float)) {
        return 0;
    }
    auto values = reinterpret_cast<const float *>(alignData + used);
    floats.assign(values, values + count);
    used += sizeof(float) * count;
    return used;
}

std::vector<uint8_t> RawDataParser::PackageRawData(const std::map<std::string, Asset> &assets)
{
    Assets res;
    for (auto asset : assets) {
        res.push_back(asset.second);
    }
    return PackageRawData(res);
}

std::vector<uint8_t> RawDataParser::PackageRawData(const BigInteger &bigint)
{
    size_t offset = 0;
    auto size = sizeof(BIG_INT) + sizeof(uint32_t) + sizeof(uint64_t) * (bigint.Size() + 1);
    std::vector<uint8_t> rawData(size, 0);
    uint8_t *data = rawData.data();
    *(reinterpret_cast<uint32_t *>(&data[offset])) = Endian::HToLe(BIG_INT);
    offset += sizeof(BIG_INT);
    *(reinterpret_cast<uint32_t *>(&data[offset])) = Endian::HToLe(uint32_t(bigint.Sign()));
    offset += sizeof(uint32_t);
    *(reinterpret_cast<uint64_t *>(&data[offset])) = Endian::HToLe(uint64_t(bigint.Size()));
    offset += sizeof(uint64_t);
    auto trueForm = bigint.TrueForm();
    if (trueForm == nullptr) {
        return {};
    }
    for (size_t i = 0; i < bigint.Size(); ++i) {
        *(reinterpret_cast<uint64_t *>(&data[offset])) = Endian::HToLe(trueForm[i]);
        offset += sizeof(uint64_t);
    }
    return rawData;
}

std::vector<uint8_t> RawDataParser::PackageRawData(const RawDataParser::Floats &floats)
{
    size_t offset = 0;
    auto size = sizeof(FLOUT32_ARRAY) + sizeof(uint32_t) + sizeof(float) * floats.size();
    std::vector<uint8_t> rawData(size, 0);
    uint8_t *data = rawData.data();
    *(reinterpret_cast<uint32_t *>(&data[offset])) = Endian::HToLe(FLOUT32_ARRAY);
    offset += sizeof(FLOUT32_ARRAY);
    *(reinterpret_cast<uint32_t *>(&data[offset])) = Endian::HToLe(uint32_t(floats.size()));
    offset += sizeof(uint32_t);
    for (size_t i = 0; i < floats.size(); ++i) {
        *(reinterpret_cast<float *>(&data[offset])) = floats[i];
        offset += sizeof(float);
    }
    return rawData;
}

bool RawDataParser::InnerAsset::Marshal(Serializable::json &node) const
{
    SetValue(node[GET_NAME(version)], asset_.version);
    SetValue(node[GET_NAME(expiresTime)], asset_.expiresTime);
    SetValue(node[GET_NAME(id)], asset_.id);
    SetValue(node[GET_NAME(name)], asset_.name);
    SetValue(node[GET_NAME(uri)], asset_.uri);
    SetValue(node[GET_NAME(createTime)], asset_.createTime);
    SetValue(node[GET_NAME(modifyTime)], asset_.modifyTime);
    SetValue(node[GET_NAME(size)], asset_.size);
    SetValue(node[GET_NAME(hash)], asset_.hash);
    SetValue(node[GET_NAME(path)], asset_.path);
    SetValue(node[GET_NAME(status)], asset_.status);
    SetValue(node[GET_NAME(extension)], asset_.extension);
    return true;
}
bool RawDataParser::InnerAsset::Unmarshal(const Serializable::json &node)
{
    bool ret = true;
    ret = GetValue(node, GET_NAME(version), asset_.version) && ret;
    ret = GetValue(node, GET_NAME(expiresTime), asset_.expiresTime) && ret;
    ret = GetValue(node, GET_NAME(id), asset_.id) && ret;
    ret = GetValue(node, GET_NAME(name), asset_.name) && ret;
    ret = GetValue(node, GET_NAME(uri), asset_.uri) && ret;
    ret = GetValue(node, GET_NAME(createTime), asset_.createTime) && ret;
    ret = GetValue(node, GET_NAME(modifyTime), asset_.modifyTime) && ret;
    ret = GetValue(node, GET_NAME(size), asset_.size) && ret;
    ret = GetValue(node, GET_NAME(hash), asset_.hash) && ret;
    ret = GetValue(node, GET_NAME(path), asset_.path) && ret;
    ret = GetValue(node, GET_NAME(status), asset_.status) && ret;
    GetValue(node, GET_NAME(extension), asset_.extension);
    if (asset_.status == AssetValue::STATUS_DOWNLOADING &&
        asset_.expiresTime < static_cast<uint64_t>(std::chrono::system_clock::now().time_since_epoch().count())) {
        asset_.status = AssetValue::STATUS_ABNORMAL;
    }
    return ret;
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
#define LOG_TAG "SqliteFunctionRegistry"

#include "sqlite_default_function.h"

#include <sys/stat.h>

#include <vector>

#include "logger.h"
#include "raw_data_parser.h"
#include "sqlite_connection.h"
#include "sqlite_errno.h"
#include "sqlite_utils.h"

#if !defined(CROSS_PLATFORM)
#include "relational/relational_store_sqlite_ext.h"
#endif

namespace OHOS {
namespace NativeRdb {
using namespace OHOS::Rdb;

static constexpr int BACKUP_PAGES_PRE_STEP = 12800; // 1024 * 4 * 12800 == 50m
static constexpr int BACKUP_MAX_RETRY_COUNT = 10000;
static constexpr int BACKUP_MAX_TIME = 10000;
static constexpr int BACKUP_SLEEP_TIME = 1000;

void SqliteFunctionRegistry::MergeAssets(sqlite3_context *ctx, int argc, sqlite3_value **argv)
{
    // 2 is the number of parameters
    if (ctx == nullptr || argc != 2 || argv == nullptr) {
        LOG_ERROR("Parameter does not meet restrictions. ctx: %{public}d, argc: %{public}d, argv: %{public}d",
            ctx == nullptr, argc, argv == nullptr);
        return;
    }
    std::map<std::string, ValueObject::Asset> assets;
    auto data = static_cast<const uint8_t *>(sqlite3_value_blob(argv[0]));
    if (data != nullptr) {
        int len = sqlite3_value_bytes(argv[0]);
        RawDataParser::ParserRawData(data, len, assets);
    }
    std::map<std::string, ValueObject::Asset> newAssets;
    data = static_cast<const uint8_t *>(sqlite3_value_blob(argv[1]));
    if (data != nullptr) {
        int len = sqlite3_value_bytes(argv[1]);
        RawDataParser::ParserRawData(data, len, newAssets);
    }
    CompAssets(assets, newAssets);
    auto blob = RawDataParser::PackageRawData(assets);
    sqlite3_result_blob(ctx, blob.data(), blob.size(), SQLITE_TRANSIENT);
}

void SqliteFunctionRegistry::MergeAsset(sqlite3_context *ctx, int argc, sqlite3_value **argv)
{
    // 2 is the number of parameters
    if (ctx == nullptr || argc != 2 || argv == nullptr) {
        LOG_ERROR("Parameter does not meet restrictions. ctx: %{public}d, argc: %{public}d, argv: %{public}d",
            ctx == nullptr, argc, argv == nullptr);
        return;
    }
    ValueObject::Asset asset;
    size_t size = 0;
    auto data = static_cast<const uint8_t *>(sqlite3_value_blob(argv[0]));
    if (data != nullptr) {
        int len = sqlite3_value_bytes(argv[0]);
        size = RawDataParser::ParserRawData(data, len, asset);
    }
    ValueObject::Asset newAsset;
    data = static_cast<const uint8_t *>(sqlite3_value_blob(argv[1]));
    if (data != nullptr) {
        int len = sqlite3_value_bytes(argv[1]);
        RawDataParser::ParserRawData(data, len, newAsset);
    }

    if (size == 0) {
        asset = std::move(newAsset);
        if (asset.status != AssetValue::Status::STATUS_DELETE) {
            asset.status = AssetValue::Status::STATUS_INSERT;
        }
    } else if (asset.name == newAsset.name) {
        MergeAsset(asset, newAsset);
    } else {
        LOG_WARN("name change! old:%{public}s, new:%{public}s", SqliteUtils::Anonymous(asset.name).c_str(),
            SqliteUtils::Anonymous(newAsset.name).c_str());
    }
    auto blob = RawDataParser::PackageRawData(asset);
    sqlite3_result_blob(ctx, blob.data(), blob.size(), SQLITE_TRANSIENT);
}

void SqliteFunctionRegistry::CompAssets(
    std::map<std::string, ValueObject::Asset> &assets, std::map<std::string, ValueObject::Asset> &newAssets)
{
    auto oldIt = assets.begin();
    auto newIt = newAssets.begin();
    for (; oldIt != assets.end() && newIt != newAssets.end();) {
        if (oldIt->first == newIt->first) {
            MergeAsset(oldIt->second, newIt->second);
            oldIt++;
            newIt = newAssets.erase(newIt);
            continue;
        }
        if (oldIt->first < newIt->first) {
            ++oldIt;
            continue;
        }
        newIt++;
    }
    for (auto &[key, value] : newAssets) {
        value.status = ValueObject::Asset::Status::STATUS_INSERT;
        assets.insert(std::pair{ key, std::move(value) });
    }
}

void SqliteFunctionRegistry::MergeAsset(ValueObject::Asset &oldAsset, ValueObject::Asset &newAsset)
{
    using Status = ValueObject::Asset::Status;
    if (newAsset.status == Status::STATUS_DELETE) {
        oldAsset.status = Status::STATUS_DELETE;
        oldAsset.hash = "";
        oldAsset.modifyTime = "";
        oldAsset.size = "";
        oldAsset.extension = "";
        return;
    }
    auto status = static_cast<int32_t>(oldAsset.status & ~0xF0000000);
    switch (status) {
        case Status::STATUS_UNKNOWN:  // fallthrough
        case Status::STATUS_NORMAL:   // fallthrough
        case Status::STATUS_ABNORMAL: // fallthrough
        case Status::STATUS_INSERT:   // fallthrough
        case Status::STATUS_UPDATE:   // fallthrough
            if (oldAsset.modifyTime != newAsset.modifyTime || oldAsset.size != newAsset.size ||
                oldAsset.uri != newAsset.uri || oldAsset.path != newAsset.path ||
                oldAsset.extension != newAsset.extension) {
                if (oldAsset.modifyTime != newAsset.modifyTime || oldAsset.size != newAsset.size ||
                    oldAsset.uri == newAsset.uri || oldAsset.path == newAsset.path) {
                    oldAsset.expiresTime = newAsset.expiresTime;
                    oldAsset.hash = newAsset.hash;
                    oldAsset.status = Status::STATUS_UPDATE;
                }
                oldAsset.version = newAsset.version;
                oldAsset.uri = newAsset.uri;
                oldAsset.createTime = newAsset.createTime;
                oldAsset.modifyTime = newAsset.modifyTime;
                oldAsset.size = newAsset.size;
                oldAsset.path = newAsset.path;
                oldAsset.extension = newAsset.extension;
            }
            return;
        default:
            return;
    }
}

void SqliteFunctionRegistry::SqliteResultError(sqlite3_context *ctx, const int &errCode, const std::string &errMsg)
{
    sqlite3_result_error(ctx, errMsg.c_str(), -1);
    sqlite3_result_error_code(ctx, errCode);
}

void SqliteFunctionRegistry::ImportDB(sqlite3_context *ctx, int argc, sqlite3_value **argv)
{
    if (ctx == nullptr || argc != 1 || argv == nullptr) {
        LOG_ERROR("Parameter does not meet restrictions. ctx: %{public}d, argc: %{public}d, argv: %{public}d",
            ctx == nullptr, argc, argv == nullptr);
        SqliteResultError(ctx, SQLITE_ERROR, "invalid param");
        return;
    }
    std::string path;
    auto data = static_cast<const char *>(sqlite3_value_blob(argv[0]));
    if (data != nullptr) {
        path = std::string(data, sqlite3_value_bytes(argv[0]));
    }

    struct stat fileStat;
    if (stat(path.c_str(), &fileStat) != 0) {
        if (errno != ENOENT) {
            LOG_ERROR(
                "File stat error. path: %{public}s, error: %{public}d", SqliteUtils::Anonymous(path).c_str(), errno);
        }
        SqliteResultError(ctx, SQLITE_CANTOPEN, "backup failed");
        return;
    }

    sqlite3 *sourceDbHandle = nullptr;
    int32_t errCode =
        sqlite3_open_v2(path.c_str(), &sourceDbHandle, SQLITE_OPEN_READONLY | SQLITE_OPEN_FULLMUTEX, nullptr);

    auto source = std::shared_ptr<sqlite3>(sourceDbHandle, [&ctx, &errCode, &path](auto *handle) {
        sqlite3_close(handle);
        if (errCode == SQLITE_OK || errCode == SQLITE_DONE) {
            return;
        }
        LOG_ERROR("Error during backup. path: %{public}s, errCode: %{public}d, errno: %{public}d",
            SqliteUtils::Anonymous(path).c_str(), errCode, errno);
        SqliteResultError(ctx, errCode, "backup failed");
    });
    if (errCode != SQLITE_OK) {
        return;
    }
    errCode = IntegrityCheck(sourceDbHandle);
    if (errCode != SQLITE_OK) {
        return;
    }
    errCode = BackUpDB(sourceDbHandle, sqlite3_context_db_handle(ctx));
    if (errCode != SQLITE_DONE) {
        return;
    }
    sqlite3_result_null(ctx);
}

int32_t SqliteFunctionRegistry::IntegrityCheck(sqlite3 *dbHandle)
{
    int32_t errCode = SQLITE_OK;

    errCode = sqlite3_exec(
        dbHandle, "PRAGMA integrity_check",
        [](void *data, int argc, char **argv, char **colNames) -> int {
            if (argc > 0) {
                std::string result = argv[0] ? argv[0] : "";
                if (result == "ok") {
                    return 0;
                }
            }
            return 1;
        },
        nullptr, nullptr);
    if (errCode != SQLITE_OK) {
        LOG_ERROR("Integrity check failed. error: %{public}d.", errCode);
        return SQLITE_CORRUPT;
    }
    return SQLITE_OK;
}

int32_t SqliteFunctionRegistry::BackUpDB(sqlite3 *source, sqlite3 *dest)
{
    sqlite3_backup *pBackup = sqlite3_backup_init(dest, "main", source, "main");
    if (pBackup == nullptr) {
        return SQLITE_BUSY;
    }

    int retryCount = 0;
    int32_t errCode = SQLITE_OK;

    auto startTime = std::chrono::steady_clock::now();
    do {
        errCode = sqlite3_backup_step(pBackup, BACKUP_PAGES_PRE_STEP);