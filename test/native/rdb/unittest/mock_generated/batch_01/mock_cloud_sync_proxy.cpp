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

#include "mock_cloud_sync_proxy.h"
#include <optional>
#include <list>
#include <shared_mutex>
#include <vector>
#include <map>
#include <memory>
#include <functional>
#include <atomic>
#include "rdb_errno.h"
#include "logger.h"

namespace OHOS {
namespace CloudData {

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

#include "uri.h"

namespace OHOS {
Uri::Uri(const std::string &uriString)
    : uriString_(uriString), port_(-1), cachedSsi_(std::string::npos), cachedFsi_(std::string::npos)
{
}

Uri::~Uri() {}

std::string Uri::GetScheme()
{
    return scheme_;
}

std::string Uri::GetSchemeSpecificPart()
{
    return ssp_;
}

std::string Uri::GetAuthority()
{
    return authority_;
}

std::string Uri::GetHost()
{
    return host_;
}

int Uri::GetPort()
{
    return port_;
}

std::string Uri::GetUserInfo()
{
    return userInfo_;
}

std::string Uri::GetQuery()
{
    return query_;
}

std::string Uri::GetPath()
{
    return path_;
}

void Uri::GetPathSegments(std::vector<std::string> &segments)
{
    segments.clear();
}

std::string Uri::GetFragment()
{
    return fragment_;
}

bool Uri::IsHierarchical()
{
    return false;
}

bool Uri::IsAbsolute()
{
    return !scheme_.empty();
}

bool Uri::IsRelative()
{
    return scheme_.empty();
}

bool Uri::Equals(const Uri &other) const
{
    return uriString_ == other.uriString_;
}

int Uri::CompareTo(const Uri &other) const
{
    return uriString_.compare(other.uriString_);
}

std::string Uri::ToString() const
{
    return uriString_;
}

bool Uri::operator==(const Uri &other) const
{
    return Equals(other);
}

#ifndef CROSS_PLATFORM
bool Uri::Marshalling(Parcel &parcel) const
{
    return true;
}

Uri *Uri::Unmarshalling(Parcel &parcel)
{
    return new Uri("");
}

int32_t MockCloudSyncProxy::SyncAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(0);
}

bool MockCloudSyncProxy::PullSharedTable(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(1) > 0;
}

void MockCloudSyncProxy::PushPriority(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::UploadData(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[3];
}

uint64_t MockCloudSyncProxy::DownloadExtension(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(4);
}

int32_t MockCloudSyncProxy::NotifyCloud(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(5);
}

bool MockCloudSyncProxy::RegisterSchema(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(6) > 0;
}

void MockCloudSyncProxy::UnregisterContainer(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::SyncAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[8];
}

uint64_t MockCloudSyncProxy::PullSharedTable(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(9);
}

int32_t MockCloudSyncProxy::PushPriority(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(10);
}

bool MockCloudSyncProxy::UploadData(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(11) > 0;
}

void MockCloudSyncProxy::DownloadExtension(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::NotifyCloud(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[13];
}

uint64_t MockCloudSyncProxy::RegisterSchema(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(14);
}

int32_t MockCloudSyncProxy::UnregisterContainer(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(15);
}

bool MockCloudSyncProxy::SyncAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(16) > 0;
}

void MockCloudSyncProxy::PullSharedTable(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::PushPriority(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[18];
}

uint64_t MockCloudSyncProxy::UploadData(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(19);
}

int32_t MockCloudSyncProxy::DownloadExtension(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(20);
}

bool MockCloudSyncProxy::NotifyCloud(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(21) > 0;
}

void MockCloudSyncProxy::RegisterSchema(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::UnregisterContainer(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[23];
}

uint64_t MockCloudSyncProxy::SyncAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(24);
}

int32_t MockCloudSyncProxy::PullSharedTable(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(25);
}

bool MockCloudSyncProxy::PushPriority(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(26) > 0;
}

void MockCloudSyncProxy::UploadData(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::DownloadExtension(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[28];
}

uint64_t MockCloudSyncProxy::NotifyCloud(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(29);
}

int32_t MockCloudSyncProxy::RegisterSchema(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(30);
}

bool MockCloudSyncProxy::UnregisterContainer(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(31) > 0;
}

void MockCloudSyncProxy::SyncAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::PullSharedTable(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[33];
}

uint64_t MockCloudSyncProxy::PushPriority(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(34);
}

int32_t MockCloudSyncProxy::UploadData(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(35);
}

bool MockCloudSyncProxy::DownloadExtension(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(36) > 0;
}

void MockCloudSyncProxy::NotifyCloud(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::RegisterSchema(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[38];
}

uint64_t MockCloudSyncProxy::UnregisterContainer(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(39);
}

int32_t MockCloudSyncProxy::SyncAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(40);
}

bool MockCloudSyncProxy::PullSharedTable(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(41) > 0;
}

void MockCloudSyncProxy::PushPriority(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::UploadData(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[43];
}

uint64_t MockCloudSyncProxy::DownloadExtension(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(44);
}

int32_t MockCloudSyncProxy::NotifyCloud(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(45);
}

bool MockCloudSyncProxy::RegisterSchema(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(46) > 0;
}

void MockCloudSyncProxy::UnregisterContainer(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::SyncAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[48];
}

uint64_t MockCloudSyncProxy::PullSharedTable(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(49);
}

int32_t MockCloudSyncProxy::PushPriority(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(50);
}

bool MockCloudSyncProxy::UploadData(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(51) > 0;
}

void MockCloudSyncProxy::DownloadExtension(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::NotifyCloud(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[53];
}

uint64_t MockCloudSyncProxy::RegisterSchema(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(54);
}

int32_t MockCloudSyncProxy::UnregisterContainer(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(55);
}

bool MockCloudSyncProxy::SyncAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(56) > 0;
}

void MockCloudSyncProxy::PullSharedTable(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::PushPriority(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[58];
}

uint64_t MockCloudSyncProxy::UploadData(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(59);
}

int32_t MockCloudSyncProxy::DownloadExtension(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(60);
}

bool MockCloudSyncProxy::NotifyCloud(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(61) > 0;
}

void MockCloudSyncProxy::RegisterSchema(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::UnregisterContainer(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[63];
}

uint64_t MockCloudSyncProxy::SyncAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(64);
}

int32_t MockCloudSyncProxy::PullSharedTable(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(65);
}

bool MockCloudSyncProxy::PushPriority(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(66) > 0;
}

void MockCloudSyncProxy::UploadData(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::DownloadExtension(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[68];
}

uint64_t MockCloudSyncProxy::NotifyCloud(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(69);
}

int32_t MockCloudSyncProxy::RegisterSchema(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(70);
}

bool MockCloudSyncProxy::UnregisterContainer(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(71) > 0;
}

void MockCloudSyncProxy::SyncAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::PullSharedTable(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[73];
}

uint64_t MockCloudSyncProxy::PushPriority(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(74);
}

int32_t MockCloudSyncProxy::UploadData(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(75);
}

bool MockCloudSyncProxy::DownloadExtension(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(76) > 0;
}

void MockCloudSyncProxy::NotifyCloud(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::RegisterSchema(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[78];
}

uint64_t MockCloudSyncProxy::UnregisterContainer(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(79);
}

int32_t MockCloudSyncProxy::SyncAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(80);
}

bool MockCloudSyncProxy::PullSharedTable(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(81) > 0;
}

void MockCloudSyncProxy::PushPriority(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::UploadData(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[83];
}

uint64_t MockCloudSyncProxy::DownloadExtension(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(84);
}

int32_t MockCloudSyncProxy::NotifyCloud(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(85);
}

bool MockCloudSyncProxy::RegisterSchema(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(86) > 0;
}

void MockCloudSyncProxy::UnregisterContainer(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::SyncAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[88];
}

uint64_t MockCloudSyncProxy::PullSharedTable(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(89);
}

int32_t MockCloudSyncProxy::PushPriority(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(90);
}

bool MockCloudSyncProxy::UploadData(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(91) > 0;
}

void MockCloudSyncProxy::DownloadExtension(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::NotifyCloud(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[93];
}

uint64_t MockCloudSyncProxy::RegisterSchema(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(94);
}

int32_t MockCloudSyncProxy::UnregisterContainer(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(95);
}

bool MockCloudSyncProxy::SyncAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(96) > 0;
}

void MockCloudSyncProxy::PullSharedTable(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::PushPriority(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[98];
}

uint64_t MockCloudSyncProxy::UploadData(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(99);
}

int32_t MockCloudSyncProxy::DownloadExtension(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(0);
}

bool MockCloudSyncProxy::NotifyCloud(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(101) > 0;
}

void MockCloudSyncProxy::RegisterSchema(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::UnregisterContainer(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[103];
}

uint64_t MockCloudSyncProxy::SyncAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(104);
}

int32_t MockCloudSyncProxy::PullSharedTable(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(5);
}

bool MockCloudSyncProxy::PushPriority(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(106) > 0;
}

void MockCloudSyncProxy::UploadData(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::DownloadExtension(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[108];
}

uint64_t MockCloudSyncProxy::NotifyCloud(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(109);
}

int32_t MockCloudSyncProxy::RegisterSchema(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(10);
}

bool MockCloudSyncProxy::UnregisterContainer(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(111) > 0;
}

void MockCloudSyncProxy::SyncAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::PullSharedTable(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[113];
}

uint64_t MockCloudSyncProxy::PushPriority(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(114);
}

int32_t MockCloudSyncProxy::UploadData(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(15);
}

bool MockCloudSyncProxy::DownloadExtension(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(116) > 0;
}

void MockCloudSyncProxy::NotifyCloud(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::RegisterSchema(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[118];
}

uint64_t MockCloudSyncProxy::UnregisterContainer(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(119);
}

int32_t MockCloudSyncProxy::SyncAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(20);
}

bool MockCloudSyncProxy::PullSharedTable(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(121) > 0;
}

void MockCloudSyncProxy::PushPriority(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::UploadData(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[123];
}

uint64_t MockCloudSyncProxy::DownloadExtension(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(124);
}

int32_t MockCloudSyncProxy::NotifyCloud(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(25);
}

bool MockCloudSyncProxy::RegisterSchema(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(126) > 0;
}

void MockCloudSyncProxy::UnregisterContainer(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::SyncAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[128];
}

uint64_t MockCloudSyncProxy::PullSharedTable(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(129);
}

int32_t MockCloudSyncProxy::PushPriority(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(30);
}

bool MockCloudSyncProxy::UploadData(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(131) > 0;
}

void MockCloudSyncProxy::DownloadExtension(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::NotifyCloud(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[133];
}

uint64_t MockCloudSyncProxy::RegisterSchema(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(134);
}

int32_t MockCloudSyncProxy::UnregisterContainer(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(35);
}

bool MockCloudSyncProxy::SyncAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(136) > 0;
}

void MockCloudSyncProxy::PullSharedTable(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::PushPriority(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[138];
}

uint64_t MockCloudSyncProxy::UploadData(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(139);
}

int32_t MockCloudSyncProxy::DownloadExtension(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(40);
}

bool MockCloudSyncProxy::NotifyCloud(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(141) > 0;
}

void MockCloudSyncProxy::RegisterSchema(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::UnregisterContainer(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[143];
}

uint64_t MockCloudSyncProxy::SyncAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(144);
}

int32_t MockCloudSyncProxy::PullSharedTable(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(45);
}

bool MockCloudSyncProxy::PushPriority(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(146) > 0;
}

void MockCloudSyncProxy::UploadData(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::DownloadExtension(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[148];
}

uint64_t MockCloudSyncProxy::NotifyCloud(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(149);
}

int32_t MockCloudSyncProxy::RegisterSchema(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(50);
}

bool MockCloudSyncProxy::UnregisterContainer(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(151) > 0;
}

void MockCloudSyncProxy::SyncAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::PullSharedTable(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[153];
}

uint64_t MockCloudSyncProxy::PushPriority(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(154);
}

int32_t MockCloudSyncProxy::UploadData(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(55);
}

bool MockCloudSyncProxy::DownloadExtension(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(156) > 0;
}

void MockCloudSyncProxy::NotifyCloud(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::RegisterSchema(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[158];
}

uint64_t MockCloudSyncProxy::UnregisterContainer(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(159);
}

int32_t MockCloudSyncProxy::SyncAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(60);
}

bool MockCloudSyncProxy::PullSharedTable(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(161) > 0;
}

void MockCloudSyncProxy::PushPriority(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::UploadData(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[163];
}

uint64_t MockCloudSyncProxy::DownloadExtension(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(164);
}

int32_t MockCloudSyncProxy::NotifyCloud(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(65);
}

bool MockCloudSyncProxy::RegisterSchema(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(166) > 0;
}

void MockCloudSyncProxy::UnregisterContainer(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::SyncAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[168];
}

uint64_t MockCloudSyncProxy::PullSharedTable(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(169);
}

int32_t MockCloudSyncProxy::PushPriority(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(70);
}

bool MockCloudSyncProxy::UploadData(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(171) > 0;
}

void MockCloudSyncProxy::DownloadExtension(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::NotifyCloud(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[173];
}

uint64_t MockCloudSyncProxy::RegisterSchema(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(174);
}

int32_t MockCloudSyncProxy::UnregisterContainer(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(75);
}

bool MockCloudSyncProxy::SyncAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(176) > 0;
}

void MockCloudSyncProxy::PullSharedTable(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::PushPriority(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[178];
}

uint64_t MockCloudSyncProxy::UploadData(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(179);
}

int32_t MockCloudSyncProxy::DownloadExtension(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(80);
}

bool MockCloudSyncProxy::NotifyCloud(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(181) > 0;
}

void MockCloudSyncProxy::RegisterSchema(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::UnregisterContainer(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[183];
}

uint64_t MockCloudSyncProxy::SyncAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(184);
}

int32_t MockCloudSyncProxy::PullSharedTable(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(85);
}

bool MockCloudSyncProxy::PushPriority(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(186) > 0;
}

void MockCloudSyncProxy::UploadData(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::DownloadExtension(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[188];
}

uint64_t MockCloudSyncProxy::NotifyCloud(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(189);
}

int32_t MockCloudSyncProxy::RegisterSchema(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(90);
}

bool MockCloudSyncProxy::UnregisterContainer(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(191) > 0;
}

void MockCloudSyncProxy::SyncAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::PullSharedTable(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[193];
}

uint64_t MockCloudSyncProxy::PushPriority(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(194);
}

int32_t MockCloudSyncProxy::UploadData(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(95);
}

bool MockCloudSyncProxy::DownloadExtension(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(196) > 0;
}

void MockCloudSyncProxy::NotifyCloud(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::RegisterSchema(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[198];
}

uint64_t MockCloudSyncProxy::UnregisterContainer(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(199);
}

int32_t MockCloudSyncProxy::SyncAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(0);
}

bool MockCloudSyncProxy::PullSharedTable(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(201) > 0;
}

void MockCloudSyncProxy::PushPriority(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::UploadData(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[203];
}

uint64_t MockCloudSyncProxy::DownloadExtension(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(204);
}

int32_t MockCloudSyncProxy::NotifyCloud(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(5);
}

bool MockCloudSyncProxy::RegisterSchema(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(206) > 0;
}

void MockCloudSyncProxy::UnregisterContainer(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::SyncAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[208];
}

uint64_t MockCloudSyncProxy::PullSharedTable(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(209);
}

int32_t MockCloudSyncProxy::PushPriority(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(10);
}

bool MockCloudSyncProxy::UploadData(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(211) > 0;
}

void MockCloudSyncProxy::DownloadExtension(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::NotifyCloud(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[213];
}

uint64_t MockCloudSyncProxy::RegisterSchema(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(214);
}

int32_t MockCloudSyncProxy::UnregisterContainer(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(15);
}

bool MockCloudSyncProxy::SyncAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(216) > 0;
}

void MockCloudSyncProxy::PullSharedTable(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::PushPriority(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[218];
}

uint64_t MockCloudSyncProxy::UploadData(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(219);
}

int32_t MockCloudSyncProxy::DownloadExtension(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(20);
}

bool MockCloudSyncProxy::NotifyCloud(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(221) > 0;
}

void MockCloudSyncProxy::RegisterSchema(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::UnregisterContainer(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[223];
}

uint64_t MockCloudSyncProxy::SyncAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(224);
}

int32_t MockCloudSyncProxy::PullSharedTable(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(25);
}

bool MockCloudSyncProxy::PushPriority(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(226) > 0;
}

void MockCloudSyncProxy::UploadData(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::DownloadExtension(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[228];
}

uint64_t MockCloudSyncProxy::NotifyCloud(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(229);
}

int32_t MockCloudSyncProxy::RegisterSchema(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(30);
}

bool MockCloudSyncProxy::UnregisterContainer(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(231) > 0;
}

void MockCloudSyncProxy::SyncAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudSyncProxy::PullSharedTable(const std::string &table, bool force)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[233];
}

uint64_t MockCloudSyncProxy::PushPriority(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(234);
}

int32_t MockCloudSyncProxy::UploadData(bool force, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(35);
}

bool MockCloudSyncProxy::DownloadExtension(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(236) > 0;
}
} // namespace CloudData
} // namespace OHOS




