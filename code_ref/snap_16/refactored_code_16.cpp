    {
        return isFull;
    }

private:
    AppDataFwk::AbsSharedBlock *sharedBlock_;
    sqlite3_stmt *statement_ = nullptr;
    int anumColumns;
    int atotalRows;
    int astartPos;
    int raddedRows;
    bool isFull = false;
};

struct Sqlite3SharedBlockMethods {
    int iVersion;
    void *pContext;
    int countAllRows;
    int startPos;
    int requiredPos;
    int (*xAddRow)(void *pCtx, int addedRows);
    int (*xReset)(void *pCtx, int startPos);
    int (*xFinish)(void *pCtx, int addedRows, int totalRows);
    int (*xPutString)(void *pCtx, int addedRows, int column, const char *text, int len);
    int (*xPutLong)(void *pCtx, int addedRows, int column, sqlite3_int64 value);
    int (*xPutDouble)(void *pCtx, int addedRows, int column, double value);
    int (*xPutBlob)(void *pCtx, int addedRows, int column, const void *blob, int len);
    int (*xPutNull)(void *pCtx, int addedRows, int column);
    int (*xPutOther)(void *pCtx, int addedRows, int column);
    // Additional methods may be added in future releases
};

static const int SQLITE_DBCONFIG_SET_SHAREDBLOCK = 2004;

static const int SQLITE_DBCONFIG_USE_SHAREDBLOCK = 2005;
#ifdef __cplusplus
}
#endif
} // namespace NativeRdb
} // namespace OHOS

#endif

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

#define LOG_TAG "CorruptedHandleManager"

#include "corrupted_handle_manager.h"
#include "logger.h"
#include "rdb_platform.h"
#include "rdb_store_manager.h"
#include "sqlite_utils.h"
#include "task_executor.h"

namespace OHOS {
namespace NativeRdb {
using namespace OHOS::Rdb;
CorruptedHandleManager &CorruptedHandleManager::GetInstance()
{
    static CorruptedHandleManager instance;
    return instance;
}

int CorruptedHandleManager::Register(const RdbStoreConfig &config, std::shared_ptr<CorruptHandler> corruptHandler)
{
    if (corruptHandler == nullptr) {
        LOG_ERROR("register failed: corruptHandler is null.");
        return E_INVALID_ARGS;
    }

    std::string path = config.GetPath();
    if (path.empty()) {
        LOG_ERROR("register failed: invalid database path.");
        return E_INVALID_ARGS;
    }
    auto result = handlers_.ComputeIfAbsent(path, [&corruptHandler](const std::string &key) {
        return corruptHandler;
    });
    if (!result) {
        LOG_ERROR(
            "corruptHandler for path %{public}s has already been registered.", SqliteUtils::Anonymous(path).c_str());
        return E_SUB_LIMIT_REACHED;
    }
    return E_OK;
}

int CorruptedHandleManager::Unregister(const RdbStoreConfig &config)
{
    handlers_.Erase(config.GetPath());
    return E_OK;
}

void CorruptedHandleManager::PauseCallback()
{
    uint64_t tid = GetThreadId();
    pausedPaths_.Compute(tid, [](const uint64_t &key, int &value) {
        value++;
        return true;
    });
}

void CorruptedHandleManager::ResumeCallback()
{
    uint64_t tid = GetThreadId();
    pausedPaths_.ComputeIfPresent(tid, [](const uint64_t &key, int &value) {
        value--;
        return value > 0;
    });
}

std::shared_ptr<CorruptHandler> CorruptedHandleManager::GetHandler(const RdbStoreConfig &config)
{
    auto [isFound, handler] = handlers_.Find(config.GetPath());
    if (isFound) {
        return handler;
    }
    return nullptr;
}

void CorruptedHandleManager::HandleCorrupt(const RdbStoreConfig &config)
{
    uint64_t tid = GetThreadId();
    auto [isExist, count] = pausedPaths_.Find(tid);
    auto handler = CorruptedHandleManager::GetInstance().GetHandler(config.GetPath());
    if (handler == nullptr || (isExist && count > 0)) {
        return;
    }
    auto taskPool = TaskExecutor::GetInstance().GetExecutor();
    if (taskPool == nullptr) {
        LOG_ERROR("Get thread pool failed");
        return;
    }
    taskPool->Execute([handler, config]() {
        handler->OnCorruptHandler(config);
    });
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

#define LOG_TAG "RdbSqlLog"

#include "rdb_sql_log.h"

#include "concurrent_map.h"
#include "logger.h"
#include "rdb_errno.h"
#include "rdb_platform.h"
#include "task_executor.h"

namespace OHOS::NativeRdb {
ConcurrentMap<std::string, std::set<std::shared_ptr<SqlErrorObserver>>> SqlLog::observerSets_;
std::atomic<bool> SqlLog::enabled_ = false;
std::shared_mutex SqlLog::mutex_;
std::map<uint64_t, int32_t> SqlLog::suspenders_;
int SqlLog::Subscribe(const std::string storeId, std::shared_ptr<SqlErrorObserver> observer)
{
    observerSets_.Compute(storeId, [observer](const std::string& key, auto& observers) {
        observers.insert(observer);
        enabled_ = true;
        return true;
    });
    return E_OK;
}

int SqlLog::Unsubscribe(const std::string storeId, std::shared_ptr<SqlErrorObserver> observer)
{
    observerSets_.ComputeIfPresent(storeId,
        [observer](const std::string& key, std::set<std::shared_ptr<SqlErrorObserver>>& observers) {
            observers.erase(observer);
            return observer !=nullptr && !observers.empty();
        });
    observerSets_.DoActionIfEmpty([]() {
        enabled_ = false;
    });
    return E_OK;
}

void SqlLog::Notify(const std::string &storeId, const ExceptionMessage &exceptionMessage)
{
    if (!enabled_ || IsPause()) {
        return;
    }
    if (!observerSets_.Contains(storeId)) {
        return;
    }
    auto executor = TaskExecutor::GetInstance().GetExecutor();
    if (executor == nullptr) {
        return;
    }
    executor->Execute([exceptionMessage, storeId]() {
        auto it = observerSets_.Find(storeId);
        if (!it.first) {
            return;
        }
        for (const auto &observer: it.second) {
            if (observer) {
                observer->OnErrorLog(exceptionMessage);
            }
        }
    });
}

void SqlLog::Pause()
{
    std::unique_lock<decltype(mutex_)> lock(mutex_);
    suspenders_[GetThreadId()] = std::max(1, ++suspenders_[GetThreadId()]);
}

void SqlLog::Resume()
{
    std::unique_lock<decltype(mutex_)> lock(mutex_);
    suspenders_[GetThreadId()] = std::max(0, --suspenders_[GetThreadId()]);
}

bool SqlLog::IsPause()
{
    std::shared_lock<decltype(mutex_)> lock(mutex_);
    auto it = suspenders_.find(GetThreadId());
    return it != suspenders_.end() && it->second > 0;
}

SqlLog::SqlLog()
{
}

SqlLog::~SqlLog()
{
}

}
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
#include "values_buckets.h"

#include "rdb_errno.h"

namespace OHOS {
namespace NativeRdb {
ValuesBuckets::ValuesBuckets()
{
    fields_ = std::make_shared<std::set<std::string>>();
    values_ = std::make_shared<std::set<ValueObject>>();
}

ValuesBuckets::ValuesBuckets(const std::vector<ValuesBucket> &rows) : ValuesBuckets()
{
    buckets_.reserve(rows.size());
    for (const auto &bucket : rows) {
        Put(bucket);
    }
}

ValuesBuckets::ValuesBuckets(std::vector<ValuesBucket> &&rows) noexcept : ValuesBuckets()
{
    buckets_.reserve(rows.size());
    for (auto &bucket : rows) {
        Put(std::move(bucket));
    }
}

size_t ValuesBuckets::RowSize() const
{
    return buckets_.size();
}

std::pair<ValuesBuckets::FieldsType, ValuesBuckets::ValuesType> ValuesBuckets::GetFieldsAndValues() const
{
    return { fields_, values_ };
}

void ValuesBuckets::Reserve(int32_t size)
{
    buckets_.reserve(size);
}

void ValuesBuckets::Clear()
{
    buckets_.clear();
    fields_->clear();
    values_->clear();
}

void ValuesBuckets::Put(const ValuesBucket &bucket)
{
    BucketType row;
    for (const auto &[field, value] : bucket.values_) {
        auto fieldResult = fields_->insert(field);
        auto valueResult = values_->insert(value);
        row.insert(std::make_pair(std::ref(const_cast<std::string &>(*fieldResult.first)),
            std::ref(const_cast<ValueObject &>(*valueResult.first))));
    }
    buckets_.push_back(std::move(row));
}

void ValuesBuckets::Put(ValuesBucket &&bucket)
{
    BucketType row;
    for (auto &[field, value] : bucket.values_) {
        auto fieldResult = fields_->insert(std::move(field));
        auto valueResult = values_->insert(std::move(value));
        row.insert(std::make_pair(std::ref(const_cast<std::string &>(*fieldResult.first)),
            std::ref(const_cast<ValueObject &>(*valueResult.first))));
    }
    buckets_.push_back(std::move(row));
}

std::pair<int, ValuesBuckets::ValueType> ValuesBuckets::Get(size_t row, const FieldType &field) const
{
    ValueObject empty;
    std::reference_wrapper<ValueObject> emptyRef(empty);
    if (row >= buckets_.size()) {
        return { E_INVALID_ARGS, emptyRef };
    }

    auto &bucket = buckets_[row];
    auto it = bucket.find(field);
    if (it == bucket.end()) {
        return { E_INVALID_ARGS, emptyRef };
    }

    return { E_OK, it->second };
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

#ifndef NATIVE_RDB_SHARE_BLOCK_H
#define NATIVE_RDB_SHARE_BLOCK_H

#include <sqlite3sym.h>

#include <string>

namespace OHOS {
namespace AppDataFwk {
class AbsSharedBlock;
}
namespace NativeRdb {
#ifdef __cplusplus
extern "C" {
#endif
enum FillOneRowResult {
    FILL_ONE_ROW_SUCESS,
    SHARED_BLOCK_IS_FULL,
    FILL_ONE_ROW_FAIL,
};

struct SharedBlockInfo {
    AppDataFwk::AbsSharedBlock *sharedBlock = nullptr;

    int startPos;
    int addedRows;
    int requiredPos;
    int totalRows;
    int isCountAllRows;
    int columnNum;
    bool isFull;
    bool hasException;

    SharedBlockInfo(AppDataFwk::AbsSharedBlock *sharedBlock) : sharedBlock(sharedBlock)
    {
        startPos = 0;
        addedRows = 0;
        requiredPos = 0;
        totalRows = 0;
        isCountAllRows = 0;
        columnNum = 0;
        isFull = false;
        hasException = false;
    }
};

int DefAddRow(void *pCtx, int addedRows);
int DefReset(void *pCtx, int startPos);
int DefFinish(void *pCtx, int addedRows, int totalRows);
int DefPutString(void *pCtx, int addedRows, int column, const char *text, int size);
int DefPutLong(void *pCtx, int addedRows, int column, sqlite3_int64 value);
int DefPutDouble(void *pCtx, int addedRows, int column, double value);
int DefPutBlob(void *pCtx, int addedRows, int column, const void *blob, int len);
int DefPutNull(void *pCtx, int addedRows, int column);
int DefPutOther(void *pCtx, int addedRows, int column);
int SeriAddRow(void *pCtx, int addedRows);
int SeriReset(void *pCtx, int startPos);
int SeriFinish(void *pCtx, int addedRows, int totalRows);
int SeriPutString(void *pCtx, int addedRows, int column, const char *text, int size);
int SeriPutLong(void *pCtx, int addedRows, int column, sqlite3_int64 value);
int SeriPutDouble(void *pCtx, int addedRows, int column, double value);
int SeriPutBlob(void *pCtx, int addedRows, int column, const void *blob, int len);
int SeriPutNull(void *pCtx, int addedRows, int column);
int SeriPutOther(void *pCtx, int addedRows, int column);
int FillSharedBlockOpt(SharedBlockInfo *info, sqlite3_stmt *stmt, int retryTime);
FillOneRowResult FillOneRowOfString(
    AppDataFwk::AbsSharedBlock *sharedBlock, sqlite3_stmt *statement, int startPos, int addedRows, int pos);
FillOneRowResult FillOneRowOfLong(
    AppDataFwk::AbsSharedBlock *sharedBlock, sqlite3_stmt *statement, int startPos, int addedRows, int pos);
FillOneRowResult FillOneRowOfFloat(
    AppDataFwk::AbsSharedBlock *sharedBlock, sqlite3_stmt *statement, int startPos, int addedRows, int pos);
FillOneRowResult FillOneRowOfBlob(
    AppDataFwk::AbsSharedBlock *sharedBlock, sqlite3_stmt *statement, int startPos, int addedRows, int pos);
FillOneRowResult FillOneRowOfNull(
    AppDataFwk::AbsSharedBlock *sharedBlock, sqlite3_stmt *statement, int startPos, int addedRows, int pos);
FillOneRowResult FillOneRow(
    AppDataFwk::AbsSharedBlock *sharedBlock, sqlite3_stmt *statement, int numColumns, int startPos, int addedRows);
void FillRow(SharedBlockInfo *info, sqlite3_stmt *stmt);
void DefFillRow(SharedBlockInfo *info, sqlite3_stmt *stmt);
int FillSharedBlock(SharedBlockInfo *info, sqlite3_stmt *stmt, int retryTime);
bool ResetStatement(SharedBlockInfo *info, sqlite3_stmt *stmt);
#ifdef __cplusplus
}
#endif
} // namespace NativeRdb
} // namespace OHOS

#endif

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

#include "string_utils.h"

namespace OHOS {
namespace NativeRdb {
std::string StringUtils::SurroundWithQuote(const std::string &value, const std::string &quote)
{
    if (value.empty()) {
        return value;
    }
    return quote + value + quote;
}

// Join array members as parameters of a function call.
std::string StringUtils::SurroundWithFunction(
    const std::string &function, const std::string &separator, const std::vector<std::string> &array)
{
    std::string builder(function);
    builder += "(";
    bool isFirst = true;
    for (const auto &text : array) {
        if (!isFirst) {
            builder = builder + " " + separator + " ";
        } else {
            isFirst = false;
        }
        builder += text;
    }
    builder += ")";
    return builder;
}

std::vector<std::string> StringUtils::Split(const std::string &str, const std::string &delim)
{
    std::vector<std::string> res;
    size_t pos = 0;
    while (pos < str.size()) {
        size_t found = str.find(delim, pos);
        if (found == std::string::npos) {
            res.push_back(str.substr(pos));
            break;
        }
        res.push_back(str.substr(pos, found - pos));
        pos = found + delim.size();
    }
    return res;
}

std::string StringUtils::ExtractFilePath(const std::string &fileFullName)
{
    return std::string(fileFullName).substr(0, fileFullName.rfind("/") + 1);
}

std::string StringUtils::ExtractFileName(const std::string &fileFullName)
{
    return std::string(fileFullName).substr(fileFullName.rfind("/") + 1, fileFullName.size());
}

std::string StringUtils::TruncateAfterFirstParen(const std::string &str)
{
    size_t pos = str.find('(');
    return (pos != std::string::npos) ? str.substr(0, pos) : str;
}

std::string StringUtils::GetParentPath(const std::string &path)
{
    size_t pos = path.find_last_of("/\\");
    if (pos == std::string::npos) {
        return "";
    }
    if (pos == 0) {
        return "/";
    }
    return path.substr(0, pos);
}

StringUtils::StringUtils()
{
}
StringUtils::~StringUtils()
{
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

#ifndef NATIVE_RDB_SQLITE_GLOBAL_CONFIG_H
#define NATIVE_RDB_SQLITE_GLOBAL_CONFIG_H

#include <string>

#include "rdb_store_config.h"

namespace OHOS {
namespace NativeRdb {

class GlobalExpr {
public:
    static constexpr bool CALLBACK_LOG_SWITCH = true;                  /* Sqlite callback log switch */
    static constexpr int SOFT_HEAP_LIMIT = 8 * 1024 * 1024;            /* 8MB */
    static constexpr int DB_PAGE_SIZE = 4096;                          /* default page size : 4k */
    static constexpr int DB_JOURNAL_SIZE = 1024 * 1024;                /* default file size : 1M */
    static constexpr int CLEAR_MEMORY_SIZE = 1024 * 1024;              /* default file size : 1M */
    static constexpr ssize_t DB_WAL_SIZE_LIMIT_MIN = 20 * 1024 * 1024; /* default wal file maximum size : 20M */
    static constexpr ssize_t DB_WAL_WARNING_SIZE = 256 * 1024 * 1024;  /* default wal file maximum size : 256M */
    static constexpr ssize_t DB_WAL_DEFAULT_SIZE = 0x20000000;         /* default wal file size 512M */
    static constexpr ssize_t DB_WAL_SIZE_LIMIT_MAX = 0x7FFFFFFF;       /* default wal file maximum size : 2G - 1 */
    static constexpr int WAL_AUTO_CHECKPOINT = 100;                    /* 100 pages */
    static constexpr int APP_DEFAULT_UMASK = 0002;
    static constexpr int SQLITE_MAX_COLUMN = 2000;
    static constexpr char ATTACH_BACKUP_SQL[] = "ATTACH ? AS backup KEY ?";
    static constexpr char ATTACH_WITH_KEY_SQL[] = "ATTACH DATABASE ? AS ? KEY ?";
    static constexpr char ATTACH_SQL[] = "ATTACH DATABASE ? AS ?";
    static constexpr char DETACH_SQL[] = "DETACH DATABASE ?";
    static constexpr char EXPORT_SQL[] = "SELECT export_database('backup')";
    static constexpr char DETACH_BACKUP_SQL[] = "detach backup";
    static constexpr char PRAGMA_JOUR_MODE_EXP[] = "PRAGMA journal_mode";
    static constexpr char PRAGMA_BACKUP_JOUR_MODE_WAL[] = "PRAGMA backup.journal_mode=WAL";
    static constexpr char PRAGMA_VERSION[] = "PRAGMA user_version";
    static constexpr char JOURNAL_MODE_WAL[] = "WAL";
    static constexpr char DEFAULE_SYNC_MODE[] = "FULL";
    static constexpr char MEMORY_DB_PATH[] = ":memory:";
    static constexpr char SHARED_MEMORY_DB_PATH_PREFIX[] = "file:";
    static constexpr char SHARED_MEMORY_DB_PATH_SUFFIX[] = "?mode=memory&cache=shared";
    static constexpr char CODEC_HMAC_ALGO[] = "PRAGMA codec_hmac_algo=sha256";
    static constexpr char CODEC_HMAC_ALGO_PREFIX[] = "PRAGMA codec_hmac_algo='";
    static constexpr char CODEC_KDF_ALGO_PREFIX[] = "PRAGMA codec_kdf_algo='";
    static constexpr char CODEC_PAGE_SIZE_PREFIX[] = "PRAGMA codec_page_size=";
    static constexpr char CODEC_REKEY_HMAC_ALGO[] = "PRAGMA codec_rekey_hmac_algo=sha256";
    static constexpr char CIPHER_DEFAULT_ALGO[] = "PRAGMA codec_cipher='aes-256-gcm'";
    static constexpr char CIPHER_ALGO_PREFIX[] = "PRAGMA codec_cipher='";
    static constexpr char ALGO_SUFFIX[] = "'";
    static constexpr char CIPHER_KDF_ITER[] = "PRAGMA codec_kdf_iter=";
    static constexpr char CIPHER_DEFAULT_ATTACH_HMAC_ALGO[] = "PRAGMA cipher_default_attach_hmac_algo=sha256";
    static constexpr char CIPHER_DEFAULT_ATTACH_CIPHER_PREFIX[] = "PRAGMA cipher_default_attach_cipher='";
    static constexpr char CIPHER_DEFAULT_ATTACH_HMAC_ALGO_PREFIX[] = "PRAGMA cipher_default_attach_hmac_algo='";
    static constexpr char CIPHER_DEFAULT_ATTACH_KDF_ALGO_PREFIX[] = "PRAGMA cipher_default_attach_kdf_algo='";
    static constexpr char CIPHER_DEFAULT_ATTACH_PAGE_SIZE_PREFIX[] = "PRAGMA cipher_default_attach_page_size=";
    static constexpr char CIPHER_DEFAULT_ATTACH_KDF_ITER_PREFIX[] = "PRAGMA cipher_default_attach_kdf_iter=";
    static constexpr char PRAGMA_META_DOUBLE_WRITE[] = "PRAGMA meta_double_write=enabled";
    static constexpr char REKEY_HMAC_ALGO[] = "PRAGMA codec_rekey_hmac_algo='";
};

class SqliteGlobalConfig {
public:
    SqliteGlobalConfig();
    ~SqliteGlobalConfig();
    static void InitSqliteGlobalConfig();
    static void Log(const void *data, int err, const char *msg);
    static std::string GetMemoryDbPath();
    static std::string GetSharedMemoryDbPath(const std::string &name);
    static int GetPageSize();
    static std::string GetSyncMode();
    static int GetJournalFileSize();
    static int GetWalAutoCheckpoint();
    static std::string GetDefaultJournalMode();
    static int GetDbPath(const RdbStoreConfig &config, std::string &dbPath);
    static void Corruption(void *arg, const void *msg);
    static std::string GetLastCorruptionMsg();
    static int EnableIOGuard();

private:
    static void SqliteErrReport(int err, const char *msg);
};

} // namespace NativeRdb
} // namespace OHOS

#endif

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

#include "big_integer.h"

namespace OHOS::NativeRdb {
BigInteger::BigInteger(int64_t value)
{
    if (value < 0) {
        sign_ = 1;
        value *= -1;
    }
    value_.push_back(value);
}

BigInteger::BigInteger(int32_t sign, std::vector<uint64_t>&& trueForm)
    : sign_(sign), value_(std::move(trueForm))
{
}

BigInteger::BigInteger(const BigInteger &other)
{
    operator=(other);
}

BigInteger::BigInteger(BigInteger &&other)
{
    operator=(std::move(other));
}

BigInteger &BigInteger::operator=(const BigInteger &other)
{
    if (this == &other) {
        return *this;
    }
    sign_ = other.sign_;
    value_ = other.value_;
    return *this;
}

BigInteger &BigInteger::operator=(BigInteger &&other)
{
    if (this == &other) {
        return *this;
    }
    sign_ = other.sign_;
    value_ = std::move(other.value_);
    other.sign_ = 0;
    return *this;
}

bool BigInteger::operator==(const BigInteger &other)
{
    if (sign_ != other.sign_) {
        return false;
    }
    return value_ == other.value_;
}

bool BigInteger::operator<(const BigInteger &rhs)
{
    return sign_ != rhs.sign_ ? (sign_ > rhs.sign_) : (sign_ == 0 ? (value_ < rhs.value_) : (rhs.value_ < value_));
}

int32_t BigInteger::Sign() const
{
    return sign_;
}

size_t BigInteger::Size() const
{
    return value_.size();
}

const uint64_t *BigInteger::TrueForm() const
{
    return value_.data();
}

std::vector<uint64_t> BigInteger::Value() const
{
    return value_;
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

#ifndef NATIVE_RDB_SQLITE_ERRNO_H
#define NATIVE_RDB_SQLITE_ERRNO_H

#include <sqlite3sym.h>
#include <algorithm>
#include <map>

#include "rdb_errno.h"

#ifndef SQLITE_META_RECOVERED
#define SQLITE_META_RECOVERED 66
#endif
namespace OHOS {
namespace NativeRdb {
struct SQLiteErrorCode {
    int sqliteError;
    int rdbError;
};
static constexpr SQLiteErrorCode SQLiteErrorCodes[] = {
    { SQLITE_ERROR, E_SQLITE_ERROR },
    { SQLITE_PERM, E_SQLITE_PERM },
    { SQLITE_ABORT, E_SQLITE_ABORT },
    { SQLITE_BUSY, E_SQLITE_BUSY },
    { SQLITE_LOCKED, E_SQLITE_LOCKED },
    { SQLITE_NOMEM, E_SQLITE_NOMEM },
    { SQLITE_READONLY, E_SQLITE_READONLY },
    { SQLITE_INTERRUPT, E_SQLITE_INTERRUPT},
    { SQLITE_IOERR, E_SQLITE_IOERR },
    { SQLITE_CORRUPT, E_SQLITE_CORRUPT },
    { SQLITE_FULL, E_SQLITE_FULL },
    { SQLITE_CANTOPEN, E_SQLITE_CANTOPEN },
    { SQLITE_SCHEMA, E_SQLITE_SCHEMA },
    { SQLITE_TOOBIG, E_SQLITE_TOOBIG },
    { SQLITE_CONSTRAINT, E_SQLITE_CONSTRAINT },
    { SQLITE_MISMATCH, E_SQLITE_MISMATCH },
    { SQLITE_MISUSE, E_SQLITE_MISUSE },
    { SQLITE_NOTADB, E_SQLITE_CORRUPT },
    { SQLITE_META_RECOVERED, E_SQLITE_META_RECOVERED },
    { SQLITE_ROW, E_OK },
    { SQLITE_DONE, E_NO_MORE_ROWS },
};

static constexpr bool IsIncreasing()
{
    for (size_t i = 1; i < sizeof(SQLiteErrorCodes) / sizeof(SQLiteErrorCode); i++) {
        if (SQLiteErrorCodes[i].sqliteError <= SQLiteErrorCodes[i - 1].sqliteError) {
            return false;
        }
    }
    return true;
}
// JS_ERROR_CODE_MSGS must ensure increment
static_assert(IsIncreasing());

static int GetRdbErrorCode(int32_t errorCode)
{
    auto jsErrorCode = SQLiteErrorCode{ errorCode, -errorCode };
    auto iter = std::lower_bound(SQLiteErrorCodes,
        SQLiteErrorCodes + sizeof(SQLiteErrorCodes) / sizeof(SQLiteErrorCodes[0]), jsErrorCode,
        [](const SQLiteErrorCode &jsErrorCode1, const SQLiteErrorCode &jsErrorCode2) {
            return jsErrorCode1.sqliteError < jsErrorCode2.sqliteError;
        });
    if (iter < SQLiteErrorCodes + sizeof(SQLiteErrorCodes) / sizeof(SQLiteErrorCodes[0]) &&
        iter->sqliteError == errorCode) {
        return iter->rdbError;
    }
    return -errorCode;
}
class SQLiteError {
public:
    static int ErrNo(int sqliteErr)
    {
        return GetRdbErrorCode(sqliteErr);
    }
};
} // namespace NativeRdb
} // namespace OHOS

#endif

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

#include "rdb_radar_reporter.h"

#include "hisysevent_c.h"
#include "rdb_errno.h"

namespace OHOS::NativeRdb {

static constexpr const char *ORG_PKG_VALUE = "distributeddata";
static constexpr const char *EVENT_NAME = "DISTRIBUTED_RDB_BEHAVIOR";
static constexpr const char *UNKNOW = "unknow";
static constexpr const char *DISTRIBUTED_DATAMGR = "DISTDATAMGR";

std::string RdbRadar::hostPkg_{ "" };
std::mutex RdbRadar::mutex_;

RdbRadar::RdbRadar(Scene scene, const char *funcName, std::string bundleName)
    : scene_(scene), funcName_(funcName), bundleName_(bundleName)
{
    if (funcName_ == nullptr) {
        funcName_ = UNKNOW;
    }
    LocalReport(scene_, funcName_, STATE_START);
}

RdbRadar::~RdbRadar()
{
    LocalReport(scene_, funcName_, STATE_FINISH, errCode_);
}

RdbRadar &RdbRadar::operator=(int errCode)
{
    errCode_ = errCode;
    return *this;
}

RdbRadar::operator int() const
{
    return errCode_;
}

void RdbRadar::LocalReport(int bizSence, const char *funcName, int state, int errCode)
{
    int stageRes = static_cast<int>(StageRes::RES_SUCCESS);
    if (errCode != E_OK) {
        stageRes = static_cast<int>(StageRes::RES_FAILED);
    }

    std::string hostPkg = GetHostPkgInfo();
    char *hostPkgPtr = hostPkg.data();
    if (hostPkgPtr == nullptr) {
        return;
    }
    HiSysEventParam params[] = {
        {.name = "ORG_PKG", .t = HISYSEVENT_STRING, .v = { .s = const_cast<char *>(ORG_PKG_VALUE) }, .arraySize = 0, },
        {.name = "FUNC", .t = HISYSEVENT_STRING, .v = { .s = const_cast<char *>(funcName) }, .arraySize = 0, },
        {.name = "BIZ_SCENE", .t = HISYSEVENT_INT32, .v = { .i32 = bizSence }, .arraySize = 0, },
        {.name = "BIZ_STAGE", .t = HISYSEVENT_INT32, .v = { .i32 = SYNC_STAGE_RUN }, .arraySize = 0, },
        {.name = "STAGE_RES", .t = HISYSEVENT_INT32, .v = { .i32 = stageRes }, .arraySize = 0, },
        {.name = "ERROR_CODE", .t = HISYSEVENT_INT32, .v = { .i32 = errCode }, .arraySize = 0, },
        {.name = "BIZ_STATE", .t = HISYSEVENT_INT32, .v = { .i32 = state }, .arraySize = 0, },
        {.name = "HOST_PKG", .t = HISYSEVENT_STRING, .v = { .s = hostPkgPtr }, .arraySize = 0, },
    };

    OH_HiSysEvent_Write(
        DISTRIBUTED_DATAMGR, EVENT_NAME, HISYSEVENT_BEHAVIOR, params, sizeof(params) / sizeof(params[0]));
    return;
}

std::string RdbRadar::GetHostPkgInfo()
{
    std::lock_guard<std::mutex> lockGuard(mutex_);
    if (!hostPkg_.empty()) {
        return hostPkg_;
    }
    hostPkg_ = bundleName_;
    return hostPkg_;
}
} // namespace OHOS::NativeRdb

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

#define LOG_TAG "RdbICUManager"
#include "rdb_icu_manager.h"

#include <dlfcn.h>

#include "global_resource.h"
#include "logger.h"
#include "rdb_errno.h"
namespace OHOS::NativeRdb {
using namespace OHOS::Rdb;
RdbICUManager &RdbICUManager::GetInstance()
{
    static RdbICUManager instance;
    return instance;
}

int32_t RdbICUManager::ConfigLocale(sqlite3 *db, const std::string &localeStr)
{
    auto handle = GetApiInfo();
    if (handle.configIcuLocaleFunc == nullptr) {
        LOG_ERROR("dlsym(ConfigLocal) failed!");
        return E_NOT_SUPPORT;
    }
    return handle.configIcuLocaleFunc(db, localeStr);
}

RdbICUManager::RdbICUManager()
{
    handle_ = nullptr;
}

RdbICUManager::~RdbICUManager()
{
    if (handle_ != nullptr) {
        dlclose(handle_);
        handle_ = nullptr;
    }
}

int32_t RdbICUManager::CleanUp()
{
    auto handle = GetApiInfo();
    if (handle.cleanUpFunc == nullptr) {
        LOG_ERROR("dlsym(CleanUp) failed!");
        return E_NOT_SUPPORT;
    }
    auto code = handle.cleanUpFunc();
    if (code != E_OK) {
        return code;
    }
    std::lock_guard<decltype(mutex_)> lock(mutex_);
    dlclose(handle_);
    handle_ = nullptr;
    apiInfo_.cleanUpFunc = nullptr;
    apiInfo_.configIcuLocaleFunc = nullptr;
    return E_OK;
}

RdbICUManager::ICUAPIInfo RdbICUManager::GetApiInfo()
{
    std::lock_guard<decltype(mutex_)> lock(mutex_);
    if (handle_ != nullptr) {
        return apiInfo_;
    }
    handle_ = dlopen("librelational_store_icu.z.so", RTLD_LAZY);
    if (handle_ == nullptr) {
        LOG_ERROR("dlopen(librelational_store_icu) failed!");
        return apiInfo_;
    }
    GlobalResource::RegisterClean(GlobalResource::ICU, []() { return RdbICUManager::GetInstance().CleanUp(); });
    apiInfo_.configIcuLocaleFunc = reinterpret_cast<ConfigICULocaleFunc>(dlsym(handle_, "ConfigICULocale"));
    apiInfo_.cleanUpFunc = reinterpret_cast<CleanUpFunc>(dlsym(handle_, "CleanUp"));
    return apiInfo_;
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
#ifndef NATIVE_RDB_TRANSACTION_IMPL_H
#define NATIVE_RDB_TRANSACTION_IMPL_H

#include <memory>
#include <mutex>
#include <vector>

#include "connection.h"
#include "rdb_errno.h"
#include "sql_timeout_guard.h"
#include "transaction.h"

namespace OHOS::NativeRdb {
class RdbStore;
class RdbAuditLogger;
class TransactionImpl : public Transaction {
public:
    TransactionImpl(std::shared_ptr<Connection> connection, const std::string &path, bool auditEnabled);
    ~TransactionImpl() override;

    int32_t Close() override;

    std::pair<int32_t, int64_t> BatchInsert(const std::string &table, const Rows &rows) override;
    std::shared_ptr<ResultSet> QueryByStep(const std::string &sql, const Values &args, const QueryOptions &options,
        const QueryConfig &config = {}) override;
    std::shared_ptr<ResultSet> QueryByStep(const AbsRdbPredicates &predicates, const Fields &columns,
        const QueryOptions &options, const QueryConfig &config = {}) override;

    RdbErr CommitWithDetail() override;
    RdbErr RollbackWithDetail() override;
    std::pair<RdbErr, int64_t> BatchInsertWithDetail(const std::string &table, const RefRows &rows) override;
    std::pair<RdbErr, int64_t> InsertWithDetail(
        const std::string &table, const Row &row, const InsertConfig &config) override;
    std::pair<RdbErr, Results> BatchInsertWithDetail(
        const std::string &table, const RefRows &rows, const BatchInsertConfig &config) override;
    std::pair<RdbErr, Results> UpdateWithDetail(
        const Row &row, const AbsRdbPredicates &predicates, const UpdateConfig &config) override;
    std::pair<RdbErr, Results> DeleteWithDetail(
        const AbsRdbPredicates &predicates, const DeleteConfig &config) override;
    std::pair<RdbErr, ValueObject> ExecuteWithDetail(
        const std::string &sql, const Values &args, const ExecuteConfig &config) override;
    std::pair<int32_t, Results> ExecuteExt(
        const std::string &sql, const Values &args, const ExecuteConfig &config) override;
    static std::pair<int32_t, std::shared_ptr<Transaction>> Create(
        int32_t type, std::shared_ptr<Connection> connection, const std::string &path, bool auditEnabled = false);

protected:
    // Begin is invoked by TransactionImplDecorator::Create, which
    // constructs the decorated transaction for a decorated store.
    int32_t Begin(int32_t type);

private:
    static std::string GetBeginSql(int32_t type);
    int32_t CloseInner(bool connRecycle = true);
    std::shared_ptr<RdbStore> GetStore();
    std::shared_ptr<Connection> GetConnection();
    void AddResultSet(std::weak_ptr<ResultSet> resultSet);
    std::unique_ptr<SqlTimeoutGuard> MakeGuard(int64_t timeoutMs);
    void AuditSql(const std::string &op, const std::string &tbl, int64_t rows);

    std::string path_;
    uint32_t seqId_ = 0;
    std::recursive_mutex mutex_;
    std::shared_ptr<RdbStore> store_;
    std::shared_ptr<Connection> connection_;
    std::vector<std::weak_ptr<ResultSet>> resultSets_;
    const std::unique_ptr<RdbAuditLogger> auditLoggerHolder_;
    RdbAuditLogger &auditLogger_;

    static const int32_t regCreator_;
    static constexpr char COMMIT_SQL[] = "COMMIT;";
    static constexpr char ROLLBACK_SQL[] = "ROLLBACK;";
    static constexpr const char *BEGIN_SQLS[] = { "BEGIN DEFERRED;", "BEGIN IMMEDIATE;", "BEGIN EXCLUSIVE;" };
};
} // namespace OHOS::NativeRdb
#endif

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

#ifndef RDB_AUDIT_LOGGER_MANAGER_H
#define RDB_AUDIT_LOGGER_MANAGER_H

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <sys/stat.h>

namespace OHOS {
namespace NativeRdb {

// Directory mode for audit subdirectories: owner+group rwx, others no access.
// Directories require execute (x) permission to be traversable and to allow
// file creation inside; 0660 (rw-rw----) lacks x and would block file creation.
constexpr mode_t AUDIT_DIR_MODE = 0770;

// Singleton owning the events.log persistence (the append-only jsonl audit
// trail). This object operates ONLY on events.log (+ events.lock); the four
// overwrite blocks of audit.json are handled by the separate RdbDbLoggerManager.
// Both share the same audit root directory, which the RdbAuditLogger façade
// probes once and passes in via Init (per confirmed design).
//
// Writes are best-effort and asynchronous (TaskExecutor), never blocking the DB
// caller. Callers dispatch the entire pipeline (data collection + JSON building
// + file write) onto the executor thread themselves; AppendEventSync is the
// synchronous write used inside that pipeline.
//
// Directory layout (probed by the façade):
//   SA:  /data/log/hiaudit/rdb/{uid}/
//   App: /data/storage/el2/log/rdb/
// Files: events.log, events.1.log, events.lock
class RdbAuditLoggerManager {
public:
    static RdbAuditLoggerManager &GetInstance();
    ~RdbAuditLoggerManager();
    RdbAuditLoggerManager(const RdbAuditLoggerManager &) = delete;
    RdbAuditLoggerManager &operator=(const RdbAuditLoggerManager &) = delete;

    // Receive the probed audit root directory from the façade. Idempotent.
    void Init(const std::string &auditDir);

    bool IsInitialized() const { return initialized_.load(std::memory_order_acquire); }

    // Synchronous append of a jsonl line to events.log. Called from inside an
    // executor task — not intended for direct caller use.
    void AppendEventSync(const std::string &jsonLine);

    // Convenience: build an IGR log line and append it asynchronously.
    // Convenience: build a PRG log line (PRAGMA statement + rc) and append asynchronously.
    void OnPragma(const std::string &dbPath, const std::string &sql, int rc, const std::string &result);

private:
    RdbAuditLoggerManager();

    void MaybeRotateLog();
    void WriteLineLocked(const std::string &line);

    std::string auditDir_;
    int writeFd_ = -1;  // persistent fd for events.log
    int lockFd_ = -1;  // persistent fd for events.lock (cross-process)
    std::atomic<bool> initialized_ = false;
    // Rate limit: at most 60 lines per second. Excess lines are dropped; one
    // RATE_LIMIT summary line replaces all dropped lines at the next window start.
    int64_t rateLimitWindowStart_ = 0;
    size_t rateLimitCount_ = 0;
    size_t droppedCount_ = 0;
    mutable std::mutex mutex_;
};

} // namespace NativeRdb
} // namespace OHOS

#endif // RDB_AUDIT_LOGGER_MANAGER_H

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
#define LOG_TAG "RdbStatReporter"

#include "rdb_stat_reporter.h"

#include <chrono>

#include "logger.h"
#include "rdb_errno.h"
#include "rdb_time_utils.h"
#include "sqlite_global_config.h"
#include "sqlite_utils.h"
#include "task_executor.h"

namespace OHOS::NativeRdb {
using namespace OHOS::Rdb;
constexpr int32_t WAIT_TIME = 600;
constexpr int32_t TIMEOUT_FIRST = 1500;
constexpr int32_t TIMEOUT_SECOND = 5000;
constexpr int32_t TIMEOUT_THIRD = 10000;
std::atomic<std::chrono::steady_clock::time_point> RdbStatReporter::reportTime_ =
    std::chrono::steady_clock::time_point();

RdbStatReporter::RdbStatReporter(
    StatType statType, SubType subType, const RdbStoreConfig &config, std::shared_ptr<ReportFunc> func)
{
    if (func == nullptr) {
        return;
    }
    startTime_ = std::chrono::steady_clock::now();
    statEvent_.statType = static_cast<uint32_t>(statType);
    statEvent_.bundleName = config.GetBundleName();
    statEvent_.storeName = SqliteUtils::Anonymous(config.GetName());
    statEvent_.subType = static_cast<uint32_t>(subType);
    reportFunc_ = std::move(func);
}

RdbStatReporter::~RdbStatReporter()
{
    if (reportFunc_ == nullptr) {
        return;
    }
    auto endTime = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime_).count();
    auto loadedReportTime = reportTime_.load();
    auto reportInterval = std::chrono::duration_cast<std::chrono::seconds>(endTime - loadedReportTime).count();
    statEvent_.costTime = GetTimeType(static_cast<uint32_t>(duration));
    if (statEvent_.costTime > TIME_LEVEL_NONE &&
        (loadedReportTime == std::chrono::steady_clock::time_point() || reportInterval >= WAIT_TIME)) {
        auto pool = TaskExecutor::GetInstance().GetExecutor();
        if (pool == nullptr) {
            LOG_WARN("task pool err when RdbStatReporter");
            return;
        }
        pool->Execute([report = std::move(reportFunc_), statEvent = std::move(statEvent_)]() {
            (*report)(statEvent);
        });
        reportTime_.store(std::chrono::steady_clock::now());
    }
}

TimeType RdbStatReporter::GetTimeType(uint32_t costTime)
{
    if (costTime < TIMEOUT_FIRST) {
        return TIME_LEVEL_NONE;
    } else if (costTime < TIMEOUT_SECOND) {
        return TIME_LEVEL_FIRST;
    } else if (costTime < TIMEOUT_THIRD) {
        return TIME_LEVEL_SECOND;
    }
    return TIME_LEVEL_THIRD;
}

} // namespace OHOS::NativeRdb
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

#ifndef NATIVE_RDB_HMFS_TAG_UTIL_H
#define NATIVE_RDB_HMFS_TAG_UTIL_H

#include <cstdint>
#include <string>

namespace OHOS {
namespace NativeRdb {

/**
 * @brief Utility of the HMFS key-file dump-stack tag (deletion dump-stack for db/wal/shm).
 *
 * The tag state is owned by the HMFS file system (inode level); this utility only forwards
 * get/clear requests through HMFS ioctl commands. All methods degrade silently: on
 * failure a negative value is returned and callers must not block database business flows.
 */
class HmfsTagUtil {
public:
    // Return contract of the query API: FLAG_SET (1) means the dump-stack tag is set;
    // 0 means not set; a negative value means failure (silent degrade).
    static constexpr int FLAG_SET = 1; /* NOLINT */

    /**
     * @brief Queries the dump-stack tag of the file.
     * @return FLAG_SET if the tag is set, 0 if not; a negative value on failure.
     */
    static int GetKeyFileFlag(const std::string &path);

    /**
     * @brief Clears the dump-stack tag of the file.
     * @return 0 on success; a negative value on failure.
     */
    static int ClearKeyFileFlag(const std::string &path);

    /**
     * @brief Clears the dump-stack tags of db/wal/shm of the given database path before
     * a journal-mode switch (Attach/Detach); SQLite removes wal/shm through its own VFS,
     * outside DeleteFile. Only tagged files are cleared; failures fall through silently.
     */
    static void ClearDbFileTags(const std::string &dbPath);

private:
    static constexpr int FLAG_UNSET = 0;                       /* NOLINT */
    static constexpr int MAX_FILE_NAME_LEN = 255; /* NOLINT */ // bytes, excluding the terminator

    /**
     * @brief Checks whether the file name is valid for the HMFS key-file ioctl.
     * Only a plain file name (no path separator, not "." or "..", length within
     * MAX_FILE_NAME_LEN) is allowed, which prevents directory traversal.
     */
    static bool IsValidFileName(const std::string &fileName);

    /**
     * @brief Queries the dump-stack tag of the file.
     * @return FLAG_SET if the tag is set, FLAG_UNSET if not; a negative value on failure.
     */
    static int GetKeyFileFlag(int dirFd, const std::string &fileName);

    /**
     * @brief Clears the dump-stack tag of the file.
     * @return 0 on success; a negative value on failure.
     */
    static int ClearKeyFileFlag(int dirFd, const std::string &fileName);

    static int ExecuteIoctl(int dirFd, unsigned long cmd, const std::string &fileName, uint32_t *outFlags);

    static int ExecuteByPath(unsigned long cmd, const std::string &path, uint32_t *outFlags);
};
} // namespace NativeRdb
} // namespace OHOS
#endif // NATIVE_RDB_HMFS_TAG_UTIL_H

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
#define LOG_TAG "RestrictedDBManager"
#include "restricted_db_manager.h"
#include <sstream>
#include <fstream>

#include "logger.h"
namespace OHOS::NativeRdb {
using namespace OHOS::Rdb;
static constexpr const char *RESTRICTED_DB_CONF_PATH = "/system/etc/restricteddb/conf/";
static constexpr const char *RESTRICTED_DB_JSON_PATH = "restricted_db_config.json";
RestrictedDBManager &RestrictedDBManager::GetInstance()
{
    static RestrictedDBManager instance;
    return instance;
}

void RestrictedDBManager::Init()
{
    if (isInitialized_) {
        return;
    }
    std::lock_guard<std::mutex> lock(initMutex_);
    if (isInitialized_) {
        return;
    }
    std::ifstream fin(std::string(RESTRICTED_DB_CONF_PATH) + std::string(RESTRICTED_DB_JSON_PATH));
    if (!fin.good()) {
        return;
    }
    std::string jsonStr;
    std::string line;
    while (fin.good()) {
        std::string line;
        std::getline(fin, line);
        jsonStr += line;
    }
    RestrictedDBManager::DBInfo dbInfo;
    dbInfo.Unmarshall(jsonStr);
    owner_ = dbInfo.owner;
    storeName_ = dbInfo.storeName;
    fin.close();
    isInitialized_ = true;
}

bool RestrictedDBManager::IsDbAccessOutOfBounds(const std::string &caller)
{
    return owner_ != caller;
}

bool RestrictedDBManager::IsTargetDB(const std::string &storeName)
{
    Init();
    return storeName_ == storeName;
}

bool RestrictedDBManager::DBInfo::Marshal(Serializable::json &node) const
{
    SetValue(node[GET_NAME(owner)], owner);
    SetValue(node[GET_NAME(storeName)], storeName);
    return true;
}

bool RestrictedDBManager::DBInfo::Unmarshal(const Serializable::json &node)
{
    GetValue(node, GET_NAME(owner), owner);
    GetValue(node, GET_NAME(storeName), storeName);
    return true;
}

} // namespace OHOS::NativeRdb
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

#ifndef OHOS_DISTRIBUTED_DATA_RELATIONAL_STORE_FRAMEWORKS_NATIVE_RDB_PARSER_H
#define OHOS_DISTRIBUTED_DATA_RELATIONAL_STORE_FRAMEWORKS_NATIVE_RDB_PARSER_H

#include "serializable.h"
#include "traits.h"
#include "value_object.h"
namespace OHOS::NativeRdb {
class RawDataParser final {
public:
    using Asset = ValueObject::Asset;
    using Assets = ValueObject::Assets;
    using Floats = ValueObject::FloatVector;
    template<typename T, typename... Rest>
    static bool Convert(T input, std::variant<Rest...> &output);

    static size_t ParserRawData(const uint8_t *data, size_t length, Asset &asset);
    static size_t ParserRawData(const uint8_t *data, size_t length, Assets &assets);
    static size_t ParserRawData(const uint8_t *data, size_t length, std::map<std::string, Asset> &assets);
    static size_t ParserRawData(const uint8_t *data, size_t length, BigInteger &bigint);
    static size_t ParserRawData(const uint8_t *data, size_t length, Floats &floats);

    static std::vector<uint8_t> PackageRawData(const Asset &asset);
    static std::vector<uint8_t> PackageRawData(const Assets &assets);
    static std::vector<uint8_t> PackageRawData(const std::map<std::string, Asset> &assets);
    static std::vector<uint8_t> PackageRawData(const BigInteger &bigint);
    static std::vector<uint8_t> PackageRawData(const Floats &floats);

private:
    struct InnerAsset : public Serializable {
        Asset &asset_;
        explicit InnerAsset(Asset &asset) : asset_(asset) {}

        bool Marshal(json &node) const override;
        bool Unmarshal(const json &node) override;
    };

    template<typename T, typename O>
    static bool Get(T &&input, O &output)
    {
        return false;
    }

    template<typename T, typename O, typename First, typename... Rest>
    static bool Get(T &&input, O &output)
    {
        auto *val = Traits::get_if<First>(&input);
        if (val != nullptr) {
            output = std::move(*val);
            return true;
        }
        return Get<T, O, Rest...>(std::move(input), output);
    }

    static constexpr const uint32_t ASSET_MAGIC = 0x41534554;
    static constexpr const uint32_t ASSETS_MAGIC = 0x41534553;
    static constexpr const uint32_t FLOUT32_ARRAY = 0x46333241;
    static constexpr const uint32_t BIG_INT = 0x42494749;
};

template<typename T, typename... Rest>
bool RawDataParser::Convert(T input, std::variant<Rest...> &output)
{
    return Get<T, decltype(output), Rest...>(std::move(input), output);
}
} // namespace OHOS::NativeRdb

#endif // OHOS_DISTRIBUTED_DATA_RELATIONAL_STORE_FRAMEWORKS_NATIVE_RDB_PARSER_H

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

#ifndef OHOS_DISTRIBUTED_DATA_RELATIONAL_STORE_FRAMEWORKS_NATIVE_RDB_PERFSTAT_H
#define OHOS_DISTRIBUTED_DATA_RELATIONAL_STORE_FRAMEWORKS_NATIVE_RDB_PERFSTAT_H
#include <atomic>
#include <chrono>
#include <shared_mutex>
#include <memory>
#include <list>

#include "rdb_types.h"
#include "rdb_visibility.h"

namespace OHOS {
template<typename _Key, typename _Tp>
class ConcurrentMap;
namespace DistributedRdb {
class PerfStat {
public:
    struct ThreadParam {
        int32_t suspenders_ = 0;
        size_t size_ = 0;
    };
    enum Step : int32_t {
        STEP_TOTAL,
        STEP_TOTAL_REF,
        STEP_TOTAL_RES,
        STEP_WAIT,
        STEP_PREPARE,
        STEP_EXECUTE,
        STEP_TRANS_START,
        STEP_TRANS,
        STEP_TRANS_END,
        STEP_BUTT,
    };
    API_EXPORT static int Subscribe(const std::string &storeId, std::shared_ptr<SqlObserver> observer);
    API_EXPORT static int Unsubscribe(const std::string &storeId, std::shared_ptr<SqlObserver> observer);
    static uint32_t GenerateId();
    static void Pause(uint32_t seqId = 0);
    static void Resume(uint32_t seqId = 0);

    ~PerfStat();
    PerfStat(const std::string &storeId, const std::string &sql, int32_t step, uint32_t seqId = 0, size_t size = 0);

private:
    using SqlExecInfo = SqlObserver::SqlExecutionInfo;
    using Release = std::function<void(SqlExecInfo *)>;
    void FormatSql(const std::string& sql);
    static Release GetRelease(int32_t step, uint32_t seqId, const std::string &storeId);
    static void Merge(uint32_t seqId, SqlExecInfo *execInfo);
    static void Notify(SqlExecInfo *execInfo, const std::string &storeId);
    static bool IsPaused();
    static size_t GetSize();
    static void SetSize(size_t size);
    static ConcurrentMap<std::string, std::set<std::shared_ptr<SqlObserver>>> observers_;
    static ConcurrentMap<uint64_t, std::shared_ptr<SqlExecInfo>> execInfos_;
    static bool enabled_;
    static std::atomic_uint32_t seqId_;
    static std::shared_mutex mutex_;
    static std::map<uint64_t, ThreadParam> threadParams_;

    int32_t step_ = 0;
    uint64_t key_ = 0;
    std::chrono::steady_clock::time_point time_;
    std::shared_ptr<SqlExecInfo> execInfo_;
};
} // namespace DistributedRdb
} // namespace OHOS
#endif // OHOS_DISTRIBUTED_DATA_RELATIONAL_STORE_FRAMEWORKS_NATIVE_RDB_PERFSTAT_H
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

#ifndef NATIVE_RDB_TRANSACTION_IMPL_DECORATOR_H
#define NATIVE_RDB_TRANSACTION_IMPL_DECORATOR_H

#include <memory>
#include <string>
#include <utility>

#include "rdb_fault_injector.h"
#include "transaction_impl.h"

namespace OHOS {
namespace NativeRdb {

// Fault-injection decorator of the transaction implementation - the
// transaction object constructed by RdbStoreDecorator, which passes its
// fault injector in at construction (see
// TransactionImplDecorator::Create). Each override applies the injection
class TransactionImplDecorator final : public TransactionImpl {
public:
    TransactionImplDecorator(std::shared_ptr<Connection> connection, const std::string &path, bool auditEnabled,
        std::shared_ptr<RdbFaultInjector> injector);

    // Mirrors TransactionImpl::Create, but constructs this decorator with
    // the store's fault injector so budget state is shared with the store.
    static std::pair<int32_t, std::shared_ptr<Transaction>> Create(int32_t type,
        std::shared_ptr<Connection> connection, const std::string &path, bool auditEnabled,
        std::shared_ptr<RdbFaultInjector> injector);

    RdbErr CommitWithDetail() override;
    RdbErr RollbackWithDetail() override;
    int32_t Close() override;

    std::pair<RdbErr, int64_t> InsertWithDetail(
        const std::string &table, const Row &row, const InsertConfig &config) override;
    std::pair<int32_t, int64_t> BatchInsert(const std::string &table, const Rows &rows) override;
    std::pair<RdbErr, int64_t> BatchInsertWithDetail(const std::string &table, const RefRows &rows) override;
    std::pair<RdbErr, Results> BatchInsertWithDetail(
        const std::string &table, const RefRows &rows, const BatchInsertConfig &config) override;
    std::pair<RdbErr, Results> UpdateWithDetail(
        const Row &row, const AbsRdbPredicates &predicates, const UpdateConfig &config) override;
    std::pair<RdbErr, Results> DeleteWithDetail(
        const AbsRdbPredicates &predicates, const DeleteConfig &config) override;
    std::shared_ptr<ResultSet> QueryByStep(const std::string &sql, const Values &args,
        const QueryOptions &options, const QueryConfig &config = {}) override;
    std::shared_ptr<ResultSet> QueryByStep(const AbsRdbPredicates &predicates, const Fields &columns,
        const QueryOptions &options, const QueryConfig &config = {}) override;
    std::pair<RdbErr, ValueObject> ExecuteWithDetail(
        const std::string &sql, const Values &args, const ExecuteConfig &config) override;

    std::pair<int32_t, Results> ExecuteExt(
        const std::string &sql, const Values &args, const ExecuteConfig &config) override;

private:
    // Wraps a step result set when the database has an injection entry.
    std::shared_ptr<ResultSet> WrapIfConfigured(std::shared_ptr<ResultSet> resultSet) const;

    // The store's fault injector (see rdb_fault_injector.h), consumed only
    // through the RDB_FAULT_INJECT_* macros. [[maybe_unused]]: user builds
    // compile the macros out, so the injector is only written there, never
    // read.
    [[maybe_unused]] std::shared_ptr<RdbFaultInjector> injector_;
};

} // namespace NativeRdb
} // namespace OHOS

#endif // NATIVE_RDB_TRANSACTION_IMPL_DECORATOR_H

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

#ifndef DISTRIBUTEDDATAMGR_NATIVERDB_RDB_PLATFORM_H
#define DISTRIBUTEDDATAMGR_NATIVERDB_RDB_PLATFORM_H

#include <sys/stat.h>

#include <cstdint>
#include <string>

#include "unistd.h"
#ifdef WINDOWS_PLATFORM
#include <dir.h>
#endif
#define UNUSED_FUNCTION __attribute__((unused))
namespace OHOS {
namespace NativeRdb {
static constexpr mode_t DIR_RIGHT = 0771;
static UNUSED_FUNCTION uint32_t GetAppUid()
{
#ifdef WINDOWS_PLATFORM
    return 0;
#elif defined(CROSS_PLATFORM)
    return getuid();
#else
    return getappuid();
#endif
}

static UNUSED_FUNCTION int32_t GetPid()
{
#ifdef WINDOWS_PLATFORM
    return 0;
#else
    return static_cast<int32_t>(getpid());
#endif
}

static UNUSED_FUNCTION uint32_t GetGid()
{
#ifdef WINDOWS_PLATFORM
    return 0;
#else
    return getgid();
#endif
}

static UNUSED_FUNCTION int MkDir(const std::string &filePath, mode_t dirRight = DIR_RIGHT)
{
#ifdef WINDOWS_PLATFORM
    return mkdir(filePath.c_str());
#else
    return mkdir(filePath.c_str(), dirRight);
#endif
}

static UNUSED_FUNCTION uint64_t GetThreadId()
{
#ifdef WINDOWS_PLATFORM
    return 0;
#else
    return (uint64_t)pthread_self();
#endif
}

} // namespace NativeRdb
} // namespace OHOS
#endif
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

#include "base_transaction.h"

namespace OHOS ::NativeRdb {
BaseTransaction::BaseTransaction(int id)
    : allBeforeSuccessful(true), markedSuccessful(false), childFailure(false), type(ROLLBACK_SELF), id(id)
{
}

BaseTransaction::~BaseTransaction()
{
}

bool BaseTransaction::IsAllBeforeSuccessful() const
{
    return allBeforeSuccessful;
}

void BaseTransaction::SetAllBeforeSuccessful(bool allBeforeSuccessful)
{
    this->allBeforeSuccessful = allBeforeSuccessful;
}

bool BaseTransaction::IsMarkedSuccessful() const
{
    return markedSuccessful;
}

void BaseTransaction::SetMarkedSuccessful(bool markedSuccessful)
{
    this->markedSuccessful = markedSuccessful;
}

int BaseTransaction::GetType() const
{
    return type;
}

bool BaseTransaction::IsChildFailure() const
{
    return childFailure;
}

void BaseTransaction::SetChildFailure(bool failureFlag)
{
    this->childFailure = failureFlag;
}

std::string BaseTransaction::GetTransactionStr()
{
    std::string retStr = this->id == 0 ? BEGIN_IMMEDIATE : SAVE_POINT + " " + TRANS_STR + std::to_string(this->id);
    return retStr + ";";
}

std::string BaseTransaction::GetCommitStr()
{
    std::string retStr = this->id == 0 ? COMMIT : "";
    return retStr + ";";
}

std::string BaseTransaction::GetRollbackStr()
{
    std::string retStr = this->id == 0 ? ROLLBACK : ROLLBACK_TO + " " + TRANS_STR + std::to_string(this->id);
    return retStr + ";";
}
} // namespace OHOS::NativeRdb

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