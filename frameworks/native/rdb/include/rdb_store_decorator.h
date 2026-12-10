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

#ifndef NATIVE_RDB_RDB_STORE_DECORATOR_H
#define NATIVE_RDB_RDB_STORE_DECORATOR_H

#include <memory>
#include <string>
#include <utility>

#include "rdb_fault_injector.h"
#include "rdb_store_impl.h"

namespace OHOS {
namespace NativeRdb {

// Decorated store - the default store object returned by RdbStoreManager.
// It derives from RdbStoreImpl so every method it does not override is
// inherited and works unchanged (Sync, Backup, observers, ...), and it
// overrides only the final sinks that the RdbStore base-class template
// methods funnel every public overload of a family into (see rdb_store.cpp).
// The role is twofold: each override carries the per-call instrumentation
// (HITRACE, stat reporting, SQL statistics, perf statistics - moved here
// from rdb_store_impl.cpp so the implementation keeps only the functional
// core), and it applies the fault-injection verdict carried by the per-store
// injector through the RDB_FAULT_INJECT_* guards: a hit
// returns E_SQLITE_CORRUPT without touching the database (still fully
// observable, since the instrumentation has already run), otherwise the
// call goes to the parent. Result sets returned by the query sinks are
// wrapped so resultSetRead faults surface on the read interface callers
// use, and transactions are constructed decorated with the same injector.
// When the mock is compiled out (user builds, RDB_FAULT_INJECTION_ENABLE
// unset) the guards expand to nothing and the decorator behaves exactly
// like the plain implementation.

class RdbStoreDecorator final : public RdbStoreImpl {
public:
    explicit RdbStoreDecorator(const RdbStoreConfig &config);

    std::pair<RdbErr, int64_t> InsertWithDetail(
        const std::string &table, const Row &row, const InsertConfig &config) override;
    std::pair<RdbErr, int64_t> BatchInsertWithDetail(const std::string &table, const ValuesBuckets &rows) override;
    std::pair<RdbErr, Results> BatchInsertWithDetail(
        const std::string &table, const RefRows &rows, const BatchInsertConfig &config) override;
    std::pair<RdbErr, Results> UpdateWithDetail(
        const Row &row, const AbsRdbPredicates &predicates, const UpdateConfig &config) override;
    std::pair<RdbErr, Results> DeleteWithDetail(
        const AbsRdbPredicates &predicates, const DeleteConfig &config) override;
    std::shared_ptr<AbsSharedResultSet> QuerySql(
        const std::string &sql, const Values &args, const QueryConfig &config) override;
    std::shared_ptr<ResultSet> QueryByStep(
        const std::string &sql, const Values &args, const QueryOptions &options, const QueryConfig &config) override;
    std::pair<RdbErr, ValueObject> ExecuteWithDetail(
        const std::string &sql, const Values &args, int64_t trxId, const ExecuteConfig &config) override;
    RdbErr ExecuteSqlWithDetail(const std::string &sql, const Values &args) override;
    std::pair<int32_t, Results> ExecuteExt(const std::string &sql, const Values &args) override;
    int ExecuteAndGetLong(int64_t &outValue, const std::string &sql, const Values &args) override;
    int ExecuteAndGetString(std::string &outValue, const std::string &sql, const Values &args) override;
    int ExecuteForLastInsertedRowId(int64_t &outValue, const std::string &sql, const Values &args) override;
    int ExecuteForChangedRowCount(int64_t &outValue, const std::string &sql, const Values &args) override;
    int Count(int64_t &outValue, const AbsRdbPredicates &predicates) override;
    std::pair<RdbErr, std::shared_ptr<Transaction>> CreateTransactionWithDetail(int32_t type) override;
    RdbErr BeginTransactionWithDetail() override;
    std::pair<RdbErr, int64_t> BeginTransWithDetail() override;
    RdbErr RollBackWithDetail() override;
    RdbErr RollBackWithDetail(int64_t trxId) override;
    RdbErr CommitWithDetail() override;
    RdbErr CommitWithDetail(int64_t trxId) override;

    RdbErr BackupWithDetail(
        const std::string &databasePath, const std::vector<uint8_t> &encryptKey, bool verifyDb) override;
    RdbErr RestoreWithDetail(const std::string &backupPath, const std::vector<uint8_t> &newKey) override;
    int ForceRestore(const std::string &backupPath, const std::vector<uint8_t> &newKey) override;

    int32_t Init(int version, RdbOpenCallback &openCallback, bool isNeedSetAcl = false,
        bool isSilentAccessible = false) override;

private:
    std::pair<int32_t, std::shared_ptr<Transaction>> CreateTransactionObj(
        int32_t type, std::shared_ptr<Connection> conn) override;

    std::string dbPath_;
    // Per-store fault injector (see rdb_fault_injector.h): created
    // idempotently at the start of Init - outside the manager lock so the
    // config file read never happens inside a critical section, and before
    // the base call so the open callbacks' operations are covered by the
    // budget too. Passed to the transaction and result-set decorators this
    // store creates, so the budget state is shared by everything serving
    // the database. Consumed only through the RDB_FAULT_INJECT_* macros; a
    // null injector reads as a miss.
    std::shared_ptr<RdbFaultInjector> injector_;
    // Per-store once_flag serializing injector creation (replaces a process-global
    // mutex): only concurrent opens of the same store block each other.
    std::once_flag createOnce_;
};

} // namespace NativeRdb
} // namespace OHOS

#endif // NATIVE_RDB_RDB_STORE_DECORATOR_H
