
void PerfStat::SetSize(size_t size)
{
    std::unique_lock<decltype(mutex_)> lock(mutex_);
    threadParams_[GetThreadId()].size_ = size;
}
} // namespace OHOS::DistributedRdb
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

#define LOG_TAG "RdbDbLoggerManager"
#include "rdb_db_logger_manager.h"

#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cerrno>
#include <cctype>
#include <cstring>
#include <fstream>
#include <sstream>

#include "logger.h"
#include "rdb_db_info_manager.h"
#include "rdb_time_utils.h"
#include "serializable.h"
#include "sqlite_utils.h"
#include "string_utils.h"
#include "task_executor.h"

namespace OHOS {
namespace NativeRdb {
using namespace OHOS::Rdb;
namespace {
constexpr const char *AUDIT_JSON_SUFFIX = "_audit.json";
constexpr const char *AUDIT_LOCK_SUFFIX = "_audit.lock";
constexpr uint64_t AUDIT_FD_TAG_ID = 0xD001650;
const uint64_t AUDIT_FD_TAG = fdsan_create_owner_tag(FDSAN_OWNER_TYPE_FILE, AUDIT_FD_TAG_ID);
// RAII single-layer flock: opens a fresh fd per lock attempt so open file
// descriptions are distinct — flock conflicts across same-process threads too
// (no in-process mutex needed). Mirrors the SecurityManager::KeyFiles pattern.
class AuditFileLock {
public:
    explicit AuditFileLock(const std::string &lockPath)
    {
        fd_ = open(lockPath.c_str(), O_RDONLY | O_CREAT, S_IRUSR | S_IWUSR);
        if (fd_ < 0) {
            return;
        }
        fdsan_exchange_owner_tag(fd_, 0, AUDIT_FD_TAG);
        int rc = -1;
        do {
            rc = flock(fd_, LOCK_EX);
        } while (rc < 0 && errno == EINTR);
        if (rc < 0) {
            fdsan_close_with_tag(fd_, AUDIT_FD_TAG);
            fd_ = -1;
        }
    }
    ~AuditFileLock()
    {
        if (fd_ >= 0) {
            int rc = -1;
            do {
                rc = flock(fd_, LOCK_UN);
            } while (rc < 0 && errno == EINTR);
            fdsan_close_with_tag(fd_, AUDIT_FD_TAG);
            fd_ = -1;
        }
    }
    bool IsLocked() const { return fd_ >= 0; }
    AuditFileLock(const AuditFileLock &) = delete;
    AuditFileLock &operator=(const AuditFileLock &) = delete;

private:
    int fd_ = -1;
};

bool ReadAll(const std::string &path, std::string &out)
{
    std::ifstream ifs(path, std::ios::binary | std::ios::ate);
    if (!ifs.is_open()) {
        return false;
    }
    std::streamsize size = ifs.tellg();
    if (size < 0) {
        return false;
    }
    ifs.seekg(0, std::ios::beg);
    out.resize(static_cast<size_t>(size));
    if (size > 0 && !ifs.read(&out[0], size)) {
        return false;
    }
    return true;
}

bool WriteAll(const std::string &path, const std::string &content)
{
    std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
    if (!ofs.is_open()) {
        return false;
    }
    ofs.write(content.data(), static_cast<std::streamsize>(content.size()));
    ofs.flush();
    return ofs.good();
}
} // namespace

RdbDbLoggerManager &RdbDbLoggerManager::GetInstance()
{
    static RdbDbLoggerManager instance;
    return instance;
}

RdbDbLoggerManager::RdbDbLoggerManager() {}

RdbDbLoggerManager::~RdbDbLoggerManager() {}

void RdbDbLoggerManager::Init(const std::string &auditDir)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (initialized_.load(std::memory_order_acquire)) {
        return;
    }
    if (auditDir.empty()) {
        return;
    }
    auditDir_ = auditDir;
    initialized_.store(true, std::memory_order_release);
}

void RdbDbLoggerManager::RecordOpenSync(const std::string &dbPath, const LastOpenDbInfo &lastOpen)
{
    WithAuditRecord(dbPath, [&lastOpen](RdbDbInfoRecord &rec) {
        DbFileInfo prevMain = rec.lastOpen.main;
        rec.lastOpen = lastOpen;
        if (prevMain.IsEmpty()) {
            return;
        }
        auto changed = DiffDbFileInfo("main", prevMain, lastOpen.main);
        if (changed.empty()) {
            return;
        }
        rec.inodeChange.before = prevMain;
        rec.inodeChange.after = lastOpen.main;
        rec.inodeChange.changedFields = changed;
        rec.inodeChange.time = lastOpen.time;
        rec.inodeChange.callerInfo = lastOpen.callerInfo;
    });
}

void RdbDbLoggerManager::WriteIoErrorSync(const std::string &dbPath, const IoErrorInfo &ioError)
{
    WithAuditRecord(dbPath, [&ioError](RdbDbInfoRecord &rec) { rec.ioError = ioError; });
}

void RdbDbLoggerManager::WriteDeleteSync(const std::string &dbPath, const DeleteInfo &del)
{
    WithAuditRecord(dbPath, [&del](RdbDbInfoRecord &rec) { rec.dbDelete = del; });
}

void RdbDbLoggerManager::WriteCorruptSync(const std::string &dbPath, const CorruptInfo &corrupt)
{
    WithAuditRecord(dbPath, [&corrupt](RdbDbInfoRecord &rec) { rec.corrupt = corrupt; });
}

void RdbDbLoggerManager::RecordCorrupt(const std::string &dbPath, int rc, int osErrno, const std::string &detail)
{
    auto executor = TaskExecutor::GetInstance().GetExecutor();
    if (executor == nullptr) {
        return;
    }
    executor->Execute([dbPath, rc, osErrno, detail, this]() {
        CorruptInfo corrupt;
        corrupt.rc = rc;
        corrupt.osErrno = osErrno;
        corrupt.detail = detail;
        corrupt.files = RdbDbInfoManager::GetInstance().CollectDbFileInfo(dbPath);
        corrupt.callerInfo = RdbDbInfoManager::GetInstance().CollectCaller();
        corrupt.time = RdbTimeUtils::GetCurSysTimeWithMs();
        WriteCorruptSync(dbPath, corrupt);
    });
}

void RdbDbLoggerManager::RecordIoError(
    const std::string &op, const std::string &file, int rc, int osErrno)
{
    auto executor = TaskExecutor::GetInstance().GetExecutor();
    if (executor == nullptr) {
        return;
    }
    executor->Execute([op, file, rc, osErrno, this]() {
        IoErrorInfo ioError;
        ioError.op = op;
        ioError.rc = rc;
        ioError.osErrno = osErrno;
        ioError.callerInfo = RdbDbInfoManager::GetInstance().CollectCaller();
        ioError.time = RdbTimeUtils::GetCurSysTimeWithMs();
        WriteIoErrorSync(file, ioError);
    });
}

void RdbDbLoggerManager::WithAuditRecord(
    const std::string &dbPath, const std::function<void(RdbDbInfoRecord &)> &mutator)
{
    if (!initialized_.load(std::memory_order_acquire) || dbPath.empty()) {
        return;
    }
    std::string jsonPath = BuildAuditPath(dbPath, AUDIT_JSON_SUFFIX);
    if (jsonPath.empty()) {
        return;
    }
    AuditFileLock lock(BuildAuditPath(dbPath, AUDIT_LOCK_SUFFIX));
    if (!lock.IsLocked()) {
        return; // best-effort: lock unavailable, skip to never block the caller
    }
    struct stat st;
    if (stat(jsonPath.c_str(), &st) != 0) {
        int fd = open(jsonPath.c_str(), O_WRONLY | O_CREAT, S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP);
        if (fd >= 0) {
            fdsan_exchange_owner_tag(fd, 0, AUDIT_FD_TAG);
            fdsan_close_with_tag(fd, AUDIT_FD_TAG);
            fd = -1;
        } else {
            LOG_ERROR("create file failed errno:%{public}d", errno);
            return;
        }
    }
    RdbDbInfoRecord rec;
    std::string content;
    if (ReadAll(jsonPath, content) && !content.empty()) {
        (void)Serializable::Unmarshall(content, rec);
    }
    mutator(rec);
    std::string out = Serializable::Marshall(rec);
    (void)WriteAll(jsonPath, out);
}

std::string RdbDbLoggerManager::BuildAuditPath(const std::string &dbPath, const std::string &suffix) const
{
    if (auditDir_.empty()) {
        return "";
    }
    std::string el = SqliteUtils::GetArea(dbPath);
    std::string dbName = SqliteUtils::RemoveSuffix(StringUtils::ExtractFileName(dbPath));
    if (el.empty() || dbName.empty()) {
        return "";
    }
    return auditDir_ + el + dbName + suffix;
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

#include "cloud_types_util.h"

namespace OHOS::ITypesUtil {
template<>
bool Marshalling(const Participant &input, MessageParcel &data)
{
    return ITypesUtil::Marshal(data, input.identity, input.role, input.state, input.privilege, input.attachInfo);
}

template<>
bool Unmarshalling(Participant &output, MessageParcel &data)
{
    return ITypesUtil::Unmarshal(data, output.identity, output.role, output.state, output.privilege, output.attachInfo);
}

template<>
bool Marshalling(const Privilege &input, MessageParcel &data)
{
    return ITypesUtil::Marshal(data, input.writable, input.readable, input.creatable, input.deletable, input.shareable);
}

template<>
bool Unmarshalling(Privilege &output, MessageParcel &data)
{
    return ITypesUtil::Unmarshal(
        data, output.writable, output.readable, output.creatable, output.deletable, output.shareable);
}

template<>
bool Marshalling(const Role &input, MessageParcel &data)
{
    return data.WriteInt32(static_cast<int32_t>(input));
}

template<>
bool Unmarshalling(Role &output, MessageParcel &data)
{
    int32_t result;
    if (!data.ReadInt32(result) || result < Role::ROLE_NIL || result >= Role::ROLE_BUTT) {
        return false;
    }
    output = static_cast<Role>(result);
    return true;
}

template<>
bool Marshalling(const Confirmation &input, MessageParcel &data)
{
    return data.WriteInt32(static_cast<int32_t>(input));
}

template<>
bool Unmarshalling(Confirmation &output, MessageParcel &data)
{
    int32_t result;
    if (!data.ReadInt32(result) || result < Confirmation::CFM_NIL || result >= Confirmation::CFM_BUTT) {
        return false;
    }
    output = static_cast<Confirmation>(result);
    return true;
}

template<>
bool Marshalling(const SharingCode &input, MessageParcel &data)
{
    return data.WriteInt32(static_cast<int32_t>(input));
}

template<>
bool Unmarshalling(SharingCode &output, MessageParcel &data)
{
    int32_t result;
    if (!data.ReadInt32(result) || result < SharingCode::SUCCESS) {
        return false;
    }
    output = static_cast<SharingCode>(result);
    return true;
}

template<>
bool Marshalling(const Asset &input, MessageParcel &data)
{
    return Marshal(data, input.version, input.name, input.size, input.modifyTime, input.uri, input.extension);
}
template<>
bool Unmarshalling(Asset &output, MessageParcel &data)
{
    return Unmarshal(data, output.version, output.name, output.size, output.modifyTime, output.uri, output.extension);
}
template<>
bool Marshalling(const ValueObject &input, MessageParcel &data)
{
    return Marshal(data, input.value);
}
template<>
bool Unmarshalling(ValueObject &output, MessageParcel &data)
{
    return Unmarshal(data, output.value);
}
template<>
bool Marshalling(const ValuesBucket &input, MessageParcel &data)
{
    return Marshal(data, input.values_);
}
template<>
bool Unmarshalling(ValuesBucket &output, MessageParcel &data)
{
    return Unmarshal(data, output.values_);
}

template<>
bool Unmarshalling(StatisticInfo &output, MessageParcel &data)
{
    return ITypesUtil::Unmarshal(data, output.table, output.inserted, output.updated, output.normal);
}

template<>
bool Marshalling(const Strategy &input, MessageParcel &data)
{
    return data.WriteUint32(static_cast<uint32_t>(input));
}

template<>
bool Marshalling(const CommonAsset &input, MessageParcel &data)
{
    return ITypesUtil::Marshal(data, input.name, input.uri, input.path, input.createTime, input.modifyTime, input.size,
        input.status, input.hash, input.extension);
}

template<>
bool Marshalling(const CloudSyncInfo &input, MessageParcel &data)
{
    return Marshal(data, input.startTime, input.finishTime, input.code, input.syncStatus, input.message);
}
template<>
bool Unmarshalling(CloudSyncInfo &output, MessageParcel &data)
{
    return Unmarshal(data, output.startTime, output.finishTime, output.code, output.syncStatus, output.message);
}

template<>
bool Marshalling(const Option &input, MessageParcel &data)
{
    return Marshal(data, input.syncMode, input.isDownloadOnly, input.seqNum, input.isFullSync);
}
template<>
bool Unmarshalling(Option &output, MessageParcel &data)
{
    return Unmarshal(data, output.syncMode, output.isDownloadOnly, output.seqNum, output.isFullSync);
}

template<>
bool Marshalling(const SwitchConfig &input, MessageParcel &data)
{
    return Marshal(data, input.dbInfo);
}

template<>
bool Marshalling(const DBSwitchInfo &input, MessageParcel &data)
{
    return Marshal(data, input.enable, input.tableInfo);
}

template<>
bool Marshalling(const ClearConfig &input, MessageParcel &data)
{
    return Marshal(data, input.dbInfo);
}

template<>
bool Marshalling(const DBActionInfo &input, MessageParcel &data)
{
    return Marshal(data, input.action, input.tableInfo);
}

template<>
bool Marshalling(const BundleInfo &input, MessageParcel &data)
{
    return Marshal(data, input.bundleName, input.storeId);
}

template<>
bool Marshalling(const CloudSubscribeType &type, MessageParcel &data)
{
    return Marshal(data, static_cast<uint32_t>(type));
}

template<>
bool Unmarshalling(ProgressDetail &output, MessageParcel &data)
{
    return Unmarshal(data, output.progress, output.code, output.details, output.message);
}

template<>
bool Unmarshalling(TableDetail &output, MessageParcel &data)
{
    return Unmarshal(data, output.upload, output.download);
}

template<>
bool Unmarshalling(Statistic &output, MessageParcel &data)
{
    return Unmarshal(data, output.total, output.success, output.failed, output.untreated);
}

template<>
bool Marshalling(const RdbOperation &input, MessageParcel &data)
{
    return Marshal(data, static_cast<int32_t>(input.operator_), input.field_, input.values_);
}

template<>
bool Unmarshalling(RdbOperation &output, MessageParcel &data)
{
    int32_t option;
    auto ret = Unmarshal(data, option, output.field_, output.values_);
    output.operator_ = static_cast<decltype(output.operator_)>(option);
    return ret;
}

template<>
bool Marshalling(const RdbPredicates &input, MessageParcel &data)
{
    return Marshal(data, input.tables_, input.devices_, input.operations_);
}

template<>
bool Marshalling(const BigInt &input, MessageParcel &data)
{
    return Marshal(data, input.Sign(), input.Value());
}

template<>
bool Unmarshalling(BigInt &output, MessageParcel &data)
{
    int32_t sign = 0;
    std::vector<uint64_t> value;
    if (!Unmarshal(data, sign, value)) {
        return false;
    }
    output = BigInt(sign, std::move(value));
    return true;
}
} // namespace OHOS::ITypesUtil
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
#define LOG_TAG "CacheBlock"
#include "cache_block.h"

#include <string>
#include <vector>

#include "logger.h"
#include "raw_data_parser.h"
#include "values_bucket.h"
namespace OHOS {
using namespace NativeRdb;
using namespace Rdb;
namespace AppDataFwk {

CacheBlock::CacheBlock(int32_t maxCount, const std::vector<std::string> &columns)
    : columns_(columns), maxCount_(maxCount)
{
}
CacheBlock::~CacheBlock()
{
    rows_.clear();
}

int CacheBlock::Clear()
{
    rows_.clear();
    return BLOCK_OK;
}

int CacheBlock::SetColumnNum(uint32_t numColumns)
{
    return BLOCK_OK;
}

int CacheBlock::AllocRow()
{
    if (rows_.size() >= static_cast<size_t>(maxCount_)) {
        isFull_ = true;
        return BLOCK_OK;
    }
    rows_.push_back(ValuesBucket());
    return BLOCK_OK;
}

int CacheBlock::FreeLastRow()
{
    if (!rows_.empty()) {
        rows_.pop_back();
    }
    return BLOCK_OK;
}

int CacheBlock::PutBlob(uint32_t row, uint32_t column, const void *value, size_t size)
{
    if (isFull_) {
        return BLOCK_OK;
    }

    if (row >= rows_.size() || column >= columns_.size() || value == nullptr) {
        LOG_ERROR("Failed to put row %{public}" PRIu32 ", column %{public}" PRIu32 " to a CacheBlock"
                  " which has %{public}zu rows, %{public}zu columns.",
            row, column, rows_.size(), columns_.size());
        hasException_ = true;
        return BLOCK_BAD_VALUE;
    }
    const uint8_t *ptr = static_cast<const uint8_t *>(value);
    rows_[row].Put(columns_[column], std::vector<uint8_t>(ptr, ptr + size));
    return BLOCK_OK;
}

int CacheBlock::PutString(uint32_t row, uint32_t column, const char *value, size_t size)
{
    if (isFull_) {
        return BLOCK_OK;
    }
    if (row >= rows_.size() || column >= columns_.size() || value == nullptr) {
        LOG_ERROR("Failed to put row %{public}" PRIu32 ", column %{public}" PRIu32 " to a CacheBlock"
                  " which has %{public}zu rows, %{public}zu columns.",
            row, column, rows_.size(), columns_.size());
        hasException_ = true;
        return BLOCK_BAD_VALUE;
    }
    if (size < 1) {
        rows_[row].PutString(columns_[column], "");
        return BLOCK_OK;
    }
    // The size includes '\0', which needs to be removed when constructing the string.
    rows_[row].PutString(columns_[column], std::string(value, size - 1));
    return BLOCK_OK;
}

int CacheBlock::PutAsset(uint32_t row, uint32_t column, const void *value, size_t size)
{
    if (isFull_) {
        return BLOCK_OK;
    }
    if (row >= rows_.size() || column >= columns_.size() || value == nullptr) {
        LOG_ERROR("Failed to put row %{public}" PRIu32 ", column %{public}" PRIu32 " to a CacheBlock"
                  " which has %{public}zu rows, %{public}zu columns.",
            row, column, rows_.size(), columns_.size());
        hasException_ = true;
        return BLOCK_BAD_VALUE;
    }
    ValueObject::Asset asset;
    auto dataLen = RawDataParser::ParserRawData(static_cast<const uint8_t *>(value), size, asset);
    if (dataLen == 0) {
        hasException_ = true;
        return BLOCK_BAD_VALUE;
    }
    rows_[row].Put(columns_[column], std::move(asset));
    return BLOCK_OK;
}

int CacheBlock::PutAssets(uint32_t row, uint32_t column, const void *value, size_t size)
{
    if (isFull_) {
        return BLOCK_OK;
    }
    if (row >= rows_.size() || column >= columns_.size() || value == nullptr) {
        LOG_ERROR("Failed to put row %{public}" PRIu32 ", column %{public}" PRIu32 " to a CacheBlock"
                  " which has %{public}zu rows, %{public}zu columns.",
            row, column, rows_.size(), columns_.size());
        hasException_ = true;
        return BLOCK_BAD_VALUE;
    }
    ValueObject::Assets assets;
    auto dataLen = RawDataParser::ParserRawData(static_cast<const uint8_t *>(value), size, assets);
    if (dataLen == 0) {
        hasException_ = true;
        return BLOCK_BAD_VALUE;
    }
    rows_[row].Put(columns_[column], std::move(assets));
    return BLOCK_OK;
}

int CacheBlock::PutFloats(uint32_t row, uint32_t column, const void *value, size_t size)
{
    if (isFull_) {
        return BLOCK_OK;
    }
    if (row >= rows_.size() || column >= columns_.size() || value == nullptr) {
        LOG_ERROR("Failed to put row %{public}" PRIu32 ", column %{public}" PRIu32 " to a CacheBlock"
                  " which has %{public}zu rows, %{public}zu columns.",
            row, column, rows_.size(), columns_.size());
        hasException_ = true;
        return BLOCK_BAD_VALUE;
    }
    std::vector<float> floats;
    auto dataLen = RawDataParser::ParserRawData(static_cast<const uint8_t *>(value), size, floats);
    if (dataLen == 0) {
        hasException_ = true;
        return BLOCK_BAD_VALUE;
    }
    rows_[row].Put(columns_[column], std::move(floats));
    return BLOCK_OK;
}

int CacheBlock::PutBigInt(uint32_t row, uint32_t column, const void *value, size_t size)
{
    if (isFull_) {
        return BLOCK_OK;
    }
    if (row >= rows_.size() || column >= columns_.size() || value == nullptr) {
        LOG_ERROR("Failed to put row %{public}" PRIu32 ", column %{public}" PRIu32 " to a CacheBlock"
                  " which has %{public}zu rows, %{public}zu columns.",
            row, column, rows_.size(), columns_.size());
        hasException_ = true;
        return BLOCK_BAD_VALUE;
    }
    ValueObject::BigInt bigint;
    auto dataLen = RawDataParser::ParserRawData(static_cast<const uint8_t *>(value), size, bigint);
    if (dataLen == 0) {
        hasException_ = true;
        return BLOCK_BAD_VALUE;
    }
    rows_[row].Put(columns_[column], std::move(bigint));
    return BLOCK_OK;
}

int CacheBlock::PutLong(uint32_t row, uint32_t column, int64_t value)
{
    if (isFull_) {
        return BLOCK_OK;
    }
    if (row >= rows_.size() || column >= columns_.size()) {
        LOG_ERROR("Failed to put row %{public}" PRIu32 ", column %{public}" PRIu32 " to a CacheBlock"
                  " which has %{public}zu rows, %{public}zu columns.",
            row, column, rows_.size(), columns_.size());
        hasException_ = true;
        return BLOCK_BAD_VALUE;
    }
    rows_[row].PutLong(columns_[column], value);
    return BLOCK_OK;
}

int CacheBlock::PutDouble(uint32_t row, uint32_t column, double value)
{
    if (isFull_) {
        return BLOCK_OK;
    }
    if (row >= rows_.size() || column >= columns_.size()) {
        LOG_ERROR("Failed to put row %{public}" PRIu32 ", column %{public}" PRIu32 " to a CacheBlock"
                  " which has %{public}zu rows, %{public}zu columns.",
            row, column, rows_.size(), columns_.size());
        hasException_ = true;
        return BLOCK_BAD_VALUE;
    }
    rows_[row].PutDouble(columns_[column], value);
    return BLOCK_OK;
}

int CacheBlock::PutNull(uint32_t row, uint32_t column)
{
    if (isFull_) {
        return BLOCK_OK;
    }
    if (row >= rows_.size() || column >= columns_.size()) {
        LOG_ERROR("Failed to put row %{public}" PRIu32 ", column %{public}" PRIu32 " to a CacheBlock"
                  " which has %{public}zu rows, %{public}zu columns.",
            row, column, rows_.size(), columns_.size());
        hasException_ = true;
        return BLOCK_BAD_VALUE;
    }
    rows_[row].PutNull(columns_[column]);
    return BLOCK_OK;
}

bool CacheBlock::HasException()
{
    return hasException_;
}

std::vector<NativeRdb::ValuesBucket> CacheBlock::StealRows()
{
    return std::move(rows_);
}
} // namespace AppDataFwk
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

#define LOG_TAG "RdbAuditLoggerManager"
#include "rdb_audit_logger_manager.h"

#include <algorithm>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cerrno>
#include <chrono>
#include <cstring>
#include <sstream>

#include "logger.h"
#include "rdb_db_info_manager.h"
#include "rdb_time_utils.h"
#include "sqlite_utils.h"
#include "string_utils.h"
#include "task_executor.h"

namespace OHOS {
namespace NativeRdb {
using namespace OHOS::Rdb;

namespace {
constexpr size_t MAX_LOG_SIZE = 256 * 1024; // 256 KB per log file
constexpr const char *EVENTS_LOG = "events.log";
constexpr const char *EVENTS_LOG_1 = "events.1.log";
constexpr const char *EVENTS_LOCK = "events.lock";
// Length of the "YYYY-" year prefix in "YYYY-MM-DD HH:MM:SS.mmm" (stripped by TsLog).
constexpr size_t YEAR_PREFIX_LEN = 5;

constexpr uint64_t AUDIT_FD_TAG_ID = 0xD001650;
const uint64_t AUDIT_FD_TAG = fdsan_create_owner_tag(FDSAN_OWNER_TYPE_FILE, AUDIT_FD_TAG_ID);

// Hard rate limit: at most 60 lines written to events.log per second.
constexpr int64_t RATE_LIMIT_WINDOW_MS = 1000;
constexpr size_t RATE_LIMIT_MAX_LINES = 60;

int64_t NowMs()
{
    auto dur = std::chrono::steady_clock::now().time_since_epoch();
    return std::chrono::duration_cast<std::chrono::milliseconds>(dur).count();
}

// hilog-style timestamp: "MM-DD HH:MM:SS.mmm" (strip the year prefix).
std::string TsLog()
{
    std::string ts = RdbTimeUtils::GetCurSysTimeWithMs();
    return ts.size() > YEAR_PREFIX_LEN ? ts.substr(YEAR_PREFIX_LEN) : ts;
}

std::string BuildPragmaLine(
    const std::string &dbPath, const std::string &sql, int rc, const std::string &result)
{
    std::string ts = TsLog();
    auto caller = RdbDbInfoManager::GetInstance().CollectCaller();
    std::string dbName = SqliteUtils::Anonymous(StringUtils::ExtractFileName(dbPath));
    std::ostringstream os;
    os << ts << " " << caller.pid << " " << caller.tid << " PRG:"
       << " db=" << dbName << " sql=" << SqliteUtils::SqlAnonymous(sql)
       << " rc=" << rc << " result=" << result;
    return os.str();
}

std::string BuildRateLimitLine(size_t dropped)
{
    std::string ts = TsLog();
    auto caller = RdbDbInfoManager::GetInstance().CollectCaller();
    std::ostringstream os;
    os << ts << " " << caller.pid << " " << caller.tid << " RATE_LIMIT:"
       << " dropped=" << dropped;
    return os.str();
}

// Replace embedded newlines with spaces so a single events.log line cannot be
// split into forged lines by field content containing 0x0A / 0x0D (AUD-3).
std::string SanitizeOneLine(const std::string &line)
{
    std::string safe = line;
    std::replace(safe.begin(), safe.end(), '\n', ' ');
    std::replace(safe.begin(), safe.end(), '\r', ' ');
    return safe;
}
} // namespace

RdbAuditLoggerManager &RdbAuditLoggerManager::GetInstance()
{
    static RdbAuditLoggerManager instance;
    return instance;
}

RdbAuditLoggerManager::RdbAuditLoggerManager() {}

RdbAuditLoggerManager::~RdbAuditLoggerManager()
{
    if (lockFd_ >= 0) {
        fdsan_close_with_tag(lockFd_, AUDIT_FD_TAG);
        lockFd_ = -1;
    }
    if (writeFd_ >= 0) {
        fdsan_close_with_tag(writeFd_, AUDIT_FD_TAG);
        writeFd_ = -1;
    }
}

void RdbAuditLoggerManager::Init(const std::string &auditDir)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (initialized_.load(std::memory_order_acquire)) {
        return;
    }
    if (auditDir.empty()) {
        return;
    }
    auditDir_ = auditDir;
    std::string logPath = auditDir_ + EVENTS_LOG;
    writeFd_ = open(logPath.c_str(), O_WRONLY | O_CREAT | O_APPEND, S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP);
    if (writeFd_ < 0) {
        LOG_ERROR("Init: failed to open audit log, path=%{public}s, errno=%{public}d", logPath.c_str(), errno);
        auditDir_.clear();
        return;
    }
    fdsan_exchange_owner_tag(writeFd_, 0, AUDIT_FD_TAG);
    lockFd_ = open((auditDir_ + EVENTS_LOCK).c_str(),
        O_WRONLY | O_CREAT, S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP);
    if (lockFd_ >= 0) {
        fdsan_exchange_owner_tag(lockFd_, 0, AUDIT_FD_TAG);
    }
    initialized_.store(true, std::memory_order_release);
}

void RdbAuditLoggerManager::AppendEventSync(const std::string &jsonLine)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_.load(std::memory_order_acquire) || writeFd_ < 0 || jsonLine.empty()) {
        return;
    }
    int64_t now = NowMs();
    if (now - rateLimitWindowStart_ >= RATE_LIMIT_WINDOW_MS) {
        // Window expired. If lines were dropped, emit one summary line that
        // replaces all the dropped lines.
        if (droppedCount_ > 0) {
            WriteLineLocked(BuildRateLimitLine(droppedCount_));
            rateLimitCount_ = 1;
        } else {
            rateLimitCount_ = 0;
        }
        rateLimitWindowStart_ = now;
        droppedCount_ = 0;
    }
    if (rateLimitCount_ >= RATE_LIMIT_MAX_LINES) {
        droppedCount_++;
        return;
    }
    rateLimitCount_++;
    WriteLineLocked(jsonLine);
}

void RdbAuditLoggerManager::WriteLineLocked(const std::string &line)
{
    // Non-blocking flock: never block the TaskExecutor thread (AUD-2).
    if (lockFd_ >= 0 && flock(lockFd_, LOCK_EX | LOCK_NB) != 0) {
        LOG_WARN("AppendEventSync: flock LOCK_EX|NB failed, errno=%{public}d", errno);
    }
    MaybeRotateLog();
    std::string buf = SanitizeOneLine(line) + "\n";
    size_t total = 0;
    while (total < buf.size()) {
        ssize_t n = write(writeFd_, buf.data() + total, buf.size() - total);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            LOG_ERROR("AppendEventSync: write failed, fd=%{public}d, errno=%{public}d", writeFd_, errno);
            break;
        }
        total += static_cast<size_t>(n);
    }
    if (lockFd_ >= 0) {
        flock(lockFd_, LOCK_UN);
    }
}

void RdbAuditLoggerManager::OnPragma(
    const std::string &dbPath, const std::string &sql, int rc, const std::string &result)
{
    auto executor = TaskExecutor::GetInstance().GetExecutor();
    if (executor == nullptr) {
        return;
    }
    executor->Execute([dbPath, sql, rc, result, this]() {
        AppendEventSync(BuildPragmaLine(dbPath, sql, rc, result));
    });
}

void RdbAuditLoggerManager::MaybeRotateLog()
{
    struct stat st;
    if (fstat(writeFd_, &st) != 0 || static_cast<size_t>(st.st_size) < MAX_LOG_SIZE) {
        return;
    }
    fdsan_close_with_tag(writeFd_, AUDIT_FD_TAG);
    writeFd_ = -1;
    std::string logPath = auditDir_ + EVENTS_LOG;
    std::string log1Path = auditDir_ + EVENTS_LOG_1;
    if (remove(log1Path.c_str()) != 0 && errno != ENOENT) {
        LOG_ERROR("MaybeRotateLog: remove old events.1.log failed, errno=%{public}d", errno);
    }
    bool rotated = (rename(logPath.c_str(), log1Path.c_str()) == 0);
    if (!rotated) {
        LOG_ERROR("MaybeRotateLog: rename failed, errno=%{public}d", errno);
    }
    int openFlags = rotated ? (O_CREAT | O_TRUNC | O_APPEND | O_RDWR)
                            : (O_CREAT | O_APPEND | O_RDWR);
    writeFd_ = open(logPath.c_str(), openFlags, S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP);
    if (writeFd_ < 0) {
        LOG_ERROR("MaybeRotateLog: reopen events.log failed, errno=%{public}d", errno);
        return;
    }
    fdsan_exchange_owner_tag(writeFd_, 0, AUDIT_FD_TAG);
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

#ifndef NATIVE_RDB_SQLITE_UTILS_H
#define NATIVE_RDB_SQLITE_UTILS_H

#include <map>
#include <string>
#include <sys/stat.h>
#include <unordered_map>

#include "rdb_types.h"
#include "rdb_store_config.h"

namespace OHOS {
namespace NativeRdb {

struct ErrMsgState {
    bool isCreated = false;
    bool isDeleted = false;
    bool isRenamed = false;
};

using DebugInfo = OHOS::DistributedRdb::RdbDebugInfo;
using DfxInfo = OHOS::DistributedRdb::RdbDfxInfo;
class SqliteUtils {
public:
    static constexpr int STATEMENT_SELECT = 1;
    static constexpr int STATEMENT_UPDATE = 2;
    static constexpr int STATEMENT_ATTACH = 3;
    static constexpr int STATEMENT_DETACH = 4;
    static constexpr int STATEMENT_BEGIN = 5;
    static constexpr int STATEMENT_COMMIT = 6;
    static constexpr int STATEMENT_ROLLBACK = 7;
    static constexpr int STATEMENT_PRAGMA = 8;
    static constexpr int STATEMENT_DDL = 9;
    static constexpr int STATEMENT_INSERT = 10;
    static constexpr int STATEMENT_ERROR = 11;
    static constexpr int STATEMENT_OTHER = 99;
    static constexpr int CONFLICT_CLAUSE_COUNT = 6;
    static constexpr int DISABLE_LOAD_EXTENSION = 0;
    static constexpr int ENABLE_LOAD_EXTENSION = 1;
    static constexpr int MAX_LOAD_EXTENSION_COUNT = 16;
    static constexpr int64_t MSEC_PER_SEC = 1000;
    static constexpr int64_t NSEC_PER_MSEC = 1000000;
    static constexpr int PATH_DEPTH = 3;
    static constexpr int BINLOG_ERR_CAT_BITS = 16;
    static constexpr const char *REP = "#_";
    static constexpr const char *SLAVE_FAILURE = "-slaveFailure";
    static constexpr const char *SLAVE_INTERRUPT = "-syncInterrupt";
    static constexpr const char *SLAVE_RESTORE = "-restoring";
    static constexpr const char *DB_SUFFIX = ".db";
    static constexpr const char *SLAVE_SUFFIX = "_slave.db";
    static constexpr const char *BINLOG_FOLDER_SUFFIX = "_binlog";
    static constexpr const char *INVALID_PATH_PART = "..";
    static constexpr const char *BINLOG_LOCK_FILE_SUFFIX = "/binlog_default.readIndex";
    static constexpr ssize_t SLAVE_ASYNC_REPAIR_CHECK_LIMIT = 367001600; // 367001600 = 350 * 1024 * 1024

    enum class SlaveInvalidReason : int32_t {
        OPEN_FAILED = 0,
        OPEN_WAL_OVER_LIMIT,
        PREPARE_FAILED,
        BIND_FAILED,
        STEP_FAILED,
        FINALIZE_FAILED,
        BINLOG_REPLAY_FAILED,
        VERIFY_FAILED,
        BACKUP_VERIFY_FAILED,
        EXCHANGE_FAILED,
        STALE_BINLOG,
        ASYNC_RESTORE,
        BINLOG_CORRUPT,
        SYSTEM_RESOURCE_ERR,
        BINLOG_EXEC_FAILED,
        BINLOG_BUSY,
        BINLOG_INTERNAL_ERR,
    };

    enum BinlogErrScene : int32_t {
        BINLOG_ERR_SCENE_REPLAY = 1,
        BINLOG_ERR_SCENE_WRITE = 2,
        BINLOG_ERR_SCENE_SEARCH = 3,
        BINLOG_ERR_SCENE_LOCK = 4,
        BINLOG_ERR_SCENE_CLEAN = 5,
    };

    enum BinlogErrCategory : int32_t {
        BINLOG_ERR_CAT_CORRUPT = 1,
        BINLOG_ERR_CAT_IO = 2,
        BINLOG_ERR_CAT_NOMEM = 3,
        BINLOG_ERR_CAT_FULL = 4,
        BINLOG_ERR_CAT_EXEC = 5,
        BINLOG_ERR_CAT_LOCK = 6,
        BINLOG_ERR_CAT_INTERNAL = 7,
    };

    static constexpr const char *SLAVE_INVALID_REASON_STR[] = {
        "open_failed", "open_wal_over_limit", "prepare_failed", "bind_failed", "step_failed",
        "finalize_failed", "binlog_replay_failed", "verify_failed", "backup_verify_failed",
        "exchange_failed", "stale_binlog", "async_restore", "binlog_corrupt", "system_resource_err",
        "binlog_exec_failed", "binlog_busy", "binlog_internal_err",
    };

    static int GetSqlStatementType(const std::string &sql, int32_t dbType = DB_SQLITE);
    static bool IsSupportSqlForExecute(int sqlType);
    static bool IsSqlReadOnly(int sqlType);
    static bool IsSpecial(int sqlType);
    static const char *GetConflictClause(int conflictResolution);
    static std::string StrToUpper(const std::string &s);
    static std::string Replace(const std::string &src, const std::string &rep, const std::string &dst);
    static bool DeleteFile(const std::string &filePath);
    static bool RenameFile(const std::string &srcFile, const std::string &destFile);
    static bool CopyFile(const std::string &srcFile, const std::string &destFile);
    static bool AllocateFileSpace(const std::string &filePath, int64_t length, mode_t mode = 0666);
    static size_t DeleteFolder(const std::string &folderPath, bool removeSelf = true);
    static size_t GetFileCount(const std::string &folderPath);
    API_EXPORT static std::string Anonymous(const std::string &srcFile);
    static std::string RemoveSuffix(const std::string &name);
    static std::string SqlAnonymous(const std::string &sql);
    static std::string GetArea(const std::string &srcFile);
    static ssize_t GetFileSize(const std::string &fileName);
    static bool IsSlaveDbName(const std::string &fileName);
    static bool DeleteFiles(const std::vector<std::string> &filePaths);
    static std::string GetSlavePath(const std::string &name);
    static std::string GetSlavePath(const RdbStoreConfig &config);
    static std::string GetBinlogFolderPath(const std::string &dbPath);
    static std::string GetBinlogFolderPath(const RdbStoreConfig &config);
    static bool IsValidReplicaPath(const std::string &replicaPath);
    static bool NeedMigrateDefaultReplica(const RdbStoreConfig &config);
    static bool NeedMigrateReplica(const RdbStoreConfig &config);
    static bool NeedMigrateBinlog(const RdbStoreConfig &config);
    static std::string GetMasterBackupPath(const std::string &name);
    static int SetSlaveInvalid(const std::string &dbPath, SlaveInvalidReason reason);
    static int SetSlaveInvalid(const std::string &dbPath);
    static int SetSlaveInterrupted(const std::string &dbPath);
    static int SetSlaveRestoring(const std::string &dbPath, bool isRestore = true);
    static bool IsSlaveRestoring(const std::string &dbPath);
    static ssize_t GetDecompressedSize(const std::string &dbPath);
    static bool IsSlaveLarge(const std::string &dbPath);
    static bool IsSupportBinlog(const RdbStoreConfig &config);
    static bool IsSlaveInvalid(const std::string &dbPath);
    static bool IsSlaveInterrupted(const std::string &dbPath);
    static std::string ReadSlaveInvalidReason(const std::string &dbPath);
    static bool IsBinlogRetryableLockError(int32_t errCode);
    static SlaveInvalidReason MapBinlogErrToSlaveReason(int32_t errCode);
    static uint32_t GetProcUmask();
    static void SetSlaveValid(const std::string &dbPath);
    static const char *HmacAlgoDescription(int32_t hmacAlgo);
    static const char *KdfAlgoDescription(int32_t kdfAlgo);
    static const char *EncryptAlgoDescription(int32_t encryptAlgo);
    static bool DeleteDirtyFiles(const std::string &backupFilePath);
    static std::pair<int32_t, DistributedRdb::RdbDebugInfo> Stat(const std::string &path);
    static RdbBinlogInfo CaptureBinlogInfo(const RdbStoreConfig &config);
    static bool IsFileEmpty(const std::string &filePath);
    static bool IsFilesEmpty(const std::vector<std::string> &filePaths);
    static void WriteSqlToFile(const std::string &comparePath, const std::string &sql);
    static bool CleanFileContent(const std::string &filePath);
    static std::string GetErrInfoFromMsg(const std::string &message, const std::string &errStr);
    static ErrMsgState CompareTableFileContent(const std::string &dbPath, const std::string &bundleName,
        const std::string &tableName);
    static ErrMsgState CompareColumnFileContent(const std::string &dbPath, const std::string &bundleName,
        const std::string &columnName);
    static std::string ReadFileHeader(const std::string &filePath);
    static std::string FormatDebugInfo(const std::map<std::string, DebugInfo> &debugs, const std::string &header);
    static std::string FormatDebugInfoBrief(const std::map<std::string, DebugInfo> &debugs, const std::string &header);
    static std::string FormatDfxInfo(const DfxInfo &dfxInfo);
    static std::string GetParentModes(const std::string &path, int pathDepth = PATH_DEPTH);
    static std::pair<std::string, std::string> DiagnoseAccessFailure(const std::string &path);
    static std::string GetFileStatInfo(const DebugInfo &debugInfo);
    static bool HasDefaultAcl(const std::string &path, int32_t gid);
    static bool HasAccessAcl(const std::string &path, int32_t gid);
    static bool SetDbFileGid(const std::string &path, const std::vector<std::string> &files, int32_t gid);
    static bool SetDbDirGid(
        const std::string &path, int32_t gid, bool isDefault = false, const std::string &bundleName = "");
    static bool IsUseAsyncRestore(const RdbStoreConfig &config, const std::string &newPath,
        const std::string &backupPath);
    static int ConvertRdbStatusNative(int32_t status);
    static int ConvertDBStatusNative(int32_t status);

private:
    struct SqlType {
        const char *sql;
        int32_t type;
    };
    static constexpr SqlType SQL_TYPE_MAP[] = {
        { "ALT", SqliteUtils::STATEMENT_DDL },
        { "ATT", SqliteUtils::STATEMENT_ATTACH },
        { "BEG", SqliteUtils::STATEMENT_BEGIN },
        { "COM", SqliteUtils::STATEMENT_COMMIT },
        { "CRE", SqliteUtils::STATEMENT_DDL },
        { "DEL", SqliteUtils::STATEMENT_UPDATE },
        { "DET", SqliteUtils::STATEMENT_DETACH },
        { "DRO", SqliteUtils::STATEMENT_DDL },
        { "END", SqliteUtils::STATEMENT_COMMIT },
        { "INS", SqliteUtils::STATEMENT_INSERT },
        { "PRA", SqliteUtils::STATEMENT_PRAGMA },
        { "REP", SqliteUtils::STATEMENT_UPDATE },
        { "ROL", SqliteUtils::STATEMENT_ROLLBACK },
        { "SAV", SqliteUtils::STATEMENT_BEGIN },
        { "SEL", SqliteUtils::STATEMENT_SELECT },
        { "UPD", SqliteUtils::STATEMENT_UPDATE }
    };
    static constexpr size_t TYPE_SIZE = sizeof(SQL_TYPE_MAP) / sizeof(SqlType);
    static constexpr const char *ON_CONFLICT_CLAUSE[CONFLICT_CLAUSE_COUNT] = { "", " OR ROLLBACK", " OR ABORT",
        " OR FAIL", " OR IGNORE", " OR REPLACE" };
    static const std::unordered_map<int32_t, int> STATUS_MAP;

    static std::string GetAnonymousName(const std::string &fileName);
    static std::string AnonymousDigits(const std::string &digits, bool fullyAnonymize);
    static bool IsKeyword(const std::string& word);
    static std::string GetModeInfo(uint32_t st_mode);
    static int GetPageCountCallback(void *data, int argc, char **argv, char **azColName);
    static bool HasPermit(const std::string &path, mode_t mode);
    static bool SetDefaultGid(const std::string &path, int32_t gid);
    static bool IsMigrationAllowed(const RdbStoreConfig &config);
};

} // namespace NativeRdb
} // namespace OHOS
#endif
/*
 * Copyright (c) 2023-2026 Huawei Device Co., Ltd.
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
#define LOG_TAG "CloudManager"
#include "cloud_manager.h"

#include "cloud_service_proxy.h"
#include "icloud_service.h"
#include "iservice_registry.h"
#include "itypes_util.h"
#include "logger.h"
#include "system_ability_definition.h"
#include "system_ability_load_callback_stub.h"

namespace OHOS::CloudData {
using namespace OHOS::Rdb;
using namespace OHOS::DistributedRdb::RelationalStore;

class ServiceProxyLoadCallback : public SystemAbilityLoadCallbackStub {
public:
    ServiceProxyLoadCallback() = default;
    virtual ~ServiceProxyLoadCallback() = default;

    void OnLoadSystemAbilitySuccess(int32_t systemAbilityId, const sptr<IRemoteObject> &remoteObject) override;
    void OnLoadSystemAbilityFail(int32_t systemAbilityId) override;
};

class DataMgrService : public IRemoteProxy<CloudData::IKvStoreDataService> {
public:
    explicit DataMgrService(const sptr<IRemoteObject> &impl);
    ~DataMgrService() = default;
    sptr<IRemoteObject> GetFeatureInterface(const std::string &name) override;
};
class CloudDeath : public IRemoteObject::DeathRecipient {
public:
    explicit CloudDeath(std::function<void()> action) : action_(std::move(action)) {};
    void OnRemoteDied(const wptr<IRemoteObject> &object) override
    {
        if (action_) {
            action_();
        }
    }

private:
    std::function<void()> action_;
};

CloudManager &CloudManager::GetInstance()
{
    static CloudManager instance;
    return instance;
}

std::pair<int32_t, std::shared_ptr<CloudService>> CloudManager::GetCloudService()
{
    std::lock_guard<decltype(mutex_)> lg(mutex_);
    if (cloudService_ != nullptr) {
        return std::make_pair(CloudService::Status::SUCCESS, cloudService_);
    }

    auto saMgr = SystemAbilityManagerClient::GetInstance().GetSystemAbilityManager();
    if (saMgr == nullptr) {
        LOG_ERROR("Get system ability manager failed.");
        return std::make_pair(CloudService::Status::SERVER_UNAVAILABLE, nullptr);
    }
    auto dataMgrObject = saMgr->CheckSystemAbility(DISTRIBUTED_KV_DATA_SERVICE_ABILITY_ID);
    if (dataMgrObject == nullptr) {
        // check SA failed, try load SA
        LOG_ERROR("Get distributed data manager CheckSystemAbility failed.");
        // callback of load
        sptr<ServiceProxyLoadCallback> loadCallback = new (std::nothrow) ServiceProxyLoadCallback();
        if (loadCallback == nullptr) {
            LOG_ERROR("Create load callback failed.");
            return std::make_pair(CloudService::Status::SERVER_UNAVAILABLE, nullptr);
        }
        // The data management service process is asynchronously invoked, but the handle cannot be returned normally
        // Therefore, the handle in the callback is not processed
        int32_t errCode = saMgr->LoadSystemAbility(DISTRIBUTED_KV_DATA_SERVICE_ABILITY_ID, loadCallback);
        // start load failed
        if (errCode != ERR_OK) {
            LOG_ERROR("Get distributed data manager LoadSystemAbility failed, err: %{public}d", errCode);
        }
        return std::make_pair(CloudService::Status::SERVER_UNAVAILABLE, nullptr);
    }

    return CreateCloudService(dataMgrObject);
}

std::pair<int32_t, std::shared_ptr<CloudService>> CloudManager::CreateCloudService(
    const sptr<IRemoteObject> &dataMgrObject)
{
    sptr<DataMgrService> dataMgr = new (std::nothrow) DataMgrService(dataMgrObject);
    if (dataMgr == nullptr) {
        LOG_ERROR("New CloudDataServiceProxy failed.");
        return std::make_pair(CloudService::Status::SERVER_UNAVAILABLE, nullptr);
    }

    auto cloudObject = dataMgr->GetFeatureInterface(CloudService::SERVICE_NAME);
    if (cloudObject == nullptr) {
        LOG_ERROR("Get cloud service failed.");
        return std::make_pair(CloudService::Status::FEATURE_UNAVAILABLE, nullptr);
    }

    cloudObject->AddDeathRecipient(new CloudDeath([this]() {
        OnRemoteDied();
    }));

    sptr<CloudServiceProxy> proxy = new (std::nothrow) CloudServiceProxy(cloudObject);
    if (proxy == nullptr) {
        return std::make_pair(CloudService::Status::FEATURE_UNAVAILABLE, nullptr);
    }
    if (proxy->InitNotifier() != CloudService::Status::SUCCESS) {
        LOG_ERROR("Init notifier failed.");
        return { CloudService::Status::ERROR, nullptr };
    }

    cloudService_ = std::shared_ptr<CloudService>(proxy.GetRefPtr(), [holder = proxy](const auto *) {});
    if (cloudService_ == nullptr) {
        return std::make_pair(CloudService::Status::FEATURE_UNAVAILABLE, nullptr);
    }
    return std::make_pair(CloudService::Status::SUCCESS, cloudService_);
}

void CloudManager::OnRemoteDied()
{
    LOG_INFO("Cloud service has dead!");
    std::shared_ptr<CloudService> serviceHandle;
    {
        std::lock_guard<decltype(mutex_)> lg(mutex_);
        serviceHandle = cloudService_;
        // Clear the dead handle in the same critical section, so concurrent GetCloudService
        // cannot observe a dead proxy after OnRemoteDied starts.
        cloudService_ = nullptr;
    }
    
    if (serviceHandle == nullptr) {
        return;
    }

    auto proxy = std::static_pointer_cast<CloudServiceProxy>(serviceHandle);
    if (proxy == nullptr) {
        ResetServiceHandle();
        return;
    }

    auto observers = proxy->ExportSubObservers();
    ResetServiceHandle();

    auto [errCode, service] = GetCloudService();
    if (errCode != CloudService::Status::SUCCESS || service == nullptr) {
        LOG_ERROR("Reconnect service failed");
        return;
    }

    proxy = std::static_pointer_cast<CloudServiceProxy>(service);
    if (proxy != nullptr) {
        proxy->ImportSubObservers(observers);
        LOG_INFO("Subscriptions restored successfully");
    }
}

void CloudManager::ResetServiceHandle()
{
    std::lock_guard<decltype(mutex_)> lg(mutex_);
    cloudService_ = nullptr;
}

DataMgrService::DataMgrService(const sptr<IRemoteObject> &impl) : IRemoteProxy<CloudData::IKvStoreDataService>(impl)
{
}

sptr<IRemoteObject> DataMgrService::GetFeatureInterface(const std::string &name)
{
    LOG_INFO("%s", name.c_str());
    MessageParcel data;
    if (!data.WriteInterfaceToken(DataMgrService::GetDescriptor())) {
        LOG_ERROR("Write descriptor failed.");
        return nullptr;
    }

    if (!ITypesUtil::Marshal(data, name)) {
        LOG_ERROR("Write descriptor failed.");
        return nullptr;
    }

    MessageParcel reply;
    MessageOption mo{ MessageOption::TF_SYNC };
    int32_t error = Remote()->SendRequest(
        static_cast<uint32_t>(CloudKvStoreInterfaceCode::GET_FEATURE_INTERFACE), data, reply, mo);
    if (error != 0) {
        LOG_ERROR("SendRequest returned %{public}d", error);
        return nullptr;
    }

    sptr<IRemoteObject> remoteObject;
    if (!ITypesUtil::Unmarshal(reply, remoteObject)) {
        LOG_ERROR("Remote object is nullptr.");
        return nullptr;
    }
    return remoteObject;
}

void ServiceProxyLoadCallback::OnLoadSystemAbilitySuccess(
    int32_t systemAbilityId, const sptr<IRemoteObject> &remoteObject)
{
    if (systemAbilityId != DISTRIBUTED_KV_DATA_SERVICE_ABILITY_ID) {
        LOG_ERROR("Incorrect SA Id: %{public}d", systemAbilityId);
        return;
    }
    if (remoteObject == nullptr) {
        LOG_ERROR("remote object is nullptr");
        return;
    }
}

void ServiceProxyLoadCallback::OnLoadSystemAbilityFail(int32_t systemAbilityId)
{
    LOG_ERROR("Load SA: %{public}d failed", systemAbilityId);
}
} // namespace OHOS::CloudData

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
#define LOG_TAG "DelayNotify"
#include "delay_notify.h"

#include "logger.h"
#include "task_executor.h"
namespace OHOS::NativeRdb {
using namespace OHOS::Rdb;
DelayNotify::DelayNotify() : pauseCount_(0), task_(nullptr), pool_(nullptr)
{
}

DelayNotify::~DelayNotify()
{
    if (pool_ == nullptr) {
        return;
    }
    if (delaySyncTaskId_ != TaskExecutor::INVALID_TASK_ID) {
        pool_->Remove(delaySyncTaskId_, true);
    }
    if (task_ != nullptr && (changedData_.tableData.size() > 0 || isFull_)) {
        DistributedRdb::RdbNotifyConfig rdbNotifyConfig;
        rdbNotifyConfig.delay_ = 0;
        rdbNotifyConfig.isFull_ = isFull_;
        auto errCode = task_(changedData_, rdbNotifyConfig);
        if (errCode != 0) {
            LOG_ERROR("NotifyDataChange is failed, err is %{public}d.", errCode);
        }
    }
}

void DelayNotify::UpdateNotify(const DistributedRdb::RdbChangedData &changedData, bool isFull)
{
    LOG_DEBUG("Update changed data.");
    {
        std::lock_guard<std::mutex> lock(mutex_);
        for (auto &[k, v] : changedData.tableData) {
            if (!v.isP2pSyncDataChange && !v.isKnowledgeDataChange && !v.isCloudSyncDataChange) {
                continue;
            }
            auto it = changedData_.tableData.find(k);
            if (it == changedData_.tableData.end()) {
                changedData_.tableData.insert_or_assign(k, v);
                tableChanged_ = true;
            } else {
                it->second.isTrackedDataChange = it->second.isTrackedDataChange || v.isTrackedDataChange;
                it->second.isP2pSyncDataChange = it->second.isP2pSyncDataChange || v.isP2pSyncDataChange;
                it->second.isKnowledgeDataChange = it->second.isKnowledgeDataChange || v.isKnowledgeDataChange;
                it->second.isCloudSyncDataChange = it->second.isCloudSyncDataChange || v.isCloudSyncDataChange;
            }
        }
        isFull_ |= isFull;
    }
    StartTimer();
}

void DelayNotify::SetExecutorPool(std::shared_ptr<ExecutorPool> pool)
{
    if (pool_ != nullptr) {
        return;
    }
    pool_ = pool;
}

void DelayNotify::SetTask(Task task)
{
    task_ = std::move(task);
}

void DelayNotify::StartTimer()
{
    DistributedRdb::RdbChangedData changedData;
    bool needExecTask = false;
    bool isFull = false;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        changedData.tableData = changedData_.tableData;
        isFull = isFull_;
        if (pool_ == nullptr) {
            return;
        }

        if (delaySyncTaskId_ == TaskExecutor::INVALID_TASK_ID) {
            std::weak_ptr<DelayNotify> delayNotify = shared_from_this();
            delaySyncTaskId_ = pool_->Schedule(std::chrono::milliseconds(autoSyncInterval_),
                [delayNotify]() {
                    auto lockedDelayNotify = delayNotify.lock();
                    if (lockedDelayNotify != nullptr) {
                        lockedDelayNotify->ExecuteTask();
                    }
                });
        } else {
            delaySyncTaskId_ = pool_->Reset(delaySyncTaskId_, std::chrono::milliseconds(autoSyncInterval_));
        }

        if (changedData.tableData.empty()) {
            return;
        }

        if (!isInitialized_) {
            needExecTask = true;
            lastTimePoint_ = std::chrono::steady_clock::now();
            isInitialized_ = true;
        } else {
            Time curTime = std::chrono::steady_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(curTime - lastTimePoint_);
            if (duration >= std::chrono::milliseconds(MAX_NOTIFY_INTERVAL)) {
                needExecTask = true;
                lastTimePoint_ = std::chrono::steady_clock::now();
            }
        }

        if (tableChanged_) {
            tableChanged_ = false;
            needExecTask = true;
        }
    }

    if (needExecTask) {
        DistributedRdb::RdbNotifyConfig rdbNotifyConfig;
        rdbNotifyConfig.delay_ = SERVICE_INTERVAL;
        rdbNotifyConfig.isFull_ = isFull;
        task_(changedData, rdbNotifyConfig);
    }
}

void DelayNotify::StopTimer()
{
    if (pool_ != nullptr) {
        pool_->Remove(delaySyncTaskId_);
    }
    delaySyncTaskId_ = TaskExecutor::INVALID_TASK_ID;
}

void DelayNotify::MergeChangeData(const DistributedRdb::RdbChangedData &changedData)
{
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto &[k, v] : changedData.tableData) {
        auto it = changedData_.tableData.find(k);
        if (it == changedData_.tableData.end()) {
            changedData_.tableData.insert_or_assign(k, v);
        } else {
            it->second.isTrackedDataChange = it->second.isTrackedDataChange || v.isTrackedDataChange;
            it->second.isP2pSyncDataChange = it->second.isP2pSyncDataChange || v.isP2pSyncDataChange;
            it->second.isKnowledgeDataChange = it->second.isKnowledgeDataChange || v.isKnowledgeDataChange;
            it->second.isCloudSyncDataChange = it->second.isCloudSyncDataChange || v.isCloudSyncDataChange;
        }
    }
}

void DelayNotify::ExecuteTask()
{
    LOG_DEBUG("Notify data change.");
    DistributedRdb::RdbChangedData changedData;
    bool isFull = false;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        changedData.tableData = std::move(changedData_.tableData);
        isFull = isFull_;
        RestoreDefaultSyncInterval();
        StopTimer();
        isFull_ = false;
    }
    if (task_ != nullptr && (changedData.tableData.size() > 0 || isFull)) {
        DistributedRdb::RdbNotifyConfig rdbNotifyConfig;
        rdbNotifyConfig.delay_ = 0;
        rdbNotifyConfig.isFull_ = isFull;
        int errCode = task_(changedData, rdbNotifyConfig);
        if (errCode != 0) {
            LOG_ERROR("NotifyDataChange is failed, err is %{public}d.", errCode);
            MergeChangeData(changedData);
            return;
        }
    }
}

void DelayNotify::SetAutoSyncInterval(uint32_t interval)
{
    std::lock_guard<std::mutex> lock(mutex_);
    autoSyncInterval_ = interval;
}

void DelayNotify::RestoreDefaultSyncInterval()
{
    autoSyncInterval_ = AUTO_SYNC_INTERVAL;
}

void DelayNotify::Pause()
{
    std::lock_guard<std::mutex> lock(mutex_);
    StopTimer();
    pauseCount_.fetch_add(1, std::memory_order_relaxed);
}

void DelayNotify::Resume()
{
    pauseCount_.fetch_sub(1, std::memory_order_relaxed);
    if (pauseCount_.load() == 0) {
        StartTimer();
    }
}

PauseDelayNotify::PauseDelayNotify(std::shared_ptr<DelayNotify> delayNotifier) : delayNotifier_(delayNotifier)
{
    if (delayNotifier_ != nullptr) {
        delayNotifier_->Pause();
        delayNotifier_->SetAutoSyncInterval(AUTO_SYNC_MAX_INTERVAL);
    }
}

PauseDelayNotify::~PauseDelayNotify()
{
    if (delayNotifier_ != nullptr) {
        delayNotifier_->Resume();
    }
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
#define LOG_TAG "Config"
#include "sqlite_global_config.h"

#include <sys/stat.h>
#include <sys/types.h>

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cinttypes>
#include <cstring>
#include <iterator>
#include <mutex>
#include <regex>

#include "logger.h"
#include "rdb_errno.h"
#include "sqlite3sym.h"
#include "sqlite_utils.h"
#include "rdb_fault_hiview_reporter.h"

namespace OHOS {
namespace NativeRdb {
using namespace OHOS::Rdb;
using namespace std::chrono;

static std::string g_lastCorruptionMsg;
static std::mutex g_corruptionMutex;

static constexpr uint32_t CRITICAL_ERRORS[] = {
    SQLITE_ERROR, SQLITE_BUSY, SQLITE_LOCKED, SQLITE_NOMEM, SQLITE_READONLY, SQLITE_INTERRUPT, SQLITE_IOERR,
    SQLITE_CORRUPT, SQLITE_FULL, SQLITE_CANTOPEN, SQLITE_PROTOCOL, SQLITE_SCHEMA, SQLITE_CONSTRAINT, SQLITE_NOLFS,
    SQLITE_AUTH, SQLITE_NOTADB, SQLITE_IOERR_READ, SQLITE_IOERR_SHORT_READ, SQLITE_CONSTRAINT_NOTNULL,
    SQLITE_CONSTRAINT_PRIMARYKEY, SQLITE_CONSTRAINT_UNIQUE, SQLITE_IOERR_DATA
};

static constexpr bool IsIncreasing()
{
    for (size_t i = 1; i < sizeof(CRITICAL_ERRORS) / sizeof(CRITICAL_ERRORS[0]); i++) {
        if (CRITICAL_ERRORS[i] <= CRITICAL_ERRORS[i - 1]) {
            return false;
        }
    }
    return true;
}
// CRITICAL_ERRORS must ensure increment
static_assert(IsIncreasing());

void SqliteGlobalConfig::InitSqliteGlobalConfig()
{
    static SqliteGlobalConfig globalConfig;
}

SqliteGlobalConfig::SqliteGlobalConfig()
{
    umask(GlobalExpr::APP_DEFAULT_UMASK);

    sqlite3_config(SQLITE_CONFIG_MULTITHREAD);

    sqlite3_config(SQLITE_CONFIG_LOG, &Log, GlobalExpr::CALLBACK_LOG_SWITCH ? reinterpret_cast<void *>(1) : NULL);

    sqlite3_config(SQLITE_CONFIG_CORRUPTION, &Corruption, nullptr);

    sqlite3_soft_heap_limit(GlobalExpr::SOFT_HEAP_LIMIT);

    sqlite3_initialize();

    sqlite3_register_cksumvfs(0);
}

SqliteGlobalConfig::~SqliteGlobalConfig()
{
    sqlite3_unregister_cksumvfs();
    // Disable logging first: clearing the corruption callback after initialization logs SQLITE_MISUSE.
    sqlite3_config(SQLITE_CONFIG_LOG, nullptr, nullptr);
    sqlite3_config(SQLITE_CONFIG_CORRUPTION, nullptr, nullptr);
    LOG_INFO("Destruct.");
}

void SqliteGlobalConfig::Corruption(void *arg, const void *msg)
{
    std::lock_guard<std::mutex> lockGuard(g_corruptionMutex);
    g_lastCorruptionMsg = (const char *)msg;
}

void SqliteGlobalConfig::Log(const void *data, int err, const char *msg)
{
    bool verboseLog = (data != nullptr);
    auto errType = static_cast<unsigned int>(err);
    errType &= 0xFF;
    if (errType == SQLITE_ERROR && strstr(msg, "\"?\": syntax error in \"PRAGMA user_ve") != nullptr) {
        return;
    }
    if (errType == 0 || errType == SQLITE_CONSTRAINT || errType == SQLITE_SCHEMA || errType == SQLITE_NOTICE ||
        err == SQLITE_WARNING_AUTOINDEX) {
        if (verboseLog) {
            LOG_INFO("Error(%{public}d) %{public}s ", err, SqliteUtils::SqlAnonymous(msg).c_str());
        }
    } else if (errType == SQLITE_WARNING) {
        LOG_WARN("WARNING(%{public}d) %{public}s ", err, SqliteUtils::SqlAnonymous(msg).c_str());
    } else {
        LOG_ERROR("Error(%{public}d) errno is:%{public}d %{public}s.", err, errno,
            SqliteUtils::SqlAnonymous(msg).c_str());
        SqliteErrReport(err, msg);
    }
}

void SqliteGlobalConfig::SqliteErrReport(int err, const char *msg)
{
    auto lowErr = static_cast<uint32_t>(err) & 0xFF;
    const auto begin = std::begin(CRITICAL_ERRORS);
    const auto end = std::end(CRITICAL_ERRORS);
    auto it = std::lower_bound(begin, end, lowErr);
    if (it != end && *it == lowErr) {
        std::string log(msg == nullptr ? "" : SqliteUtils::Anonymous(msg).c_str());
        log.append(", errcode=").append(std::to_string(err)).append(", errno=").append(std::to_string(errno));
        RdbFaultHiViewReporter::ReportFault(RdbFaultEvent(RdbFaultType::FT_SQLITE,
            E_DFX_SQLITE_LOG, RdbFaultType::BUNDLE_NAME_COMMON, log));
    }
}

std::string SqliteGlobalConfig::GetMemoryDbPath()
{
    return GlobalExpr::MEMORY_DB_PATH;
}

std::string SqliteGlobalConfig::GetSharedMemoryDbPath(const std::string &name)
{
    static const std::regex pattern(R"(^[\w\-\.]+$)");
    if (!name.empty() && !std::regex_match(name, pattern)) {
        return "";
    }
    return GlobalExpr::SHARED_MEMORY_DB_PATH_PREFIX + name + GlobalExpr::SHARED_MEMORY_DB_PATH_SUFFIX;
}

int SqliteGlobalConfig::GetPageSize()
{
    return GlobalExpr::DB_PAGE_SIZE;
}

std::string SqliteGlobalConfig::GetSyncMode()
{
    return GlobalExpr::DEFAULE_SYNC_MODE;
}

int SqliteGlobalConfig::GetJournalFileSize()
{
    return GlobalExpr::DB_JOURNAL_SIZE;
}

int SqliteGlobalConfig::GetWalAutoCheckpoint()
{
    return GlobalExpr::WAL_AUTO_CHECKPOINT;
}

std::string SqliteGlobalConfig::GetDefaultJournalMode()
{
    return GlobalExpr::JOURNAL_MODE_WAL;
}

int SqliteGlobalConfig::GetDbPath(const RdbStoreConfig &config, std::string &dbPath)
{
    if (config.GetStorageMode() == StorageMode::MODE_MEMORY) {
        if (config.GetRoleType() != OWNER) {
            LOG_ERROR("not support MODE_MEMORY, storeName:%{public}s, role:%{public}d",
                SqliteUtils::Anonymous(config.GetName()).c_str(), config.GetRoleType());
            return E_NOT_SUPPORT;
        }
        dbPath = SqliteGlobalConfig::GetSharedMemoryDbPath(config.GetName());
        return dbPath.empty() ? E_INVALID_FILE_PATH : E_OK;
    }
    std::string path;
    if (config.GetRoleType() == OWNER) {
        path = config.GetPath();
    } else if (config.GetRoleType() == VISITOR || config.GetRoleType() == VISITOR_WRITE) {
        path = config.GetVisitorDir();
    } else {
        LOG_ERROR("not support Role, storeName:%{public}s, role:%{public}d",
            SqliteUtils::Anonymous(config.GetName()).c_str(), config.GetRoleType());
        return E_NOT_SUPPORT;
    }