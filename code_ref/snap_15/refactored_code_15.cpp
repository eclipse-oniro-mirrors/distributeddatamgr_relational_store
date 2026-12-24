    }
    args.flags = 0;
    int ret = ioctl(dirFd, cmd, &args);
    if (ret != 0) {
        // GETFLAGS failures are expected on non-HMFS file systems (silent skip); only
        // CLEAR failures indicate a tagging problem worth logging.
        if (cmd != HMFS_IOC_KEY_FILE_GETFLAGS) {
            LOG_WARN("hmfs key file ioctl failed, errno %{public}d, name %{public}s", errno,
                SqliteUtils::Anonymous(fileName).c_str());
        }
        return (errno != 0) ? -errno : -EIO;
    }
    if (outFlags != nullptr) {
        *outFlags = args.flags;
    }
    return 0;
}

int HmfsTagUtil::ExecuteByPath(unsigned long cmd, const std::string &path, uint32_t *outFlags)
{
    if (path.empty()) {
        return -EINVAL;
    }
    auto pos = path.find_last_of('/');
    if (pos == std::string::npos || pos == 0 || pos + 1 == path.length()) {
        LOG_WARN("invalid path for hmfs key file ioctl, path %{public}s", SqliteUtils::Anonymous(path).c_str());
        return -EINVAL;
    }
    std::string dir = path.substr(0, pos);
    std::string fileName = path.substr(pos + 1);
    int dirFd = open(dir.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (dirFd < 0) {
        LOG_WARN(
            "open directory failed, errno %{public}d, path %{public}s", errno, SqliteUtils::Anonymous(path).c_str());
        return (errno != 0) ? -errno : -EIO;
    }
    uint64_t tag = fdsan_create_owner_tag(FDSAN_OWNER_TYPE_FILE, 0xD001650);
    fdsan_exchange_owner_tag(dirFd, 0, tag);
    int ret = ExecuteIoctl(dirFd, cmd, fileName, outFlags);
    fdsan_close_with_tag(dirFd, tag);
    return ret;
}

bool HmfsTagUtil::IsValidFileName(const std::string &fileName)
{
    if (fileName.empty() || fileName.length() > static_cast<size_t>(MAX_FILE_NAME_LEN)) {
        return false;
    }
    if (fileName == "." || fileName == "..") {
        return false;
    }
    return fileName.find('/') == std::string::npos;
}

int HmfsTagUtil::GetKeyFileFlag(int dirFd, const std::string &fileName)
{
    uint32_t flags = 0;
    int ret = ExecuteIoctl(dirFd, HMFS_IOC_KEY_FILE_GETFLAGS, fileName, &flags);
    if (ret != 0) {
        return ret;
    }
    return (flags == static_cast<uint32_t>(FLAG_SET)) ? FLAG_SET : FLAG_UNSET;
}

int HmfsTagUtil::ClearKeyFileFlag(int dirFd, const std::string &fileName)
{
    return ExecuteIoctl(dirFd, HMFS_IOC_KEY_FILE_CLEARFLAGS, fileName, nullptr);
}

int HmfsTagUtil::GetKeyFileFlag(const std::string &path)
{
    uint32_t flags = 0;
    int ret = ExecuteByPath(HMFS_IOC_KEY_FILE_GETFLAGS, path, &flags);
    if (ret != 0) {
        return ret;
    }
    return (flags == static_cast<uint32_t>(FLAG_SET)) ? FLAG_SET : FLAG_UNSET;
}

int HmfsTagUtil::ClearKeyFileFlag(const std::string &path)
{
    return ExecuteByPath(HMFS_IOC_KEY_FILE_CLEARFLAGS, path, nullptr);
}

void HmfsTagUtil::ClearDbFileTags(const std::string &dbPath)
{
    // BR-4/AC-2.5: clear the dump-stack tags of db/wal/shm before a journal-mode switch
    // (Attach/Detach); SQLite removes wal/shm through its own VFS, outside DeleteFile.
    // EX-6: only tagged files are cleared; GETFLAGS failures (non-HMFS) fall through.
    static const char *suffixes[] = { "", "-wal", "-shm" };
    for (auto suffix : suffixes) {
        std::string file = dbPath + suffix;
        if (GetKeyFileFlag(file) != FLAG_SET) {
            continue;
        }
        if (ClearKeyFileFlag(file) != 0) {
            LOG_WARN(
                "clear dump stack tag for mode switch fail, file %{public}s", SqliteUtils::Anonymous(file).c_str());
        }
    }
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

#include "values_bucket.h"
#include "marshal_utils.h"

namespace OHOS {
namespace NativeRdb {
ValuesBucket::ValuesBucket()
{
}

ValuesBucket::ValuesBucket(std::map<std::string, ValueObject> values) : values_(std::move(values))
{
}

ValuesBucket::ValuesBucket(const ValuesBucket &values) : values_(values.values_)
{
}

ValuesBucket &ValuesBucket::operator=(const ValuesBucket &values)
{
    values_ = values.values_;
    return *this;
}

ValuesBucket::ValuesBucket(ValuesBucket &&values) noexcept : values_(std::move(values.values_))
{
}

ValuesBucket &ValuesBucket::operator=(ValuesBucket &&values) noexcept
{
    values_ = std::move(values.values_);
    return *this;
}

ValuesBucket::~ValuesBucket()
{
}

void ValuesBucket::PutString(const std::string &columnName, const std::string &value)
{
    values_.insert(std::make_pair(columnName, ValueObject(value)));
}

void ValuesBucket::PutInt(const std::string &columnName, int value)
{
    values_.insert(std::make_pair(columnName, ValueObject(value)));
}

void ValuesBucket::PutLong(const std::string &columnName, int64_t value)
{
    values_.insert(std::make_pair(columnName, ValueObject(value)));
}

void ValuesBucket::PutDouble(const std::string &columnName, double value)
{
    values_.insert(std::make_pair(columnName, ValueObject(value)));
}

void ValuesBucket::PutBool(const std::string &columnName, bool value)
{
    values_.insert(std::make_pair(columnName, ValueObject(value)));
}

void ValuesBucket::PutBlob(const std::string &columnName, const std::vector<uint8_t> &value)
{
    values_.insert(std::make_pair(columnName, ValueObject(value)));
}

void ValuesBucket::PutNull(const std::string &columnName)
{
    values_.insert(std::make_pair(columnName, ValueObject()));
}

void ValuesBucket::Put(const std::string &columnName, const ValueObject &value)
{
    values_.insert_or_assign(columnName, value);
}

void ValuesBucket::Put(const std::string &columnName, ValueObject &&value)
{
    values_.insert_or_assign(columnName, std::move(value));
}

void ValuesBucket::Delete(const std::string &columnName)
{
    values_.erase(columnName);
}

void ValuesBucket::Clear()
{
    values_.clear();
}

int ValuesBucket::Size() const
{
    return values_.size();
}

bool ValuesBucket::IsEmpty() const
{
    return values_.empty();
}

bool ValuesBucket::HasColumn(const std::string &columnName) const
{
    auto iter = values_.find(columnName);
    if (iter == values_.end()) {
        return false;
    }
    return true;
}

bool ValuesBucket::GetObject(const std::string &columnName, ValueObject &value) const
{
    auto iter = values_.find(columnName);
    if (iter == values_.end()) {
        return false;
    }
    value = iter->second;
    return true;
}

std::map<std::string, ValueObject> ValuesBucket::GetAll() const
{
    return values_;
}

void ValuesBucket::GetAll(std::map<std::string, ValueObject> &output) const
{
    output = values_;
}

bool ValuesBucket::Marshalling(Parcel &parcel) const
{
    return MarshalUtils::Marshal(parcel, values_);
}

ValuesBucket ValuesBucket::Unmarshalling(Parcel &parcel)
{
    ValuesBucket bucket;
    MarshalUtils::Unmarshal(parcel, bucket.values_);
    return bucket;
}
} // namespace NativeRdb
} // namespace OHOS

/*
 * Copyright (c) 2022 Huawei Device Co., Ltd.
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
#define LOG_TAG "RdbPredicates"
#include "rdb_predicates.h"

#include "logger.h"
#include "string_utils.h"

namespace OHOS {
namespace NativeRdb {
using namespace OHOS::Rdb;

RdbPredicates::RdbPredicates(const std::string &tableName) : AbsRdbPredicates(tableName)
{
    InitialParam();
}

std::string RdbPredicates::GetJoinClause() const
{
    return joinTableNames.empty() ? "" : ProcessJoins();
}

/**
 * Adds a {@code cross join} condition to a SQL statement.
 */
RdbPredicates *RdbPredicates::CrossJoin(const std::string &tableName)
{
    return Join(JoinType::CROSS, tableName);
}

/**
 * Adds an {@code inner join} condition to a SQL statement.
 */
RdbPredicates *RdbPredicates::InnerJoin(const std::string &tableName)
{
    return Join(JoinType::INNER, tableName);
}

/**
 * Adds a {@code left outer join} condition to a SQL statement.
 */
RdbPredicates *RdbPredicates::LeftOuterJoin(const std::string &tableName)
{
    return Join(JoinType::LEFT, tableName);
}
/**
 * Adds a condition to a SQL statement.
 */
RdbPredicates *RdbPredicates::Join(int join, const std::string &tableName)
{
    if (tableName.empty()) {
        LOG_WARN("RdbPredicates join failed: table name is null or empty.");
        return this;
    }

    joinTypes.push_back(GetGrammar(join));
    joinTableNames.push_back(tableName);
    joinCount++;
    return this;
}

/**
 * Adds a {@code using} condition to the predicate. This method is similar to {@code using} of the SQL statement.
 */
RdbPredicates *RdbPredicates::Using(const std::vector<std::string> &fields)
{
    if (fields.size() == 0) {
        LOG_WARN("RdbPredicates Using failed : clauses is null.");
        return this;
    }
    if (joinCount <= 0) {
        LOG_WARN("No active join operation before using.");
        return this;
    }
    while (joinCount > 1) {
        joinConditions.push_back("");
        joinCount--;
    }
    joinCount--;
    joinConditions.push_back(StringUtils::SurroundWithFunction("USING", ",", fields));
    return this;
}

/**
 * Adds an {@code on} condition to the predicate.
 */
RdbPredicates *RdbPredicates::On(const std::vector<std::string> &clauses)
{
    if (clauses.size() == 0) {
        LOG_WARN("RdbPredicates on failed : clauses is null.");
        return this;
    }
    if (joinCount <= 0) {
        LOG_WARN("No active join operation before on.");
        return this;
    }
    while (joinCount > 1) {
        joinConditions.push_back("");
        joinCount--;
    }
    joinCount--;
    joinConditions.push_back(StringUtils::SurroundWithFunction("ON", "AND", clauses));
    return this;
}

std::string RdbPredicates::ProcessJoins() const
{
    std::string builder;
    size_t size = joinTableNames.size();
    if (joinTypes.size() < size) {
        LOG_WARN("joinTypes size %{public}zu is less than joinTableNames size %{public}zu",
                 joinTypes.size(), size);
        size = joinTypes.size();
    }
    for (size_t i = 0; i < size; i++) {
        if (i != 0) {
            builder = builder + " ";
        }
        builder = builder + joinTypes[i] + " " + joinTableNames[i];
        if (i < joinConditions.size() && joinConditions[i] != "") {
            builder = builder + " " + joinConditions[i];
        }
    }
    return builder;
}

std::string RdbPredicates::GetGrammar(int type) const
{
    if (type == INNER) {
        return "INNER JOIN";
    }
    if (type == LEFT) {
        return "LEFT OUTER JOIN";
    }
    return "CROSS JOIN";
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

#define LOG_TAG "RdbDbInfoManager"
#include "rdb_db_info_manager.h"

#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cerrno>
#include <cinttypes>
#include <cstring>
#include <sstream>

#include "acl.h"
#include "logger.h"
#include "rdb_errno.h"
#include "rdb_platform.h"
#include "rdb_security_manager.h"
#include "rdb_time_utils.h"
#include "sqlite_utils.h"
#include "string_utils.h"

namespace OHOS {
namespace NativeRdb {
using namespace OHOS::Rdb;
using OHOS::DATABASE_UTILS::Acl;

RdbDbInfoManager &RdbDbInfoManager::GetInstance()
{
    static RdbDbInfoManager instance;
    return instance;
}

CallerInfo RdbDbInfoManager::CollectCaller()
{
    CallerInfo info;
    info.pid = GetPid();
    info.tid = gettid();
    info.uid = GetAppUid();
    info.gid = GetGid();
    return info;
}

FileInfo RdbDbInfoManager::BuildFileInfo(const std::string &path)
{
    FileInfo fi;
    auto [err, debug] = SqliteUtils::Stat(path);
    if (err != E_OK) {
        return fi; // file missing / stat failed => empty FileInfo (node == 0)
    }
    fi.node = static_cast<int64_t>(debug.inode_);
    fi.size = static_cast<int64_t>(debug.size_);
    std::ostringstream modeOs;
    modeOs << std::oct << debug.mode_;
    fi.permission.mode = modeOs.str();
    fi.permission.acl = Acl::Dump(path, Acl::ACL_XATTR_ACCESS);
    fi.time.ctime = RdbTimeUtils::TimeToStr(debug.ctime_.sec_);
    fi.time.atime = RdbTimeUtils::TimeToStr(debug.atime_.sec_);
    fi.time.mtime = RdbTimeUtils::TimeToStr(debug.mtime_.sec_);
    return fi;
}

DbFileInfo RdbDbInfoManager::CollectDbFileInfo(const std::string &dbPath)
{
    DbFileInfo info;
    info.db = BuildFileInfo(dbPath);
    info.wal = BuildFileInfo(dbPath + "-wal");
    info.shm = BuildFileInfo(dbPath + "-shm");
    size_t lastSlash = dbPath.rfind('/');
    if (lastSlash != std::string::npos) {
        info.parent = BuildFileInfo(dbPath.substr(0, lastSlash));
    }
    return info;
}

BinlogInfo RdbDbInfoManager::CollectBinlog(const std::string &dbPath)
{
    BinlogInfo info;
    std::string binlogDir = dbPath + "_binlog";
    DIR *dir = opendir(binlogDir.c_str());
    if (dir == nullptr) {
        info.exist = false;
        return info;
    }
    info.exist = true;
    uint32_t count = 0;
    int64_t total = 0;
    struct dirent *ent = nullptr;
    while ((ent = readdir(dir)) != nullptr) {
        if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) {
            continue;
        }
        std::string full = binlogDir + "/" + ent->d_name;
        struct stat st;
        if (stat(full.c_str(), &st) == 0 && S_ISREG(st.st_mode)) {
            count++;
            total += static_cast<int64_t>(st.st_size);
        }
    }
    closedir(dir);
    info.fileCount = count;
    info.totalSize = total;
    return info;
}

KeyInfo RdbDbInfoManager::CollectKey(const std::string &dbPath)
{
    KeyInfo info;
    // KeyFiles ctor only computes key paths; it does not open the lock fd until
    // Lock() is called, so this is side-effect-free.
    RdbSecurityManager::KeyFiles keyFiles(dbPath);
    info.pubKey = BuildFileInfo(keyFiles.GetKeyFile(RdbSecurityManager::PUB_KEY_FILE));
    info.pubKeyNew = BuildFileInfo(keyFiles.GetKeyFile(RdbSecurityManager::PUB_KEY_FILE_NEW_KEY));
    return info;
}

LastOpenDbInfo RdbDbInfoManager::BuildLastOpen(const std::string &dbPath, bool created)
{
    LastOpenDbInfo info;
    info.main = CollectDbFileInfo(dbPath);
    info.replica = CollectDbFileInfo(SqliteUtils::GetSlavePath(dbPath));
    info.binlog = CollectBinlog(dbPath);
    info.config.name = SqliteUtils::Anonymous(StringUtils::ExtractFileName(dbPath));
    info.key = CollectKey(dbPath);
    info.time = RdbTimeUtils::GetCurSysTimeWithMs();
    info.callerInfo = CollectCaller();
    info.integrityResult = 0;
    info.created = created;
    info.keyPresent = RdbSecurityManager::GetInstance().IsKeyFileExists(dbPath, RdbSecurityManager::PUB_KEY_FILE);
    return info;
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

#define LOG_TAG "RdbObsManager"

#include "rdb_obs_manager.h"

#include <dlfcn.h>

#include "global_resource.h"
#include "logger.h"
#include "obs_mgr_adapter.h"
#include "rdb_errno.h"
#include "sqlite_utils.h"

namespace OHOS::NativeRdb {
using RdbStoreObserver = DistributedRdb::RdbStoreObserver;
using namespace OHOS::Rdb;
std::mutex RdbObsManager::mutex_;
RdbObsManager::ObsAPIInfo RdbObsManager::apiInfo_;
void *RdbObsManager::handle_ = nullptr;
RdbObsManager::~RdbObsManager()
{
    if (obs_.Empty()) {
        return;
    }
    auto handle = GetApiInfo();
    if (handle.unregisterFunc == nullptr) {
        LOG_ERROR("dlsym(Unregister) failed");
        return;
    }
    obs_.ForEach([handle](const auto &key, auto &value) {
        for (auto &obs : value) {
            handle.unregisterFunc(key, obs);
        }
        return false;
    });
}

RdbObsManager::ObsAPIInfo RdbObsManager::GetApiInfo()
{
    std::lock_guard<decltype(mutex_)> lock(mutex_);
    if (handle_ != nullptr) {
        return apiInfo_;
    }
    handle_ = dlopen("librdb_obs_mgr_adapter.z.so", RTLD_LAZY);
    if (handle_ == nullptr) {
        LOG_ERROR("dlopen(librdb_obs_mgr_adapter) failed(%{public}d)!", errno);
        return apiInfo_;
    }
    GlobalResource::RegisterClean(GlobalResource::OBS, CleanUp);
    apiInfo_.registerFunc = reinterpret_cast<RegisterFunc>(dlsym(handle_, "Register"));
    apiInfo_.unregisterFunc = reinterpret_cast<UnregisterFunc>(dlsym(handle_, "Unregister"));
    apiInfo_.notifyFunc = reinterpret_cast<NotifyFunc>(dlsym(handle_, "NotifyChange"));
    apiInfo_.cleanFunc = reinterpret_cast<CleanFunc>(dlsym(handle_, "CleanUp"));
    return apiInfo_;
}

int32_t RdbObsManager::CleanUp()
{
    auto handle = GetApiInfo();
    if (handle.cleanFunc == nullptr) {
        LOG_ERROR("dlsym(CleanUp) fail!");
        return E_ERROR;
    }
    if (!handle.cleanFunc()) {
        return E_ERROR;
    }
    std::lock_guard<decltype(mutex_)> lock(mutex_);
    dlclose(handle_);
    handle_ = nullptr;
    apiInfo_.registerFunc = nullptr;
    apiInfo_.unregisterFunc = nullptr;
    apiInfo_.notifyFunc = nullptr;
    apiInfo_.cleanFunc = nullptr;
    return E_OK;
}

int32_t RdbObsManager::Register(const std::string &uri, std::shared_ptr<RdbStoreObserver> obs)
{
    auto handle = GetApiInfo();
    if (handle.registerFunc == nullptr) {
        LOG_ERROR("dlsym(Register) fail!, uri:%{public}s", SqliteUtils::Anonymous(uri).c_str());
        return E_ERROR;
    }
    auto code = handle.registerFunc(uri, obs);
    if (code == E_OK) {
        obs_.Compute(uri, [obs](const auto &key, auto &value) {
            value.push_back(obs);
            return !value.empty();
        });
        return E_OK;
    }
    return code == RDB_OBS_DUPLICATE_SUB ? E_OK : code;
}

int32_t RdbObsManager::Unregister(const std::string &uri, std::shared_ptr<RdbStoreObserver> obs)
{
    auto handle = GetApiInfo();
    if (handle.unregisterFunc == nullptr) {
        LOG_ERROR("dlsym(Unregister) fail!, uri:%{public}s", SqliteUtils::Anonymous(uri).c_str());
        return E_ERROR;
    }
    auto code = handle.unregisterFunc(uri, obs);
    if (code != E_OK) {
        return code;
    }
    obs_.Compute(uri, [obs](const auto &key, auto &value) {
        if (obs == nullptr) {
            value.clear();
        }
        for (auto it = value.begin(); it != value.end();) {
            if (*it == obs) {
                value.erase(it);
                break;
            }
            ++it;
        }
        return !value.empty();
    });
    return code;
}

int32_t RdbObsManager::Notify(const std::string &uri)
{
    auto handle = GetApiInfo();
    if (handle.notifyFunc == nullptr) {
        LOG_ERROR("dlsym(NotifyChange) fail! uri:%{public}s", SqliteUtils::Anonymous(uri).c_str());
        return E_ERROR;
    }
    return handle.notifyFunc(uri);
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

#ifndef OHOS_DISTRIBUTED_DATA_RELATIONAL_STORE_FRAMEWORKS_NATIVE_RDB_INCLUDE_CONNECTION_H
#define OHOS_DISTRIBUTED_DATA_RELATIONAL_STORE_FRAMEWORKS_NATIVE_RDB_INCLUDE_CONNECTION_H
#include <cstdint>
#include <functional>
#include <memory>
#include <set>
#include <string>
#include <utility>

#include "knowledge_types.h"
#include "rdb_common.h"
#include "rdb_errno.h"
#include "rdb_store_config.h"
#include "rdb_types.h"
#include "statement.h"

namespace DistributedDB {
class StoreObserver;
}

namespace OHOS::NativeRdb {
class RdbStoreConfig;
class Statement;
struct PrimaryAndReplicaInfo;
class Connection {
public:
    using Info = DistributedRdb::RdbDebugInfo;
    using SConn = std::shared_ptr<Connection>;
    using Stmt = std::shared_ptr<Statement>;
    using Notifier = std::function<void(const DistributedRdb::RdbChangedData &rdbChangedData)>;
    using Creator = std::pair<int32_t, SConn> (*)(const RdbStoreConfig &config, bool isWriter);
    using Repairer = int32_t (*)(const RdbStoreConfig &config);
    using Deleter = int32_t (*)(const RdbStoreConfig &config);
    using Renamer = int32_t (*)(const RdbStoreConfig &config, const std::string &tmpPath,
        const std::string &backupPath);
    using Collector = std::map<std::string, Info> (*)(const RdbStoreConfig &config);
    using GetDbFileser = std::vector<std::string> (*)(const RdbStoreConfig &config);
    using ReplicaChecker = int32_t (*)(const RdbStoreConfig &config);
    using RekeyExcuter = int32_t (*)(const RdbStoreConfig &config, const RdbStoreConfig::CryptoParam &cryptoParam);
    using ReplayCallBack = std::function<void(void)>;
    using PRIKey = DistributedRdb::RdbStoreObserver::PrimaryKey;
    static std::pair<int32_t, SConn> Create(const RdbStoreConfig &config, bool isWriter);
    static int32_t Repair(const RdbStoreConfig &config);
    static int32_t Delete(const RdbStoreConfig &config);
    static int32_t Rename(const RdbStoreConfig &config, const std::string &tmpPath,
        const std::string &backupPath);
    static std::map<std::string, Info> Collect(const RdbStoreConfig &config);
    static std::vector<std::string> GetDbFiles(const RdbStoreConfig &config);
    static int32_t CheckReplicaIntegrity(const RdbStoreConfig &config);
    static int32_t RekeyEx(const RdbStoreConfig &config, const RdbStoreConfig::CryptoParam &cryptoParam);
    static int32_t RegisterCreator(int32_t dbType, Creator creator);
    static int32_t RegisterRepairer(int32_t dbType, Repairer repairer);
    static int32_t RegisterDeleter(int32_t dbType, Deleter deleter);
    static int32_t RegisterRenamer(int32_t dbType, Renamer renamer);
    static int32_t RegisterCollector(int32_t dbType, Collector collector);
    static int32_t RegisterGetDbFileser(int32_t dbType, GetDbFileser getDbFileser);
    static int32_t RegisterReplicaChecker(int32_t dbType, ReplicaChecker replicaChecker);
    static int32_t RegisterRekeyExcuter(int32_t dbType, RekeyExcuter rekeyExcuter);

    int32_t SetId(int32_t id);
    int32_t GetId() const;
    void SetIsRecyclable(bool recyclable);
    bool IsRecyclable() const;
    virtual ~Connection() = default;
    virtual int32_t VerifyAndRegisterHook(const RdbStoreConfig &config) = 0;
    virtual std::pair<int32_t, Stmt> CreateStatement(
        const std::string &sql, SConn conn, const std::string &returningSql = "") = 0;
    virtual std::pair<int32_t, Stmt> CreateReplicaStatement(
        const std::string &sql, SConn conn, const std::string &returningSql = "") = 0;
    virtual void Interrupt() = 0;
    virtual int CheckReplicaForRestore(const bool isForceRestore = false) = 0;
    virtual int32_t Rekey(const RdbStoreConfig::CryptoParam &cryptoParam) = 0;
    virtual int32_t GetDBType() const = 0;
    virtual bool IsWriter() const = 0;
    virtual bool IsSlave_available() const { return false; }
    virtual int32_t ResetKey(const RdbStoreConfig &config) = 0;
    virtual int32_t TryCheckPoint(bool timeout) = 0;
    virtual int32_t LimitWalSize() = 0;
    virtual int32_t ConfigLocale(const std::string &localeStr) = 0;
    virtual int32_t SetTokenizer(Tokenizer tokenizer) = 0;
    virtual int32_t CleanDirtyData(const std::string &table, uint64_t cursor) = 0;
    virtual int32_t SubscribeTableChanges(const Notifier &notifier) = 0;
    virtual int32_t GetMaxVariable() const = 0;
    virtual int32_t GetJournalMode() = 0;
    virtual int32_t ClearCache(bool isForceClear = false) = 0;
    virtual int32_t Subscribe(const std::shared_ptr<DistributedDB::StoreObserver> &observer) = 0;
    virtual int32_t Unsubscribe(const std::shared_ptr<DistributedDB::StoreObserver> &observer) = 0;
    virtual int32_t Backup(const std::string &databasePath, const std::vector<uint8_t> &destEncryptKey, bool isAsync,
        std::shared_ptr<SlaveStatus> slaveStatus, bool verifyDb = true) = 0;
    virtual int32_t Restore(
        const std::string &databasePath, const std::vector<uint8_t> &destEncryptKey,
        std::shared_ptr<SlaveStatus> slaveStatus, const bool isForceRestore = false) = 0;
    virtual ExchangeStrategy GenerateExchangeStrategy(std::shared_ptr<SlaveStatus> status, bool isRelpay = true) = 0;
    virtual int SetKnowledgeSchema(const DistributedRdb::RdbKnowledgeSchema &schema) = 0;
    virtual int CleanDirtyLog(const std::string &table, uint64_t cursor) = 0;
    virtual int ArchiveSyncedData(const std::string &table, uint64_t cursor) = 0;
    virtual int DeleteSyncedData(const std::string &table, const std::vector<std::vector<PRIKey>> &keys) = 0;
    virtual int RegisterAlgo(const std::string &clstAlgoName, ClusterAlgoFunc func) = 0;
    virtual int32_t RegisterReplayCallback(const RdbStoreConfig &config, const ReplayCallBack &replayCallback) = 0;
    virtual void ReplayBinlog(const RdbStoreConfig &config, bool chkBinlogCount) = 0;
    virtual int SetMatrixFileInfo(const DistributedRdb::MatrixFileInfo &fileInfo) = 0;
    virtual int UpdateTrackerMatrix(const DistributedRdb::RdbChangedData &rdbChangedData, bool isFull) = 0;
    virtual int32_t SetScreenLockState([[gnu::unused]] ScreenLockState state)
    {
        return E_NOT_SUPPORT;
    }
    virtual int32_t SetDeviceHealthyState([[gnu::unused]] DeviceHealthyState state)
    {
        return E_NOT_SUPPORT;
    }
    virtual int32_t AddPolicy([[gnu::unused]] const std::string &policy)
    {
        return E_NOT_SUPPORT;
    }
    virtual int32_t RemovePolicy([[gnu::unused]] const std::string &policyName)
    {
        return E_NOT_SUPPORT;
    }

    // Diagnostic: returns raw primary/replica file metadata without time summarization.
    // Default returns E_NOT_SUPPORT (defined in connection.cpp); SqliteConnection overrides.
    virtual std::pair<int, PrimaryAndReplicaInfo> GetPrimaryAndReplicaInfo(const std::vector<std::string> &tableNames);

    virtual std::string GetLastErrorMsg() const { return ""; }

private:
    int32_t id_ = 0;
    bool isRecyclable_ = true;
};
} // namespace OHOS::NativeRdb
#endif // OHOS_DISTRIBUTED_DATA_RELATIONAL_STORE_FRAMEWORKS_NATIVE_RDB_INCLUDE_CONNECTION_H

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
#define LOG_TAG "SharedBlockSerializerInfo"
#include "shared_block_serializer_info.h"

#include "logger.h"
#include "sqlite_utils.h"
#include "string_utils.h"
#include "value_object.h"

namespace OHOS {
namespace NativeRdb {
using namespace OHOS::Rdb;

SharedBlockSerializerInfo::SharedBlockSerializerInfo(
    AppDataFwk::AbsSharedBlock *sharedBlock, sqlite3_stmt *stat, int numColumns, int startPos)
    : sharedBlock_(sharedBlock), statement_(stat), anumColumns(numColumns), atotalRows(0), astartPos(startPos),
      raddedRows(0)
{
}

SharedBlockSerializerInfo::~SharedBlockSerializerInfo() {}

int SharedBlockSerializerInfo::AddRow(int addedRows)
{
    // Allocate a new field directory for the row.
    int status = sharedBlock_->AllocRow();
    if (status == AppDataFwk::SharedBlock::SHARED_BLOCK_OK) {
        raddedRows = addedRows + 1;
        return SQLITE_OK;
    }
    if (status == AppDataFwk::SharedBlock::SHARED_BLOCK_NO_MEMORY) {
        isFull = true;
    }
    return SQLITE_FULL;
}

int SharedBlockSerializerInfo::Reset(int startPos)
{
    int status = sharedBlock_->Clear();
    if (status != AppDataFwk::SharedBlock::SHARED_BLOCK_OK) {
        LOG_ERROR("SharedBlockSerializerInfo::Reset() Failed in Clear(), error=%{public}d.", status);
        return SQLITE_ERROR;
    }
    status = sharedBlock_->SetColumnNum(anumColumns);
    if (status != AppDataFwk::SharedBlock::SHARED_BLOCK_OK) {
        LOG_ERROR("SharedBlockSerializerInfo::Reset() Failed in SetColumnNum(), error=%{public}d.", status);
        return SQLITE_ERROR;
    }
    astartPos = startPos;
    raddedRows = 0;
    isFull = false;
    return SQLITE_OK;
}

int SharedBlockSerializerInfo::Finish(int addedRows, int totalRows)
{
    raddedRows = addedRows;
    atotalRows = totalRows;
    return SQLITE_OK;
}

int SharedBlockSerializerInfo::PutLong(int row, int column, sqlite3_int64 value)
{
    int status = sharedBlock_->PutLong(row, column, value);
    if (status == AppDataFwk::SharedBlock::SHARED_BLOCK_OK) {
        return SQLITE_OK;
    }
    if (status == AppDataFwk::SharedBlock::SHARED_BLOCK_NO_MEMORY) {
        isFull = true;
    }
    sharedBlock_->FreeLastRow();
    return SQLITE_FULL;
}

int SharedBlockSerializerInfo::PutDouble(int row, int column, double value)
{
    int status = sharedBlock_->PutDouble(row, column, value);
    if (status == AppDataFwk::SharedBlock::SHARED_BLOCK_OK) {
        return SQLITE_OK;
    }
    if (status == AppDataFwk::SharedBlock::SHARED_BLOCK_NO_MEMORY) {
        isFull = true;
    }
    sharedBlock_->FreeLastRow();
    return SQLITE_FULL;
}

int SharedBlockSerializerInfo::PutBlob(int row, int column, const void *blob, int len)
{
    auto action = &AppDataFwk::AbsSharedBlock::PutBlob;
    auto *declType = sqlite3_column_decltype(statement_, column);
    if (declType != nullptr) {
        auto type = StringUtils::TruncateAfterFirstParen(SqliteUtils::StrToUpper(declType));
        action = (type == ValueObject::DeclType<ValueObject::Asset>())         ? &AppDataFwk::AbsSharedBlock::PutAsset
                : (type == ValueObject::DeclType<ValueObject::Assets>())      ? &AppDataFwk::AbsSharedBlock::PutAssets
                : (type == ValueObject::DeclType<ValueObject::FloatVector>()) ? &AppDataFwk::AbsSharedBlock::PutFloats
                : (type == ValueObject::DeclType<ValueObject::BigInt>())      ? &AppDataFwk::AbsSharedBlock::PutBigInt
                                                                               : &AppDataFwk::AbsSharedBlock::PutBlob;
    }

    int status = (sharedBlock_->*action)(row, column, blob, len);
    if (status == AppDataFwk::SharedBlock::SHARED_BLOCK_OK) {
        return SQLITE_OK;
    }
    if (status == AppDataFwk::SharedBlock::SHARED_BLOCK_NO_MEMORY) {
        isFull = true;
    }
    sharedBlock_->FreeLastRow();
    return SQLITE_FULL;
}

int SharedBlockSerializerInfo::PutNull(int row, int column)
{
    int status = sharedBlock_->PutNull(row, column);
    if (status == AppDataFwk::SharedBlock::SHARED_BLOCK_OK) {
        return SQLITE_OK;
    }
    if (status == AppDataFwk::SharedBlock::SHARED_BLOCK_NO_MEMORY) {
        isFull = true;
    }
    sharedBlock_->FreeLastRow();
    LOG_ERROR("Failed allocating space for a null in column %{public}d, error=%{public}d", column, status);
    return SQLITE_FULL;
}

int SharedBlockSerializerInfo::PutOther(int row, int column)
{
    sharedBlock_->FreeLastRow();
    return SQLITE_ERROR;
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

#ifndef RDB_AUDIT_LOGGER_H
#define RDB_AUDIT_LOGGER_H

#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <utility>

namespace OHOS {
namespace NativeRdb {

// Audit logger interface. The base class is a no-op implementation: every On*
// method is an empty inline body, so callers that hold a base instance pay no
// I/O cost. RdbAuditLoggerImpl (below) overrides the methods to actually
// collect context and persist to events.log / audit.json via the singleton
// managers. RdbStoreImpl holds a pointer obtained from
// RdbAuditLogger::Create(config) and invokes On* directly — no
// IsAuditEnabled gating at the call site. When audit is disabled Create
// returns a base instance (all calls are no-ops); when enabled it returns an
// Impl instance whose constructor has already probed the audit root and
// initialized the singleton managers.
//
// Writes are best-effort and asynchronous: they never block the caller's
// database operations.
class RdbAuditLogger {
public:
    RdbAuditLogger() = default;
    virtual ~RdbAuditLogger() = default;
    RdbAuditLogger(const RdbAuditLogger &) = delete;
    RdbAuditLogger &operator=(const RdbAuditLogger &) = delete;

    // Factory: returns an RdbAuditLoggerImpl when auditEnabled is true,
    // otherwise a no-op base instance.
    static std::unique_ptr<RdbAuditLogger> Create(bool auditEnabled);

    virtual void OnOpenOk(const std::string &dbPath, bool created) {}
    virtual void OnOpenFail(const std::string &dbPath, int rc, int osErrno) {}
    virtual void OnIoError(const std::string &op, const std::string &file, int rc, int osErrno) {}
    virtual void OnSqlAudit(const std::string &dbPath, const std::string &op, const std::string &sql, int64_t rows) {}
    virtual void OnPragma(const std::string &dbPath, const std::string &sql, int rc, const std::string &result) {}
    virtual void OnCorrupt(const std::string &dbPath, int rc, int osErrno, const std::string &detail) {}
    virtual void OnDbDelete(const std::string &dbPath, const std::string &op) {}
    // op is one of "BEGIN" / "COMMIT" / "ROLLBACK"; rc is the statement result code.
    // outer=true marks the outermost transaction boundary (stack transitions to/from
    // empty). SQL events between BEGIN and the outermost COMMIT/ROLLBACK are buffered:
    // flushed to events.log only on successful outermost COMMIT, discarded on ROLLBACK.
    virtual void OnTransaction(const std::string &dbPath, const std::string &op, int rc, bool outer) {}
    // Emits a TRX line without managing inTransaction_/txnBuffer_ state.
    // Used by TransactionImpl (connection-based transactions) to avoid
    // interfering with BeginTransaction's stack-based buffering.
    virtual void OnTransactionEvent(const std::string &dbPath, const std::string &op, int rc) {}
};

// Real audit implementation. The constructor probes the shared audit root
// and initializes the singleton managers (so On* needs no lazy init).
// Delegates all persistence to the RdbAuditLoggerManager / RdbDbLoggerManager
// singletons. Created only when config.IsAuditEnabled() is true (via
// RdbAuditLogger::Create).
class RdbAuditLoggerImpl : public RdbAuditLogger {
public:
    RdbAuditLoggerImpl();
    ~RdbAuditLoggerImpl() override; // AUD-8: flush pending throttle data
    RdbAuditLoggerImpl(const RdbAuditLoggerImpl &) = delete;
    RdbAuditLoggerImpl &operator=(const RdbAuditLoggerImpl &) = delete;

    void OnOpenOk(const std::string &dbPath, bool created) override;
    void OnOpenFail(const std::string &dbPath, int rc, int osErrno) override;
    void OnIoError(const std::string &op, const std::string &file, int rc, int osErrno) override;
    void OnSqlAudit(const std::string &dbPath, const std::string &op, const std::string &sql, int64_t rows) override;
    void OnPragma(const std::string &dbPath, const std::string &sql, int rc, const std::string &result) override;
    void OnCorrupt(const std::string &dbPath, int rc, int osErrno, const std::string &detail) override;
    void OnDbDelete(const std::string &dbPath, const std::string &op) override;
    void OnTransaction(const std::string &dbPath, const std::string &op, int rc, bool outer) override;
    void OnTransactionEvent(const std::string &dbPath, const std::string &op, int rc) override;

private:
    // Outcome of a throttle window lookup for INSERT/UPDATE (high-frequency
    // ops that accumulate rows within a 60s window before flushing).
    struct ThrottleDecision {
        bool suppressed = false;       // event accumulated (not flushed now)
        bool throttleStarted = false;  // first suppression in window - emit THROTTLE log
        int64_t flushRows = 0;         // accumulated rows to flush now
        int64_t accumulated = 0;       // total accumulated rows (for throttle log)
    };
    ThrottleDecision AccumulateOrFlush(
        const std::string &dbPath, const std::string &op, const std::string &tbl, int64_t rows);
    bool IsActive() const { return enabled_; }

    void EmitSqlAudit(const std::string &dbPath, const std::string &op, const std::string &tbl, int64_t rows);
    void EmitThrottleLog(const std::string &dbPath, const std::string &op, const std::string &tbl,
        int64_t accumulated);
    void EmitCombinedTransaction(const std::string &dbPath, const std::string &finalOp, int rc);

    static std::string BuildOpenOkLine(const std::string &dbPath);
    static std::string BuildOpenFailLine(const std::string &dbPath, int rc, int osErrno);
    static std::string BuildSqlAuditLine(
        const std::string &dbPath, const std::string &op, const std::string &tbl, int64_t rows);
    std::string BuildCombinedTransactionLine(const std::string &dbPath, const std::string &finalOp, int rc);
    static std::string BuildThrottleLine(
        const std::string &dbPath, const std::string &op, const std::string &tbl, int64_t accumulated);

    bool enabled_ = false;
    std::string dbPath_; // remembered for destructor throttle flush (AUD-8)
    struct ThrottleEntry {
        int64_t timestamp = 0;
        int64_t accumulatedRows = 0;
        bool throttleLogged = false; // THROTTLE line already emitted for this window
        std::string op;  // for destructor flush (AUD-8)
        std::string tbl; // for destructor flush (AUD-8)
    };
    std::unordered_map<std::string, ThrottleEntry> throttleMap_;
    std::mutex mutex_;

    // Transaction buffering: SQL events inside a transaction are buffered (aggregated
    // by op+tbl) and emitted as a single combined TRX line on COMMIT or ROLLBACK.
    // Format: TRX: db=xxx BEGIN>OP(tbl=***,rows=N)>...>COMMIT rc=0
    // ROLLBACK also emits a combined line showing the discarded ops.
    std::mutex txnMutex_;
    bool inTransaction_ = false;
    bool commitSucceeded_ = false; // set when OnTransaction/OnTransactionEvent records a successful COMMIT
    std::map<std::pair<std::string, std::string>, int64_t> txnBuffer_;
};

} // namespace NativeRdb
} // namespace OHOS

#endif // RDB_AUDIT_LOGGER_H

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

#define LOG_TAG "RdbSqlStatistic"

#include "rdb_sql_statistic.h"

#include <thread>

#include "concurrent_map.h"
#include "logger.h"
#include "rdb_errno.h"
#include "rdb_platform.h"
#include "task_executor.h"
namespace OHOS::DistributedRdb {
using namespace OHOS::Rdb;
using namespace OHOS::NativeRdb;
ConcurrentMap<SqlObserver *, std::shared_ptr<SqlObserver>> SqlStatistic::observers_;
ConcurrentMap<uint64_t, std::shared_ptr<SqlObserver::SqlExecutionInfo>> SqlStatistic::execInfos_;
bool SqlStatistic::enabled_ = false;
std::atomic_uint32_t SqlStatistic::seqId_ = 0;
int SqlStatistic::Subscribe(std::shared_ptr<SqlObserver> observer)
{
    observers_.ComputeIfAbsent(observer.get(), [observer](auto &) {
        enabled_ = true;
        return observer;
    });
    return E_OK;
}

int SqlStatistic::Unsubscribe(std::shared_ptr<SqlObserver> observer)
{
    observers_.Erase(observer.get());
    observers_.DoActionIfEmpty([]() {
        enabled_ = false;
        execInfos_.Clear();
    });
    return E_OK;
}

SqlStatistic::SqlStatistic(const std::string &sql, int32_t step, uint32_t seqId)
{
    if (!enabled_) {
        return;
    }
    step_ = step;
    key_ = seqId == 0 ? GetThreadId() : uint64_t(seqId);
    time_ = std::chrono::steady_clock::now();
    auto it = execInfos_.Find(key_);
    if (it.first) {
        execInfo_ = it.second;
    }

    if (execInfo_ == nullptr && seqId != 0) {
        it = execInfos_.Find(GetThreadId());
        execInfo_ = it.second;
    }

    if (execInfo_ == nullptr) {
        execInfo_ = std::shared_ptr<SqlExecInfo>(new (std::nothrow) SqlExecInfo(), Release);
        execInfos_.Insert(key_, execInfo_);
    }

    if (step_ == STEP_PREPARE && !sql.empty()) {
        execInfo_->sql_.emplace_back(sql);
    }
}

SqlStatistic::~SqlStatistic()
{
    if (!enabled_) {
        return;
    }
    if (execInfo_ == nullptr) {
        return;
    }
    auto interval = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - time_);
    switch (step_) {
        case STEP_WAIT:
            execInfo_->waitTime_ += interval.count();
            break;
        case STEP_PREPARE:
            execInfo_->prepareTime_ += interval.count();
            break;
        case STEP_EXECUTE:
            execInfo_->executeTime_ += interval.count();
            break;
        case STEP_TOTAL:
        case STEP_TOTAL_RES:
            execInfo_->totalTime_ += interval.count();
            execInfos_.Erase(key_);
            break;
        default:
            execInfo_->totalTime_ += interval.count();
            break;
    }
}

void SqlStatistic::Release(SqlExecInfo *execInfo)
{
    if (execInfo == nullptr) {
        return;
    }
    if (execInfo->sql_.empty()) {
        delete execInfo;
        return;
    }
    auto executor = TaskExecutor::GetInstance().GetExecutor();
    if (executor == nullptr) {
        delete execInfo;
        return;
    }
    executor->Execute([info = std::move(*execInfo)]() {
        observers_.ForEachCopies([&info](auto key, std::shared_ptr<SqlObserver> &observer) {
            if (observer == nullptr) {
                return false;
            }
            observer->OnStatistic(info);
            return false;
        });
    });
    delete execInfo;
}
}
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

#ifndef NATIVE_RDB_SQLITE_STATEMENT_H
#define NATIVE_RDB_SQLITE_STATEMENT_H

#include <memory>
#include <vector>

#include "rdb_store_config.h"
#include "share_block.h"
#include "sqlite3sym.h"
#include "sqlite_utils.h"
#include "statement.h"
#include "value_object.h"

namespace OHOS {
namespace NativeRdb {
class Connection;
class SqliteStatement : public Statement {
public:
    static constexpr int COLUMN_TYPE_ASSET = 1000;
    static constexpr int COLUMN_TYPE_ASSETS = 1001;
    static constexpr int COLUMN_TYPE_FLOATS = 1002;
    static constexpr int COLUMN_TYPE_BIGINT = 1003;
    SqliteStatement(const RdbStoreConfig *config = nullptr);
    ~SqliteStatement();
    int Prepare(const std::string &sql) override;
    int Bind(const std::vector<ValueObject> &args) override;
    std::pair<int32_t, int32_t> Count() override;
    int Step() override;
    int Reset() override;
    int Finalize() override;
    int Execute(const std::vector<ValueObject> &args) override;
    int32_t Execute(const std::vector<std::reference_wrapper<ValueObject>> &args) override;
    std::pair<int, ValueObject> ExecuteForValue(const std::vector<ValueObject> &args) override;
    std::pair<int, std::vector<ValuesBucket>> ExecuteForRows(
        const std::vector<ValueObject> &args, int32_t maxCount) override;
    std::pair<int, std::vector<ValuesBucket>> ExecuteForRows(
        const std::vector<std::reference_wrapper<ValueObject>> &args, int32_t maxCount) override;
    int Changes() const override;
    int64_t LastInsertRowId() const override;
    int32_t GetColumnCount() const override;
    std::pair<int32_t, std::string> GetColumnName(int index) const override;
    std::pair<int32_t, int32_t> GetColumnType(int index) const override;
    std::pair<int32_t, size_t> GetSize(int index) const override;
    std::pair<int32_t, ValueObject> GetColumn(int index) const override;
    std::pair<int32_t, std::vector<ValuesBucket>> GetRows(int32_t maxCount) override;
    bool ReadOnly() const override;
    bool SupportBlockInfo() const override;
    int32_t FillBlockInfo(SharedBlockInfo *info, int retryTime = RETRY_TIME) const override;
    int ModifyLockStatus(
        const std::string &table, const std::vector<std::vector<uint8_t>> &hashKeys, bool isLock) override;
    std::string GetLastErrorMsg() const override;
    // Set a semantic error message that GetLastErrorMsg reports with priority
    // over sqlite3_errmsg; callers copy it into the store's last error message.
    void SetErrorMsg(const std::string &msg) const
    {
        lastErrMsg_ = msg;
    }

private:
    friend class SqliteConnection;
    using Asset = ValueObject::Asset;
    using Assets = ValueObject::Assets;
    using BigInt = ValueObject::BigInt;
    using Floats = ValueObject::FloatVector;
    using Action = int32_t (*)(sqlite3_stmt *stat, int index, const ValueObject::Type &object);
    static int32_t BindNil(sqlite3_stmt *stat, int index, const ValueObject::Type &object);
    static int32_t BindInteger(sqlite3_stmt *stat, int index, const ValueObject::Type &object);
    static int32_t BindDouble(sqlite3_stmt *stat, int index, const ValueObject::Type &object);
    static int32_t BindText(sqlite3_stmt *stat, int index, const ValueObject::Type &object);
    static int32_t BindBool(sqlite3_stmt *stat, int index, const ValueObject::Type &object);
    static int32_t BindBlob(sqlite3_stmt *stat, int index, const ValueObject::Type &object);
    static int32_t BindAsset(sqlite3_stmt *stat, int index, const ValueObject::Type &object);
    static int32_t BindAssets(sqlite3_stmt *stat, int index, const ValueObject::Type &object);
    static int32_t BindFloats(sqlite3_stmt *stat, int index, const ValueObject::Type &object);
    static int32_t BindBigInt(sqlite3_stmt *stat, int index, const ValueObject::Type &object);
    static const int SQLITE_SET_SHAREDBLOCK = 2004;
    static const int SQLITE_USE_SHAREDBLOCK = 2005;
    static constexpr Action ACTIONS[ValueObject::TYPE_MAX] = { BindNil, BindInteger, BindDouble, BindText, BindBool,
        BindBlob, BindAsset, BindAssets, BindFloats, BindBigInt };

    int CheckEnvironment(int paramCount) const;
    int CheckValueObjectValid(const ValueObject &obj, int paramPos, size_t totalParams) const;
    int Prepare(sqlite3 *dbHandle, const std::string &sql);
    int BindArgs(const std::vector<ValueObject> &bindArgs);
    int BindArgs(const std::vector<std::reference_wrapper<ValueObject>> &bindArgs);
    int IsValid(int index) const;
    int InnerStep();
    int InnerFinalize();
    ValueObject GetValueFromBlob(int32_t index, int32_t type) const;
    void ReadFile2Buffer();
    void PrintInfoForDbError(int errCode, const std::string &sql);
    void TableReport(const std::string &errMsg, const std::string &bundleName, ErrMsgState state);
    void ColumnReport(const std::string &errMsg, const std::string &bundleName, ErrMsgState state);
    void HandleErrMsg(const std::string &errMsg, const std::string &dbPath, const std::string &bundleName);
    void TryNotifyErrorLog(const int &errCode, sqlite3 *dbHandle, const std::string &sql);

    static constexpr uint32_t BUFFER_LEN = 16;

    static constexpr int MAX_RETRY_TIMES = 50;
    // Interval of retrying query in millisecond
    static constexpr int RETRY_INTERVAL = 1000;

    bool readOnly_;
    bool bound_ = false;
    int columnCount_ = -1;
    int numParameters_;
    uint32_t seqId_ = 0;
    sqlite3_stmt *stmt_;
    std::shared_ptr<Connection> conn_;
    std::string sql_;
    mutable std::string lastErrMsg_;
    mutable std::vector<int32_t> types_;
    std::shared_ptr<Statement> slave_;
    const RdbStoreConfig *config_ = nullptr;
};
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
#define LOG_TAG "CloudNotifierStub"

#include "cloud_notifier_stub.h"

#include <ipc_skeleton.h>

#include "cloud_service.h"
#include "cloud_types_util.h"
#include "itypes_util.h"
#include "logger.h"

namespace OHOS::CloudData {
using namespace Rdb;
CloudNotifierStub::CloudNotifierStub(const SyncCompleteHandler &completeNotifier)
    : IRemoteStub<CloudNotifierStubBroker>(), completeNotifier_(completeNotifier)
{
}

CloudNotifierStub::CloudNotifierStub(const SyncCompleteHandler &syncComplete,
    const SyncInfoNotifyHandler &subscribeNotify, const CloudSyncTriggerHandler &triggerHandler)
    : IRemoteStub<CloudNotifierStubBroker>(), completeNotifier_(syncComplete), syncInfoNotifier_(subscribeNotify),
    triggerHandler_(triggerHandler)
{
}
CloudNotifierStub::~CloudNotifierStub() noexcept
{
}

bool CloudNotifierStub::CheckInterfaceToken(MessageParcel &data)
{
    auto localDescriptor = GetDescriptor();
    auto remoteDescriptor = data.ReadInterfaceToken();
    if (remoteDescriptor != localDescriptor) {
        LOG_ERROR("interface token is not equal.");
        return false;
    }
    return true;
}

int CloudNotifierStub::OnRemoteRequest(uint32_t code, MessageParcel &data, MessageParcel &reply, MessageOption &option)
{
    LOG_DEBUG("code:%{public}u, callingPid:%{public}d", code, IPCSkeleton::GetCallingPid());
    if (!CheckInterfaceToken(data)) {
        return CloudService::ERROR;
    }

    if (code < static_cast<uint32_t>(NotifierCode::CLOUD_NOTIFIER_CMD_MAX)) {
        return (this->*HANDLES[code])(data, reply);
    }

    return IPCObjectStub::OnRemoteRequest(code, data, reply, option);
}

int32_t CloudNotifierStub::OnCompleteInner(MessageParcel &data, MessageParcel &reply)
{
    uint32_t seqNum = 0;
    Details result;
    if (!ITypesUtil::Unmarshal(data, seqNum, result)) {
        LOG_ERROR("read sync result failed.");
        return CloudService::ERROR;
    }
    return OnComplete(seqNum, std::move(result));
}

int32_t CloudNotifierStub::OnComplete(uint32_t seqNum, Details &&result)
{
    if (completeNotifier_) {
        completeNotifier_(seqNum, std::move(result));
    }
    return CloudService::SUCCESS;
}

int32_t CloudNotifierStub::OnSyncInfoNotify(const BatchQueryLastResults &data)
{
    if (syncInfoNotifier_) {
        syncInfoNotifier_(data);
    }
    return CloudService::SUCCESS;
}

int32_t CloudNotifierStub::OnCloudSyncTrigger(const int32_t triggerMode)
{
    if (triggerHandler_) {
        triggerHandler_(triggerMode);
    }
    return CloudService::SUCCESS;
}

int32_t CloudNotifierStub::OnCloudSyncTriggerInner(MessageParcel &data, MessageParcel &reply)
{
    int32_t triggerMode = 0;
    if (!ITypesUtil::Unmarshal(data, triggerMode)) {
        LOG_ERROR("read cloud sync trigger params failed.");
        return CloudService::ERROR;
    }
    return OnCloudSyncTrigger(triggerMode);
}

int32_t CloudNotifierStub::OnSyncInfoNotifyInner(MessageParcel& data, MessageParcel& reply)
{
    BatchQueryLastResults notifyData;
    if (!ITypesUtil::Unmarshal(data, notifyData)) {
        LOG_ERROR("read subscribe notify data failed.");
        return CloudService::IPC_PARCEL_ERROR;
    }
    return OnSyncInfoNotify(notifyData);
}
} // namespace OHOS::CloudData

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

#define LOG_TAG "RdbFileSystem"
#include "rdb_file_system.h"

#include <filesystem>
#include <string>
#include <unistd.h>
#include <utility>
#include <vector>

#include "logger.h"
#include "sqlite_utils.h"

namespace OHOS {
namespace NativeRdb {
using namespace OHOS::Rdb;
std::vector<std::string> RdbFileSystem::GetEntries(const std::string &path)
{
    namespace fs = std::filesystem;
    std::vector<std::string> paths;
    std::vector<fs::directory_iterator> directories;
    const fs::directory_iterator end;

    auto openDirectory = [&directories](const fs::path &directory) {
        std::error_code ec;
        fs::directory_iterator entries(directory, ec);
        if (ec) {
            const bool readable = access(directory.c_str(), R_OK) == 0;
            const bool searchable = access(directory.c_str(), X_OK) == 0;
            LOG_WARN("GetEntries open directory failed, path=%{public}s, ec=%{public}d, "
                "realUidCanRead=%{public}d, realUidCanSearch=%{public}d",
                SqliteUtils::Anonymous(directory.string()).c_str(), ec.value(), readable, searchable);
            return;
        }
        directories.push_back(std::move(entries));
    };

    openDirectory(path);
    while (!directories.empty()) {
        auto &current = directories.back();
        if (current == end) {
            directories.pop_back();
            continue;
        }
        const fs::directory_entry entry = *current;
        paths.push_back(entry.path().string());

        std::error_code ec;
        current.increment(ec);
        if (ec) {
            LOG_WARN("GetEntries read directory failed, path=%{public}s, ec=%{public}d",
                SqliteUtils::Anonymous(entry.path().parent_path().string()).c_str(), ec.value());
            directories.pop_back();
        }
        const auto status = entry.symlink_status(ec);
        if (ec) {
            LOG_WARN("GetEntries stat entry failed, path=%{public}s, ec=%{public}d",
                SqliteUtils::Anonymous(entry.path().string()).c_str(), ec.value());
        } else if (fs::is_directory(status)) {
            openDirectory(entry.path());
        }
    }
    return paths;
}

std::pair<size_t, int32_t> RdbFileSystem::RemoveAll(const std::string &path, bool removeSelf)
{
    std::error_code ec;
    size_t count = 0;

    if (removeSelf) {
        count = std::filesystem::remove_all(path, ec);
        if (ec) {
            LOG_WARN("RemoveAll failed, dir: %{public}s, ec: %{public}d",
                     SqliteUtils::Anonymous(path).c_str(), ec.value());
        }
        return std::make_pair(count, ec.value());
    }
    for (const auto &subPath : RdbFileSystem::GetEntries(path)) {
        auto res = std::filesystem::remove_all(subPath, ec);
        if (ec) {
            LOG_WARN("RemoveAll remove entry failed, dir: %{public}s, ec: %{public}d",
                     SqliteUtils::Anonymous(subPath).c_str(), ec.value());
            ec.clear();
            continue;
        }
        count += res;
    }
    return std::make_pair(count, ec.value());
}

std::string RdbFileSystem::RealPath(const std::string &path)
{
    char *canonicalPath = realpath(path.c_str(), nullptr);
    if (canonicalPath == nullptr) {
        return "";
    }
    std::string realPath = canonicalPath;
    free(canonicalPath);
    canonicalPath = nullptr;
    return realPath;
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

#include "rdb_audit_utils.h"

#include <cstring>

namespace OHOS {
namespace NativeRdb {
namespace RdbAuditUtils {

namespace {

constexpr int KEYWORD_LEN_TABLE = 5;
constexpr int KEYWORD_LEN_IF = 2;
constexpr int KEYWORD_LEN_EXISTS = 6;
constexpr int KEYWORD_LEN_DROP = 4;
constexpr int KEYWORD_LEN_TRUNCATE = 8;

size_t SkipSpaces(const std::string &sql, size_t pos)
{
    while (pos < sql.size() && std::isspace(static_cast<unsigned char>(sql[pos]))) {
        ++pos;
    }
    return pos;
}

size_t SkipWord(const std::string &sql, size_t pos)
{
    while (pos < sql.size() && !std::isspace(static_cast<unsigned char>(sql[pos]))) {
        ++pos;
    }
    return pos;
}

bool MatchKeyword(const std::string &sql, size_t pos, const char *word)
{
    size_t len = std::strlen(word);
    if (pos + len > sql.size() || strncasecmp(sql.c_str() + pos, word, len) != 0) {
        return false;
    }
    return (pos + len == sql.size()) || std::isspace(static_cast<unsigned char>(sql[pos + len]));
}

bool MatchTableAfter(const std::string &sql, size_t pos, int keywordLen)
{
    size_t after = SkipSpaces(sql, pos + keywordLen);
    return after + KEYWORD_LEN_TABLE <= sql.size() &&
        strncasecmp(sql.c_str() + after, "TABLE", KEYWORD_LEN_TABLE) == 0;
}

size_t SkipIfExists(const std::string &sql, size_t pos)
{
    pos = SkipSpaces(sql, pos);
    if (pos + KEYWORD_LEN_IF > sql.size() || strncasecmp(sql.c_str() + pos, "IF", KEYWORD_LEN_IF) != 0) {
        return pos;
    }
    pos = SkipSpaces(sql, pos + KEYWORD_LEN_IF);
    if (pos + KEYWORD_LEN_EXISTS > sql.size() || strncasecmp(sql.c_str() + pos, "EXISTS", KEYWORD_LEN_EXISTS) != 0) {
        return pos;
    }
    return SkipSpaces(sql, pos + KEYWORD_LEN_EXISTS);
}

} // namespace

std::string ParseDropTruncateOp(const std::string &sql)
{
    size_t pos = SkipSpaces(sql, 0);
    if (MatchKeyword(sql, pos, "DROP")) {
        if (MatchTableAfter(sql, pos, KEYWORD_LEN_DROP)) {
            return "DROP";
        }
    } else if (MatchKeyword(sql, pos, "TRUNCATE")) {
        if (MatchTableAfter(sql, pos, KEYWORD_LEN_TRUNCATE)) {
            return "TRUNCATE";
        }
    }
    return "";
}

std::string ParseDropTruncateTable(const std::string &sql)
{
    size_t pos = SkipSpaces(sql, 0);
    pos = SkipSpaces(sql, SkipWord(sql, pos));
    pos = SkipSpaces(sql, SkipWord(sql, pos));
    pos = SkipIfExists(sql, pos);
    size_t start = pos;
    while (pos < sql.size() && !std::isspace(static_cast<unsigned char>(sql[pos])) && sql[pos] != ';' &&
           sql[pos] != '(') {
        ++pos;
    }
    if (start == pos) {
        return "";
    }
    return sql.substr(start, pos - start);
}

} // namespace RdbAuditUtils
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

#ifndef SHARED_BLOCK_SERIALIZER_INFO_H
#define SHARED_BLOCK_SERIALIZER_INFO_H

#include <sqlite3sym.h>

#include "abs_shared_block.h"
#include "shared_block.h"

namespace OHOS {
namespace NativeRdb {
#ifdef __cplusplus
extern "C" {
#endif
class SharedBlockSerializerInfo {
public:
    SharedBlockSerializerInfo(
        AppDataFwk::AbsSharedBlock *sharedBlock, sqlite3_stmt *stat, int numColumns, int startPos);
    ~SharedBlockSerializerInfo();
    int AddRow(int addedRows);
    int Reset(int startPos);
    int Finish(int addedRows, int totalRows);
    int PutLong(int row, int column, sqlite3_int64 value);
    int PutDouble(int row, int column, double value);
    int PutBlob(int row, int column, const void *blob, int len);
    int PutNull(int row, int column);
    int PutOther(int row, int column);
    int PutString(int row, int column, const char *text, int sizeIncludingNull)
    {
        int status = sharedBlock_->PutString(row, column, text, sizeIncludingNull);
        if (status == AppDataFwk::SharedBlock::SHARED_BLOCK_OK) {
            return SQLITE_OK;
        }
        if (status == AppDataFwk::SharedBlock::SHARED_BLOCK_NO_MEMORY) {
            isFull = true;
        }
        sharedBlock_->FreeLastRow();
        return SQLITE_FULL;
    }

    int GetTotalRows() const
    {
        return atotalRows;
    }

    int GetAddedRows() const
    {
        return raddedRows;
    }

    int GetStartPos() const
    {
        return astartPos;
    }

    bool IsFull() const