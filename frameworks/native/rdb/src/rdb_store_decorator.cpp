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
