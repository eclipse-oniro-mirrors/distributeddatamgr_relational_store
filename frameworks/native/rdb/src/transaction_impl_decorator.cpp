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
