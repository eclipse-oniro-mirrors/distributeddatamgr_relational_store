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
