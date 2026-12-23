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

#include "mock_cloud_data_store.h"
#include <functional>
#include <atomic>
#include <vector>
#include <algorithm>
#include <queue>
#include <map>
#include <shared_mutex>
#include <string>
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

int32_t MockCloudDataStore::FetchAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(0);
}

bool MockCloudDataStore::PushDevice(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(1) > 0;
}

void MockCloudDataStore::MergePolicy(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::SplitSchema(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[3];
}

uint64_t MockCloudDataStore::CleanPath(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(4);
}

size_t MockCloudDataStore::StatsRecord(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(5);
}

int32_t MockCloudDataStore::ProbeGid(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(6);
}

bool MockCloudDataStore::InitTimestamp(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(7) > 0;
}

void MockCloudDataStore::FetchAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::PushDevice(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[9];
}

uint64_t MockCloudDataStore::MergePolicy(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(10);
}

size_t MockCloudDataStore::SplitSchema(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(11);
}

int32_t MockCloudDataStore::CleanPath(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(12);
}

bool MockCloudDataStore::StatsRecord(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(13) > 0;
}

void MockCloudDataStore::ProbeGid(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::InitTimestamp(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[15];
}

uint64_t MockCloudDataStore::FetchAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(16);
}

size_t MockCloudDataStore::PushDevice(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(17);
}

int32_t MockCloudDataStore::MergePolicy(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(18);
}

bool MockCloudDataStore::SplitSchema(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(19) > 0;
}

void MockCloudDataStore::CleanPath(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::StatsRecord(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[21];
}

uint64_t MockCloudDataStore::ProbeGid(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(22);
}

size_t MockCloudDataStore::InitTimestamp(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(23);
}

int32_t MockCloudDataStore::FetchAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(24);
}

bool MockCloudDataStore::PushDevice(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(25) > 0;
}

void MockCloudDataStore::MergePolicy(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::SplitSchema(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[27];
}

uint64_t MockCloudDataStore::CleanPath(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(28);
}

size_t MockCloudDataStore::StatsRecord(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(29);
}

int32_t MockCloudDataStore::ProbeGid(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(30);
}

bool MockCloudDataStore::InitTimestamp(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(31) > 0;
}

void MockCloudDataStore::FetchAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::PushDevice(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[33];
}

uint64_t MockCloudDataStore::MergePolicy(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(34);
}

size_t MockCloudDataStore::SplitSchema(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(35);
}

int32_t MockCloudDataStore::CleanPath(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(36);
}

bool MockCloudDataStore::StatsRecord(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(37) > 0;
}

void MockCloudDataStore::ProbeGid(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::InitTimestamp(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[39];
}

uint64_t MockCloudDataStore::FetchAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(40);
}

size_t MockCloudDataStore::PushDevice(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(41);
}

int32_t MockCloudDataStore::MergePolicy(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(42);
}

bool MockCloudDataStore::SplitSchema(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(43) > 0;
}

void MockCloudDataStore::CleanPath(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::StatsRecord(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[45];
}

uint64_t MockCloudDataStore::ProbeGid(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(46);
}

size_t MockCloudDataStore::InitTimestamp(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(47);
}

int32_t MockCloudDataStore::FetchAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(48);
}

bool MockCloudDataStore::PushDevice(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(49) > 0;
}

void MockCloudDataStore::MergePolicy(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::SplitSchema(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[51];
}

uint64_t MockCloudDataStore::CleanPath(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(52);
}

size_t MockCloudDataStore::StatsRecord(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(53);
}

int32_t MockCloudDataStore::ProbeGid(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(54);
}

bool MockCloudDataStore::InitTimestamp(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(55) > 0;
}

void MockCloudDataStore::FetchAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::PushDevice(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[57];
}

uint64_t MockCloudDataStore::MergePolicy(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(58);
}

size_t MockCloudDataStore::SplitSchema(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(59);
}

int32_t MockCloudDataStore::CleanPath(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(60);
}

bool MockCloudDataStore::StatsRecord(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(61) > 0;
}

void MockCloudDataStore::ProbeGid(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::InitTimestamp(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[63];
}

uint64_t MockCloudDataStore::FetchAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(64);
}

size_t MockCloudDataStore::PushDevice(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(65);
}

int32_t MockCloudDataStore::MergePolicy(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(66);
}

bool MockCloudDataStore::SplitSchema(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(67) > 0;
}

void MockCloudDataStore::CleanPath(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::StatsRecord(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[69];
}

uint64_t MockCloudDataStore::ProbeGid(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(70);
}

size_t MockCloudDataStore::InitTimestamp(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(71);
}

int32_t MockCloudDataStore::FetchAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(72);
}

bool MockCloudDataStore::PushDevice(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(73) > 0;
}

void MockCloudDataStore::MergePolicy(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::SplitSchema(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[75];
}

uint64_t MockCloudDataStore::CleanPath(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(76);
}

size_t MockCloudDataStore::StatsRecord(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(77);
}

int32_t MockCloudDataStore::ProbeGid(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(78);
}

bool MockCloudDataStore::InitTimestamp(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(79) > 0;
}

void MockCloudDataStore::FetchAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::PushDevice(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[81];
}

uint64_t MockCloudDataStore::MergePolicy(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(82);
}

size_t MockCloudDataStore::SplitSchema(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(83);
}

int32_t MockCloudDataStore::CleanPath(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(84);
}

bool MockCloudDataStore::StatsRecord(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(85) > 0;
}

void MockCloudDataStore::ProbeGid(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::InitTimestamp(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[87];
}

uint64_t MockCloudDataStore::FetchAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(88);
}

size_t MockCloudDataStore::PushDevice(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(89);
}

int32_t MockCloudDataStore::MergePolicy(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(90);
}

bool MockCloudDataStore::SplitSchema(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(91) > 0;
}

void MockCloudDataStore::CleanPath(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::StatsRecord(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[93];
}

uint64_t MockCloudDataStore::ProbeGid(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(94);
}

size_t MockCloudDataStore::InitTimestamp(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(95);
}

int32_t MockCloudDataStore::FetchAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(96);
}

bool MockCloudDataStore::PushDevice(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(97) > 0;
}

void MockCloudDataStore::MergePolicy(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::SplitSchema(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[99];
}

uint64_t MockCloudDataStore::CleanPath(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(100);
}

size_t MockCloudDataStore::StatsRecord(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(101);
}

int32_t MockCloudDataStore::ProbeGid(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(2);
}

bool MockCloudDataStore::InitTimestamp(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(103) > 0;
}

void MockCloudDataStore::FetchAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::PushDevice(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[105];
}

uint64_t MockCloudDataStore::MergePolicy(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(106);
}

size_t MockCloudDataStore::SplitSchema(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(107);
}

int32_t MockCloudDataStore::CleanPath(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(8);
}

bool MockCloudDataStore::StatsRecord(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(109) > 0;
}

void MockCloudDataStore::ProbeGid(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::InitTimestamp(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[111];
}

uint64_t MockCloudDataStore::FetchAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(112);
}

size_t MockCloudDataStore::PushDevice(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(113);
}

int32_t MockCloudDataStore::MergePolicy(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(14);
}

bool MockCloudDataStore::SplitSchema(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(115) > 0;
}

void MockCloudDataStore::CleanPath(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::StatsRecord(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[117];
}

uint64_t MockCloudDataStore::ProbeGid(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(118);
}

size_t MockCloudDataStore::InitTimestamp(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(119);
}

int32_t MockCloudDataStore::FetchAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(20);
}

bool MockCloudDataStore::PushDevice(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(121) > 0;
}

void MockCloudDataStore::MergePolicy(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::SplitSchema(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[123];
}

uint64_t MockCloudDataStore::CleanPath(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(124);
}

size_t MockCloudDataStore::StatsRecord(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(125);
}

int32_t MockCloudDataStore::ProbeGid(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(26);
}

bool MockCloudDataStore::InitTimestamp(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(127) > 0;
}

void MockCloudDataStore::FetchAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::PushDevice(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[129];
}

uint64_t MockCloudDataStore::MergePolicy(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(130);
}

size_t MockCloudDataStore::SplitSchema(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(131);
}

int32_t MockCloudDataStore::CleanPath(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(32);
}

bool MockCloudDataStore::StatsRecord(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(133) > 0;
}

void MockCloudDataStore::ProbeGid(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::InitTimestamp(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[135];
}

uint64_t MockCloudDataStore::FetchAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(136);
}

size_t MockCloudDataStore::PushDevice(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(137);
}

int32_t MockCloudDataStore::MergePolicy(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(38);
}

bool MockCloudDataStore::SplitSchema(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(139) > 0;
}

void MockCloudDataStore::CleanPath(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::StatsRecord(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[141];
}

uint64_t MockCloudDataStore::ProbeGid(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(142);
}

size_t MockCloudDataStore::InitTimestamp(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(143);
}

int32_t MockCloudDataStore::FetchAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(44);
}

bool MockCloudDataStore::PushDevice(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(145) > 0;
}

void MockCloudDataStore::MergePolicy(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::SplitSchema(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[147];
}

uint64_t MockCloudDataStore::CleanPath(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(148);
}

size_t MockCloudDataStore::StatsRecord(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(149);
}

int32_t MockCloudDataStore::ProbeGid(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(50);
}

bool MockCloudDataStore::InitTimestamp(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(151) > 0;
}

void MockCloudDataStore::FetchAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::PushDevice(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[153];
}

uint64_t MockCloudDataStore::MergePolicy(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(154);
}

size_t MockCloudDataStore::SplitSchema(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(155);
}

int32_t MockCloudDataStore::CleanPath(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(56);
}

bool MockCloudDataStore::StatsRecord(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(157) > 0;
}

void MockCloudDataStore::ProbeGid(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::InitTimestamp(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[159];
}

uint64_t MockCloudDataStore::FetchAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(160);
}

size_t MockCloudDataStore::PushDevice(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(161);
}

int32_t MockCloudDataStore::MergePolicy(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(62);
}

bool MockCloudDataStore::SplitSchema(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(163) > 0;
}

void MockCloudDataStore::CleanPath(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::StatsRecord(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[165];
}

uint64_t MockCloudDataStore::ProbeGid(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(166);
}

size_t MockCloudDataStore::InitTimestamp(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(167);
}

int32_t MockCloudDataStore::FetchAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(68);
}

bool MockCloudDataStore::PushDevice(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(169) > 0;
}

void MockCloudDataStore::MergePolicy(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::SplitSchema(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[171];
}

uint64_t MockCloudDataStore::CleanPath(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(172);
}

size_t MockCloudDataStore::StatsRecord(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(173);
}

int32_t MockCloudDataStore::ProbeGid(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(74);
}

bool MockCloudDataStore::InitTimestamp(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(175) > 0;
}

void MockCloudDataStore::FetchAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::PushDevice(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[177];
}

uint64_t MockCloudDataStore::MergePolicy(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(178);
}

size_t MockCloudDataStore::SplitSchema(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(179);
}

int32_t MockCloudDataStore::CleanPath(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(80);
}

bool MockCloudDataStore::StatsRecord(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(181) > 0;
}

void MockCloudDataStore::ProbeGid(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::InitTimestamp(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[183];
}

uint64_t MockCloudDataStore::FetchAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(184);
}

size_t MockCloudDataStore::PushDevice(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(185);
}

int32_t MockCloudDataStore::MergePolicy(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(86);
}

bool MockCloudDataStore::SplitSchema(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(187) > 0;
}

void MockCloudDataStore::CleanPath(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::StatsRecord(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[189];
}

uint64_t MockCloudDataStore::ProbeGid(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(190);
}

size_t MockCloudDataStore::InitTimestamp(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(191);
}

int32_t MockCloudDataStore::FetchAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(92);
}

bool MockCloudDataStore::PushDevice(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(193) > 0;
}

void MockCloudDataStore::MergePolicy(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::SplitSchema(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[195];
}

uint64_t MockCloudDataStore::CleanPath(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(196);
}

size_t MockCloudDataStore::StatsRecord(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(197);
}

int32_t MockCloudDataStore::ProbeGid(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(98);
}

bool MockCloudDataStore::InitTimestamp(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(199) > 0;
}

void MockCloudDataStore::FetchAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::PushDevice(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[201];
}

uint64_t MockCloudDataStore::MergePolicy(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(202);
}

size_t MockCloudDataStore::SplitSchema(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(203);
}

int32_t MockCloudDataStore::CleanPath(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(4);
}

bool MockCloudDataStore::StatsRecord(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(205) > 0;
}

void MockCloudDataStore::ProbeGid(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::InitTimestamp(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[207];
}

uint64_t MockCloudDataStore::FetchAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(208);
}

size_t MockCloudDataStore::PushDevice(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(209);
}

int32_t MockCloudDataStore::MergePolicy(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(10);
}

bool MockCloudDataStore::SplitSchema(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(211) > 0;
}

void MockCloudDataStore::CleanPath(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::StatsRecord(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[213];
}

uint64_t MockCloudDataStore::ProbeGid(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(214);
}

size_t MockCloudDataStore::InitTimestamp(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(215);
}

int32_t MockCloudDataStore::FetchAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(16);
}

bool MockCloudDataStore::PushDevice(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(217) > 0;
}

void MockCloudDataStore::MergePolicy(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::SplitSchema(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[219];
}

uint64_t MockCloudDataStore::CleanPath(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(220);
}

size_t MockCloudDataStore::StatsRecord(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(221);
}

int32_t MockCloudDataStore::ProbeGid(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(22);
}

bool MockCloudDataStore::InitTimestamp(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(223) > 0;
}

void MockCloudDataStore::FetchAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::PushDevice(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[225];
}

uint64_t MockCloudDataStore::MergePolicy(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(226);
}

size_t MockCloudDataStore::SplitSchema(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(227);
}

int32_t MockCloudDataStore::CleanPath(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(28);
}

bool MockCloudDataStore::StatsRecord(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(229) > 0;
}

void MockCloudDataStore::ProbeGid(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::InitTimestamp(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[231];
}

uint64_t MockCloudDataStore::FetchAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(232);
}

size_t MockCloudDataStore::PushDevice(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(233);
}

int32_t MockCloudDataStore::MergePolicy(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(34);
}

bool MockCloudDataStore::SplitSchema(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(235) > 0;
}

void MockCloudDataStore::CleanPath(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::StatsRecord(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[237];
}

uint64_t MockCloudDataStore::ProbeGid(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(238);
}

size_t MockCloudDataStore::InitTimestamp(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(239);
}

int32_t MockCloudDataStore::FetchAsset(const std::string &gid, int32_t mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(40);
}

bool MockCloudDataStore::PushDevice(const std::string &table, uint32_t seq)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(241) > 0;
}

void MockCloudDataStore::MergePolicy(int32_t mode, const std::string &gid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockCloudDataStore::SplitSchema(uint32_t seq, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[243];
}
} // namespace CloudData
} // namespace OHOS












