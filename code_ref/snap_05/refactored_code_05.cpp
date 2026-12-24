    }
    int errCode = E_OK;
    if (count_ == 0) {
        errCode = AcquireNode(lock, interval);
    }
    if (errCode != E_OK) {
        return { errCode, nullptr };
    }
    if (nodes_.empty()) {
        LOG_ERROR("Nodes is empty.count %{public}d max %{public}d total %{public}d left %{public}d right%{public}d",
            count_, max_, total_, left_, right_);
        count_ = 0;
        return { E_ERROR, nullptr };
    }
    auto node = nodes_.back();
    nodes_.pop_back();
    count_--;
    return { E_OK, node };
}

int32_t ConnPool::Container::AcquireNode(std::unique_lock<std::mutex> &lock,
    std::chrono::milliseconds interval)
{
    if (!disable_ && !extending_) {
        return ExtendNode(lock);
    }
    if (!cond_.wait_for(lock, interval, [this]() {
        return count_ > 0 || (!disable_ && !extending_);
    })) {
        return E_DATABASE_BUSY;
    }
    if (count_ == 0 && !disable_) {
        return ExtendNode(lock);
    }
    return E_OK;
}

int32_t ConnPool::Container::ExtendNode()
{
    if (creator_ == nullptr) {
        return E_ERROR;
    }
    auto [errCode, connection] = creator_();
    return AddNode(errCode, std::move(connection));
}

int32_t ConnPool::Container::ExtendNode(std::unique_lock<std::mutex> &lock)
{
    if (creator_ == nullptr) {
        return E_ERROR;
    }
    auto creator = creator_;
    extending_ = true;
    lock.unlock();
    auto [errCode, connection] = creator();
    lock.lock();
    extending_ = false;
    errCode = AddNode(errCode, std::move(connection));
    cond_.notify_all();
    return errCode;
}

int32_t ConnPool::Container::AddNode(int32_t errCode, std::shared_ptr<Connection> connection)
{
    if (connection == nullptr) {
        return errCode;
    }
    auto node = std::make_shared<ConnNode>(connection);
    node->id_ = right_++;
    connection->SetId(node->id_);
    nodes_.push_back(node);
    details_.push_back(node);
    count_++;
    total_++;
    return E_OK;
}

void ConnPool::Container::WaitForExtension(std::unique_lock<std::mutex> &lock)
{
    cond_.wait(lock, [this]() { return !extending_; });
}

std::pair<bool, std::list<std::shared_ptr<ConnPool::ConnNode>>> ConnPool::Container::AcquireAll(
    std::chrono::milliseconds milliS)
{
    std::list<std::shared_ptr<ConnNode>> nodes;
    int32_t count = 0;
    auto interval = (milliS == INVALID_TIME) ? timeout_ : milliS;
    auto time = std::chrono::steady_clock::now() + interval;
    std::unique_lock<decltype(mutex_)> lock(mutex_);
    // Preserve a caller-owned disabled state after collecting all available nodes.
    const bool wasDisabled = disable_;
    // Prevent new connection creation while waiting for all existing nodes.
    disable_ = true;
    WaitForExtension(lock);
    while (count < total_ && cond_.wait_until(lock, time, [this]() { return count_ > 0; })) {
        nodes.merge(std::move(nodes_));
        nodes_.clear();
        count += count_;
        count_ = 0;
    }

    if (count != total_) {
        count_ = count;
        nodes_ = std::move(nodes);
        nodes.clear();
        disable_ = wasDisabled;
        cond_.notify_all();
        return {false, nodes};
    }
    auto func = [](const std::list<std::shared_ptr<ConnNode>> &nodes) -> bool {
        for (auto &node : nodes) {
            if (node->connect_ == nullptr) {
                continue;
            }
            if (node->connect_.use_count() != 1) {
                return false;
            }
        }
        return true;
    };
    bool failed = false;
    while (failed = !func(nodes), failed && cond_.wait_until(lock, time) != std::cv_status::timeout) {
    }
    if (failed) {
        count_ = count;
        nodes_ = std::move(nodes);
        nodes.clear();
    }
    disable_ = wasDisabled;
    cond_.notify_all();
    return {!failed, nodes};
}

std::shared_ptr<ConnPool::ConnNode> ConnPool::Container::AcquireById(int32_t id)
{
    std::unique_lock<decltype(mutex_)> lock(mutex_);
    WaitForExtension(lock);
    if (count_ == 0) {
        return nullptr;
    }

    std::shared_ptr<ConnPool::ConnNode> node = nullptr;
    auto it = nodes_.begin();
    decltype(it) res = nodes_.end();
    for (; it != nodes_.end(); ++it) {
        if ((*it) == nullptr || (*it)->id_ <= id) {
            continue;
        }
        if (res == nodes_.end() || (*res)->id_ > (*it)->id_) {
            res = it;
        }
    }
    if (res != nodes_.end()) {
        count_--;
        node = *res;
        nodes_.erase(res);
    }
    return node;
}

void ConnPool::Container::Disable()
{
    {
        std::unique_lock<decltype(mutex_)> lock(mutex_);
        disable_ = true;
        WaitForExtension(lock);
    }
    cond_.notify_all();
}

void ConnPool::Container::Enable()
{
    {
        std::unique_lock<decltype(mutex_)> lock(mutex_);
        disable_ = false;
    }
    cond_.notify_all();
}

int32_t ConnPool::Container::Release(std::shared_ptr<ConnNode> node)
{
    {
        std::unique_lock<decltype(mutex_)> lock(mutex_);
        if (node->id_ < left_ || node->id_ >= right_) {
            return E_OK;
        }
        if (count_ == max_) {
            total_ = total_ > count_ ? total_ - 1 : count_;
            RelDetails(node);
        } else {
            nodes_.push_front(node);
            count_++;
        }
    }
    // Wake all waiters after returning a node.
    cond_.notify_all();
    return E_OK;
}

int32_t ConnectionPool::Container::ReleaseTrans(std::shared_ptr<ConnNode> node)
{
    {
        std::unique_lock<decltype(mutex_)> lock(mutex_);
        if (node->id_ < left_ || node->id_ >= right_) {
            return E_OK;
        }
        if (node->IsRecyclable()) {
            nodes_.push_back(node);
            count_++;
        } else {
            total_--;
            RelDetails(node);
        }
    }
    // Wake all waiters after returning a node.
    cond_.notify_all();
    return E_OK;
}

int32_t ConnectionPool::Container::RelDetails(std::shared_ptr<ConnNode> node)
{
    for (auto it = details_.begin(); it != details_.end();) {
        auto detailNode = it->lock();
        if (detailNode == nullptr || detailNode->id_ == node->id_) {
            it = details_.erase(it);
        } else {
            it++;
        }
    }
    return E_OK;
}

bool ConnectionPool::CheckIntegrity(const std::string &dbPath)
{
    RdbStoreConfig config(config_);
    config.SetPath(dbPath);
    config.SetIntegrityCheck(IntegrityCheck::FULL);
    config.SetHaMode(HAMode::SINGLE);
    for (uint32_t retry = 0; retry < ITERS_COUNT; ++retry) {
        auto [ret, connection] = Connection::Create(config, true);
        if (ret == E_OK) {
            return true;
        }
        if (ret != E_SQLITE_CORRUPT || !config.IsEncrypt()) {
            break;
        }
        config.SetIter(ITER_V1);
    }
    return false;
}

int32_t ConnPool::Container::Clear()
{
    std::list<std::shared_ptr<ConnNode>> nodes;
    std::list<std::weak_ptr<ConnNode>> details;
    {
        std::unique_lock<decltype(mutex_)> lock(mutex_);
        disable_ = true;
        WaitForExtension(lock);
        nodes = std::move(nodes_);
        details = std::move(details_);
        total_ = 0;
        count_ = 0;
        if (right_ > MAX_RIGHT) {
            right_ = 0;
        }
        left_ = right_;
        creator_ = nullptr;
    }
    nodes.clear();
    details.clear();
    return 0;
}

std::pair<int32_t, std::shared_ptr<ConnPool::ConnNode>> ConnPool::Container::Create(
    bool isWriter, const RdbStoreConfig &config)
{
    auto [errCode, conn] = Connection::Create(config, isWriter);
    if (conn == nullptr) {
        LOG_ERROR("create temp connection failed, err:%{public}d", errCode);
        return { errCode, nullptr };
    }
    auto node = std::make_shared<ConnNode>(conn);
    std::unique_lock<decltype(mutex_)> lock(mutex_);
    for (auto it = details_.begin(); it != details_.end();) {
        if (it->expired()) {
            it = details_.erase(it);
        } else {
            it++;
        }
    }
    node->id_ = right_++;
    node->connect_->SetId(node->id_);
    details_.push_back(node);
    return { E_OK, node };
}

bool ConnPool::Container::IsFull()
{
    std::unique_lock<decltype(mutex_)> lock(mutex_);
    WaitForExtension(lock);
    return total_ == count_;
}

bool ConnPool::Container::Empty()
{
    std::unique_lock<decltype(mutex_)> lock(mutex_);
    WaitForExtension(lock);
    return total_ == 0;
}

int32_t ConnPool::Container::Dump(const char *header, int32_t count)
{
    std::string info;
    std::string allInfo;
    std::vector<std::shared_ptr<ConnNode>> details;
    std::string title = "B_M_T_C[" + std::to_string(count) + "," + std::to_string(max_) + "," +
                        std::to_string(total_) + "," + std::to_string(count_) + "]";
    {
        std::unique_lock<decltype(mutex_)> lock(mutex_);
        details.reserve(details_.size());
        for (auto &detail : details_) {
            auto node = detail.lock();
            if (node == nullptr) {
                continue;
            }
            details.push_back(node);
        }
    }

    for (auto &node : details) {
        info.append("<")
            .append(std::to_string(node->id_))
            .append(",")
            .append(std::to_string(node->tid_))
            .append(",")
            .append(std::to_string(node->GetUsingTime()))
            .append(">");
        // 256 represent that limit to info length
        if (info.size() > 256) {
            LOG_WARN("%{public}s %{public}s:%{public}s", header, title.c_str(), info.c_str());
            allInfo.append(header).append(": ").append(title).append(std::move(info)).append("\n");
            info.clear();
        }
    }
    LOG_WARN("%{public}s %{public}s:%{public}s", header, title.c_str(), info.c_str());
    allInfo.append(header).append(": ").append(title).append(std::move(info));
    Reportor::ReportFault(RdbFaultEvent(RdbFaultType::FT_CURD,
        E_DFX_DUMP_INFO, RdbFaultType::BUNDLE_NAME_COMMON, allInfo));
    return 0;
}

int32_t ConnectionPool::Container::ClearUnusedTrans(std::shared_ptr<ConnectionPool> pool)
{
    std::unique_lock<decltype(mutex_)> lock(mutex_);
    WaitForExtension(lock);
    int transCount = total_;
    for (auto it = nodes_.begin(); it != nodes_.end();) {
        auto unusedDuration = std::chrono::steady_clock::now() - (*it)->time_;
        if (unusedDuration < TRANS_CLEAR_INTERVAL) {
            it++;
            continue;
        }
        RelDetails(*it);
        it = nodes_.erase(it);
        total_--;
        count_--;
    }
    if (total_ != 0) {
        pool->DelayClearTrans();
    }
    LOG_INFO("%{public}d have been cleaned up, and there are %{public}d remaining to be cleaned up",
        transCount - total_, total_);
    return E_OK;
}

bool ConnPool::ConnNode::IsRecyclable()
{
    if (connect_ != nullptr) {
        return connect_->IsRecyclable();
    }
    return false;
}

std::shared_ptr<Conn> ConnPool::AcquireById(bool isReadOnly, int32_t id)
{
    Container *container = isReadOnly ? &readers_ : &writers_;
    std::shared_ptr<ConnPool::ConnNode> node = container->AcquireById(id);
    if (node == nullptr) {
        return nullptr;
    }
    auto conn = node->connect_;
    if (conn == nullptr) {
        return nullptr;
    }
    return std::shared_ptr<Connection>(conn.get(), [pool = weak_from_this(), node](auto *) mutable {
        auto realPool = pool.lock();
        if (realPool == nullptr) {
            return;
        }
        auto &container = node->IsWriter() ? realPool->writers_ : realPool->readers_;
        container.Release(node);
        node = nullptr;
    });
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
#define LOG_TAG "SqliteStatement"
#include "sqlite_statement.h"

#include <cstdint>
#include <iomanip>
#include <memory>
#include <sstream>
#include <utility>

#include "cache_block.h"
#include "connection_pool.h"
#include "corrupted_handle_manager.h"
#include "logger.h"
#include "raw_data_parser.h"
#include "rdb_errno.h"
#include "rdb_fault_hiview_reporter.h"
#include "rdb_perfStat.h"
#include "rdb_sql_log.h"
#include "rdb_db_logger_manager.h"
#include "rdb_sql_statistic.h"
#include "rdb_types.h"
#include "relational_store_client.h"
#include "remote_result_set.h"
#include "share_block.h"
#include "shared_block_serializer_info.h"
#include "sqlite3.h"
#include "sqlite3ext.h"
#include "sqlite_connection.h"
#include "sqlite_errno.h"
#include "sqlite_global_config.h"
#include "sqlite_utils.h"
#include "string_utils.h"
namespace OHOS {
namespace NativeRdb {
using namespace OHOS::Rdb;
using namespace std::chrono;
using SqlStatistic = DistributedRdb::SqlStatistic;

using PerfStat = DistributedRdb::PerfStat;
using Reportor = RdbFaultHiViewReporter;
// Setting Data Precision
constexpr SqliteStatement::Action SqliteStatement::ACTIONS[ValueObject::TYPE_MAX];
static constexpr int ERR_MSG_SIZE = 2;
static constexpr const char *ERR_MSG[] = {
    "no such table:",
    "no such column:",
    "has no column named"
};

SqliteStatement::SqliteStatement(const RdbStoreConfig *config)
    : readOnly_(false), columnCount_(0), numParameters_(0), stmt_(nullptr), sql_(""), config_(config)
{
    seqId_ = PerfStat::GenerateId();
    SqlStatistic sqlStatistic("", SqlStatistic::Step::STEP_TOTAL_REF, seqId_);
    PerfStat perfStat((config_ != nullptr) ? config_->GetPath() : "", "", SqlStatistic::Step::STEP_TOTAL_REF, seqId_);
}

SqliteStatement::~SqliteStatement()
{
    SqlStatistic sqlStatistic("", SqlStatistic::Step::STEP_TOTAL_RES, seqId_);
    PerfStat perfStat((config_ != nullptr) ? config_->GetPath() : "", "", PerfStat::Step::STEP_TOTAL_RES, seqId_);
    Finalize();
    slave_ = nullptr;
    conn_ = nullptr;
    config_ = nullptr;
}

void SqliteStatement::TableReport(const std::string &errMsg, const std::string &bundleName, ErrMsgState state)
{
    std::string custLog;
    if (!state.isCreated) {
        custLog = "table is not created " + errMsg;
        Reportor::ReportFault(RdbFaultEvent(RdbFaultType::FT_CURD, E_DFX_IS_NOT_CREATE, bundleName, custLog));
    } else if (state.isDeleted) {
        custLog = "table is deleted " + errMsg;
        Reportor::ReportFault(RdbFaultEvent(RdbFaultType::FT_CURD, E_DFX_IS_DELETE, bundleName, custLog));
    } else if (state.isRenamed) {
        custLog = "table is renamed " + errMsg;
        Reportor::ReportFault(RdbFaultEvent(RdbFaultType::FT_CURD, E_DFX_IS_RENAME, bundleName, custLog));
    } else {
        custLog = errMsg;
        Reportor::ReportFault(RdbFaultEvent(RdbFaultType::FT_CURD, E_DFX_IS_NOT_EXIST, bundleName, custLog));
    }
}

void SqliteStatement::ColumnReport(const std::string &errMsg, const std::string &bundleName, ErrMsgState state)
{
    std::string custLog;
    if (!state.isCreated) {
        custLog = "column is not created " + errMsg;
        Reportor::ReportFault(RdbFaultEvent(RdbFaultType::FT_CURD, E_DFX_IS_NOT_CREATE, bundleName, custLog));
    } else if (state.isDeleted) {
        custLog = "column is deleted " + errMsg;
        Reportor::ReportFault(RdbFaultEvent(RdbFaultType::FT_CURD, E_DFX_IS_DELETE, bundleName, custLog));
    } else if (state.isRenamed) {
        custLog = "column is renamed " + errMsg;
        Reportor::ReportFault(RdbFaultEvent(RdbFaultType::FT_CURD, E_DFX_IS_RENAME, bundleName, custLog));
    } else {
        custLog = errMsg;
        Reportor::ReportFault(RdbFaultEvent(RdbFaultType::FT_CURD, E_DFX_IS_NOT_EXIST, bundleName, custLog));
    }
}

void SqliteStatement::HandleErrMsg(const std::string &errMsg, const std::string &dbPath, const std::string &bundleName)
{
    for (auto err: ERR_MSG) {
        if (errMsg.find(err) == std::string::npos) {
            continue;
        }
        if (err == ERR_MSG[0]) {
            std::string tableName = SqliteUtils::GetErrInfoFromMsg(errMsg, err);
            ErrMsgState state = SqliteUtils::CompareTableFileContent(dbPath, bundleName, tableName);
            TableReport(errMsg, bundleName, state);
        }
        if (err == ERR_MSG[1] || err == ERR_MSG[ERR_MSG_SIZE]) {
            std::string columnName = SqliteUtils::GetErrInfoFromMsg(errMsg, err);
            ErrMsgState state = SqliteUtils::CompareColumnFileContent(dbPath, bundleName, columnName);
            ColumnReport(errMsg, bundleName, state);
        }
    }
}

void SqliteStatement::TryNotifyErrorLog(const int &errCode, sqlite3 *dbHandle, const std::string &sql)
{
    if (errCode == SQLITE_ROW || errCode == SQLITE_DONE || errCode == SQLITE_OK) {
        return ;
    }
    std::string errMsg(sqlite3_errmsg(dbHandle));
    DistributedRdb::SqlErrorObserver::ExceptionMessage exceMessage;
    exceMessage.code = errCode;
    exceMessage.message = std::move(errMsg);
    exceMessage.sql = sql;
    NativeRdb::SqlLog::Notify(config_->GetPath(), exceMessage);
}

int SqliteStatement::Prepare(sqlite3 *dbHandle, const std::string &newSql)
{
    if (sql_.compare(newSql) == 0) {
        return E_OK;
    }
    // prepare the new sqlite3_stmt
    sqlite3_stmt *stmt = nullptr;
    SqlStatistic sqlStatistic(newSql, SqlStatistic::Step::STEP_PREPARE, seqId_);
    PerfStat perfStat((config_ != nullptr) ? config_->GetPath() : "", newSql, PerfStat::Step::STEP_PREPARE, seqId_);
    int errCode = sqlite3_prepare_v2(dbHandle, newSql.c_str(), newSql.length(), &stmt, nullptr);
    if (errCode != SQLITE_OK) {
        std::string errMsg(sqlite3_errmsg(dbHandle));
        TryNotifyErrorLog(errCode, dbHandle, newSql);
        if (errMsg.size() != 0) {
            HandleErrMsg(errMsg, config_->GetPath(), config_->GetBundleName());
        }
        if (stmt != nullptr) {
            sqlite3_finalize(stmt);
        }
        if (errCode == SQLITE_NOTADB) {
            ReadFile2Buffer();
        }
        int ret = SQLiteError::ErrNo(errCode);
        if (config_ != nullptr &&
            (errCode == SQLITE_CORRUPT || (errCode == SQLITE_NOTADB && config_->GetIter() != 0))) {
            std::string detail = errCode == SQLITE_CORRUPT ? SqliteGlobalConfig::GetLastCorruptionMsg()
                : "SqliteStatement::Prepare";
            auto event = Reportor::Create(*config_, ret, detail, true);
            event.subCaseDesc = (errCode == SQLITE_CORRUPT ? RdbSubCase::NON_FIRST_PAGE : RdbSubCase::FIRST_PAGE);
            Reportor::ReportCorruptedOnce(event);
            if (config_->IsAuditEnabled()) {
                RdbDbLoggerManager::GetInstance().RecordCorrupt(config_->GetPath(), ret, errno, detail);
            }
            CorruptedHandleManager::GetInstance().HandleCorrupt(*config_);
        }
        if (config_ != nullptr) {
            Reportor::ReportFault(RdbFaultDbFileEvent(RdbFaultType::FT_CURD,
                (errCode == SQLITE_NOTADB ? E_SQLITE_NOT_DB : ret), *config_, "sqlite3_prepare_v2", true));
        }
        PrintInfoForDbError(ret, newSql);
        return ret;
    }
    InnerFinalize(); // finalize the old
    sql_ = newSql;
    stmt_ = stmt;
    readOnly_ = (sqlite3_stmt_readonly(stmt_) != 0);
    columnCount_ = sqlite3_column_count(stmt_);
    types_ = std::vector<int32_t>(columnCount_, COLUMN_TYPE_INVALID);
    numParameters_ = sqlite3_bind_parameter_count(stmt_);
    return E_OK;
}

void SqliteStatement::PrintInfoForDbError(int errCode, const std::string &sql)
{
    if (config_ == nullptr) {
        return;
    }

    if (errCode == E_SQLITE_ERROR && sql == std::string(GlobalExpr::PRAGMA_VERSION) + "=?") {
        return;
    }

    if (errCode == E_SQLITE_ERROR || errCode == E_SQLITE_BUSY || errCode == E_SQLITE_LOCKED ||
        errCode == E_SQLITE_IOERR || errCode == E_SQLITE_CANTOPEN) {
        LOG_ERROR("DbError errCode:%{public}d errno:%{public}d DbName: %{public}s ", errCode, errno,
            SqliteUtils::Anonymous(config_->GetName()).c_str());
    }
}

void SqliteStatement::ReadFile2Buffer()
{
    if (config_ == nullptr) {
        return;
    }
    std::string fileName;
    if (SqliteGlobalConfig::GetDbPath(*config_, fileName) != E_OK || access(fileName.c_str(), F_OK) != 0) {
        return;
    }
    uint64_t buffer[BUFFER_LEN] = { 0x0 };
    FILE *file = fopen(fileName.c_str(), "r");
    if (file == nullptr) {
        LOG_ERROR(
            "Open db file failed: %{public}s, errno is %{public}d", SqliteUtils::Anonymous(fileName).c_str(), errno);
        return;
    }
    size_t readSize = fread(buffer, sizeof(uint64_t), BUFFER_LEN, file);
    if (readSize != BUFFER_LEN) {
        LOG_ERROR("read db file size: %{public}zu, errno is %{public}d", readSize, errno);
        (void)fclose(file);
        return;
    }
    constexpr int bufferSize = 4;
    for (uint32_t i = 0; i < BUFFER_LEN; i += bufferSize) {
        LOG_WARN("line%{public}d: %{public}016" PRIx64 "%{public}016" PRIx64 "%{public}016" PRIx64
                 "%{public}016" PRIx64, i >> 2, buffer[i], buffer[i + 1], buffer[i + 2], buffer[i + 3]);
    }
    (void)fclose(file);
}

int SqliteStatement::BindArgs(const std::vector<ValueObject> &bindArgs)
{
    std::vector<std::reference_wrapper<ValueObject>> refBindArgs;
    for (auto &object : bindArgs) {
        refBindArgs.emplace_back(std::ref(const_cast<ValueObject &>(object)));
    }
    return BindArgs(refBindArgs);
}

int SqliteStatement::BindArgs(const std::vector<std::reference_wrapper<ValueObject>> &bindArgs)
{
    SqlStatistic sqlStatistic("", SqlStatistic::Step::STEP_PREPARE, seqId_);
    PerfStat perfStat((config_ != nullptr) ? config_->GetPath() : "", "", PerfStat::Step::STEP_PREPARE, seqId_);
    if (bound_) {
        sqlite3_reset(stmt_);
        sqlite3_clear_bindings(stmt_);
    }
    bound_ = true;
    int index = 1;
    for (auto &arg : bindArgs) {
        int ret = CheckValueObjectValid(arg.get(), index, bindArgs.size());
        if (ret != E_OK) {
            return ret;
        }
        auto action = ACTIONS[arg.get().value.index()];
        if (action == nullptr) {
            LOG_ERROR("not support the type %{public}zu", arg.get().value.index());
            return E_INVALID_ARGS;
        }
        auto errCode = action(stmt_, index, arg.get().value);
        if (errCode != SQLITE_OK) {
            LOG_ERROR("Bind has error: %{public}d, sql: %{public}s, errno %{public}d",
                errCode, SqliteUtils::SqlAnonymous(sql_).c_str(), errno);
            return SQLiteError::ErrNo(errCode);
        }
        index++;
    }

    return E_OK;
}

int SqliteStatement::CheckValueObjectValid(const ValueObject &obj, int paramPos, size_t totalParams) const
{
    std::string bundleName = (config_ != nullptr) ? config_->GetBundleName() : "";
    if (obj.value.valueless_by_exception()) {
        std::string custLog = "BindArgs valueless_by_exception: paramPos=" + std::to_string(paramPos) +
                              "/" + std::to_string(totalParams) + ", sql=" + SqliteUtils::SqlAnonymous(sql_) +
                              ", db=" + (config_ != nullptr ? SqliteUtils::Anonymous(config_->GetPath()) : "null");
        LOG_ERROR("%{public}s", custLog.c_str());
        Reportor::ReportFault(RdbFaultEvent(RdbFaultType::FT_CURD, E_DFX_VALUELESS_BY_EXCEPTION,
            bundleName, custLog));
        SetErrorMsg("Invalid args: the bind arg value is valueless by exception");
        return E_INVALID_ARGS;
    }
    size_t typeIndex = obj.value.index();
    if (typeIndex >= ValueObject::TYPE_MAX) {
        std::string custLog = "BindArgs type index out of range: typeIndex=" + std::to_string(typeIndex) +
                              ", TYPE_MAX=" + std::to_string(ValueObject::TYPE_MAX) +
                              ", paramPos=" + std::to_string(paramPos) + "/" + std::to_string(totalParams) +
                              ", sql=" + SqliteUtils::SqlAnonymous(sql_) +
                              ", db=" + (config_ != nullptr ? SqliteUtils::Anonymous(config_->GetPath()) : "null");
        LOG_ERROR("%{public}s", custLog.c_str());
        Reportor::ReportFault(RdbFaultEvent(RdbFaultType::FT_CURD, E_DFX_TYPE_INDEX_OUT_OF_RANGE,
            bundleName, custLog));
        SetErrorMsg("Invalid args: the bind arg type index is out of range");
        return E_INVALID_ARGS;
    }
    return E_OK;
}

int SqliteStatement::IsValid(int index) const
{
    if (stmt_ == nullptr) {
        LOG_ERROR("statement already close.");
        return E_ALREADY_CLOSED;
    }

    if (index >= columnCount_ || index < 0) {
        LOG_ERROR("index (%{public}d) is out of range [0, %{public}d]", index, columnCount_ - 1);
        return E_COLUMN_OUT_RANGE;
    }
    return E_OK;
}

int SqliteStatement::Prepare(const std::string &sql)
{
    if (stmt_ == nullptr) {
        SetErrorMsg("Failed to prepare statement: statement is null");
        return E_ERROR;
    }
    auto db = sqlite3_db_handle(stmt_);
    int errCode = Prepare(db, sql);
    if (errCode != E_OK) {
        return errCode;
    }

    if (slave_) {
        int errCode = slave_->Prepare(sql);
        if (errCode != E_OK) {
            LOG_WARN("slave prepare Error:%{public}d", errCode);
            SqliteUtils::SetSlaveInvalid(config_->GetPath(), SqliteUtils::SlaveInvalidReason::PREPARE_FAILED);
        }
    }
    return E_OK;
}

int SqliteStatement::Bind(const std::vector<ValueObject> &args)
{
    // A new binding round starts: drop any message from a previous round so a
    // stale semantic message can never shadow the sqlite error of this round.
    lastErrMsg_.clear();
    int count = static_cast<int>(args.size());
    std::vector<ValueObject> abindArgs;

    if (count == 0) {
        return E_OK;
    }
    // Obtains the bound parameter set.
    if ((numParameters_ != 0) && (count <= numParameters_)) {
        for (const auto &i : args) {
            abindArgs.push_back(i);
        }

        for (int i = count; i < numParameters_; i++) { // TD: when count <> numParameters
            ValueObject val;
            abindArgs.push_back(val);
        }
    }

    if (count > numParameters_) {
        LOG_ERROR("bind args count(%{public}d) > numParameters(%{public}d), sql: %{public}s", count, numParameters_,
            SqliteUtils::SqlAnonymous(sql_).c_str());
        SetErrorMsg("The number of bind args is incorrect.");
        return E_INVALID_BIND_ARGS_COUNT;
    }

    int errCode = BindArgs(abindArgs);
    if (errCode != E_OK) {
        return errCode;
    }

    if (slave_) {
        int errCode = slave_->Bind(args);
        if (errCode != E_OK) {
            LOG_ERROR("slave bind error:%{public}d", errCode);
            SqliteUtils::SetSlaveInvalid(config_->GetPath(), SqliteUtils::SlaveInvalidReason::BIND_FAILED);
        }
    }
    return E_OK;
}

std::pair<int32_t, int32_t> SqliteStatement::Count()
{
    SharedBlockInfo info(nullptr);
    info.isCountAllRows = true;
    info.isFull = true;
    info.totalRows = -1;
    auto errCode = FillBlockInfo(&info);
    if (errCode != E_OK) {
        return { errCode, INVALID_COUNT };
    }
    return { errCode, info.totalRows };
}

int SqliteStatement::Step()
{
    int ret = InnerStep();
    if (ret != E_OK) {
        return ret;
    }
    if (slave_) {
        ret = slave_->Step();
        if (ret != E_OK) {
            LOG_WARN("slave step error:%{public}d", ret);
        }
    }
    return E_OK;
}

int SqliteStatement::InnerStep()
{
    SqlStatistic sqlStatistic("", SqlStatistic::Step::STEP_EXECUTE, seqId_);
    PerfStat perfStat((config_ != nullptr) ? config_->GetPath() : "", "", PerfStat::Step::STEP_EXECUTE, seqId_);
    auto errCode = sqlite3_step(stmt_);
    auto db = sqlite3_db_handle(stmt_);
    TryNotifyErrorLog(errCode, db, sql_);
    int ret = SQLiteError::ErrNo(errCode);
    if (errCode == SQLITE_INTERRUPT) {
        LOG_WARN("InnerStep: sqlite3_step interrupted by timer during execution, sql[%{public}s]",
            SqliteUtils::SqlAnonymous(sql_).c_str());
    }
    if (config_ != nullptr && (errCode == SQLITE_CORRUPT || (errCode == SQLITE_NOTADB && config_->GetIter() != 0))) {
        std::string detail = errCode == SQLITE_CORRUPT
            ? SqliteGlobalConfig::GetLastCorruptionMsg()
            : "SqliteStatement::InnerStep";
        auto event = Reportor::Create(*config_, ret, detail, true);
        event.subCaseDesc = (errCode == SQLITE_CORRUPT ? RdbSubCase::NON_FIRST_PAGE : RdbSubCase::FIRST_PAGE);
        Reportor::ReportCorruptedOnce(event);
        if (config_->IsAuditEnabled()) {
            RdbDbLoggerManager::GetInstance().RecordCorrupt(config_->GetPath(), ret, errno, detail);
        }
        CorruptedHandleManager::GetInstance().HandleCorrupt(*config_);
    }
    if (config_ != nullptr && ret != E_OK && !config_->GetBundleName().empty()) {
        Reportor::ReportFault(RdbFaultDbFileEvent(RdbFaultType::FT_CURD, ret, *config_, "sqlite3_step", true));
    }
    PrintInfoForDbError(ret, sql_);
    return ret;
}

int SqliteStatement::Reset()
{
    if (stmt_ == nullptr) {
        return E_OK;
    }

    int errCode = sqlite3_reset(stmt_);
    if (errCode != SQLITE_OK) {
        LOG_ERROR("reset ret is %{public}d, errno is %{public}d", errCode, errno);
        return SQLiteError::ErrNo(errCode);
    }
    if (slave_) {
        errCode = slave_->Reset();
        if (errCode != E_OK) {
            LOG_WARN("slave reset error:%{public}d", errCode);
        }
    }
    return E_OK;
}

int SqliteStatement::Finalize()
{
    int errCode = InnerFinalize();
    if (errCode != E_OK) {
        return errCode;
    }

    if (slave_) {
        errCode = slave_->Finalize();
        if (errCode != E_OK) {
            LOG_WARN("slave finalize error:%{public}d", errCode);
        }
    }
    return E_OK;
}

int SqliteStatement::Execute(const std::vector<ValueObject> &args)
{
    std::vector<std::reference_wrapper<ValueObject>> refArgs;
    for (auto &object : args) {
        refArgs.emplace_back(std::ref(const_cast<ValueObject &>(object)));
    }
    return Execute(refArgs);
}

int32_t SqliteStatement::Execute(const std::vector<std::reference_wrapper<ValueObject>> &args)
{
    // A new execute round starts: drop any message from a previous round so a
    // stale semantic message can never shadow the sqlite error of this round.
    lastErrMsg_.clear();
    auto errCode = CheckEnvironment(static_cast<int>(args.size()));
    if (errCode != E_OK) {
        return errCode;
    }
    errCode = BindArgs(args);
    if (errCode != E_OK) {
        return errCode;
    }
    errCode = InnerStep();
    if (errCode != E_NO_MORE_ROWS && errCode != E_OK) {
        LOG_ERROR("sqlite3_step failed %{public}d, sql is %{public}s, errno %{public}d",
            errCode, SqliteUtils::SqlAnonymous(sql_).c_str(), errno);
        auto db = sqlite3_db_handle(stmt_);
        // errno: 28 No space left on device
        errCode = (errCode == E_SQLITE_IOERR && sqlite3_system_errno(db) == 28) ? E_SQLITE_IOERR_FULL : errCode;
        if ((errCode == E_SQLITE_IOERR || errCode == E_SQLITE_IOERR_FULL) && config_ != nullptr) {
            if (config_->IsAuditEnabled()) {
                RdbDbLoggerManager::GetInstance().RecordIoError(
                    "execute", config_->GetPath(), errCode, sqlite3_system_errno(db));
            }
        }
        return errCode;
    }

    if (slave_) {
        int code = slave_->Execute(args);
        if (code != E_OK) {
            LOG_ERROR("slave execute errCode:%{public}d, sql is %{public}s, errno %{public}d code %{public}d", errCode,
                SqliteUtils::SqlAnonymous(sql_).c_str(), errno, code);
            SqliteUtils::SetSlaveInvalid(config_->GetPath(), SqliteUtils::SlaveInvalidReason::STEP_FAILED);
        }
    }
    return E_OK;
}

std::pair<int, ValueObject> SqliteStatement::ExecuteForValue(const std::vector<ValueObject> &args)
{
    auto errCode = Execute(args);
    if (errCode == E_OK) {
        return GetColumn(0);
    }
    return { errCode, ValueObject() };
}

std::pair<int, std::vector<ValuesBucket>> SqliteStatement::ExecuteForRows(
    const std::vector<ValueObject> &args, int32_t maxCount)
{
    std::vector<std::reference_wrapper<ValueObject>> refArgs;
    for (auto &object : args) {
        refArgs.emplace_back(std::ref(const_cast<ValueObject &>(object)));
    }
    return ExecuteForRows(refArgs, maxCount);
}

std::pair<int, std::vector<ValuesBucket>> SqliteStatement::ExecuteForRows(
    const std::vector<std::reference_wrapper<ValueObject>> &args, int32_t maxCount)
{
    if (columnCount_ <= 0) {
        return { Execute(args), {} };
    }
    std::pair<int, std::vector<ValuesBucket>> ret;
    auto &[errCode, rows] = ret;
    errCode = CheckEnvironment(static_cast<int>(args.size()));
    if (errCode != E_OK) {
        return ret;
    }
    errCode = BindArgs(args);
    if (errCode != E_OK) {
        return ret;
    }

    ret = GetRows(maxCount);
    if (errCode != E_NO_MORE_ROWS && errCode != E_OK) {
        LOG_ERROR("sqlite3_step failed %{public}d, sql is %{public}s, errno %{public}d", errCode,
            SqliteUtils::SqlAnonymous(sql_).c_str(), errno);
        auto db = sqlite3_db_handle(stmt_);
        // errno: 28 No space left on device
        errCode = (errCode == E_SQLITE_IOERR && sqlite3_system_errno(db) == 28) ? E_SQLITE_IOERR_FULL : errCode;
        if ((errCode == E_SQLITE_IOERR || errCode == E_SQLITE_IOERR_FULL) && config_ != nullptr) {
            if (config_->IsAuditEnabled()) {
                RdbDbLoggerManager::GetInstance().RecordIoError(
                    "execute_for_rows", config_->GetPath(), errCode, sqlite3_system_errno(db));
            }
        }
        return ret;
    }

    if (slave_) {
        int code = slave_->Execute(args);
        if (code != E_OK) {
            LOG_ERROR("slave execute errCode:%{public}d, sql is %{public}s, errno %{public}d code %{public}d", errCode,
                SqliteUtils::SqlAnonymous(sql_).c_str(), errno, code);
            SqliteUtils::SetSlaveInvalid(config_->GetPath(), SqliteUtils::SlaveInvalidReason::STEP_FAILED);
        }
    }
    return {E_OK, rows};
}

int SqliteStatement::Changes() const
{
    if (stmt_ == nullptr) {
        return -1;
    }
    auto db = sqlite3_db_handle(stmt_);
    return sqlite3_changes(db);
}

int64_t SqliteStatement::LastInsertRowId() const
{
    if (stmt_ == nullptr) {
        return -1;
    }
    auto db = sqlite3_db_handle(stmt_);
    return sqlite3_last_insert_rowid(db);
}

int32_t SqliteStatement::GetColumnCount() const
{
    return columnCount_;
}

std::pair<int32_t, std::string> SqliteStatement::GetColumnName(int index) const
{
    int ret = IsValid(index);
    if (ret != E_OK) {
        return { ret, "" };
    }

    const char *name = sqlite3_column_name(stmt_, index);
    if (name == nullptr) {
        LOG_ERROR("column_name is null.");
        return { E_ERROR, "" };
    }
    return { E_OK, std::string(name) };
}

static int32_t Convert2ColumnType(int32_t type)
{
    switch (type) {
        case SQLITE_INTEGER:
            return int32_t(ColumnType::TYPE_INTEGER);
        case SQLITE_FLOAT:
            return int32_t(ColumnType::TYPE_FLOAT);
        case SQLITE_BLOB:
            return int32_t(ColumnType::TYPE_BLOB);
        case SQLITE_TEXT:
            return int32_t(ColumnType::TYPE_STRING);
        default:
            break;
    }
    return int32_t(ColumnType::TYPE_NULL);
}

std::pair<int32_t, int32_t> SqliteStatement::GetColumnType(int index) const
{
    int ret = IsValid(index);
    if (ret != E_OK) {
        return { ret, int32_t(ColumnType::TYPE_NULL) };
    }

    int type = sqlite3_column_type(stmt_, index);
    if (type != SQLITE_BLOB) {
        return { E_OK, Convert2ColumnType(type) };
    }

    if (types_[index] != COLUMN_TYPE_INVALID) {
        return { E_OK, types_[index] };
    }

    const char *decl = sqlite3_column_decltype(stmt_, index);
    if (decl == nullptr) {
        LOG_ERROR("invalid type %{public}d, errno %{public}d.", type, errno);
        return { E_ERROR, int32_t(ColumnType::TYPE_NULL) };
    }

    auto declType = StringUtils::TruncateAfterFirstParen(SqliteUtils::StrToUpper(decl));
    if (declType == ValueObject::DeclType<ValueObject::Asset>()) {
        types_[index] = int32_t(ColumnType::TYPE_ASSET);
    } else if (declType == ValueObject::DeclType<ValueObject::Assets>()) {
        types_[index] = int32_t(ColumnType::TYPE_ASSETS);
    } else if (declType == ValueObject::DeclType<ValueObject::FloatVector>()) {
        types_[index] = int32_t(ColumnType::TYPE_FLOAT32_ARRAY);
    } else if (declType == ValueObject::DeclType<ValueObject::BigInt>()) {
        types_[index] = int32_t(ColumnType::TYPE_BIGINT);
    } else {
        types_[index] = int32_t(ColumnType::TYPE_BLOB);
    }

    return { E_OK, types_[index] };
}

std::pair<int32_t, size_t> SqliteStatement::GetSize(int index) const
{
    auto [errCode, type] = GetColumnType(index);
    if (errCode != E_OK) {
        return { errCode, 0 };
    }

    if (type == static_cast<int32_t>(ColumnType::TYPE_BLOB) || type == static_cast<int32_t>(ColumnType::TYPE_NULL)) {
        auto size = static_cast<size_t>(sqlite3_column_bytes(stmt_, index));
        return { E_OK, size };
    } else if (type == static_cast<int32_t>(ColumnType::TYPE_STRING)) {
        // Add 1 to size for the string terminator (null character).
        auto size = static_cast<size_t>(sqlite3_column_bytes(stmt_, index) + 1);
        return { E_OK, size };
    }
    return { E_INVALID_COLUMN_TYPE, 0 };
}

std::pair<int32_t, ValueObject> SqliteStatement::GetColumn(int index) const
{
    auto [errCode, type] = GetColumnType(index);
    if (errCode != E_OK) {
        return { errCode, ValueObject() };
    }

    switch (static_cast<ColumnType>(type)) {
        case ColumnType::TYPE_FLOAT:
            return { E_OK, ValueObject(sqlite3_column_double(stmt_, index)) };
        case ColumnType::TYPE_INTEGER:
            return { E_OK, ValueObject(static_cast<int64_t>(sqlite3_column_int64(stmt_, index))) };
        case ColumnType::TYPE_STRING: {
            int size = sqlite3_column_bytes(stmt_, index);
            auto text = reinterpret_cast<const char *>(sqlite3_column_text(stmt_, index));
            return { E_OK, ValueObject(text == nullptr ? std::string("") : std::string(text, size)) };
        }
        case ColumnType::TYPE_NULL:
            return { E_OK, ValueObject() };
        default:
            break;
    }
    return { E_OK, GetValueFromBlob(index, type) };
}

std::pair<int32_t, std::vector<ValuesBucket>> SqliteStatement::GetRows(int32_t maxCount)
{
    auto colCount = GetColumnCount();
    if (colCount <= 0) {
        return { E_OK, {} };
    }
    std::vector<std::string> colNames;
    colNames.reserve(colCount);
    for (int i = 0; i < colCount; i++) {
        auto [code, colName] = GetColumnName(i);
        if (code != E_OK) {
            LOG_ERROR("GetColumnName ret %{public}d", code);
            return { code, {} };
        }
        colNames.push_back(std::move(colName));
    }
    AppDataFwk::CacheBlock block(maxCount, colNames);
    SharedBlockInfo info(&block);
    info.isCountAllRows = true;
    info.totalRows = -1;
    auto res = FillBlockInfo(&info, 0);
    if (res != E_OK) {
        LOG_ERROR("FillBlockInfo ret %{public}d", res);
        return { res, {} };
    }
    if (block.HasException()) {
        LOG_ERROR("HasException ret");
        return { E_ERROR, {} };
    }
    return { E_OK, block.StealRows() };
}

ValueObject SqliteStatement::GetValueFromBlob(int32_t index, int32_t type) const
{
    int size = sqlite3_column_bytes(stmt_, index);
    auto blob = static_cast<const uint8_t *>(sqlite3_column_blob(stmt_, index));
    if (blob == nullptr || size <= 0) {
        return ValueObject();
    }
    switch (static_cast<ColumnType>(type)) {
        case ColumnType::TYPE_ASSET: {
            Asset asset;
            RawDataParser::ParserRawData(blob, size, asset);
            return ValueObject(std::move(asset));
        }
        case ColumnType::TYPE_ASSETS: {
            Assets assets;
            RawDataParser::ParserRawData(blob, size, assets);
            return ValueObject(std::move(assets));
        }
        case ColumnType::TYPE_FLOAT32_ARRAY: {
            Floats floats;
            RawDataParser::ParserRawData(blob, size, floats);
            return ValueObject(std::move(floats));
        }
        case ColumnType::TYPE_BIGINT: {
            BigInt bigint;
            RawDataParser::ParserRawData(blob, size, bigint);
            return ValueObject(std::move(bigint));
        }
        default:
            break;
    }
    return ValueObject(std::vector<uint8_t>(blob, blob + size));
}

bool SqliteStatement::ReadOnly() const
{
    return readOnly_;
}

bool SqliteStatement::SupportBlockInfo() const
{
    auto db = sqlite3_db_handle(stmt_);
    return db != nullptr && sqlite3_db_config(db, SQLITE_USE_SHAREDBLOCK) == SQLITE_OK;
}

int32_t SqliteStatement::FillBlockInfo(SharedBlockInfo *info, int retryTime) const
{
    SqlStatistic sqlStatistic("", SqlStatistic::Step::STEP_EXECUTE, seqId_);
    PerfStat perfStat((config_ != nullptr) ? config_->GetPath() : "", "", PerfStat::Step::STEP_EXECUTE, seqId_);
    if (info == nullptr || stmt_ == nullptr) {
        return E_INVALID_ARGS;
    }
    int32_t errCode = E_OK;
    if (SupportBlockInfo()) {
        errCode = FillSharedBlockOpt(info, stmt_, retryTime);
    } else {
        errCode = FillSharedBlock(info, stmt_, retryTime);
    }
    if (errCode != E_OK) {
        if (config_ != nullptr) {
            Reportor::ReportFault(RdbFaultDbFileEvent(RdbFaultType::FT_CURD, errCode, *config_,
                "FillBlockInfo", true));
        }
        auto ret = (config_ != nullptr && errCode == E_SQLITE_CORRUPT);
        if (ret) {
            auto event = Reportor::Create(*config_, errCode,
                "FillBlockInfo: " + SqliteGlobalConfig::GetLastCorruptionMsg(), true);
            event.subCaseDesc = RdbSubCase::NON_FIRST_PAGE;
            Reportor::ReportCorruptedOnce(event);
            if (config_->IsAuditEnabled()) {
                RdbDbLoggerManager::GetInstance().RecordCorrupt(config_->GetPath(), errCode, errno,
                    "FillBlockInfo: " + SqliteGlobalConfig::GetLastCorruptionMsg());
            }
            CorruptedHandleManager::GetInstance().HandleCorrupt(*config_);
        }
        return errCode;
    }
    if (!ResetStatement(info, stmt_)) {
        LOG_ERROR("ResetStatement Failed.");
        SetErrorMsg("Failed to fill block info: reset failed");
        return E_ERROR;
    }
    return E_OK;
}

int32_t SqliteStatement::BindNil(sqlite3_stmt *stat, int index, const ValueObject::Type &arg)
{
    return sqlite3_bind_null(stat, index);
}

int32_t SqliteStatement::BindInteger(sqlite3_stmt *stat, int index, const ValueObject::Type &arg)
{
    auto val = std::get_if<int64_t>(&arg);
    if (val == nullptr) {
        return SQLITE_MISMATCH;
    }
    return sqlite3_bind_int64(stat, index, *val);
}

int32_t SqliteStatement::BindDouble(sqlite3_stmt *stat, int index, const ValueObject::Type &arg)
{
    auto val = std::get_if<double>(&arg);
    if (val == nullptr) {
        return SQLITE_MISMATCH;
    }
    return sqlite3_bind_double(stat, index, *val);
}

int32_t SqliteStatement::BindText(sqlite3_stmt *stat, int index, const ValueObject::Type &arg)
{
    auto val = std::get_if<std::string>(&arg);
    if (val == nullptr) {
        return SQLITE_MISMATCH;
    }
    return sqlite3_bind_text(stat, index, val->c_str(), val->length(), SQLITE_TRANSIENT);
}

int32_t SqliteStatement::BindBool(sqlite3_stmt *stat, int index, const ValueObject::Type &arg)
{
    auto val = std::get_if<bool>(&arg);
    if (val == nullptr) {
        return SQLITE_MISMATCH;
    }
    return sqlite3_bind_int64(stat, index, *val ? 1 : 0);
}

int32_t SqliteStatement::BindBlob(sqlite3_stmt *stat, int index, const ValueObject::Type &arg)
{
    auto val = std::get_if<std::vector<uint8_t>>(&arg);
    if (val == nullptr) {
        return SQLITE_MISMATCH;
    }

    if (val->empty()) {
        return sqlite3_bind_zeroblob(stat, index, 0);
    }
    return sqlite3_bind_blob(stat, index, static_cast<const void *>((*val).data()), (*val).size(), SQLITE_TRANSIENT);
}

int32_t SqliteStatement::BindAsset(sqlite3_stmt *stat, int index, const ValueObject::Type &arg)
{
    auto val = std::get_if<Asset>(&arg);
    if (val == nullptr) {
        return SQLITE_MISMATCH;
    }
    auto rawData = RawDataParser::PackageRawData(*val);
    return sqlite3_bind_blob(stat, index, static_cast<const void *>(rawData.data()), rawData.size(), SQLITE_TRANSIENT);
}

int32_t SqliteStatement::BindAssets(sqlite3_stmt *stat, int index, const ValueObject::Type &arg)
{
    auto val = std::get_if<Assets>(&arg);
    if (val == nullptr) {
        return SQLITE_MISMATCH;
    }
    auto rawData = RawDataParser::PackageRawData(*val);
    return sqlite3_bind_blob(stat, index, static_cast<const void *>(rawData.data()), rawData.size(), SQLITE_TRANSIENT);
}

int32_t SqliteStatement::BindFloats(sqlite3_stmt *stat, int index, const ValueObject::Type &object)
{
    auto val = std::get_if<Floats>(&object);
    if (val == nullptr) {
        return SQLITE_MISMATCH;
    }
    auto rawData = RawDataParser::PackageRawData(*val);
    return sqlite3_bind_blob(stat, index, static_cast<const void *>(rawData.data()), rawData.size(), SQLITE_TRANSIENT);
}

int32_t SqliteStatement::BindBigInt(sqlite3_stmt *stat, int index, const ValueObject::Type &arg)
{
    auto val = std::get_if<BigInt>(&arg);
    if (val == nullptr) {
        return SQLITE_MISMATCH;
    }
    auto rawData = RawDataParser::PackageRawData(*val);
    return sqlite3_bind_blob(stat, index, static_cast<const void *>(rawData.data()), rawData.size(), SQLITE_TRANSIENT);
}

int SqliteStatement::ModifyLockStatus(
    const std::string &table, const std::vector<std::vector<uint8_t>> &hashKeys, bool isLock)
{
    // A new lock round starts: drop any message from a previous round.
    lastErrMsg_.clear();
    ::DistributedDB::DBStatus ret;
    auto db = sqlite3_db_handle(stmt_);
    if (db == nullptr) {
        SetErrorMsg("Failed to modify lock status: db handle is null");
        return E_ERROR;
    }
    if (isLock) {
        ret = Lock(table, hashKeys, db);
    } else {
        ret = UnLock(table, hashKeys, db);
    }
    if (ret == ::DistributedDB::DBStatus::OK) {
        return E_OK;
    }
    if (ret == ::DistributedDB::DBStatus::WAIT_COMPENSATED_SYNC) {
        SetErrorMsg("Wait for compensated sync before modifying lock status");
        return E_WAIT_COMPENSATED_SYNC;
    }
    if (ret == ::DistributedDB::DBStatus::NOT_FOUND) {
        return E_NO_ROW_IN_QUERY;
    }
    LOG_ERROR("Lock/Unlock failed, err is %{public}d.", ret);
    SetErrorMsg("Failed to modify lock status");
    return E_ERROR;
}

std::string SqliteStatement::GetLastErrorMsg() const
{
    if (!lastErrMsg_.empty()) {
        // Read-once semantics aligned with RdbStoreImpl/AbsResultSet: the
        // message is consumed by the first reader after a failure.
        return std::move(lastErrMsg_);
    }
    auto dbHandle = sqlite3_db_handle(stmt_);
    // sqlite3_errmsg returns "not an error" (SQLITE_OK's message) when no actual
    // sqlite error occurred (e.g. the failure was in BindArgs before step()).
    // After a successful step the errcode is SQLITE_DONE/SQLITE_ROW, the same
    // "no actual error" state, so the whole success family returns empty to
    // keep the artifact from leaking.
    int errcode = sqlite3_errcode(dbHandle);
    if (errcode == SQLITE_OK || errcode == SQLITE_DONE || errcode == SQLITE_ROW) {
        return std::string();
    }
    return std::string(sqlite3_errmsg(dbHandle));
}

int SqliteStatement::InnerFinalize()
{
    if (stmt_ == nullptr) {
        return E_OK;
    }

    auto db = sqlite3_db_handle(stmt_);
    int errCode = sqlite3_finalize(stmt_);
    TryNotifyErrorLog(errCode, db, sql_);
    stmt_ = nullptr;
    sql_ = "";
    readOnly_ = false;
    columnCount_ = -1;
    numParameters_ = 0;
    types_ = std::vector<int32_t>();
    if (errCode != SQLITE_OK) {
        LOG_ERROR("finalize ret is %{public}d, errno is %{public}d", errCode, errno);
        return SQLiteError::ErrNo(errCode);
    }
    return E_OK;
}

int SqliteStatement::CheckEnvironment(int paramCount) const
{
    if (paramCount != numParameters_) {
        LOG_ERROR("bind args count(%{public}d) > numParameters(%{public}d), sql is %{public}s", paramCount,
            numParameters_, SqliteUtils::SqlAnonymous(sql_).c_str());
        SetErrorMsg("The number of bind args is incorrect.");
        return E_INVALID_BIND_ARGS_COUNT;
    }

    if (conn_ != nullptr) {
        if (!conn_->IsWriter() && !ReadOnly()) {
            return E_EXECUTE_WRITE_IN_READ_CONNECTION;
        }
        auto errCode = E_OK;
        int sqlType = SqliteUtils::GetSqlStatementType(sql_);
        if (sqlType != SqliteUtils::STATEMENT_COMMIT && sqlType != SqliteUtils::STATEMENT_ROLLBACK) {
            errCode = conn_->LimitWalSize();
        }
        if (errCode != E_OK) {
            return errCode;
        }
    }
    return E_OK;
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
#include "rdb_store.h"

#include "logger.h"
#include "sqlite_sql_builder.h"
#include "sqlite_utils.h"
#include "traits.h"
namespace OHOS::NativeRdb {
using namespace OHOS::Rdb;
RdbStore::ModifyTime::ModifyTime(
    std::shared_ptr<ResultSet> result, std::map<std::vector<uint8_t>, PRIKey> hashKeys, bool isFromRowId)
    : result_(std::move(result)), hash_(std::move(hashKeys)), isFromRowId_(isFromRowId)
{
    for (auto &[_, priKey] : hash_) {
        if (priKey.index() != Traits::variant_index_of_v<std::string, PRIKey>) {
            break;
        }
        auto *val = Traits::get_if<std::string>(&priKey);
        if (val != nullptr && maxOriginKeySize_ <= val->length()) {
            maxOriginKeySize_ = val->length() + 1;
        }
    }
}

RdbStore::ModifyTime::operator std::map<PRIKey, Date>()
{
    if (result_ == nullptr) {
        return {};
    }
    int count = 0;
    if (result_->GetRowCount(count) != E_OK || count <= 0) {
        return {};
    }
    std::map<PRIKey, Date> result;
    for (int i = 0; i < count; i++) {
        result_->GoToRow(i);
        int64_t timeStamp = 0;
        result_->GetLong(1, timeStamp);
        PRIKey index = int64_t{ 0 };
        if (isFromRowId_) {
            int64_t rowid = 0;
            result_->GetLong(0, rowid);
            index = rowid;
        } else {
            std::vector<uint8_t> hashKey;
            result_->GetBlob(0, hashKey);
            index = hash_[hashKey];
        }
        result[index] = Date(timeStamp);
    }
    return result;
}

RdbStore::ModifyTime::operator std::shared_ptr<ResultSet>()
{
    return result_;
}

RdbStore::PRIKey RdbStore::ModifyTime::GetOriginKey(const std::vector<uint8_t> &hash)
{
    auto it = hash_.find(hash);
    return it != hash_.end() ? it->second : std::monostate();
}

size_t RdbStore::ModifyTime::GetMaxOriginKeySize()
{
    return maxOriginKeySize_;
}

bool RdbStore::ModifyTime::NeedConvert() const
{
    return !hash_.empty();
}

static std::vector<ValueObject> ToValues(const std::vector<std::string> &args)
{
    std::vector<ValueObject> newArgs;
    std::for_each(args.begin(), args.end(), [&newArgs](const auto &it) {
        newArgs.push_back(ValueObject(it));
    });
    return newArgs;
}

static bool ColHasSpecificField(const std::vector<std::string> &columns)
{
    for (const std::string &column : columns) {
        if (column.find(SqliteUtils::REP) != std::string::npos) {
            return true;
        }
    }
    return false;
}

std::pair<int, int64_t> RdbStore::Insert(const std::string &table, const Row &row, Resolution resolution)
{
    InsertConfig config;
    config.resolution = resolution;
    return Insert(table, row, config);
}

std::pair<int, int64_t> RdbStore::Insert(
    const std::string &table, const Row &row, const InsertConfig &config)
{
    auto [err, rowId] = InsertWithDetail(table, row, config);
    return { err.code, rowId };
}

std::pair<RdbErr, int64_t> RdbStore::InsertWithDetail(
    const std::string &table, const Row &row, const InsertConfig &config)
{
    (void)table;
    (void)row;
    (void)config;
    return { RdbErr{ E_NOT_SUPPORT }, -1 };
}

int RdbStore::Insert(int64_t &outRowId, const std::string &table, const Row &row)
{
    auto [errCode, rowid] = Insert(table, row, NO_ACTION);
    if (errCode == E_OK) {
        outRowId = rowid;
    }
    return errCode;
}

int RdbStore::InsertWithConflictResolution(
    int64_t &outRowId, const std::string &table, const Row &row, Resolution resolution)
{
    auto [errCode, rowid] = Insert(table, row, resolution);
    if (errCode == E_OK) {
        outRowId = rowid;
    }
    return errCode;
}

int RdbStore::Replace(int64_t &outRowId, const std::string &table, const Row &row)
{
    auto [errCode, rowid] = Insert(table, row, Resolution::ON_CONFLICT_REPLACE);
    if (errCode == E_OK) {
        outRowId = rowid;
    }
    return errCode;
}

std::pair<int, int64_t> RdbStore::BatchInsert(const std::string &table, const RefRows &rows)
{
    auto [err, count] = BatchInsertWithDetail(table, rows);
    return { err.code, count };
}

int RdbStore::BatchInsert(int64_t &outInsertNum, const std::string &table, const Rows &rows)
{
    ValuesBuckets refRows;
    for (auto &row : rows) {
        refRows.Put(row);
    }
    auto [errCode, count] = BatchInsert(table, refRows);
    if (errCode == E_OK) {
        outInsertNum = count;
    }
    return errCode;
}

std::pair<int, int64_t> RdbStore::BatchInsert(const std::string &table, const RefRows &rows, Resolution resolution)
{
    auto [code, result] = BatchInsert(table, rows, ReturningConfig{}, resolution);
    return { code, result.changed };
}

std::pair<int, Results> RdbStore::BatchInsert(const std::string &table, const RefRows &rows,
    const ReturningConfig &config, Resolution resolution)
{
    BatchInsertConfig cfg;
    cfg.returning = config;
    cfg.resolution = resolution;
    return BatchInsert(table, rows, cfg);
}

std::pair<int32_t, Results> RdbStore::BatchInsert(const std::string &table, const RefRows &rows,
    const BatchInsertConfig &config)
{
    auto [err, results] = BatchInsertWithDetail(table, rows, config);
    return { err.code, results };
}

std::pair<RdbErr, Results> RdbStore::BatchInsertWithDetail(
    const std::string &table, const RefRows &rows, const BatchInsertConfig &config)
{
    (void)table;
    (void)rows;
    (void)config;
    return { RdbErr{ E_NOT_SUPPORT }, -1 };
}

std::pair<RdbErr, int64_t> RdbStore::BatchInsertWithDetail(const std::string &table, const ValuesBuckets &rows)
{
    (void)table;
    (void)rows;
    return { RdbErr{ E_NOT_SUPPORT }, -1 };
}

std::pair<int, int> RdbStore::Update(
    const std::string &table, const Row &row, const std::string &where, const Values &args, Resolution resolution)
{
    AbsRdbPredicates predicates(table);
    predicates.SetWhereClause(where);
    predicates.SetBindArgs(args);
    auto [code, result] = Update(row, predicates, ReturningConfig{}, resolution);
    return { code, result.changed };
}

int RdbStore::Update(
    int &changedRows, const std::string &table, const Row &row, const std::string &whereClause, const Values &args)
{
    auto [errCode, changes] = Update(table, row, whereClause, args, NO_ACTION);
    if (errCode == E_OK) {
        changedRows = changes;
    }
    return errCode;
}

int RdbStore::Update(int &changedRows, const Row &row, const AbsRdbPredicates &predicates)
{
    return Update(changedRows, predicates.GetTableName(), row, predicates.GetWhereClause(), predicates.GetBindArgs());
}

int RdbStore::Update(
    int &changedRows, const std::string &table, const Row &row, const std::string &whereClause, const Olds &args)
{
    return Update(changedRows, table, row, whereClause, ToValues(args));
};

std::pair<int32_t, Results> RdbStore::Update(const Row &row, const AbsRdbPredicates &predicates,
    const ReturningConfig &config, Resolution resolution)
{
    UpdateConfig cfg;
    cfg.returning = config;
    cfg.resolution = resolution;
    return Update(row, predicates, cfg);
}

std::pair<int32_t, Results> RdbStore::Update(const Row &row, const AbsRdbPredicates &predicates,
    const UpdateConfig &config)
{
    auto [err, results] = UpdateWithDetail(row, predicates, config);
    return { err.code, results };
}

std::pair<RdbErr, Results> RdbStore::UpdateWithDetail(
    const Row &row, const AbsRdbPredicates &predicates, const UpdateConfig &config)
{
    (void)row;
    (void)predicates;
    (void)config;
    return { RdbErr{ E_NOT_SUPPORT }, -1 };
}

int RdbStore::UpdateWithConflictResolution(int &changedRows, const std::string &table, const Row &row,
    const std::string &whereClause, const Olds &args, Resolution resolution)
{
    auto [errCode, changes] = Update(table, row, whereClause, ToValues(args), resolution);
    if (errCode == E_OK) {
        changedRows = changes;
    }
    return errCode;
}

int RdbStore::UpdateWithConflictResolution(int &changedRows, const std::string &table, const Row &row,
    const std::string &whereClause, const Values &args, Resolution resolution)
{
    auto [errCode, changes] = Update(table, row, whereClause, args, resolution);
    if (errCode == E_OK) {
        changedRows = changes;
    }
    return errCode;
}

int RdbStore::Delete(int &deletedRows, const std::string &table, const std::string &whereClause, const Olds &args)
{
    return Delete(deletedRows, table, whereClause, ToValues(args));
}

int RdbStore::Delete(int &deletedRows, const AbsRdbPredicates &predicates)
{
    return Delete(deletedRows, predicates.GetTableName(), predicates.GetWhereClause(), predicates.GetBindArgs());
}

int RdbStore::Delete(
    int &deletedRows, const std::string &table, const std::string &whereClause, const RdbStore::Values &args)
{
    AbsRdbPredicates predicates(table);
    predicates.SetWhereClause(whereClause);
    predicates.SetBindArgs(args);
    auto [code, result] = Delete(predicates);
    deletedRows = result.changed;
    return code;
}

std::pair<int32_t, Results> RdbStore::Delete(
    const AbsRdbPredicates &predicates, const ReturningConfig &config)
{
    // old calls new: ReturningConfig overload delegates to the per-op config canonical entry.
    return Delete(predicates, DeleteConfig{0, config});
}

std::pair<int32_t, Results> RdbStore::Delete(
    const AbsRdbPredicates &predicates, const DeleteConfig &config)
{
    auto [err, results] = DeleteWithDetail(predicates, config);
    return { err.code, results };
}

std::pair<RdbErr, Results> RdbStore::DeleteWithDetail(
    const AbsRdbPredicates &predicates, const DeleteConfig &config)
{
    (void)predicates;
    (void)config;
    return { RdbErr{ E_NOT_SUPPORT }, -1 };
}

std::shared_ptr<AbsSharedResultSet> RdbStore::Query(int &errCode, bool distinct, const std::string &table,
    const Fields &columns, const std::string &whereClause, const Values &args, const std::string &groupBy,
    const std::string &indexName, const std::string &orderBy, const int &limit, const int &offset)
{
    std::string sql;
    errCode = SqliteSqlBuilder::BuildQueryString(
        distinct, table, "", columns, whereClause, groupBy, indexName, orderBy, limit, offset, sql);
    if (errCode != E_OK) {
        return nullptr;
    }
    return QuerySql(sql, args);
}

std::shared_ptr<AbsSharedResultSet> RdbStore::Query(const AbsRdbPredicates &predicates, const Fields &columns)
{
    std::string sql;
    std::pair<bool, bool> queryStatus = { ColHasSpecificField(columns), predicates.HasSpecificField() };
    if (queryStatus.first || queryStatus.second) {
        std::string logTable = GetLogTableName(predicates.GetTableName());
        sql = SqliteSqlBuilder::BuildCursorQueryString(predicates, columns, logTable, queryStatus);
    } else {
        sql = SqliteSqlBuilder::BuildQueryString(predicates, columns);
    }
    return QuerySql(sql, predicates.GetBindArgs());
}

std::shared_ptr<AbsSharedResultSet> RdbStore::QuerySql(const std::string &sql, const Olds &args)
{
    return QuerySql(sql, ToValues(args));
}

std::shared_ptr<AbsSharedResultSet> RdbStore::QuerySql(const std::string &sql, const Values &args)
{
    return QuerySql(sql, args, QueryConfig{});
}

std::shared_ptr<AbsSharedResultSet> RdbStore::QuerySql(
    const std::string &sql, const Values &args, const QueryConfig &config)
{
    (void)sql;
    (void)args;
    (void)config;
    return nullptr;
}

std::shared_ptr<ResultSet> RdbStore::QueryByStep(const std::string &sql, const Olds &args)
{
    return QueryByStep(sql, ToValues(args));
}

std::shared_ptr<ResultSet> RdbStore::QueryByStep(const AbsRdbPredicates &predicates, const RdbStore::Fields &columns,
    bool preCount)
{
    QueryOptions options{.preCount = preCount, .isGotoNextRowReturnLastError = false};
    return QueryByStep(predicates, columns, options);
}

std::shared_ptr<ResultSet> RdbStore::QueryByStep(const std::string &sql, const Values &args, bool preCount)
{
    QueryOptions options{.preCount = preCount, .isGotoNextRowReturnLastError = false};
    return QueryByStep(sql, args, options);
}

std::shared_ptr<ResultSet> RdbStore::QueryByStep(const std::string &sql, const Values &args,
    const QueryOptions &options)
{
    return QueryByStep(sql, args, options, QueryConfig{});
}

std::shared_ptr<ResultSet> RdbStore::QueryByStep(const std::string &sql, const Values &args,
    const QueryOptions &options, const QueryConfig &config)
{
    (void)sql;
    (void)args;
    (void)options;
    (void)config;
    return nullptr;
}

std::shared_ptr<ResultSet> RdbStore::QueryByStep(const AbsRdbPredicates &predicates, const RdbStore::Fields &columns,
    const QueryOptions &options)
{
    std::string sql;
    std::pair<bool, bool> queryStatus = { ColHasSpecificField(columns), predicates.HasSpecificField() };
    if (queryStatus.first || queryStatus.second) {
        std::string table = predicates.GetTableName();
        std::string logTable = GetLogTableName(table);
        sql = SqliteSqlBuilder::BuildLockRowQueryString(predicates, columns, logTable);
    } else {
        sql = SqliteSqlBuilder::BuildQueryString(predicates, columns);
    }
    return QueryByStep(sql, predicates.GetBindArgs(), options);
}

std::shared_ptr<ResultSet> RdbStore::RemoteQuery(
    const std::string &device, const AbsRdbPredicates &predicates, const Fields &columns, int &errCode)
{
    (void)device;
    (void)predicates;
    (void)columns;
    errCode = E_NOT_SUPPORT;
    return nullptr;
}

std::pair<int32_t, std::shared_ptr<ResultSet>> RdbStore::QuerySharingResource(
    const AbsRdbPredicates &predicates, const Fields &columns)
{
    (void)predicates;
    (void)columns;
    return { E_NOT_SUPPORT, nullptr };
}

int RdbStore::ExecuteSql(const std::string &sql, const Values &args)
{
    return ExecuteSqlWithDetail(sql, args).code;
}

RdbErr RdbStore::ExecuteSqlWithDetail(const std::string &sql, const Values &args)
{
    return ExecuteWithDetail(sql, args, 0).first;
}

std::pair<int32_t, ValueObject> RdbStore::Execute(const std::string &sql, const Values &args, int64_t trxId)
{
    return Execute(sql, args, trxId, ExecuteConfig{});
}

std::pair<int32_t, ValueObject> RdbStore::Execute(
    const std::string &sql, const Values &args, int64_t trxId, const ExecuteConfig &config)
{
    auto [err, value] = ExecuteWithDetail(sql, args, trxId, config);
    return { err.code, value };
}

std::pair<RdbErr, ValueObject> RdbStore::ExecuteWithDetail(
    const std::string &sql, const Values &args, int64_t trxId, const ExecuteConfig &config)