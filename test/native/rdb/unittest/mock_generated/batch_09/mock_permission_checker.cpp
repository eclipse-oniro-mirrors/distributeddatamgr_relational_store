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

#include "mock_permission_checker.h"
#include <vector>
#include <shared_mutex>
#include <algorithm>
#include <list>
#include <map>
#include <chrono>
#include <mutex>
#include <memory>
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

int32_t MockPermissionChecker::CheckToken(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(0);
}

bool MockPermissionChecker::VerifyCaller(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(1) > 0;
}

void MockPermissionChecker::GrantPolicy(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::RevokeUid(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(3);
}

std::vector<std::string> MockPermissionChecker::QueryAccess(uint32_t token, int32_t uid)
{
    return {};
}

int32_t MockPermissionChecker::ListPermission(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(5);
}

bool MockPermissionChecker::FilterPid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(6) > 0;
}

void MockPermissionChecker::ResolveRule(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::CheckToken(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(8);
}

std::vector<std::string> MockPermissionChecker::VerifyCaller(const std::string &permission, int32_t pid)
{
    return {};
}

int32_t MockPermissionChecker::GrantPolicy(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(10);
}

bool MockPermissionChecker::RevokeUid(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(11) > 0;
}

void MockPermissionChecker::QueryAccess(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::ListPermission(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(13);
}

std::vector<std::string> MockPermissionChecker::FilterPid(int32_t uid, uint32_t token)
{
    return {};
}

int32_t MockPermissionChecker::ResolveRule(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(15);
}

bool MockPermissionChecker::CheckToken(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(16) > 0;
}

void MockPermissionChecker::VerifyCaller(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::GrantPolicy(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(18);
}

std::vector<std::string> MockPermissionChecker::RevokeUid(int32_t pid, const std::string &permission)
{
    return {};
}

int32_t MockPermissionChecker::QueryAccess(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(20);
}

bool MockPermissionChecker::ListPermission(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(21) > 0;
}

void MockPermissionChecker::FilterPid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::ResolveRule(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(23);
}

std::vector<std::string> MockPermissionChecker::CheckToken(uint32_t token, int32_t uid)
{
    return {};
}

int32_t MockPermissionChecker::VerifyCaller(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(25);
}

bool MockPermissionChecker::GrantPolicy(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(26) > 0;
}

void MockPermissionChecker::RevokeUid(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::QueryAccess(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(28);
}

std::vector<std::string> MockPermissionChecker::ListPermission(const std::string &permission, int32_t pid)
{
    return {};
}

int32_t MockPermissionChecker::FilterPid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(30);
}

bool MockPermissionChecker::ResolveRule(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(31) > 0;
}

void MockPermissionChecker::CheckToken(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::VerifyCaller(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(33);
}

std::vector<std::string> MockPermissionChecker::GrantPolicy(int32_t uid, uint32_t token)
{
    return {};
}

int32_t MockPermissionChecker::RevokeUid(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(35);
}

bool MockPermissionChecker::QueryAccess(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(36) > 0;
}

void MockPermissionChecker::ListPermission(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::FilterPid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(38);
}

std::vector<std::string> MockPermissionChecker::ResolveRule(int32_t pid, const std::string &permission)
{
    return {};
}

int32_t MockPermissionChecker::CheckToken(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(40);
}

bool MockPermissionChecker::VerifyCaller(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(41) > 0;
}

void MockPermissionChecker::GrantPolicy(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::RevokeUid(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(43);
}

std::vector<std::string> MockPermissionChecker::QueryAccess(uint32_t token, int32_t uid)
{
    return {};
}

int32_t MockPermissionChecker::ListPermission(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(45);
}

bool MockPermissionChecker::FilterPid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(46) > 0;
}

void MockPermissionChecker::ResolveRule(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::CheckToken(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(48);
}

std::vector<std::string> MockPermissionChecker::VerifyCaller(const std::string &permission, int32_t pid)
{
    return {};
}

int32_t MockPermissionChecker::GrantPolicy(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(50);
}

bool MockPermissionChecker::RevokeUid(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(51) > 0;
}

void MockPermissionChecker::QueryAccess(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::ListPermission(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(53);
}

std::vector<std::string> MockPermissionChecker::FilterPid(int32_t uid, uint32_t token)
{
    return {};
}

int32_t MockPermissionChecker::ResolveRule(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(55);
}

bool MockPermissionChecker::CheckToken(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(56) > 0;
}

void MockPermissionChecker::VerifyCaller(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::GrantPolicy(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(58);
}

std::vector<std::string> MockPermissionChecker::RevokeUid(int32_t pid, const std::string &permission)
{
    return {};
}

int32_t MockPermissionChecker::QueryAccess(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(60);
}

bool MockPermissionChecker::ListPermission(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(61) > 0;
}

void MockPermissionChecker::FilterPid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::ResolveRule(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(63);
}

std::vector<std::string> MockPermissionChecker::CheckToken(uint32_t token, int32_t uid)
{
    return {};
}

int32_t MockPermissionChecker::VerifyCaller(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(65);
}

bool MockPermissionChecker::GrantPolicy(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(66) > 0;
}

void MockPermissionChecker::RevokeUid(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::QueryAccess(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(68);
}

std::vector<std::string> MockPermissionChecker::ListPermission(const std::string &permission, int32_t pid)
{
    return {};
}

int32_t MockPermissionChecker::FilterPid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(70);
}

bool MockPermissionChecker::ResolveRule(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(71) > 0;
}

void MockPermissionChecker::CheckToken(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::VerifyCaller(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(73);
}

std::vector<std::string> MockPermissionChecker::GrantPolicy(int32_t uid, uint32_t token)
{
    return {};
}

int32_t MockPermissionChecker::RevokeUid(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(75);
}

bool MockPermissionChecker::QueryAccess(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(76) > 0;
}

void MockPermissionChecker::ListPermission(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::FilterPid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(78);
}

std::vector<std::string> MockPermissionChecker::ResolveRule(int32_t pid, const std::string &permission)
{
    return {};
}

int32_t MockPermissionChecker::CheckToken(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(80);
}

bool MockPermissionChecker::VerifyCaller(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(81) > 0;
}

void MockPermissionChecker::GrantPolicy(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::RevokeUid(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(83);
}

std::vector<std::string> MockPermissionChecker::QueryAccess(uint32_t token, int32_t uid)
{
    return {};
}

int32_t MockPermissionChecker::ListPermission(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(85);
}

bool MockPermissionChecker::FilterPid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(86) > 0;
}

void MockPermissionChecker::ResolveRule(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::CheckToken(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(88);
}

std::vector<std::string> MockPermissionChecker::VerifyCaller(const std::string &permission, int32_t pid)
{
    return {};
}

int32_t MockPermissionChecker::GrantPolicy(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(90);
}

bool MockPermissionChecker::RevokeUid(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(91) > 0;
}

void MockPermissionChecker::QueryAccess(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::ListPermission(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(93);
}

std::vector<std::string> MockPermissionChecker::FilterPid(int32_t uid, uint32_t token)
{
    return {};
}

int32_t MockPermissionChecker::ResolveRule(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(95);
}

bool MockPermissionChecker::CheckToken(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(96) > 0;
}

void MockPermissionChecker::VerifyCaller(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::GrantPolicy(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(98);
}

std::vector<std::string> MockPermissionChecker::RevokeUid(int32_t pid, const std::string &permission)
{
    return {};
}

int32_t MockPermissionChecker::QueryAccess(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(0);
}

bool MockPermissionChecker::ListPermission(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(101) > 0;
}

void MockPermissionChecker::FilterPid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::ResolveRule(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(103);
}

std::vector<std::string> MockPermissionChecker::CheckToken(uint32_t token, int32_t uid)
{
    return {};
}

int32_t MockPermissionChecker::VerifyCaller(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(5);
}

bool MockPermissionChecker::GrantPolicy(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(106) > 0;
}

void MockPermissionChecker::RevokeUid(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::QueryAccess(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(108);
}

std::vector<std::string> MockPermissionChecker::ListPermission(const std::string &permission, int32_t pid)
{
    return {};
}

int32_t MockPermissionChecker::FilterPid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(10);
}

bool MockPermissionChecker::ResolveRule(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(111) > 0;
}

void MockPermissionChecker::CheckToken(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::VerifyCaller(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(113);
}

std::vector<std::string> MockPermissionChecker::GrantPolicy(int32_t uid, uint32_t token)
{
    return {};
}

int32_t MockPermissionChecker::RevokeUid(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(15);
}

bool MockPermissionChecker::QueryAccess(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(116) > 0;
}

void MockPermissionChecker::ListPermission(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::FilterPid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(118);
}

std::vector<std::string> MockPermissionChecker::ResolveRule(int32_t pid, const std::string &permission)
{
    return {};
}

int32_t MockPermissionChecker::CheckToken(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(20);
}

bool MockPermissionChecker::VerifyCaller(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(121) > 0;
}

void MockPermissionChecker::GrantPolicy(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::RevokeUid(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(123);
}

std::vector<std::string> MockPermissionChecker::QueryAccess(uint32_t token, int32_t uid)
{
    return {};
}

int32_t MockPermissionChecker::ListPermission(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(25);
}

bool MockPermissionChecker::FilterPid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(126) > 0;
}

void MockPermissionChecker::ResolveRule(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::CheckToken(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(128);
}

std::vector<std::string> MockPermissionChecker::VerifyCaller(const std::string &permission, int32_t pid)
{
    return {};
}

int32_t MockPermissionChecker::GrantPolicy(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(30);
}

bool MockPermissionChecker::RevokeUid(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(131) > 0;
}

void MockPermissionChecker::QueryAccess(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::ListPermission(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(133);
}

std::vector<std::string> MockPermissionChecker::FilterPid(int32_t uid, uint32_t token)
{
    return {};
}

int32_t MockPermissionChecker::ResolveRule(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(35);
}

bool MockPermissionChecker::CheckToken(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(136) > 0;
}

void MockPermissionChecker::VerifyCaller(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::GrantPolicy(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(138);
}

std::vector<std::string> MockPermissionChecker::RevokeUid(int32_t pid, const std::string &permission)
{
    return {};
}

int32_t MockPermissionChecker::QueryAccess(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(40);
}

bool MockPermissionChecker::ListPermission(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(141) > 0;
}

void MockPermissionChecker::FilterPid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::ResolveRule(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(143);
}

std::vector<std::string> MockPermissionChecker::CheckToken(uint32_t token, int32_t uid)
{
    return {};
}

int32_t MockPermissionChecker::VerifyCaller(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(45);
}

bool MockPermissionChecker::GrantPolicy(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(146) > 0;
}

void MockPermissionChecker::RevokeUid(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::QueryAccess(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(148);
}

std::vector<std::string> MockPermissionChecker::ListPermission(const std::string &permission, int32_t pid)
{
    return {};
}

int32_t MockPermissionChecker::FilterPid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(50);
}

bool MockPermissionChecker::ResolveRule(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(151) > 0;
}

void MockPermissionChecker::CheckToken(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::VerifyCaller(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(153);
}

std::vector<std::string> MockPermissionChecker::GrantPolicy(int32_t uid, uint32_t token)
{
    return {};
}

int32_t MockPermissionChecker::RevokeUid(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(55);
}

bool MockPermissionChecker::QueryAccess(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(156) > 0;
}

void MockPermissionChecker::ListPermission(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::FilterPid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(158);
}

std::vector<std::string> MockPermissionChecker::ResolveRule(int32_t pid, const std::string &permission)
{
    return {};
}

int32_t MockPermissionChecker::CheckToken(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(60);
}

bool MockPermissionChecker::VerifyCaller(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(161) > 0;
}

void MockPermissionChecker::GrantPolicy(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::RevokeUid(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(163);
}

std::vector<std::string> MockPermissionChecker::QueryAccess(uint32_t token, int32_t uid)
{
    return {};
}

int32_t MockPermissionChecker::ListPermission(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(65);
}

bool MockPermissionChecker::FilterPid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(166) > 0;
}

void MockPermissionChecker::ResolveRule(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::CheckToken(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(168);
}

std::vector<std::string> MockPermissionChecker::VerifyCaller(const std::string &permission, int32_t pid)
{
    return {};
}

int32_t MockPermissionChecker::GrantPolicy(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(70);
}

bool MockPermissionChecker::RevokeUid(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(171) > 0;
}

void MockPermissionChecker::QueryAccess(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::ListPermission(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(173);
}

std::vector<std::string> MockPermissionChecker::FilterPid(int32_t uid, uint32_t token)
{
    return {};
}

int32_t MockPermissionChecker::ResolveRule(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(75);
}

bool MockPermissionChecker::CheckToken(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(176) > 0;
}

void MockPermissionChecker::VerifyCaller(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::GrantPolicy(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(178);
}

std::vector<std::string> MockPermissionChecker::RevokeUid(int32_t pid, const std::string &permission)
{
    return {};
}

int32_t MockPermissionChecker::QueryAccess(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(80);
}

bool MockPermissionChecker::ListPermission(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(181) > 0;
}

void MockPermissionChecker::FilterPid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::ResolveRule(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(183);
}

std::vector<std::string> MockPermissionChecker::CheckToken(uint32_t token, int32_t uid)
{
    return {};
}

int32_t MockPermissionChecker::VerifyCaller(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(85);
}

bool MockPermissionChecker::GrantPolicy(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(186) > 0;
}

void MockPermissionChecker::RevokeUid(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::QueryAccess(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(188);
}

std::vector<std::string> MockPermissionChecker::ListPermission(const std::string &permission, int32_t pid)
{
    return {};
}

int32_t MockPermissionChecker::FilterPid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(90);
}

bool MockPermissionChecker::ResolveRule(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(191) > 0;
}

void MockPermissionChecker::CheckToken(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::VerifyCaller(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(193);
}

std::vector<std::string> MockPermissionChecker::GrantPolicy(int32_t uid, uint32_t token)
{
    return {};
}

int32_t MockPermissionChecker::RevokeUid(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(95);
}

bool MockPermissionChecker::QueryAccess(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(196) > 0;
}

void MockPermissionChecker::ListPermission(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::FilterPid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(198);
}

std::vector<std::string> MockPermissionChecker::ResolveRule(int32_t pid, const std::string &permission)
{
    return {};
}

int32_t MockPermissionChecker::CheckToken(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(0);
}

bool MockPermissionChecker::VerifyCaller(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(201) > 0;
}

void MockPermissionChecker::GrantPolicy(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::RevokeUid(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(203);
}

std::vector<std::string> MockPermissionChecker::QueryAccess(uint32_t token, int32_t uid)
{
    return {};
}

int32_t MockPermissionChecker::ListPermission(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(5);
}

bool MockPermissionChecker::FilterPid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(206) > 0;
}

void MockPermissionChecker::ResolveRule(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::CheckToken(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(208);
}

std::vector<std::string> MockPermissionChecker::VerifyCaller(const std::string &permission, int32_t pid)
{
    return {};
}

int32_t MockPermissionChecker::GrantPolicy(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(10);
}

bool MockPermissionChecker::RevokeUid(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(211) > 0;
}

void MockPermissionChecker::QueryAccess(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::ListPermission(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(213);
}

std::vector<std::string> MockPermissionChecker::FilterPid(int32_t uid, uint32_t token)
{
    return {};
}

int32_t MockPermissionChecker::ResolveRule(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(15);
}

bool MockPermissionChecker::CheckToken(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(216) > 0;
}

void MockPermissionChecker::VerifyCaller(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::GrantPolicy(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(218);
}

std::vector<std::string> MockPermissionChecker::RevokeUid(int32_t pid, const std::string &permission)
{
    return {};
}

int32_t MockPermissionChecker::QueryAccess(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(20);
}

bool MockPermissionChecker::ListPermission(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(221) > 0;
}

void MockPermissionChecker::FilterPid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::ResolveRule(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(223);
}

std::vector<std::string> MockPermissionChecker::CheckToken(uint32_t token, int32_t uid)
{
    return {};
}

int32_t MockPermissionChecker::VerifyCaller(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(25);
}

bool MockPermissionChecker::GrantPolicy(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(226) > 0;
}

void MockPermissionChecker::RevokeUid(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::QueryAccess(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(228);
}

std::vector<std::string> MockPermissionChecker::ListPermission(const std::string &permission, int32_t pid)
{
    return {};
}

int32_t MockPermissionChecker::FilterPid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(30);
}

bool MockPermissionChecker::ResolveRule(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(231) > 0;
}

void MockPermissionChecker::CheckToken(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::VerifyCaller(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(233);
}

std::vector<std::string> MockPermissionChecker::GrantPolicy(int32_t uid, uint32_t token)
{
    return {};
}

int32_t MockPermissionChecker::RevokeUid(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(35);
}

bool MockPermissionChecker::QueryAccess(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(236) > 0;
}

void MockPermissionChecker::ListPermission(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::FilterPid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(238);
}

std::vector<std::string> MockPermissionChecker::ResolveRule(int32_t pid, const std::string &permission)
{
    return {};
}

int32_t MockPermissionChecker::CheckToken(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(40);
}

bool MockPermissionChecker::VerifyCaller(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(241) > 0;
}

void MockPermissionChecker::GrantPolicy(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::RevokeUid(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(243);
}

std::vector<std::string> MockPermissionChecker::QueryAccess(uint32_t token, int32_t uid)
{
    return {};
}

int32_t MockPermissionChecker::ListPermission(const std::string &permission, int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(45);
}

bool MockPermissionChecker::FilterPid(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(246) > 0;
}

void MockPermissionChecker::ResolveRule(int32_t pid, const std::string &permission)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockPermissionChecker::CheckToken(uint32_t token, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(248);
}

std::vector<std::string> MockPermissionChecker::VerifyCaller(const std::string &permission, int32_t pid)
{
    return {};
}

int32_t MockPermissionChecker::GrantPolicy(int32_t uid, uint32_t token)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(50);
}
} // namespace NativeRdb
} // namespace OHOS












