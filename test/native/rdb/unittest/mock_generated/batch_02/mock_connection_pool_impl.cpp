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

#include "mock_connection_pool_impl.h"
#include <map>
#include <mutex>
#include <atomic>
#include <chrono>
#include <vector>
#include <queue>
#include <unordered_map>
#include <algorithm>
#include "rdb_errno.h"
#include "logger.h"

namespace OHOS {
namespace NativeRdb {

// Copyright (c) 2026 Huawei Device Co., Ltd.
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "ani_base_context.h"

namespace OHOS {
namespace AbilityRuntime {
namespace AniBaseContext {
// Mock implementation for host build
void Initialize() {}
}
}
}


int32_t MockConnectionPoolImpl::AcquirePool(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(0);
}

bool MockConnectionPoolImpl::ReleaseStatement(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(1) > 0;
}

sptr<Connection> MockConnectionPoolImpl::CreateSnapshot(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::DestroyReader(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::AttachCursor(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(4);
}

int32_t MockConnectionPoolImpl::DetachConnection(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(5);
}

bool MockConnectionPoolImpl::BeginWriter(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(6) > 0;
}

sptr<Connection> MockConnectionPoolImpl::CommitLock(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::AcquirePool(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::ReleaseStatement(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(9);
}

int32_t MockConnectionPoolImpl::CreateSnapshot(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(10);
}

bool MockConnectionPoolImpl::DestroyReader(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(11) > 0;
}

sptr<Connection> MockConnectionPoolImpl::AttachCursor(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::DetachConnection(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::BeginWriter(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(14);
}

int32_t MockConnectionPoolImpl::CommitLock(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(15);
}

bool MockConnectionPoolImpl::AcquirePool(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(16) > 0;
}

sptr<Connection> MockConnectionPoolImpl::ReleaseStatement(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::CreateSnapshot(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::DestroyReader(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(19);
}

int32_t MockConnectionPoolImpl::AttachCursor(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(20);
}

bool MockConnectionPoolImpl::DetachConnection(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(21) > 0;
}

sptr<Connection> MockConnectionPoolImpl::BeginWriter(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::CommitLock(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::AcquirePool(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(24);
}

int32_t MockConnectionPoolImpl::ReleaseStatement(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(25);
}

bool MockConnectionPoolImpl::CreateSnapshot(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(26) > 0;
}

sptr<Connection> MockConnectionPoolImpl::DestroyReader(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::AttachCursor(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::DetachConnection(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(29);
}

int32_t MockConnectionPoolImpl::BeginWriter(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(30);
}

bool MockConnectionPoolImpl::CommitLock(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(31) > 0;
}

sptr<Connection> MockConnectionPoolImpl::AcquirePool(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::ReleaseStatement(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::CreateSnapshot(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(34);
}

int32_t MockConnectionPoolImpl::DestroyReader(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(35);
}

bool MockConnectionPoolImpl::AttachCursor(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(36) > 0;
}

sptr<Connection> MockConnectionPoolImpl::DetachConnection(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::BeginWriter(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::CommitLock(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(39);
}

int32_t MockConnectionPoolImpl::AcquirePool(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(40);
}

bool MockConnectionPoolImpl::ReleaseStatement(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(41) > 0;
}

sptr<Connection> MockConnectionPoolImpl::CreateSnapshot(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::DestroyReader(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::AttachCursor(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(44);
}

int32_t MockConnectionPoolImpl::DetachConnection(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(45);
}

bool MockConnectionPoolImpl::BeginWriter(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(46) > 0;
}

sptr<Connection> MockConnectionPoolImpl::CommitLock(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::AcquirePool(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::ReleaseStatement(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(49);
}

int32_t MockConnectionPoolImpl::CreateSnapshot(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(50);
}

bool MockConnectionPoolImpl::DestroyReader(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(51) > 0;
}

sptr<Connection> MockConnectionPoolImpl::AttachCursor(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::DetachConnection(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::BeginWriter(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(54);
}

int32_t MockConnectionPoolImpl::CommitLock(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(55);
}

bool MockConnectionPoolImpl::AcquirePool(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(56) > 0;
}

sptr<Connection> MockConnectionPoolImpl::ReleaseStatement(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::CreateSnapshot(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::DestroyReader(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(59);
}

int32_t MockConnectionPoolImpl::AttachCursor(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(60);
}

bool MockConnectionPoolImpl::DetachConnection(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(61) > 0;
}

sptr<Connection> MockConnectionPoolImpl::BeginWriter(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::CommitLock(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::AcquirePool(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(64);
}

int32_t MockConnectionPoolImpl::ReleaseStatement(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(65);
}

bool MockConnectionPoolImpl::CreateSnapshot(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(66) > 0;
}

sptr<Connection> MockConnectionPoolImpl::DestroyReader(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::AttachCursor(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::DetachConnection(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(69);
}

int32_t MockConnectionPoolImpl::BeginWriter(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(70);
}

bool MockConnectionPoolImpl::CommitLock(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(71) > 0;
}

sptr<Connection> MockConnectionPoolImpl::AcquirePool(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::ReleaseStatement(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::CreateSnapshot(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(74);
}

int32_t MockConnectionPoolImpl::DestroyReader(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(75);
}

bool MockConnectionPoolImpl::AttachCursor(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(76) > 0;
}

sptr<Connection> MockConnectionPoolImpl::DetachConnection(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::BeginWriter(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::CommitLock(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(79);
}

int32_t MockConnectionPoolImpl::AcquirePool(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(80);
}

bool MockConnectionPoolImpl::ReleaseStatement(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(81) > 0;
}

sptr<Connection> MockConnectionPoolImpl::CreateSnapshot(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::DestroyReader(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::AttachCursor(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(84);
}

int32_t MockConnectionPoolImpl::DetachConnection(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(85);
}

bool MockConnectionPoolImpl::BeginWriter(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(86) > 0;
}

sptr<Connection> MockConnectionPoolImpl::CommitLock(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::AcquirePool(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::ReleaseStatement(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(89);
}

int32_t MockConnectionPoolImpl::CreateSnapshot(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(90);
}

bool MockConnectionPoolImpl::DestroyReader(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(91) > 0;
}

sptr<Connection> MockConnectionPoolImpl::AttachCursor(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::DetachConnection(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::BeginWriter(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(94);
}

int32_t MockConnectionPoolImpl::CommitLock(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(95);
}

bool MockConnectionPoolImpl::AcquirePool(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(96) > 0;
}

sptr<Connection> MockConnectionPoolImpl::ReleaseStatement(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::CreateSnapshot(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::DestroyReader(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(99);
}

int32_t MockConnectionPoolImpl::AttachCursor(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(0);
}

bool MockConnectionPoolImpl::DetachConnection(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(101) > 0;
}

sptr<Connection> MockConnectionPoolImpl::BeginWriter(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::CommitLock(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::AcquirePool(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(104);
}

int32_t MockConnectionPoolImpl::ReleaseStatement(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(5);
}

bool MockConnectionPoolImpl::CreateSnapshot(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(106) > 0;
}

sptr<Connection> MockConnectionPoolImpl::DestroyReader(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::AttachCursor(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::DetachConnection(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(109);
}

int32_t MockConnectionPoolImpl::BeginWriter(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(10);
}

bool MockConnectionPoolImpl::CommitLock(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(111) > 0;
}

sptr<Connection> MockConnectionPoolImpl::AcquirePool(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::ReleaseStatement(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::CreateSnapshot(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(114);
}

int32_t MockConnectionPoolImpl::DestroyReader(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(15);
}

bool MockConnectionPoolImpl::AttachCursor(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(116) > 0;
}

sptr<Connection> MockConnectionPoolImpl::DetachConnection(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::BeginWriter(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::CommitLock(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(119);
}

int32_t MockConnectionPoolImpl::AcquirePool(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(20);
}

bool MockConnectionPoolImpl::ReleaseStatement(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(121) > 0;
}

sptr<Connection> MockConnectionPoolImpl::CreateSnapshot(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::DestroyReader(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::AttachCursor(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(124);
}

int32_t MockConnectionPoolImpl::DetachConnection(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(25);
}

bool MockConnectionPoolImpl::BeginWriter(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(126) > 0;
}

sptr<Connection> MockConnectionPoolImpl::CommitLock(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::AcquirePool(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::ReleaseStatement(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(129);
}

int32_t MockConnectionPoolImpl::CreateSnapshot(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(30);
}

bool MockConnectionPoolImpl::DestroyReader(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(131) > 0;
}

sptr<Connection> MockConnectionPoolImpl::AttachCursor(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::DetachConnection(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::BeginWriter(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(134);
}

int32_t MockConnectionPoolImpl::CommitLock(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(35);
}

bool MockConnectionPoolImpl::AcquirePool(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(136) > 0;
}

sptr<Connection> MockConnectionPoolImpl::ReleaseStatement(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::CreateSnapshot(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::DestroyReader(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(139);
}

int32_t MockConnectionPoolImpl::AttachCursor(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(40);
}

bool MockConnectionPoolImpl::DetachConnection(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(141) > 0;
}

sptr<Connection> MockConnectionPoolImpl::BeginWriter(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::CommitLock(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::AcquirePool(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(144);
}

int32_t MockConnectionPoolImpl::ReleaseStatement(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(45);
}

bool MockConnectionPoolImpl::CreateSnapshot(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(146) > 0;
}

sptr<Connection> MockConnectionPoolImpl::DestroyReader(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::AttachCursor(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::DetachConnection(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(149);
}

int32_t MockConnectionPoolImpl::BeginWriter(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(50);
}

bool MockConnectionPoolImpl::CommitLock(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(151) > 0;
}

sptr<Connection> MockConnectionPoolImpl::AcquirePool(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::ReleaseStatement(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::CreateSnapshot(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(154);
}

int32_t MockConnectionPoolImpl::DestroyReader(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(55);
}

bool MockConnectionPoolImpl::AttachCursor(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(156) > 0;
}

sptr<Connection> MockConnectionPoolImpl::DetachConnection(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::BeginWriter(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::CommitLock(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(159);
}

int32_t MockConnectionPoolImpl::AcquirePool(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(60);
}

bool MockConnectionPoolImpl::ReleaseStatement(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(161) > 0;
}

sptr<Connection> MockConnectionPoolImpl::CreateSnapshot(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::DestroyReader(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::AttachCursor(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(164);
}

int32_t MockConnectionPoolImpl::DetachConnection(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(65);
}

bool MockConnectionPoolImpl::BeginWriter(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(166) > 0;
}

sptr<Connection> MockConnectionPoolImpl::CommitLock(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::AcquirePool(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::ReleaseStatement(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(169);
}

int32_t MockConnectionPoolImpl::CreateSnapshot(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(70);
}

bool MockConnectionPoolImpl::DestroyReader(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(171) > 0;
}

sptr<Connection> MockConnectionPoolImpl::AttachCursor(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::DetachConnection(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::BeginWriter(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(174);
}

int32_t MockConnectionPoolImpl::CommitLock(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(75);
}

bool MockConnectionPoolImpl::AcquirePool(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(176) > 0;
}

sptr<Connection> MockConnectionPoolImpl::ReleaseStatement(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::CreateSnapshot(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::DestroyReader(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(179);
}

int32_t MockConnectionPoolImpl::AttachCursor(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(80);
}

bool MockConnectionPoolImpl::DetachConnection(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(181) > 0;
}

sptr<Connection> MockConnectionPoolImpl::BeginWriter(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::CommitLock(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::AcquirePool(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(184);
}

int32_t MockConnectionPoolImpl::ReleaseStatement(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(85);
}

bool MockConnectionPoolImpl::CreateSnapshot(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(186) > 0;
}

sptr<Connection> MockConnectionPoolImpl::DestroyReader(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::AttachCursor(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::DetachConnection(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(189);
}

int32_t MockConnectionPoolImpl::BeginWriter(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(90);
}

bool MockConnectionPoolImpl::CommitLock(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(191) > 0;
}

sptr<Connection> MockConnectionPoolImpl::AcquirePool(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::ReleaseStatement(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::CreateSnapshot(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(194);
}

int32_t MockConnectionPoolImpl::DestroyReader(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(95);
}

bool MockConnectionPoolImpl::AttachCursor(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(196) > 0;
}

sptr<Connection> MockConnectionPoolImpl::DetachConnection(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::BeginWriter(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::CommitLock(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(199);
}

int32_t MockConnectionPoolImpl::AcquirePool(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(0);
}

bool MockConnectionPoolImpl::ReleaseStatement(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(201) > 0;
}

sptr<Connection> MockConnectionPoolImpl::CreateSnapshot(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::DestroyReader(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::AttachCursor(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(204);
}

int32_t MockConnectionPoolImpl::DetachConnection(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(5);
}

bool MockConnectionPoolImpl::BeginWriter(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(206) > 0;
}

sptr<Connection> MockConnectionPoolImpl::CommitLock(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::AcquirePool(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::ReleaseStatement(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(209);
}

int32_t MockConnectionPoolImpl::CreateSnapshot(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(10);
}

bool MockConnectionPoolImpl::DestroyReader(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(211) > 0;
}

sptr<Connection> MockConnectionPoolImpl::AttachCursor(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::DetachConnection(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::BeginWriter(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(214);
}

int32_t MockConnectionPoolImpl::CommitLock(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(15);
}

bool MockConnectionPoolImpl::AcquirePool(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(216) > 0;
}

sptr<Connection> MockConnectionPoolImpl::ReleaseStatement(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::CreateSnapshot(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::DestroyReader(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(219);
}

int32_t MockConnectionPoolImpl::AttachCursor(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(20);
}

bool MockConnectionPoolImpl::DetachConnection(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(221) > 0;
}

sptr<Connection> MockConnectionPoolImpl::BeginWriter(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::CommitLock(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::AcquirePool(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(224);
}

int32_t MockConnectionPoolImpl::ReleaseStatement(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(25);
}

bool MockConnectionPoolImpl::CreateSnapshot(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(226) > 0;
}

sptr<Connection> MockConnectionPoolImpl::DestroyReader(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnectionPoolImpl::AttachCursor(uint32_t connType, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnectionPoolImpl::DetachConnection(int32_t timeout, const std::string &dbPath)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(229);
}

int32_t MockConnectionPoolImpl::BeginWriter(bool isWrite, uint32_t connType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(30);
}

bool MockConnectionPoolImpl::CommitLock(const std::string &dbPath, int32_t timeout)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(231) > 0;
}
} // namespace NativeRdb
} // namespace OHOS







