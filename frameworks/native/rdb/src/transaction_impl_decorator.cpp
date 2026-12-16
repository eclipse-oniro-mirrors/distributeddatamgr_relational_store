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

// Inject-and-return guard for the decorated transaction data sinks: the
// verdict is by method name first, then operation family - the same shape
// as RDB_INJECT_GUARD in rdb_store_decorator.h.
#define RDB_TXN_INJECT_GUARD(op, name, ...) \
    if (injector_.Hit(name, RdbFaultOp::op)) { \
        return __VA_ARGS__; \
    }
// Inject-and-return guard for the decorated transaction cleanup methods
// (Commit/Rollback/Close): only an explicit per-method configuration can
// hit them, so the transaction-family verdict stays at the store entry
// points. On a hit return the given value without executing the parent.
#define RDB_TXN_METHOD_GUARD(name, ...) \
    if (injector_.CheckMethod(name)) { \
        return __VA_ARGS__; \
    }

TransactionImplDecorator::TransactionImplDecorator(std::shared_ptr<Connection> connection,
    const std::string &path, bool auditEnabled, std::shared_ptr<RdbFaultInjector> injector)
    : TransactionImpl(std::move(connection), path, auditEnabled), injectorHolder_(std::move(injector)),
      injector_(*injectorHolder_)
{
}

std::pair<int32_t, std::shared_ptr<Transaction>> TransactionImplDecorator::Create(int32_t type,
    std::shared_ptr<Connection> connection, const std::string &path, bool auditEnabled,
    std::shared_ptr<RdbFaultInjector> injector)
{
    // Fault-injection mock: the decorator is the transaction object of a
    // decorated store; it behaves exactly like the plain implementation
    // when the injector is inactive.
    if (injector == nullptr) {
        // RdbStoreDecorator creates its injector only after the base Init
        // returns, but the OnCreate callback runs inside that call and may
        // open transactions; bind a valid injector instead of a null one.
        injector = std::make_shared<RdbFaultInjector>(path);
    }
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

int32_t TransactionImplDecorator::Commit()
{
    // Fault-injection mock: return the corruption error without touching the database.
    RDB_TXN_METHOD_GUARD("Commit", E_SQLITE_CORRUPT)
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    return TransactionImpl::Commit();
}

int32_t TransactionImplDecorator::Rollback()
{
    RDB_TXN_METHOD_GUARD("Rollback", E_SQLITE_CORRUPT)
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    return TransactionImpl::Rollback();
}

int32_t TransactionImplDecorator::Close()
{
    RDB_TXN_METHOD_GUARD("Close", E_SQLITE_CORRUPT)
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    return TransactionImpl::Close();
}

std::pair<int32_t, int64_t> TransactionImplDecorator::Insert(
    const std::string &table, const Row &row, const InsertConfig &config)
{
    RDB_TXN_INJECT_GUARD(INSERT, "Insert", { E_SQLITE_CORRUPT, -1 })
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    return TransactionImpl::Insert(table, row, config);
}

std::pair<int32_t, int64_t> TransactionImplDecorator::BatchInsert(
    const std::string &table, const Rows &rows)
{
    RDB_TXN_INJECT_GUARD(INSERT, "BatchInsert", { E_SQLITE_CORRUPT, -1 })
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    return TransactionImpl::BatchInsert(table, rows);
}

std::pair<int32_t, int64_t> TransactionImplDecorator::BatchInsert(
    const std::string &table, const RefRows &rows)
{
    RDB_TXN_INJECT_GUARD(INSERT, "BatchInsert", { E_SQLITE_CORRUPT, -1 })
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    return TransactionImpl::BatchInsert(table, rows);
}

std::pair<int32_t, Results> TransactionImplDecorator::BatchInsert(
    const std::string &table, const RefRows &rows, const BatchInsertConfig &config)
{
    RDB_TXN_INJECT_GUARD(INSERT, "BatchInsert", { E_SQLITE_CORRUPT, {} })
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    return TransactionImpl::BatchInsert(table, rows, config);
}

std::pair<int32_t, Results> TransactionImplDecorator::Update(
    const Row &row, const AbsRdbPredicates &predicates, const UpdateConfig &config)
{
    RDB_TXN_INJECT_GUARD(UPDATE, "Update", { E_SQLITE_CORRUPT, {} })
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    return TransactionImpl::Update(row, predicates, config);
}

std::pair<int32_t, Results> TransactionImplDecorator::Delete(
    const AbsRdbPredicates &predicates, const DeleteConfig &config)
{
    RDB_TXN_INJECT_GUARD(DELETE, "Delete", { E_SQLITE_CORRUPT, {} })
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    return TransactionImpl::Delete(predicates, config);
}

std::shared_ptr<ResultSet> TransactionImplDecorator::QueryByStep(const std::string &sql, const Values &args,
    const QueryOptions &options, const QueryConfig &config)
{
    RDB_TXN_INJECT_GUARD(QUERY, "QueryByStep", nullptr)
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    return WrapIfConfigured(TransactionImpl::QueryByStep(sql, args, options, config));
}

std::shared_ptr<ResultSet> TransactionImplDecorator::QueryByStep(const AbsRdbPredicates &predicates,
    const Fields &columns, const QueryOptions &options, const QueryConfig &config)
{
    RDB_TXN_INJECT_GUARD(QUERY, "QueryByStep", nullptr)
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    return WrapIfConfigured(TransactionImpl::QueryByStep(predicates, columns, options, config));
}

std::pair<int32_t, ValueObject> TransactionImplDecorator::Execute(
    const std::string &sql, const Values &args, const ExecuteConfig &config)
{
    RDB_TXN_INJECT_GUARD(EXECUTE_SQL, "Execute", { E_SQLITE_CORRUPT, {} })
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    return TransactionImpl::Execute(sql, args, config);
}

std::pair<int32_t, Results> TransactionImplDecorator::ExecuteExt(
    const std::string &sql, const Values &args, const ExecuteConfig &config)
{
    RDB_TXN_INJECT_GUARD(EXECUTE_SQL, "ExecuteExt", { E_SQLITE_CORRUPT, {} })
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    return TransactionImpl::ExecuteExt(sql, args, config);
}

std::shared_ptr<ResultSet> TransactionImplDecorator::WrapIfConfigured(
    std::shared_ptr<ResultSet> resultSet) const
{
    if (resultSet != nullptr && injector_.HasEntry()) {
        return std::make_shared<RdbResultSetDecorator<ResultSet>>(resultSet, injectorHolder_);
    }
    return resultSet;
}

} // namespace NativeRdb
} // namespace OHOS
