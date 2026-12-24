        }
    }

    auto [res, rdbSecretContent] = UnpackV0(content);
    std::tie(res, keyData) = DecryptV0(rdbSecretContent);
    if (!res) {
        LOG_ERROR("DecryptV0 %{public}s failed, size:%{public}zu.", SqliteUtils::Anonymous(keyPath).c_str(),
            rdbSecretContent.encrypt_.size());
    }
    return { res, keyData };
}

std::pair<bool, RdbSecretKeyData> RdbSecurityManager::LoadSecretKeyFromDiskV1(const std::string &keyPath)
{
    LOG_INFO("load secret key path:%{public}s.", SqliteUtils::Anonymous(keyPath).c_str());
    RdbSecretKeyData keyData;
    if (SqliteUtils::IsFileEmpty(keyPath)) {
        return { false, keyData };
    }
    std::vector<char> content;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!LoadBufferFromFile(keyPath, content)) {
            Reportor::ReportFault(RdbFaultEvent(RdbFaultType::FT_EX_FILE, E_WORK_KEY_DECRYPT_FAIL, GetBundleName(),
                "LoadBufferFromFile fail, errno=" + std::to_string(errno)));
            LOG_ERROR("LoadBufferFromFile failed:%{public}s.", SqliteUtils::Anonymous(keyPath).c_str());
            return { false, keyData };
        }
    }

    auto [res, rdbSecretContent] = UnpackV1(content);
    if (!res) {
        LOG_ERROR("UnpackV1 failed:%{public}s.", SqliteUtils::Anonymous(keyPath).c_str());
        return { false, keyData };
    }
    std::tie(res, keyData) = DecryptV1(rdbSecretContent);
    if (!res) {
        LOG_ERROR("DecryptV1 failed:%{public}s.", SqliteUtils::Anonymous(keyPath).c_str());
    }
    return { res, keyData };
}

void RdbSecurityManager::UpgradeKey(const std::string &keyPath, const std::string &dbPath, KeyFileType keyFileType)
{
    auto suffixes = (keyFileType == PUB_KEY_FILE) ? OLD_PUB_KEY_SUFFIXES : OLD_PUB_NEW_KEY_SUFFIXES;
    const std::string dbKeyDir = StringUtils::ExtractFilePath(dbPath) + "key/";
    const std::string dbName = SqliteUtils::RemoveSuffix(StringUtils::ExtractFileName(dbPath));
    std::vector<std::string> oldKeyPaths;
    for (int32_t i = 0; i < PUB_KEY_FILE_BUTT; i++) {
        std::string oldKeyPath = dbKeyDir + dbName + suffixes[i];
        oldKeyPaths.push_back(std::move(oldKeyPath));
    }
    if (SqliteUtils::IsFilesEmpty(oldKeyPaths)) {
        return;
    }
    for (int32_t type = PUB_KEY_FILE; type < PUB_KEY_FILE_BUTT; type++) {
        auto [ret, keyData] = (this->*LOAD_KEY_HANDLERS[type])(oldKeyPaths[type]);
        if (!ret || keyData.secretKey.empty()) {
            continue;
        }
        LOG_INFO("begin to upgrade key path:%{public}s", SqliteUtils::Anonymous(oldKeyPaths[type]).c_str());
        if (SaveSecretKeyToFile(keyPath, keyData.secretKey)) {
            SqliteUtils::DeleteFiles(oldKeyPaths);
            keyData.secretKey.assign(keyData.secretKey.size(), 0);
            LOG_INFO("UpgradeKey success oldversion:%{public}d, path:%{public}s", type,
                SqliteUtils::Anonymous(oldKeyPaths[type]).c_str());
            return;
        }
        LOG_WARN("upgrade key failed path:%{public}s", SqliteUtils::Anonymous(oldKeyPaths[type]).c_str());
        Reportor::ReportFault(RdbFaultEvent(RdbFaultType::FT_EX_FILE, E_DFX_UPGRADE_KEY_FAIL, GetBundleName(),
            "version:" + std::to_string(type) + "upgrade key failed" + std::to_string(errno)));
        keyData.secretKey.assign(keyData.secretKey.size(), 0);
    }
}

RdbPassword RdbSecurityManager::LoadSecretKeyFromFile(const std::string &keyPath)
{
    RdbPassword rdbPasswd;
    auto [res, keyData] = LoadSecretKeyFromDisk(keyPath);
    if (!keyData.secretKey.empty()) {
        rdbPasswd.SetValue(keyData.secretKey.data(), keyData.secretKey.size());
        keyData.secretKey.assign(keyData.secretKey.size(), 0);
        return rdbPasswd;
    }
    return {};
}

std::pair<bool, RdbSecretKeyData> RdbSecurityManager::LoadSecretKeyFromDisk(const std::string &keyPath)
{
    LOG_INFO("LoadSecretKeyFromDisk keyPath:%{public}s", SqliteUtils::Anonymous(keyPath).c_str());
    RdbSecretKeyData keyData;
    std::vector<char> content;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!LoadBufferFromFile(keyPath, content)) {
            Reportor::ReportFault(RdbFaultEvent(RdbFaultType::FT_EX_FILE, E_WORK_KEY_DECRYPT_FAIL, GetBundleName(),
                "LoadBufferFromFile fail, errno=" + std::to_string(errno)));
            LOG_ERROR("LoadBufferFromFile failed:%{public}s.", SqliteUtils::Anonymous(keyPath).c_str());
            return { false, keyData };
        }
    }
    auto [res, rdbSecretContent] = Unpack(content);
    if (!res) {
        LOG_ERROR("Unpack failed:%{public}s.", SqliteUtils::Anonymous(keyPath).c_str());
        return { false, keyData };
    }
    std::tie(res, keyData) = Decrypt(rdbSecretContent);
    if (!res) {
        LOG_ERROR("Decrypt failed:%{public}s.", SqliteUtils::Anonymous(keyPath).c_str());
    }
    return { res, keyData };
}

RdbPassword RdbSecurityManager::GetRdbPassword(const std::string &dbPath, KeyFileType keyFileType)
{
    KeyFiles keyFiles(dbPath);
    keyFiles.Lock();
    auto &keyFile = keyFiles.GetKeyFile(keyFileType);
    UpgradeKey(keyFile, dbPath, keyFileType);
    if (SqliteUtils::IsFileEmpty(keyFile)) {
        keyFiles.InitKeyPath();
        if (!SaveSecretKeyToFile(keyFile)) {
            keyFiles.Unlock();
            LOG_ERROR("Failed to save key type:%{public}d err:%{public}d.", keyFileType, errno);
            return {};
        }
    }
    auto rdbPassword = LoadSecretKeyFromFile(keyFile);
    keyFiles.Unlock();
    return rdbPassword;
}

void RdbSecurityManager::DelAllKeyFiles(const std::string &dbPath)
{
    LOG_INFO("Delete all key files begin.");
    const std::string dbKeyDir = StringUtils::ExtractFilePath(dbPath) + "key/";
    if (access(dbKeyDir.c_str(), F_OK) != 0) {
        return;
    }
    KeyFiles keyFiles(dbPath);
    keyFiles.Lock();
    {
        std::lock_guard<std::mutex> lock(mutex_);
        for (int32_t type = PUB_KEY_FILE; type < PUB_KEY_FILE_BUTT; type++) {
            SqliteUtils::DeleteFile(keyFiles.GetKeyFile(KeyFileType(type)));
        }
    }
    keyFiles.Unlock();
    keyFiles.DestroyLock();
}

void RdbSecurityManager::DelKeyFile(const std::string &dbPath, KeyFileType keyFileType)
{
    KeyFiles keyFiles(dbPath);
    keyFiles.Lock();
    {
        std::lock_guard<std::mutex> lock(mutex_);
        SqliteUtils::DeleteFile(keyFiles.GetKeyFile(keyFileType));
    }
    keyFiles.Unlock();
}

RdbSecurityManager &RdbSecurityManager::GetInstance()
{
    static RdbSecurityManager instance;
    return instance;
}

bool RdbSecurityManager::IsKeyFileExists(const std::string &dbPath, KeyFileType keyFileType)
{
    KeyFiles keyFiles(dbPath, false);
    auto suffixes = (keyFileType == PUB_KEY_FILE) ? OLD_PUB_KEY_SUFFIXES : OLD_PUB_NEW_KEY_SUFFIXES;
    const std::string dbKeyDir = StringUtils::ExtractFilePath(dbPath) + "key/";
    const std::string dbName = SqliteUtils::RemoveSuffix(StringUtils::ExtractFileName(dbPath));
    std::vector<std::string> keyPaths;
    for (int32_t i = 0; i < PUB_KEY_FILE_BUTT; i++) {
        std::string oldKeyPath = dbKeyDir + dbName + suffixes[i];
        keyPaths.push_back(std::move(oldKeyPath));
    }
    keyPaths.push_back(keyFiles.GetKeyFile(keyFileType));
    return !SqliteUtils::IsFilesEmpty(keyPaths);
}

void RdbSecurityManager::ChangeKeyFile(const std::string &dbPath)
{
    KeyFiles keyFiles(dbPath);
    keyFiles.Lock();
    auto &reKeyFile = keyFiles.GetKeyFile(PUB_KEY_FILE_NEW_KEY);
    auto &keyFile = keyFiles.GetKeyFile(PUB_KEY_FILE);
    SqliteUtils::RenameFile(reKeyFile, keyFile);
    keyFiles.Unlock();
}

void* RdbSecurityManager::GetHandle()
{
    std::lock_guard<std::mutex> lock(handleMutex_);
    if (handle_ == nullptr) {
        handle_ = dlopen("librelational_store_crypt.z.so", RTLD_LAZY);
        if (handle_ == nullptr) {
            LOG_ERROR("crypto dlopen failed errno is %{public}d", errno);
        }
    }
    return handle_;
}

int32_t RdbSecurityManager::RestoreKeyFile(const std::string &dbPath, const std::vector<uint8_t> &key)
{
    KeyFiles keyFiles(dbPath);
    keyFiles.Lock();
    auto &keyFile = keyFiles.GetKeyFile(PUB_KEY_FILE);
    auto &reKeyFile = keyFiles.GetKeyFile(PUB_KEY_FILE_NEW_KEY);
    {
        std::lock_guard<std::mutex> lock(mutex_);
        SqliteUtils::DeleteFile(keyFile);
        SqliteUtils::DeleteFile(reKeyFile);
    }
    if (!SaveSecretKeyToFile(keyFile, key)) {
        LOG_ERROR("failed, save key err:%{public}d, file:%{public}s.", errno, SqliteUtils::Anonymous(keyFile).c_str());
    }
    keyFiles.Unlock();
    return E_OK;
}

std::pair<bool, RdbSecretContent> RdbSecurityManager::UnpackV0(const std::vector<char> &content)
{
    RdbSecretContent rdbSecretContent;
    rdbSecretContent.version = 0;
    rdbSecretContent.nonce_ = { RDB_HKS_BLOB_TYPE_NONCE,
        RDB_HKS_BLOB_TYPE_NONCE + strlen(RDB_HKS_BLOB_TYPE_NONCE) };
    rdbSecretContent.encrypt_ = { content.begin(), content.end() };
    return { true, rdbSecretContent };
}

std::pair<bool, RdbSecretContent> RdbSecurityManager::UnpackV1(const std::vector<char> &content)
{
    RdbSecretContent rdbSecretContent;

    auto size = content.size();
    std::size_t offset = sizeof(rdbSecretContent.magicNum);
    if (offset >= static_cast<std::size_t>(size)) {
        return { false, rdbSecretContent };
    }
    rdbSecretContent.magicNum = *reinterpret_cast<const uint32_t *>(&content[0]);
    if (offset + RdbSecretContent::NONCE_VALUE_SIZE >= static_cast<std::size_t>(size)) {
        return { false, rdbSecretContent };
    }
    rdbSecretContent.nonce_ = { content.begin() + offset,
        content.begin() + offset + RdbSecretContent::NONCE_VALUE_SIZE };
    offset += RdbSecretContent::NONCE_VALUE_SIZE;
    rdbSecretContent.encrypt_ = { content.begin() + offset, content.end() };
    return { true, rdbSecretContent };
}

std::pair<bool, RdbSecretContent> RdbSecurityManager::Unpack(const std::vector<char> &content)
{
    RdbSecretContent rdbSecretContent;
    if (content.size() <= HMAC_SIZE) {
        LOG_ERROR("Content too short for HMAC verification, size: %zu", content.size());
        return { false, rdbSecretContent };
    }

    size_t dataLength = content.size() - HMAC_SIZE;
    std::vector<char> originalData(content.begin(), content.begin() + dataLength);
    std::vector<char> storedHMAC(content.begin() + dataLength, content.end());
    auto calculatedHMAC = GenerateHMAC(originalData);
    if (calculatedHMAC != storedHMAC) {
        Reportor::ReportFault(RdbFaultEvent(RdbFaultType::FT_EX_FILE, E_DFX_HMAC_KEY_FAIL, GetBundleName(),
            "hmac key file failed" + std::to_string(errno)));
        LOG_ERROR("hmac check failed, bundlename:%{public}s", GetBundleName().c_str());
    }
    if (originalData.size() <= (sizeof(rdbSecretContent.version) + RdbSecretContent::NONCE_VALUE_SIZE)) {
        return { false, rdbSecretContent };
    }
    std::size_t offset = 0;
    rdbSecretContent.version = static_cast<uint8_t>(originalData[offset]);
    offset += sizeof(rdbSecretContent.version);

    rdbSecretContent.nonce_.assign(
        originalData.begin() + offset, originalData.begin() + offset + RdbSecretContent::NONCE_VALUE_SIZE);
    offset += RdbSecretContent::NONCE_VALUE_SIZE;

    rdbSecretContent.encrypt_.assign(originalData.begin() + offset, originalData.end());
    return { true, rdbSecretContent };
}

std::pair<bool, RdbSecretKeyData> RdbSecurityManager::DecryptV0(const RdbSecretContent &content)
{
    RdbSecretKeyData keyData;
    auto size = content.encrypt_.size();
    std::size_t offset = 0;
    auto iter = content.encrypt_.begin();
    if (offset + 1 >= static_cast<std::size_t>(size)) {
        return { false, keyData };
    }
    keyData.version = *iter;
    iter++;
    offset++;

    std::vector<uint8_t> createTime;
    if (offset + static_cast<std::size_t>(sizeof(time_t) / sizeof(uint8_t)) >= size) {
        return { false, keyData };
    }
    offset += sizeof(time_t) / sizeof(uint8_t);
    for (std::size_t i = 0; i < sizeof(time_t) / sizeof(uint8_t); i++) {
        createTime.push_back(*iter);
        iter++;
    }

    if (createTime.size() == sizeof(time_t)) {
        keyData.timeValue = *reinterpret_cast<time_t *>(&createTime[0]);
    }

    if (offset + AEAD_LEN >= static_cast<std::size_t>(size)) {
        return { false, keyData };
    }
    std::vector<uint8_t> key = { iter, content.encrypt_.end() };
    keyData.secretKey = DecryptWorkKey(key, content.nonce_);
    key.assign(key.size(), 0);
    return { true, keyData };
}

std::pair<bool, RdbSecretKeyData> RdbSecurityManager::DecryptV1(const RdbSecretContent &content)
{
    RdbSecretKeyData keyData;
    std::vector<uint8_t> value = DecryptWorkKey(content.encrypt_, content.nonce_);
    std::shared_ptr<const char> autoClean =
        std::shared_ptr<const char>("autoClean", [&value](const char *) mutable { value.assign(value.size(), 0); });
    auto size = value.size();
    std::size_t offset = 0;
    auto iter = value.begin();
    if (offset + 1 >= static_cast<std::size_t>(size)) {
        return { false, keyData };
    }
    keyData.version = *iter;
    iter++;
    offset++;

    std::vector<uint8_t> createTime;
    if (offset + static_cast<std::size_t>(sizeof(time_t) / sizeof(uint8_t)) >= size) {
        return { false, keyData };
    }
    offset += sizeof(time_t) / sizeof(uint8_t);
    for (std::size_t i = 0; i < sizeof(time_t) / sizeof(uint8_t); i++) {
        createTime.push_back(*iter);
        iter++;
    }

    if (createTime.size() == sizeof(time_t)) {
        keyData.timeValue = *reinterpret_cast<time_t *>(&createTime[0]);
    }

    if (offset + AEAD_LEN >= static_cast<std::size_t>(size)) {
        return { false, keyData };
    }
    keyData.secretKey = { iter, value.end() };
    return { true, keyData };
}

std::pair<bool, RdbSecretKeyData> RdbSecurityManager::Decrypt(const RdbSecretContent &content)
{
    RdbSecretKeyData keyData;
    std::vector<uint8_t> value = DecryptWorkKey(content.encrypt_, content.nonce_);
    if (value.empty()) {
        return { false, keyData };
    }
    keyData.secretKey = { value.begin(), value.end() };
    value.assign(value.size(), 0);
    return { true, keyData };
}

std::shared_ptr<RDBCrypto> RdbSecurityManager::CreateDelegate(const std::vector<uint8_t> &rootKeyAlias)
{
    auto handle = GetHandle();
    if (handle == nullptr) {
        return nullptr;
    }
    auto creator = reinterpret_cast<Creator>(dlsym(handle, "CreateRdbCryptoDelegate"));
    if (creator == nullptr) {
        LOG_ERROR("dlsym failed!");
        return nullptr;
    }
    return creator(rootKeyAlias);
}

RdbSecurityManager::KeyFiles::KeyFiles(const std::string &dbPath, bool openFile)
{
    const std::string dbKeyDir = StringUtils::ExtractFilePath(dbPath) + "key/";
    const std::string dbName = SqliteUtils::RemoveSuffix(StringUtils::ExtractFileName(dbPath));
    for (uint32_t i = 0; i < PUB_KEY_FILE_BUTT; i++) {
        keys_[i] = dbKeyDir + dbName + PUB_KEY_SUFFIXES[i];
    }
    const std::string lockDir = StringUtils::ExtractFilePath(dbPath) + "lock/";
    lock_ = lockDir + dbName + SUFFIX_KEY_LOCK;
}

RdbSecurityManager::KeyFiles::~KeyFiles()
{
    if (lockFd_ < 0) {
        return;
    }
    fdsan_close_with_tag(lockFd_, fdsan_create_owner_tag(FDSAN_OWNER_TYPE_FILE, 0xD001650));
    lockFd_ = -1;
}

const std::string &RdbSecurityManager::KeyFiles::GetKeyFile(KeyFileType type)
{
    if (type == PUB_KEY_FILE) {
        return keys_[PUB_KEY_FILE];
    }
    return keys_[PUB_KEY_FILE_NEW_KEY];
}

int32_t RdbSecurityManager::KeyFiles::InitKeyPath()
{
    const std::string keyDir = StringUtils::ExtractFilePath(keys_[PUB_KEY_FILE]);
    if (!CreateDir(keyDir)) {
        LOG_ERROR("keyDir failed, errno:%{public}d, dir:%{public}s.", errno, SqliteUtils::Anonymous(keyDir).c_str());
    }
    return E_OK;
}

int32_t RdbSecurityManager::KeyFiles::Lock(bool isBlock)
{
    if (!InitLockPath() || lockFd_ < 0) {
        return E_INVALID_FILE_PATH;
    }
    int32_t errCode;
    int lockType = isBlock ? LOCK_EX : LOCK_EX | LOCK_NB;
    do {
        errCode = flock(lockFd_, lockType);
    } while (errCode < 0 && errno == EINTR);
    if (errCode < 0) {
        LOG_WARN("lock failed, type:%{public}d, errno:%{public}d, dir:%{public}s.", lockType, errno,
            SqliteUtils::Anonymous(lock_).c_str());
        return E_ERROR;
    }
    return E_OK;
}

int32_t RdbSecurityManager::KeyFiles::Unlock()
{
    if (lockFd_ < 0) {
        return E_INVALID_FILE_PATH;
    }
    int32_t errCode;
    do {
        errCode = flock(lockFd_, LOCK_UN);
    } while (errCode < 0 && errno == EINTR);
    if (errCode < 0) {
        LOG_WARN("unlock failed, errno:%{public}d, dir:%{public}s.", errno, SqliteUtils::Anonymous(lock_).c_str());
        return E_ERROR;
    }
    return E_OK;
}

int32_t RdbSecurityManager::KeyFiles::DestroyLock()
{
    if (lockFd_ >= 0) {
        fdsan_close_with_tag(lockFd_, fdsan_create_owner_tag(FDSAN_OWNER_TYPE_FILE, 0xD001650));
        lockFd_ = -1;
    }
    SqliteUtils::DeleteFile(lock_);
    return E_OK;
}

bool RdbSecurityManager::KeyFiles::InitLockPath()
{
    bool isDirCreate = CreateDir(StringUtils::ExtractFilePath(lock_));
    if (!isDirCreate) {
        return false;
    }
    if (lockFd_ < 0) {
        lockFd_ = open(lock_.c_str(), O_RDONLY | O_CREAT, S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP);
        if (lockFd_ >= 0) {
            fdsan_exchange_owner_tag(lockFd_, 0,
                fdsan_create_owner_tag(FDSAN_OWNER_TYPE_FILE, 0xD001650));
        }
    }
    if (lockFd_ < 0) {
        LOG_WARN("open failed, errno:%{public}d, file:%{public}s.", errno, SqliteUtils::Anonymous(lock_).c_str());
        return false;
    }
    return true;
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
#define LOG_TAG "AbsPredicates"
#include "abs_predicates.h"

#include <algorithm>
#include <initializer_list>
#include <variant>

#include "logger.h"
#include "rdb_trace.h"
#include "rdb_types.h"
#include "sqlite_sql_builder.h"
#include "string_utils.h"

namespace OHOS {
namespace NativeRdb {
using namespace OHOS::Rdb;
static constexpr const char *FLAG[AbsPredicates::Origin::BUTT] = { "0x02", "0x0", "0x0" };
AbsPredicates::AbsPredicates()
{
    Initial();
}

AbsPredicates::~AbsPredicates()
{
}

void AbsPredicates::Clear()
{
    Initial();
}

bool AbsPredicates::IsNeedAnd() const
{
    return isNeedAnd;
}

/**
 * Restricts the value of the field to be greater than the specified value.
 */
AbsPredicates *AbsPredicates::EqualTo(const std::string &field, const ValueObject &value)
{
    if (!CheckParameter("equalTo", field, {})) {
        return this;
    }
    hasSpecificField = hasSpecificField || IsSpecificField(field);
    ValueObject valObj = value;
    std::string newField = field;
    std::string flagVal;
    if (newField == DistributedRdb::Field::ORIGIN_FIELD) {
        newField = LOG_ORIGIN_FIELD;
        double location = 0;
        valObj.GetDouble(location);
        if (location < 0 || location > Origin::REMOTE) {
            return this;
        }
        flagVal = FLAG[static_cast<int>(location)];
        valObj = ValueObject(flagVal);
    }
    CheckIsNeedAnd();
    if (newField == DistributedRdb::DistributedField::ORIGIN_ORIDEVICE) {
        std::string device;
        valObj.GetString(device);
        if (device.empty()) {
            whereClause += "(LENGTH(" + newField + ") = 0)";
            return this;
        }
        whereClause += "(LENGTH(" + newField + ") > 0 )";
        return this;
    }
    if (flagVal.empty()) {
        whereClause += newField + " = ? ";
        bindArgs.push_back(std::move(valObj));
    } else {
        whereClause += "(" + newField + " & 0x02 = " + flagVal + ")";
    }
    return this;
}

/**
 * Restricts the value of the field to be unequal to the specified value.
 */
AbsPredicates *AbsPredicates::NotEqualTo(const std::string &field, const ValueObject &value)
{
    if (!CheckParameter("notEqualTo", field, {})) {
        return this;
    }
    hasSpecificField = hasSpecificField || IsSpecificField(field);
    CheckIsNeedAnd();
    if (field == DistributedRdb::DistributedField::ORIGIN_ORIDEVICE) {
        std::string device;
        value.GetString(device);
        if (device.empty()) {
            whereClause += "(LENGTH(" + field + ") > 0 )";
            return this;
        }
        whereClause += "(LENGTH(" + field + ") = 0)";
        return this;
    }
    whereClause += field + " <> ? ";
    bindArgs.push_back(value);
    return this;
}

AbsPredicates *AbsPredicates::BeginWrap()
{
    if (isNeedAnd) {
        whereClause += "AND ";
        isNeedAnd = false;
    }
    whereClause += " ( ";
    return this;
}

AbsPredicates *AbsPredicates::EndWrap()
{
    if (!isNeedAnd) {
        LOG_WARN("Fail to add EndWrap.");
        return this;
    }
    whereClause += " ) ";
    return this;
}

AbsPredicates *AbsPredicates::Or()
{
    if (!isNeedAnd) {
        LOG_WARN("Fail to add Or.");
        return this;
    }
    whereClause += " OR ";
    isNeedAnd = false;
    return this;
}

AbsPredicates *AbsPredicates::And()
{
    return this;
}

/**
 * Restricts the value of the field to contain the specified string.
 */
AbsPredicates *AbsPredicates::Contains(const std::string &field, const std::string &value)
{
    if (!CheckParameter("contains", field, { value })) {
        return this;
    }
    CheckIsNeedAnd();
    whereClause += field + " LIKE ? ";
    bindArgs.push_back(ValueObject("%" + value + "%"));
    return this;
}

/**
 * Restricts the value of the field to not contain the specified string.
 */
AbsPredicates *AbsPredicates::NotContains(const std::string &field, const std::string &value)
{
    if (!CheckParameter("notContains", field, { value })) {
        return this;
    }
    CheckIsNeedAnd();
    whereClause += field + " NOT LIKE ? ";
    bindArgs.push_back(ValueObject("%" + value + "%"));
    return this;
}

/**
 * Restricts the field to start with the specified string.
 */
AbsPredicates *AbsPredicates::BeginsWith(const std::string &field, const std::string &value)
{
    if (!CheckParameter("beginsWith", field, { value })) {
        return this;
    }
    CheckIsNeedAnd();
    whereClause += field + " LIKE ? ";
    bindArgs.push_back(ValueObject(value + "%"));
    return this;
}

/**
 * Restricts the field to end with the specified string.
 */
AbsPredicates *AbsPredicates::EndsWith(const std::string &field, const std::string &value)
{
    if (!CheckParameter("endsWith", field, { value })) {
        return this;
    }
    CheckIsNeedAnd();
    whereClause += field + " LIKE ? ";
    bindArgs.push_back(ValueObject("%" + value));
    return this;
}

/**
 * Restricts the value of the field to be null.
 */
AbsPredicates *AbsPredicates::IsNull(const std::string &field)
{
    if (!CheckParameter("isNull", field, {})) {
        return this;
    }
    CheckIsNeedAnd();
    whereClause += field + " IS NULL ";
    return this;
}

/**
 * estricts the value of the field not to be null.
 */
AbsPredicates *AbsPredicates::IsNotNull(const std::string &field)
{
    if (!CheckParameter("isNotNull", field, {})) {
        return this;
    }
    CheckIsNeedAnd();
    whereClause += field + " IS NOT NULL ";
    return this;
}

/**
 * Restricts the value of the field to have a pattern like field.
 */
AbsPredicates *AbsPredicates::Like(const std::string &field, const std::string &value)
{
    if (!CheckParameter("like", field, { value })) {
        return this;
    }
    CheckIsNeedAnd();
    whereClause += field + " LIKE ? ";
    bindArgs.push_back(ValueObject(value));
    return this;
}

/**
 * Restricts the value of the field to have a pattern like field.
 */
AbsPredicates *AbsPredicates::NotLike(const std::string &field, const std::string &value)
{
    if (!CheckParameter("notLike", field, { value })) {
        return this;
    }
    CheckIsNeedAnd();
    whereClause += field + " NOT LIKE ? ";
    bindArgs.push_back(ValueObject(value));
    return this;
}

/**
 * Configures to match the specified field whose data type is String and the value contains a wildcard.
 */
AbsPredicates *AbsPredicates::Glob(const std::string &field, const std::string &value)
{
    if (!CheckParameter("glob", field, { value })) {
        return this;
    }
    CheckIsNeedAnd();
    whereClause += field + " GLOB ? ";
    bindArgs.push_back(ValueObject(value));
    return this;
}

/**
 * Configures to match the specified field whose data type is String and the value not contains a wildcard.
 */
AbsPredicates *AbsPredicates::NotGlob(const std::string &field, const std::string &value)
{
    if (!CheckParameter("notGlob", field, { value })) {
        return this;
    }
    CheckIsNeedAnd();
    whereClause += field + " NOT GLOB ? ";
    bindArgs.push_back(ValueObject(value));
    return this;
}

/**
 * Restricts the value of the field to be unequal to the specified value.
 */
AbsPredicates *AbsPredicates::Between(const std::string &field, const ValueObject &low, const ValueObject &high)
{
    if (!CheckParameter("between", field, { low, high })) {
        return this;
    }
    hasSpecificField = hasSpecificField || IsSpecificField(field);
    CheckIsNeedAnd();
    whereClause += field + " BETWEEN ? AND ? ";
    bindArgs.push_back(low);
    bindArgs.push_back(high);
    return this;
}

/**
 * Configures to match the specified field whose data type is String and value is out of a given range.
 */
AbsPredicates *AbsPredicates::NotBetween(const std::string &field, const ValueObject &low, const ValueObject &high)
{
    if (!CheckParameter("notBetween", field, { low, high })) {
        return this;
    }
    hasSpecificField = hasSpecificField || IsSpecificField(field);
    CheckIsNeedAnd();
    whereClause += field + " NOT BETWEEN ? AND ? ";
    bindArgs.push_back(low);
    bindArgs.push_back(high);
    return this;
}

/**
 * Restricts the value of the field to be greater than the specified value.
 */
AbsPredicates *AbsPredicates::GreaterThan(const std::string &field, const ValueObject &value)
{
    if (!CheckParameter("greaterThan", field, { value })) {
        return this;
    }
    hasSpecificField = hasSpecificField || IsSpecificField(field);
    CheckIsNeedAnd();
    whereClause += field + " > ? ";
    bindArgs.push_back(value);
    return this;
}

/**
 * Restricts the value of the field to be smaller than the specified value.
 */
AbsPredicates *AbsPredicates::LessThan(const std::string &field, const ValueObject &value)
{
    if (!CheckParameter("lessThan", field, { value })) {
        return this;
    }
    hasSpecificField = hasSpecificField || IsSpecificField(field);
    CheckIsNeedAnd();
    whereClause += field + " < ? ";
    bindArgs.push_back(value);
    return this;
}

/**
 * Restricts the value of the field to be greater than or equal to the specified value.
 */
AbsPredicates *AbsPredicates::GreaterThanOrEqualTo(const std::string &field, const ValueObject &value)
{
    if (!CheckParameter("greaterThanOrEqualTo", field, { value })) {
        return this;
    }
    hasSpecificField = hasSpecificField || IsSpecificField(field);
    CheckIsNeedAnd();
    whereClause += field + " >= ? ";
    bindArgs.push_back(value);
    return this;
}

/**
 * Restricts the value of the field to be smaller than or equal to the specified value.
 */
AbsPredicates *AbsPredicates::LessThanOrEqualTo(const std::string &field, const ValueObject &value)
{
    if (!CheckParameter("greaterThanOrEqualTo", field, { value })) {
        return this;
    }
    hasSpecificField = hasSpecificField || IsSpecificField(field);
    CheckIsNeedAnd();
    whereClause += field + " <= ? ";
    bindArgs.push_back(value);
    return this;
}

/**
 * Restricts the ascending order of the return list. When there are several orders,
 * the one close to the head has the highest priority.
 */
AbsPredicates *AbsPredicates::OrderByAsc(const std::string &field)
{
    if (!CheckParameter("orderByAsc", field, {})) {
        return this;
    }
    hasSpecificField = hasSpecificField || IsSpecificField(field);
    if (isSorted) {
        order += ',';
    }
    order += field + " ASC ";
    isSorted = true;
    return this;
}

/**
 * Restricts the descending order of the return list. When there are several orders,
 * the one close to the head has the highest priority.
 */
AbsPredicates *AbsPredicates::OrderByDesc(const std::string &field)
{
    if (!CheckParameter("orderByDesc", field, {})) {
        return this;
    }
    hasSpecificField = hasSpecificField || IsSpecificField(field);
    if (isSorted) {
        order += ',';
    }
    order += field + " DESC ";
    isSorted = true;
    return this;
}

AbsPredicates *AbsPredicates::Distinct()
{
    distinct = true;
    return this;
}

/**
 * Restricts the max number of return records.
 */
AbsPredicates *AbsPredicates::Limit(const int limit)
{
    this->limit = (limit <= 0) ? -1 : limit;
    return this;
}

/**
 * Restricts the max number of return records.
 */
AbsPredicates *AbsPredicates::Limit(const int offset, const int limit)
{
    return this->Limit(limit)->Offset(offset);
}

/**
 * Configures to specify the start position of the returned result.
 */
AbsPredicates *AbsPredicates::Offset(const int offset)
{
    this->offset = (offset < 0) ? -1 : offset;
    return this;
}

/**
 * Configures {@code AbsPredicates} to group query results by specified columns.
 */
AbsPredicates *AbsPredicates::GroupBy(const std::vector<std::string> &fields)
{
    if (fields.empty()) {
        LOG_WARN("GroupBy() fails because fields can't be null.");
        return this;
    }
    for (auto &field : fields) {
        if (!CheckParameter("GroupBy", field, {})) {
            return this;
        }
        group += field + ",";
    }
    size_t pos = group.find_last_of(",");
    if (pos != group.npos) {
        group.erase(pos, 1);
    }
    return this;
}

/**
 * Configures {@code AbsPredicates} to specify the index column.
 */
AbsPredicates *AbsPredicates::IndexedBy(const std::string &indexName)
{
    if (!CheckParameter("indexedBy", indexName, {})) {
        return this;
    }
    index = RemoveQuotes(indexName);
    return this;
}

AbsPredicates *AbsPredicates::In(const std::string &field, const std::vector<std::string> &values)
{
    std::vector<ValueObject> bindArgs;
    std::for_each(values.begin(), values.end(), [&bindArgs](const auto &it) { bindArgs.push_back(ValueObject(it)); });
    return In(field, bindArgs);
}

/**
 * Configures to match the specified field whose data type is String array and values are within a given range.
 */
AbsPredicates *AbsPredicates::In(const std::string &field, const std::vector<ValueObject> &values)
{
    bool chekParaFlag = CheckParameter("in", field, {});
    if (!chekParaFlag) {
        return this;
    }

    CheckIsNeedAnd();

    std::vector<std::string> replaceValues(values.size(), "?");
    bindArgs.insert(bindArgs.end(), values.begin(), values.end());
    AppendWhereClauseWithInOrNotIn(" IN ", field, replaceValues);
    return this;
}

AbsPredicates *AbsPredicates::NotIn(const std::string &field, const std::vector<std::string> &values)
{
    std::vector<ValueObject> bindArgs;
    std::for_each(values.begin(), values.end(), [&bindArgs](const auto &it) { bindArgs.push_back(ValueObject(it)); });
    return NotIn(field, bindArgs);
}

/**
 * Configures to match the specified field whose data type is String array and values are out of a given range.
 */
AbsPredicates *AbsPredicates::NotIn(const std::string &field, const std::vector<ValueObject> &values)
{
    bool chekParaFlag = CheckParameter("notIn", field, {});
    if (!chekParaFlag) {
        return this;
    }
    CheckIsNeedAnd();
    std::vector<std::string> replaceValues(values.size(), "?");
    bindArgs.insert(bindArgs.end(), values.begin(), values.end());
    AppendWhereClauseWithInOrNotIn(" NOT IN ", field, replaceValues);
    return this;
}

AbsPredicates *AbsPredicates::Having(const std::string &conditions, const std::vector<ValueObject> &values)
{
    if (!CheckParameter("having", conditions, {})) {
        return this;
    }
    havingClause = conditions;
    bindArgs.insert(bindArgs.end(), values.begin(), values.end());
    return this;
}

void AbsPredicates::Initial()
{
    distinct = false;
    isNeedAnd = false;
    isSorted = false;
    bindArgs.clear();
    whereClause.clear();
    order.clear();
    group.clear();
    index.clear();
    limit = INIT_LIMIT_VALUE;
    offset = INIT_OFFSET_VALUE;
}

/**
 * Check the parameter validity.
 */
bool AbsPredicates::CheckParameter(
    const std::string &methodName, const std::string &field, const std::initializer_list<ValueObject> &args) const
{
    if (field.empty()) {
        LOG_WARN("%{public}s: string 'field' is empty.", methodName.c_str());
        return false;
    }
    for (auto &arg : args) {
        if (auto pval = std::get_if<std::string>(&arg.value)) {
            if ((*pval).empty()) {
                LOG_WARN("%{public}s: value is empty.", methodName.c_str());
                return false;
            }
        }
    }
    return true;
}

std::string AbsPredicates::RemoveQuotes(const std::string &source) const
{
    std::string src = source;
    if (source.empty()) {
        return source;
    }
    src.erase(std::remove(src.begin(), src.end(), '\''), src.end());
    src.erase(std::remove(src.begin(), src.end(), '\"'), src.end());
    src.erase(std::remove(src.begin(), src.end(), '`'), src.end());
    return src;
}

void AbsPredicates::CheckIsNeedAnd()
{
    if (isNeedAnd) {
        whereClause += " AND ";
    } else {
        isNeedAnd = true;
    }
}

void AbsPredicates::AppendWhereClauseWithInOrNotIn(
    const std::string &methodName, const std::string &field, const std::vector<std::string> &replaceValues)
{
    whereClause += field + StringUtils::SurroundWithFunction(methodName, ",", replaceValues);
}

std::string AbsPredicates::GetStatement() const
{
    return "";
}

std::string AbsPredicates::GetWhereClause() const
{
    return whereClause;
}

void AbsPredicates::SetWhereClause(const std::string &whereClause)
{
    if (whereClause.empty()) {
        return;
    }
    this->whereClause = whereClause;
}

std::vector<std::string> AbsPredicates::GetWhereArgs() const
{
    std::vector<std::string> whereArgs;
    for (auto &arg : this->bindArgs) {
        std::string temp;
        if (!arg.GetString(temp)) {
            LOG_DEBUG("No matching type, empty string instead.");
        }
        whereArgs.push_back(temp);
    }
    return whereArgs;
}

void AbsPredicates::SetWhereArgs(const std::vector<std::string> &whereArgs)
{
    this->bindArgs.clear();
    std::for_each(whereArgs.begin(), whereArgs.end(), [this](const auto &it) { bindArgs.push_back(ValueObject(it)); });
}

std::vector<ValueObject> AbsPredicates::GetBindArgs() const
{
    return bindArgs;
}

void AbsPredicates::SetBindArgs(const std::vector<ValueObject> &bindArgs)
{
    this->bindArgs = bindArgs;
}

std::string AbsPredicates::GetOrder() const
{
    return order;
}

void AbsPredicates::SetOrder(const std::string &order)
{
    if (order.empty()) {
        return;
    }
    this->order = order;
}

int AbsPredicates::GetLimit() const
{
    return limit;
}

int AbsPredicates::GetOffset() const
{
    return offset;
}

bool AbsPredicates::IsDistinct() const
{
    return distinct;
}

bool AbsPredicates::IsSorted() const
{
    return isSorted;
}

bool AbsPredicates::HasSpecificField() const
{
    return hasSpecificField;
}

std::string AbsPredicates::GetGroup() const
{
    return group;
}

std::string AbsPredicates::GetIndex() const
{
    return index;
}

std::string AbsPredicates::GetHaving() const
{
    return havingClause;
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

#define LOG_TAG "AbsResultSet"
#include "abs_result_set.h"

#include <algorithm>
#include <tuple>
#include <utility>

#include "logger.h"
#include "rdb_errno.h"
#include "rdb_trace.h"
#include "result_set.h"
#include "sqlite_utils.h"

namespace OHOS {
namespace NativeRdb {
using namespace OHOS::Rdb;

std::string AbsResultSet::BuildRowRangeCtx()
{
    std::string msg = "The row index is " + std::to_string(rowPos_);
    if (rowCount_ >= 0) {
        msg += ", and the row count is " + std::to_string(rowCount_);
    }
    return msg + ".";
}

void AbsResultSet::SetLastErrorMsg(const std::string &msg)
{
    std::lock_guard<decltype(globalMtx_)> lockGuard(globalMtx_);
    lastErrMsg_ = msg;
}

std::string AbsResultSet::GetLastErrorMsg() const
{
    std::lock_guard<decltype(globalMtx_)> lockGuard(globalMtx_);
    return std::move(lastErrMsg_);
}

void RowEntity::Put(const std::string &name, int32_t index, ValueObject &&value)
{
    Put(std::string(name), index, std::move(value));
}

void RowEntity::Put(std::string &&name, int32_t index, ValueObject &&value)
{
    if (index < 0 || index >= static_cast<int>(indexs_.size())) {
        return;
    }
    auto it = values_.emplace(std::move(name), std::move(value));
    indexs_[index] = it.first;
}

ValueObject RowEntity::Get(const std::string &name) const
{
    auto it = values_.find(name);
    if (it == values_.end()) {
        return ValueObject();
    }
    return it->second;
}

ValueObject RowEntity::Get(int index) const
{
    if (index < 0 || index >= static_cast<int>(indexs_.size())) {
        return ValueObject();
    }
    return indexs_[index]->second;
}

const std::map<std::string, ValueObject> &RowEntity::Get() const
{
    return values_;
}

std::map<std::string, ValueObject> RowEntity::Steal()
{
    indexs_.clear();
    return std::move(values_);
}

void RowEntity::Clear(int32_t size)
{
    values_.clear();
    indexs_.clear();
    indexs_.resize(size);
}

AbsResultSet::AbsResultSet()
{
}

AbsResultSet::AbsResultSet(bool safe) : globalMtx_(safe)
{
}

AbsResultSet::~AbsResultSet()
{
    // free memory, the lifetime of wholeColumnNames must be longer than that of columnMap.
    columnMap_.clear();
    wholeColumnNames_.clear();
    rowPos_ = INIT_POS;
    isClosed_ = true;
}

int AbsResultSet::GetRowCount(int &count)
{
    count = rowCount_;
    if (lastErr_ != E_OK) {
        LOG_ERROR("ResultSet has lastErr %{public}d", lastErr_);
        return lastErr_;
    }
    if (rowCount_ != NO_COUNT) {
        return E_OK;
    }

    if (isClosed_) {
        LOG_ERROR("Fail, result set E_ALREADY_CLOSED.");
        return E_ALREADY_CLOSED;
    }

    return E_OK;
}

int AbsResultSet::GetAllColumnNames(std::vector<std::string> &columnNames)
{
    int errCode = E_OK;
    if (columnCount_ < 0) {
        errCode = InitColumnNames();
    }

    if (columnCount_ < 0) {
        return errCode;
    }
    columnNames.resize(columnCount_);
    for (auto &[name, index] : columnMap_) {
        if (index >= columnCount_) {
            continue;
        }
        columnNames[index] = name;
    }
    return E_OK;
}

int AbsResultSet::InitColumnNames()
{
    if (isClosed_) {
        return E_ALREADY_CLOSED;
    }

    auto [errCode, names] = GetColumnNames();
    if (errCode != E_OK) {
        LOG_DEBUG("Ret is %{public}d", errCode);
        return errCode;
    }

    std::lock_guard<decltype(globalMtx_)> lockGuard(globalMtx_);
    if (columnCount_ >= 0) {
        return E_OK;
    }

    wholeColumnNames_ = std::move(names);
    for (size_t i = 0; i < wholeColumnNames_.size(); ++i) {
        columnMap_.emplace(wholeColumnNames_[i], i);
    }
    columnCount_ = static_cast<int>(wholeColumnNames_.size());
    return E_OK;
}

std::pair<int, std::vector<std::string>> AbsResultSet::GetWholeColumnNames()
{
    std::vector<std::string> columnNames;
    int errCode = E_OK;
    if (columnCount_ < 0) {
        errCode = InitColumnNames();
    }

    if (columnCount_ < 0) {
        return { errCode, {} };
    }
    return { E_OK, wholeColumnNames_ };
}

int AbsResultSet::GetBlob(int columnIndex, std::vector<uint8_t> &blob)
{
    ValueObject object;
    int errorCode = Get(columnIndex, object);
    if (errorCode != E_OK) {
        return errorCode;
    }
    blob = object;
    int type = object.GetType();
    if (type == ValueObject::TYPE_ASSETS || type == ValueObject::TYPE_ASSET || type == ValueObject::TYPE_BIGINT ||
        type == ValueObject::TYPE_VECS) {
        LOG_ERROR("Type invalid col:%{public}d, type:%{public}d!", columnIndex, type);
        return E_INVALID_OBJECT_TYPE;
    }

    return E_OK;
}

int AbsResultSet::GetString(int columnIndex, std::string &value)
{
    ValueObject object;
    int errorCode = Get(columnIndex, object);
    if (errorCode != E_OK) {
        return errorCode;
    }
    value = static_cast<std::string>(object);
    int type = object.GetType();
    if (type == ValueObject::TYPE_ASSETS || type == ValueObject::TYPE_ASSET || type == ValueObject::TYPE_BIGINT ||
        type == ValueObject::TYPE_VECS) {
        LOG_ERROR("Type invalid col:%{public}d, type:%{public}d!", columnIndex, type);
        return E_INVALID_OBJECT_TYPE;
    }
    return E_OK;
}

int AbsResultSet::GetInt(int columnIndex, int &value)
{
    int64_t temp = 0;
    int errCode = GetLong(columnIndex, temp);
    if (errCode != E_OK) {
        return errCode;
    }
    value = int32_t(temp);
    return E_OK;
}

int AbsResultSet::GetLong(int columnIndex, int64_t &value)
{
    ValueObject object;
    int errorCode = Get(columnIndex, object);
    if (errorCode != E_OK) {
        return errorCode;
    }
    value = object;
    int type = object.GetType();
    if (type == ValueObject::TYPE_ASSETS || type == ValueObject::TYPE_ASSET || type == ValueObject::TYPE_BIGINT ||
        type == ValueObject::TYPE_VECS) {
        LOG_ERROR("Type invalid col:%{public}d, type:%{public}d!", columnIndex, type);
        return E_INVALID_OBJECT_TYPE;
    }
    return E_OK;
}

int AbsResultSet::GetDouble(int columnIndex, double &value)
{
    ValueObject object;
    int errorCode = Get(columnIndex, object);
    if (errorCode != E_OK) {
        return errorCode;
    }
    value = object;
    int type = object.GetType();
    if (type == ValueObject::TYPE_ASSETS || type == ValueObject::TYPE_ASSET || type == ValueObject::TYPE_BIGINT ||
        type == ValueObject::TYPE_VECS) {
        LOG_ERROR("Type invalid col:%{public}d, type:%{public}d!", columnIndex, type);
        return E_INVALID_OBJECT_TYPE;
    }
    return E_OK;
}

int AbsResultSet::IsColumnNull(int columnIndex, bool &isNull)
{
    if (lastErr_ != E_OK) {
        return lastErr_;
    }
    ColumnType columnType = ColumnType::TYPE_NULL;
    int errCode = GetColumnType(columnIndex, columnType);
    if (errCode != E_OK) {
        LOG_ERROR("Ret is %{public}d", errCode);
        return errCode;
    }
    isNull = (columnType == ColumnType::TYPE_NULL);
    return E_OK;
}

int AbsResultSet::GetRow(RowEntity &rowEntity)
{
    int errCode = E_OK;
    if (columnCount_ < 0) {
        errCode = InitColumnNames();
    }

    if (columnCount_ < 0) {
        return errCode;
    }
    rowEntity.Clear(columnCount_);
    for (auto &[name, index] : columnMap_) {
        ValueObject value;
        auto ret = Get(index, value);
        if (ret != E_OK) {
            LOG_ERROR("Get(%{public}d, %{public}s)->ret %{public}d", index,
                SqliteUtils::Anonymous(std::string(name)).c_str(), ret);
            return ret;
        }
        rowEntity.Put(std::string(name), index, std::move(value));
    }
    return E_OK;
}

std::pair<int, std::vector<ValueObject>> AbsResultSet::GetRowData()
{
    if (lastErr_ != E_OK) {
        LOG_ERROR("ResultSet has lastErr %{public}d", lastErr_);
        return { lastErr_, {} };
    }

    int errCode = E_OK;
    if (columnCount_ < 0) {
        errCode = InitColumnNames();
    }

    if (columnCount_ < 0) {
        return { errCode, {} };
    }
    std::vector<ValueObject> rowData;
    rowData.reserve(columnCount_);
    int index = 0;
    for (auto &columnName : wholeColumnNames_) {
        ValueObject value;
        auto ret = Get(index, value);
        if (ret != E_OK) {
            LOG_ERROR(
                "Get(%{public}d, %{public}s)->ret %{public}d", index, SqliteUtils::Anonymous(columnName).c_str(), ret);
            return { ret, {} };
        }
        rowData.push_back(std::move(value));
        index++;
    }
    return { E_OK, std::move(rowData) };
}

std::pair<int, std::vector<std::vector<ValueObject>>> AbsResultSet::GetRowsData(int32_t maxCount, int32_t position)
{
    DISTRIBUTED_DATA_HITRACE(std::string(__FUNCTION__));
    if (lastErr_ != E_OK) {
        LOG_ERROR("ResultSet has lastErr %{public}d", lastErr_);
        return { lastErr_, {} };
    }

    if (maxCount < 0 || position < INIT_POS) {
        LOG_ERROR("Invalid parameter! maxCount:%{public}d, position:%{public}d", maxCount, position);
        return { E_INVALID_ARGS, {} };
    }

    if (maxCount == 0) {
        LOG_WARN("maxCount is 0, no data");
        return { E_OK, {} };
    }

    int rowPos = 0;
    GetRowIndex(rowPos);
    int errCode = E_OK;
    if (position != INIT_POS && position != rowPos) {
        errCode = GoToRow(position);
    } else if (rowPos == INIT_POS) {
        errCode = GoToFirstRow();
        if (errCode == E_ROW_OUT_RANGE) {
            return { E_OK, {} };
        }
    }
    if (errCode != E_OK) {
        LOG_ERROR("Fail code:%{public}d. [%{public}d, %{public}d, %{public}d]", errCode, maxCount, position, rowPos_);
        return { errCode, {} };
    }

    std::vector<std::vector<ValueObject>> rowsData;
    for (int32_t i = 0; i < maxCount; ++i) {
        auto [errCode, rowData] = GetRowData();
        if (errCode == E_ROW_OUT_RANGE) {
            break;
        }
        if (errCode != E_OK) {
            return { errCode, {} };
        }
        rowsData.push_back(std::move(rowData));
        errCode = GoToNextRow();
        if (errCode == E_ROW_OUT_RANGE) {
            break;
        }
        if (errCode != E_OK) {
            LOG_ERROR("code:%{public}d. [%{public}d, %{public}d, %{public}d]", errCode, maxCount, position, rowPos_);
            return { errCode, {} };
        }
    }

    return { E_OK, std::move(rowsData) };
}

int AbsResultSet::GoToRow(int position)
{
    return E_OK;
}

int AbsResultSet::GetColumnType(int columnIndex, ColumnType &columnType)
{
    return E_OK;
}

int AbsResultSet::GetRowIndex(int &position) const
{
    position = rowPos_;
    return E_OK;
}

int AbsResultSet::GoTo(int offset)
{
    return GoToRow(rowPos_ + offset);
}

int AbsResultSet::GoToFirstRow()
{
    return GoToRow(0);
}

int AbsResultSet::GoToLastRow()
{
    int rowCnt = 0;
    int ret = GetRowCount(rowCnt);
    if (ret != E_OK) {
        LOG_ERROR("Failed to GetRowCount, ret is %{public}d", ret);
        return ret;
    }
    if (rowCnt == 0) {
        SetLastErrorMsg(BuildRowRangeCtx());
        return E_ROW_OUT_RANGE;
    }

    return GoToRow(rowCnt - 1);
}

int AbsResultSet::GoToNextRow()
{
    return GoToRow(rowPos_ + 1);
}

int AbsResultSet::GoToPreviousRow()
{
    return GoToRow(rowPos_ - 1);
}

int AbsResultSet::IsAtFirstRow(bool &result) const
{
    result = (rowPos_ == 0);
    return E_OK;
}

int AbsResultSet::IsAtLastRow(bool &result)
{
    int rowCnt = 0;
    int ret = GetRowCount(rowCnt);
    if (ret != E_OK) {
        LOG_ERROR("Failed to GetRowCount, ret is %{public}d", ret);
        return ret;
    }
    result = (rowPos_ == (rowCnt - 1));
    return E_OK;
}

int AbsResultSet::IsStarted(bool &result) const
{
    result = (rowPos_ != INIT_POS);
    return E_OK;
}

std::pair<int, bool> AbsResultSet::IsEnded()
{
    int rowCnt = 0;
    int ret = GetRowCount(rowCnt);
    if (ret != E_OK) {
        LOG_ERROR("Failed to GetRowCount, ret is %{public}d", ret);
        return { ret, true };
    }
    return { E_OK, (rowCnt == 0) || (rowPos_ == rowCnt) };
}

int AbsResultSet::IsEnded(bool &result)
{
    int res = E_OK;
    std::tie(res, result) = IsEnded();
    return res;
}

int AbsResultSet::GetColumnCount(int &count)
{
    if (columnCount_ >= 0) {
        count = columnCount_;
        return E_OK;
    }
    auto errCode = InitColumnNames();
    if (errCode != E_OK) {
        LOG_DEBUG("Ret is %{public}d", errCode);
        return errCode;
    }
    count = columnCount_;
    return E_OK;
}

int AbsResultSet::GetColumnIndex(const std::string &columnName, int &columnIndex)
{
    columnIndex = -1;
    int errCode = E_OK;
    if (columnCount_ < 0) {
        errCode = InitColumnNames();
    }
    if (columnCount_ < 0) {
        return errCode;
    }
    auto it = columnMap_.find(columnName);
    if (it != columnMap_.end()) {
        columnIndex = it->second;
        return E_OK;
    }

    std::string lowerName = SqliteUtils::Replace(columnName, SqliteUtils::REP, "");
    auto periodIndex = lowerName.rfind('.');
    if (periodIndex != std::string::npos) {
        lowerName = lowerName.substr(periodIndex + 1);
    }
    std::transform(lowerName.begin(), lowerName.end(), lowerName.begin(), ::tolower);
    for (const auto &[name, index] : columnMap_) {
        std::string temp(name);
        std::transform(temp.begin(), temp.end(), temp.begin(), ::tolower);
        if (lowerName == temp) {
            columnIndex = index;
            return E_OK;
        }
    }
    LOG_ERROR(
        "Failed, columnName : %{public}s, errCode : %{public}d", SqliteUtils::Anonymous(columnName).c_str(), errCode);
    SetLastErrorMsg("The columnName: " + SqliteUtils::Anonymous(columnName) + " is not found");
    return E_INVALID_ARGS;
}

int AbsResultSet::GetColumnName(int columnIndex, std::string &columnName)
{
    int32_t errCode = 0;
    if (columnCount_ < 0) {
        errCode = InitColumnNames();
    }
    if (columnCount_ < 0) {
        return errCode;
    }
    if (columnCount_ <= columnIndex || columnIndex < 0) {
        LOG_ERROR("Invalid columnIndex %{public}d", columnIndex);
        SetLastErrorMsg("The columnIndex: " + std::to_string(columnIndex) + " is out of range");
        return E_COLUMN_OUT_RANGE;
    }

    for (const auto &[name, index] : columnMap_) {
        if (index == columnIndex) {
            columnName = name;
            return E_OK;
        }
    }
    SetLastErrorMsg("The columnIndex: " + std::to_string(columnIndex) + " is out of range");
    return E_COLUMN_OUT_RANGE;
}

bool AbsResultSet::IsClosed() const
{
    return isClosed_;
}

int AbsResultSet::Close()
{
    // clear columnMap_
    auto map = std::move(columnMap_);
    auto vct = std::move(wholeColumnNames_);
    isClosed_ = true;
    rowPos_ = INIT_POS;
    rowCount_ = NO_COUNT;
    columnCount_ = -1;
    return E_OK;
}

int AbsResultSet::GetAsset(int32_t col, ValueObject::Asset &value)
{
    ValueObject valueObject;
    int errorCode = Get(col, valueObject);
    if (errorCode != E_OK) {
        return errorCode;
    }

    if (valueObject.GetType() == ValueObject::TYPE_NULL) {
        return E_NULL_OBJECT;
    }

    if (valueObject.GetType() != ValueObject::TYPE_ASSET) {
        LOG_ERROR("Failed, type is %{public}d, col is %{public}d!", valueObject.GetType(), col);
        return E_INVALID_OBJECT_TYPE;
    }
    auto *asset = std::get_if<ValueObject::Asset>(&valueObject.value);
    value = (asset != nullptr) ? std::move(*asset) : ValueObject::Asset{};
    return E_OK;
}

int AbsResultSet::GetAssets(int32_t col, ValueObject::Assets &value)
{
    ValueObject valueObject;
    int errorCode = Get(col, valueObject);
    if (errorCode != E_OK) {
        return errorCode;
    }

    if (valueObject.GetType() == ValueObject::TYPE_NULL) {
        return E_NULL_OBJECT;
    }

    if (valueObject.GetType() != ValueObject::TYPE_ASSETS) {
        LOG_ERROR("Failed, type is %{public}d, col is %{public}d!", valueObject.GetType(), col);
        return E_INVALID_OBJECT_TYPE;
    }
    auto *assets = std::get_if<ValueObject::Assets>(&valueObject.value);
    value = (assets != nullptr) ? std::move(*assets) : ValueObject::Assets{};
    return E_OK;
}

int AbsResultSet::GetFloat32Array(int32_t col, ValueObject::FloatVector &value)
{
    ValueObject valueObject;
    int errorCode = Get(col, valueObject);
    if (errorCode != E_OK) {
        return errorCode;
    }

    if (valueObject.GetType() == ValueObject::TYPE_NULL) {
        return E_NULL_OBJECT;
    }

    if (valueObject.GetType() != ValueObject::TYPE_VECS) {
        LOG_ERROR("Failed, type is %{public}d, col is %{public}d!", valueObject.GetType(), col);
        return E_INVALID_OBJECT_TYPE;
    }
    value = valueObject;
    return E_OK;
}

std::pair<int, std::vector<std::string>> AbsResultSet::GetColumnNames()
{
    return { E_NOT_SUPPORT, {} };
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
#define LOG_TAG "CloudServiceProxy"
#include "cloud_service_proxy.h"

#include "itypes_util.h"
#include "logger.h"

namespace OHOS::CloudData {
using namespace OHOS::Rdb;

#define IPC_SEND(code, reply, ...)                                              \
    ({                                                                          \
        int32_t __status = SUCCESS;                                             \
        do {                                                                    \
            MessageParcel request;                                              \
            if (!request.WriteInterfaceToken(GetDescriptor())) {                \
                __status = IPC_PARCEL_ERROR;                                    \
                break;                                                          \
            }                                                                   \
            if (!ITypesUtil::Marshal(request, ##__VA_ARGS__)) {                 \
                __status = IPC_PARCEL_ERROR;                                    \
                break;                                                          \
            }                                                                   \
            MessageOption option;                                               \
            auto result = remote_->SendRequest((code), request, reply, option); \
            if (result != 0) {                                                  \
                __status = IPC_ERROR;                                           \
                break;                                                          \
            }                                                                   \
                                                                                \
            ITypesUtil::Unmarshal(reply, __status);                             \
        } while (0);                                                            \
        __status;                                                               \
    })

CloudServiceProxy::CloudServiceProxy(const sptr<IRemoteObject> &object)
    : IRemoteProxy<ICloudService>(object)
{
    remote_ = Remote();
}

int32_t CloudServiceProxy::EnableCloud(const std::string &id, const std::map<std::string, int32_t> &switches)
{
    MessageParcel reply;
    int32_t status = IPC_SEND(TRANS_ENABLE_CLOUD, reply, id, switches);
    if (status != SUCCESS) {
        LOG_ERROR("Status:0x%{public}x id:%{public}.6s size:%{public}zu", status, id.c_str(), switches.size());
    }
    return static_cast<Status>(status);
}