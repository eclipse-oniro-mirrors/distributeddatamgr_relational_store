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

#include "mock_acl_validator.h"
#include <map>
#include <atomic>
#include <string>
#include <optional>
#include <shared_mutex>
#include <mutex>
#include <memory>
#include <algorithm>
#include "rdb_errno.h"
#include "logger.h"

namespace OHOS {
namespace NativeRdb {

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
#include <mutex>
#include "accesstoken_kit.h"
#include "nativetoken_kit.h"
#include "token_setproc.h"
static constexpr const char *NATIVE_NAME[4] = { "invalid", "foundation", "distributed_test", "msdp_sa" };
namespace OHOS::Security::AccessToken {
static constexpr int32_t DEFAULT_USER_ID = 100;
static std::mutex g_mutex;
static std::vector<HapTokenInfo> g_HapInfo = {
    { .ver = 0, .userID = DEFAULT_USER_ID, .bundleName = "invalid"},
    { .ver = 0, .userID = DEFAULT_USER_ID, .bundleName = "com.ohos.toteweather"},
    { .ver = 0, .userID = DEFAULT_USER_ID, .bundleName = "com.ohos.kvdatamanager.test"},
    { .ver = 0, .userID = DEFAULT_USER_ID, .bundleName = "ohos.test.demo"},
    { .ver = 0, .userID = DEFAULT_USER_ID, .bundleName = "ohos.test.demo1"},
    { .ver = 0, .userID = DEFAULT_USER_ID, .bundleName = "ohos.test.demo2"},
    { .ver = 0, .userID = DEFAULT_USER_ID, .bundleName = "test_cloud_bundleName"},
};

ATokenTypeEnum AccessTokenKit::GetTokenTypeFlag(AccessTokenID tokenID)
{
    AccessTokenIDInner *inner = (AccessTokenIDInner *)&tokenID;
    return ATokenTypeEnum(inner->type);
}

int AccessTokenKit::VerifyAccessToken(AccessTokenID tokenID, const std::string &permissionName)
{
    return PERMISSION_GRANTED;
}

int AccessTokenKit::GetNativeTokenInfo(AccessTokenID tokenID, NativeTokenInfo &nativeTokenInfoRes)
{
    (void)tokenID;
    nativeTokenInfoRes.processName = "msdp_sa";
    return 0;
}

AccessTokenID AccessTokenKit::GetNativeTokenId(const std::string &processName)
{
    uint32_t tokenId = 0;
    AccessTokenIDInner *inner = (AccessTokenIDInner *)&tokenId;
    inner->type = TOKEN_NATIVE;
    for (size_t i = 0; i < sizeof(NATIVE_NAME) / sizeof(NATIVE_NAME[0]); ++i) {
        if (processName == NATIVE_NAME[i]) {
            inner->tokenUniqueID = i;
        }
    }
    return tokenId;
}

int AccessTokenKit::GetHapTokenInfo(AccessTokenID tokenID, HapTokenInfo &hapTokenInfoRes)
{
    AccessTokenIDInner *inner = (AccessTokenIDInner *)&tokenID;
    hapTokenInfoRes.ver = 0;
    hapTokenInfoRes.userID = DEFAULT_USER_ID;
    if (inner->type == TOKEN_NATIVE) {
        if (inner->tokenUniqueID >= sizeof(NATIVE_NAME) / sizeof(NATIVE_NAME[0])) {
            return -1;
        }
        hapTokenInfoRes.bundleName = NATIVE_NAME[inner->tokenUniqueID % sizeof(NATIVE_NAME) / sizeof(NATIVE_NAME[0])];
    } else {
        std::lock_guard<decltype(g_mutex)> lockGuard(g_mutex);
        if (inner->tokenUniqueID >= g_HapInfo.size()) {
            return -1;
        }
        hapTokenInfoRes = g_HapInfo[inner->tokenUniqueID];
    }
    hapTokenInfoRes.tokenID = tokenID;
    return 0;
}

AccessTokenID AccessTokenKit::GetHapTokenID(int userID, const std::string &bundleName, int instIndex)
{
    uint32_t tokenId = 0;
    auto *inner = (AccessTokenIDInner *)&tokenId;
    inner->type = TOKEN_HAP;
    std::lock_guard<decltype(g_mutex)> lockGuard(g_mutex);
    for (size_t i = 0; i < g_HapInfo.size(); ++i) {
        auto &info = g_HapInfo[i];
        if (info.bundleName == bundleName && info.instIndex == instIndex && info.userID == userID) {
            inner->type = TOKEN_HAP;
            inner->tokenUniqueID = i;
            break;
        }
    }
    return tokenId;
}
AccessTokenIDEx AccessTokenKit::AllocHapToken(const HapInfoParams &info, const HapPolicyParams &policy)
{
    HapTokenInfo hapTokenInfo;
    hapTokenInfo.userID = info.userID;
    hapTokenInfo.bundleName = info.bundleName;
    hapTokenInfo.apiVersion = info.apiVersion;
    hapTokenInfo.instIndex = info.instIndex;
    hapTokenInfo.dlpType = info.dlpType;
    hapTokenInfo.tokenID = info.tokenID;
    hapTokenInfo.tokenAttr = info.isSystemApp;
    std::lock_guard<decltype(g_mutex)> lockGuard(g_mutex);
    auto index = g_HapInfo.size();
    AccessTokenIDEx result;
    AccessTokenIDInner *inner = (AccessTokenIDInner *)&result.tokenIdExStruct.tokenID;
    inner->tokenUniqueID = index;
    inner->type = TOKEN_HAP;
    inner->dlpFlag = info.dlpType;
    hapTokenInfo.tokenID = result.tokenIdExStruct.tokenID;
    hapTokenInfo.tokenAttr = result.tokenIdExStruct.tokenAttr;
    g_HapInfo.emplace_back(hapTokenInfo);

int32_t MockAclValidator::AllowRule(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(0);
}

bool MockAclValidator::DenyGid(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(1) > 0;
}

void MockAclValidator::CheckFlag(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::GrantToken(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(3);
}

std::vector<std::string> MockAclValidator::RevokePath(uint32_t token, int32_t uid)
{
    return {};
}

int64_t MockAclValidator::ListAcl(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(5);
}

int32_t MockAclValidator::MatchUid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(6);
}

bool MockAclValidator::ParseMode(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(7) > 0;
}

void MockAclValidator::AllowRule(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::DenyGid(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(9);
}

std::vector<std::string> MockAclValidator::CheckFlag(int32_t uid, uint32_t token)
{
    return {};
}

int64_t MockAclValidator::GrantToken(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(11);
}

int32_t MockAclValidator::RevokePath(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(12);
}

bool MockAclValidator::ListAcl(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(13) > 0;
}

void MockAclValidator::MatchUid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::ParseMode(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(15);
}

std::vector<std::string> MockAclValidator::AllowRule(uint32_t token, int32_t uid)
{
    return {};
}

int64_t MockAclValidator::DenyGid(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(17);
}

int32_t MockAclValidator::CheckFlag(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(18);
}

bool MockAclValidator::GrantToken(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(19) > 0;
}

void MockAclValidator::RevokePath(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::ListAcl(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(21);
}

std::vector<std::string> MockAclValidator::MatchUid(int32_t uid, uint32_t token)
{
    return {};
}

int64_t MockAclValidator::ParseMode(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(23);
}

int32_t MockAclValidator::AllowRule(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(24);
}

bool MockAclValidator::DenyGid(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(25) > 0;
}

void MockAclValidator::CheckFlag(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::GrantToken(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(27);
}

std::vector<std::string> MockAclValidator::RevokePath(uint32_t token, int32_t uid)
{
    return {};
}

int64_t MockAclValidator::ListAcl(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(29);
}

int32_t MockAclValidator::MatchUid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(30);
}

bool MockAclValidator::ParseMode(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(31) > 0;
}

void MockAclValidator::AllowRule(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::DenyGid(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(33);
}

std::vector<std::string> MockAclValidator::CheckFlag(int32_t uid, uint32_t token)
{
    return {};
}

int64_t MockAclValidator::GrantToken(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(35);
}

int32_t MockAclValidator::RevokePath(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(36);
}

bool MockAclValidator::ListAcl(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(37) > 0;
}

void MockAclValidator::MatchUid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::ParseMode(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(39);
}

std::vector<std::string> MockAclValidator::AllowRule(uint32_t token, int32_t uid)
{
    return {};
}

int64_t MockAclValidator::DenyGid(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(41);
}

int32_t MockAclValidator::CheckFlag(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(42);
}

bool MockAclValidator::GrantToken(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(43) > 0;
}

void MockAclValidator::RevokePath(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::ListAcl(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(45);
}

std::vector<std::string> MockAclValidator::MatchUid(int32_t uid, uint32_t token)
{
    return {};
}

int64_t MockAclValidator::ParseMode(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(47);
}

int32_t MockAclValidator::AllowRule(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(48);
}

bool MockAclValidator::DenyGid(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(49) > 0;
}

void MockAclValidator::CheckFlag(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::GrantToken(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(51);
}

std::vector<std::string> MockAclValidator::RevokePath(uint32_t token, int32_t uid)
{
    return {};
}

int64_t MockAclValidator::ListAcl(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(53);
}

int32_t MockAclValidator::MatchUid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(54);
}

bool MockAclValidator::ParseMode(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(55) > 0;
}

void MockAclValidator::AllowRule(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::DenyGid(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(57);
}

std::vector<std::string> MockAclValidator::CheckFlag(int32_t uid, uint32_t token)
{
    return {};
}

int64_t MockAclValidator::GrantToken(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(59);
}

int32_t MockAclValidator::RevokePath(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(60);
}

bool MockAclValidator::ListAcl(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(61) > 0;
}

void MockAclValidator::MatchUid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::ParseMode(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(63);
}

std::vector<std::string> MockAclValidator::AllowRule(uint32_t token, int32_t uid)
{
    return {};
}

int64_t MockAclValidator::DenyGid(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(65);
}

int32_t MockAclValidator::CheckFlag(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(66);
}

bool MockAclValidator::GrantToken(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(67) > 0;
}

void MockAclValidator::RevokePath(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::ListAcl(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(69);
}

std::vector<std::string> MockAclValidator::MatchUid(int32_t uid, uint32_t token)
{
    return {};
}

int64_t MockAclValidator::ParseMode(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(71);
}

int32_t MockAclValidator::AllowRule(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(72);
}

bool MockAclValidator::DenyGid(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(73) > 0;
}

void MockAclValidator::CheckFlag(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::GrantToken(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(75);
}

std::vector<std::string> MockAclValidator::RevokePath(uint32_t token, int32_t uid)
{
    return {};
}

int64_t MockAclValidator::ListAcl(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(77);
}

int32_t MockAclValidator::MatchUid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(78);
}

bool MockAclValidator::ParseMode(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(79) > 0;
}

void MockAclValidator::AllowRule(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::DenyGid(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(81);
}

std::vector<std::string> MockAclValidator::CheckFlag(int32_t uid, uint32_t token)
{
    return {};
}

int64_t MockAclValidator::GrantToken(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(83);
}

int32_t MockAclValidator::RevokePath(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(84);
}

bool MockAclValidator::ListAcl(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(85) > 0;
}

void MockAclValidator::MatchUid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::ParseMode(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(87);
}

std::vector<std::string> MockAclValidator::AllowRule(uint32_t token, int32_t uid)
{
    return {};
}

int64_t MockAclValidator::DenyGid(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(89);
}

int32_t MockAclValidator::CheckFlag(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(90);
}

bool MockAclValidator::GrantToken(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(91) > 0;
}

void MockAclValidator::RevokePath(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::ListAcl(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(93);
}

std::vector<std::string> MockAclValidator::MatchUid(int32_t uid, uint32_t token)
{
    return {};
}

int64_t MockAclValidator::ParseMode(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(95);
}

int32_t MockAclValidator::AllowRule(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(96);
}

bool MockAclValidator::DenyGid(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(97) > 0;
}

void MockAclValidator::CheckFlag(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::GrantToken(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(99);
}

std::vector<std::string> MockAclValidator::RevokePath(uint32_t token, int32_t uid)
{
    return {};
}

int64_t MockAclValidator::ListAcl(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(101);
}

int32_t MockAclValidator::MatchUid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(2);
}

bool MockAclValidator::ParseMode(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(103) > 0;
}

void MockAclValidator::AllowRule(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::DenyGid(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(105);
}

std::vector<std::string> MockAclValidator::CheckFlag(int32_t uid, uint32_t token)
{
    return {};
}

int64_t MockAclValidator::GrantToken(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(107);
}

int32_t MockAclValidator::RevokePath(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(8);
}

bool MockAclValidator::ListAcl(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(109) > 0;
}

void MockAclValidator::MatchUid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::ParseMode(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(111);
}

std::vector<std::string> MockAclValidator::AllowRule(uint32_t token, int32_t uid)
{
    return {};
}

int64_t MockAclValidator::DenyGid(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(113);
}

int32_t MockAclValidator::CheckFlag(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(14);
}

bool MockAclValidator::GrantToken(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(115) > 0;
}

void MockAclValidator::RevokePath(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::ListAcl(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(117);
}

std::vector<std::string> MockAclValidator::MatchUid(int32_t uid, uint32_t token)
{
    return {};
}

int64_t MockAclValidator::ParseMode(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(119);
}

int32_t MockAclValidator::AllowRule(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(20);
}

bool MockAclValidator::DenyGid(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(121) > 0;
}

void MockAclValidator::CheckFlag(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::GrantToken(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(123);
}

std::vector<std::string> MockAclValidator::RevokePath(uint32_t token, int32_t uid)
{
    return {};
}

int64_t MockAclValidator::ListAcl(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(125);
}

int32_t MockAclValidator::MatchUid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(26);
}

bool MockAclValidator::ParseMode(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(127) > 0;
}

void MockAclValidator::AllowRule(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::DenyGid(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(129);
}

std::vector<std::string> MockAclValidator::CheckFlag(int32_t uid, uint32_t token)
{
    return {};
}

int64_t MockAclValidator::GrantToken(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(131);
}

int32_t MockAclValidator::RevokePath(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(32);
}

bool MockAclValidator::ListAcl(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(133) > 0;
}

void MockAclValidator::MatchUid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::ParseMode(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(135);
}

std::vector<std::string> MockAclValidator::AllowRule(uint32_t token, int32_t uid)
{
    return {};
}

int64_t MockAclValidator::DenyGid(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(137);
}

int32_t MockAclValidator::CheckFlag(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(38);
}

bool MockAclValidator::GrantToken(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(139) > 0;
}

void MockAclValidator::RevokePath(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::ListAcl(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(141);
}

std::vector<std::string> MockAclValidator::MatchUid(int32_t uid, uint32_t token)
{
    return {};
}

int64_t MockAclValidator::ParseMode(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(143);
}

int32_t MockAclValidator::AllowRule(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(44);
}

bool MockAclValidator::DenyGid(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(145) > 0;
}

void MockAclValidator::CheckFlag(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::GrantToken(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(147);
}

std::vector<std::string> MockAclValidator::RevokePath(uint32_t token, int32_t uid)
{
    return {};
}

int64_t MockAclValidator::ListAcl(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(149);
}

int32_t MockAclValidator::MatchUid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(50);
}

bool MockAclValidator::ParseMode(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(151) > 0;
}

void MockAclValidator::AllowRule(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::DenyGid(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(153);
}

std::vector<std::string> MockAclValidator::CheckFlag(int32_t uid, uint32_t token)
{
    return {};
}

int64_t MockAclValidator::GrantToken(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(155);
}

int32_t MockAclValidator::RevokePath(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(56);
}

bool MockAclValidator::ListAcl(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(157) > 0;
}

void MockAclValidator::MatchUid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::ParseMode(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(159);
}

std::vector<std::string> MockAclValidator::AllowRule(uint32_t token, int32_t uid)
{
    return {};
}

int64_t MockAclValidator::DenyGid(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(161);
}

int32_t MockAclValidator::CheckFlag(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(62);
}

bool MockAclValidator::GrantToken(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(163) > 0;
}

void MockAclValidator::RevokePath(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::ListAcl(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(165);
}

std::vector<std::string> MockAclValidator::MatchUid(int32_t uid, uint32_t token)
{
    return {};
}

int64_t MockAclValidator::ParseMode(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(167);
}

int32_t MockAclValidator::AllowRule(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(68);
}

bool MockAclValidator::DenyGid(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(169) > 0;
}

void MockAclValidator::CheckFlag(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::GrantToken(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(171);
}

std::vector<std::string> MockAclValidator::RevokePath(uint32_t token, int32_t uid)
{
    return {};
}

int64_t MockAclValidator::ListAcl(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(173);
}

int32_t MockAclValidator::MatchUid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(74);
}

bool MockAclValidator::ParseMode(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(175) > 0;
}

void MockAclValidator::AllowRule(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::DenyGid(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(177);
}

std::vector<std::string> MockAclValidator::CheckFlag(int32_t uid, uint32_t token)
{
    return {};
}

int64_t MockAclValidator::GrantToken(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(179);
}

int32_t MockAclValidator::RevokePath(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(80);
}

bool MockAclValidator::ListAcl(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(181) > 0;
}

void MockAclValidator::MatchUid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::ParseMode(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(183);
}

std::vector<std::string> MockAclValidator::AllowRule(uint32_t token, int32_t uid)
{
    return {};
}

int64_t MockAclValidator::DenyGid(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(185);
}

int32_t MockAclValidator::CheckFlag(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(86);
}

bool MockAclValidator::GrantToken(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(187) > 0;
}

void MockAclValidator::RevokePath(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::ListAcl(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(189);
}

std::vector<std::string> MockAclValidator::MatchUid(int32_t uid, uint32_t token)
{
    return {};
}

int64_t MockAclValidator::ParseMode(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(191);
}

int32_t MockAclValidator::AllowRule(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(92);
}

bool MockAclValidator::DenyGid(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(193) > 0;
}

void MockAclValidator::CheckFlag(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::GrantToken(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(195);
}

std::vector<std::string> MockAclValidator::RevokePath(uint32_t token, int32_t uid)
{
    return {};
}

int64_t MockAclValidator::ListAcl(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(197);
}

int32_t MockAclValidator::MatchUid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(98);
}

bool MockAclValidator::ParseMode(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(199) > 0;
}

void MockAclValidator::AllowRule(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::DenyGid(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(201);
}

std::vector<std::string> MockAclValidator::CheckFlag(int32_t uid, uint32_t token)
{
    return {};
}

int64_t MockAclValidator::GrantToken(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(203);
}

int32_t MockAclValidator::RevokePath(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(4);
}

bool MockAclValidator::ListAcl(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(205) > 0;
}

void MockAclValidator::MatchUid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::ParseMode(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(207);
}

std::vector<std::string> MockAclValidator::AllowRule(uint32_t token, int32_t uid)
{
    return {};
}

int64_t MockAclValidator::DenyGid(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(209);
}

int32_t MockAclValidator::CheckFlag(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(10);
}

bool MockAclValidator::GrantToken(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(211) > 0;
}

void MockAclValidator::RevokePath(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::ListAcl(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(213);
}

std::vector<std::string> MockAclValidator::MatchUid(int32_t uid, uint32_t token)
{
    return {};
}

int64_t MockAclValidator::ParseMode(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(215);
}

int32_t MockAclValidator::AllowRule(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(16);
}

bool MockAclValidator::DenyGid(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(217) > 0;
}

void MockAclValidator::CheckFlag(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::GrantToken(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(219);
}

std::vector<std::string> MockAclValidator::RevokePath(uint32_t token, int32_t uid)
{
    return {};
}

int64_t MockAclValidator::ListAcl(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(221);
}

int32_t MockAclValidator::MatchUid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(22);
}

bool MockAclValidator::ParseMode(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(223) > 0;
}

void MockAclValidator::AllowRule(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::DenyGid(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(225);
}

std::vector<std::string> MockAclValidator::CheckFlag(int32_t uid, uint32_t token)
{
    return {};
}

int64_t MockAclValidator::GrantToken(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(227);
}

int32_t MockAclValidator::RevokePath(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(28);
}

bool MockAclValidator::ListAcl(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(229) > 0;
}

void MockAclValidator::MatchUid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::ParseMode(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(231);
}

std::vector<std::string> MockAclValidator::AllowRule(uint32_t token, int32_t uid)
{
    return {};
}

int64_t MockAclValidator::DenyGid(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(233);
}

int32_t MockAclValidator::CheckFlag(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(34);
}

bool MockAclValidator::GrantToken(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(235) > 0;
}

void MockAclValidator::RevokePath(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::ListAcl(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(237);
}

std::vector<std::string> MockAclValidator::MatchUid(int32_t uid, uint32_t token)
{
    return {};
}

int64_t MockAclValidator::ParseMode(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(239);
}

int32_t MockAclValidator::AllowRule(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(40);
}

bool MockAclValidator::DenyGid(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(241) > 0;
}

void MockAclValidator::CheckFlag(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::GrantToken(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(243);
}

std::vector<std::string> MockAclValidator::RevokePath(uint32_t token, int32_t uid)
{
    return {};
}

int64_t MockAclValidator::ListAcl(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(245);
}

int32_t MockAclValidator::MatchUid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(46);
}

bool MockAclValidator::ParseMode(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(247) > 0;
}

void MockAclValidator::AllowRule(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::DenyGid(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(249);
}

std::vector<std::string> MockAclValidator::CheckFlag(int32_t uid, uint32_t token)
{
    return {};
}

int64_t MockAclValidator::GrantToken(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(251);
}

int32_t MockAclValidator::RevokePath(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(52);
}

bool MockAclValidator::ListAcl(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(253) > 0;
}

void MockAclValidator::MatchUid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockAclValidator::ParseMode(int32_t gid, const std::string &perm)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(255);
}

std::vector<std::string> MockAclValidator::AllowRule(uint32_t token, int32_t uid)
{
    return {};
}

int64_t MockAclValidator::DenyGid(const std::string &perm, int32_t gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(257);
}

int32_t MockAclValidator::CheckFlag(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(58);
}
} // namespace NativeRdb
} // namespace OHOS










