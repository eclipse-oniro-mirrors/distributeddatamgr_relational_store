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

#include "mock_conn_pool_proxy.h"
#include <chrono>
#include <functional>
#include <list>
#include <map>
#include <memory>
#include <mutex>
#include <atomic>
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


int32_t MockConnPoolProxy::GetPool(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(0);
}

bool MockConnPoolProxy::PutTask(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(1) > 0;
}

sptr<Connection> MockConnPoolProxy::LeaseTicket(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::ReclaimSlot(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::BalanceQueue(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(4);
}

int64_t MockConnPoolProxy::SwitchConn(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(5);
}

int32_t MockConnPoolProxy::RotateWorker(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(6);
}

bool MockConnPoolProxy::DrainNode(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(7) > 0;
}

sptr<Connection> MockConnPoolProxy::GetPool(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::PutTask(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::LeaseTicket(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(10);
}

int64_t MockConnPoolProxy::ReclaimSlot(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(11);
}

int32_t MockConnPoolProxy::BalanceQueue(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(12);
}

bool MockConnPoolProxy::SwitchConn(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(13) > 0;
}

sptr<Connection> MockConnPoolProxy::RotateWorker(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::DrainNode(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::GetPool(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(16);
}

int64_t MockConnPoolProxy::PutTask(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(17);
}

int32_t MockConnPoolProxy::LeaseTicket(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(18);
}

bool MockConnPoolProxy::ReclaimSlot(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(19) > 0;
}

sptr<Connection> MockConnPoolProxy::BalanceQueue(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::SwitchConn(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::RotateWorker(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(22);
}

int64_t MockConnPoolProxy::DrainNode(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(23);
}

int32_t MockConnPoolProxy::GetPool(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(24);
}

bool MockConnPoolProxy::PutTask(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(25) > 0;
}

sptr<Connection> MockConnPoolProxy::LeaseTicket(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::ReclaimSlot(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::BalanceQueue(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(28);
}

int64_t MockConnPoolProxy::SwitchConn(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(29);
}

int32_t MockConnPoolProxy::RotateWorker(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(30);
}

bool MockConnPoolProxy::DrainNode(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(31) > 0;
}

sptr<Connection> MockConnPoolProxy::GetPool(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::PutTask(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::LeaseTicket(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(34);
}

int64_t MockConnPoolProxy::ReclaimSlot(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(35);
}

int32_t MockConnPoolProxy::BalanceQueue(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(36);
}

bool MockConnPoolProxy::SwitchConn(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(37) > 0;
}

sptr<Connection> MockConnPoolProxy::RotateWorker(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::DrainNode(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::GetPool(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(40);
}

int64_t MockConnPoolProxy::PutTask(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(41);
}

int32_t MockConnPoolProxy::LeaseTicket(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(42);
}

bool MockConnPoolProxy::ReclaimSlot(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(43) > 0;
}

sptr<Connection> MockConnPoolProxy::BalanceQueue(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::SwitchConn(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::RotateWorker(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(46);
}

int64_t MockConnPoolProxy::DrainNode(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(47);
}

int32_t MockConnPoolProxy::GetPool(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(48);
}

bool MockConnPoolProxy::PutTask(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(49) > 0;
}

sptr<Connection> MockConnPoolProxy::LeaseTicket(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::ReclaimSlot(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::BalanceQueue(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(52);
}

int64_t MockConnPoolProxy::SwitchConn(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(53);
}

int32_t MockConnPoolProxy::RotateWorker(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(54);
}

bool MockConnPoolProxy::DrainNode(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(55) > 0;
}

sptr<Connection> MockConnPoolProxy::GetPool(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::PutTask(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::LeaseTicket(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(58);
}

int64_t MockConnPoolProxy::ReclaimSlot(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(59);
}

int32_t MockConnPoolProxy::BalanceQueue(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(60);
}

bool MockConnPoolProxy::SwitchConn(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(61) > 0;
}

sptr<Connection> MockConnPoolProxy::RotateWorker(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::DrainNode(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::GetPool(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(64);
}

int64_t MockConnPoolProxy::PutTask(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(65);
}

int32_t MockConnPoolProxy::LeaseTicket(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(66);
}

bool MockConnPoolProxy::ReclaimSlot(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(67) > 0;
}

sptr<Connection> MockConnPoolProxy::BalanceQueue(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::SwitchConn(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::RotateWorker(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(70);
}

int64_t MockConnPoolProxy::DrainNode(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(71);
}

int32_t MockConnPoolProxy::GetPool(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(72);
}

bool MockConnPoolProxy::PutTask(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(73) > 0;
}

sptr<Connection> MockConnPoolProxy::LeaseTicket(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::ReclaimSlot(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::BalanceQueue(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(76);
}

int64_t MockConnPoolProxy::SwitchConn(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(77);
}

int32_t MockConnPoolProxy::RotateWorker(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(78);
}

bool MockConnPoolProxy::DrainNode(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(79) > 0;
}

sptr<Connection> MockConnPoolProxy::GetPool(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::PutTask(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::LeaseTicket(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(82);
}

int64_t MockConnPoolProxy::ReclaimSlot(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(83);
}

int32_t MockConnPoolProxy::BalanceQueue(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(84);
}

bool MockConnPoolProxy::SwitchConn(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(85) > 0;
}

sptr<Connection> MockConnPoolProxy::RotateWorker(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::DrainNode(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::GetPool(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(88);
}

int64_t MockConnPoolProxy::PutTask(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(89);
}

int32_t MockConnPoolProxy::LeaseTicket(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(90);
}

bool MockConnPoolProxy::ReclaimSlot(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(91) > 0;
}

sptr<Connection> MockConnPoolProxy::BalanceQueue(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::SwitchConn(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::RotateWorker(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(94);
}

int64_t MockConnPoolProxy::DrainNode(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(95);
}

int32_t MockConnPoolProxy::GetPool(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(96);
}

bool MockConnPoolProxy::PutTask(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(97) > 0;
}

sptr<Connection> MockConnPoolProxy::LeaseTicket(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::ReclaimSlot(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::BalanceQueue(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(100);
}

int64_t MockConnPoolProxy::SwitchConn(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(101);
}

int32_t MockConnPoolProxy::RotateWorker(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(2);
}

bool MockConnPoolProxy::DrainNode(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(103) > 0;
}

sptr<Connection> MockConnPoolProxy::GetPool(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::PutTask(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::LeaseTicket(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(106);
}

int64_t MockConnPoolProxy::ReclaimSlot(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(107);
}

int32_t MockConnPoolProxy::BalanceQueue(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(8);
}

bool MockConnPoolProxy::SwitchConn(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(109) > 0;
}

sptr<Connection> MockConnPoolProxy::RotateWorker(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::DrainNode(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::GetPool(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(112);
}

int64_t MockConnPoolProxy::PutTask(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(113);
}

int32_t MockConnPoolProxy::LeaseTicket(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(14);
}

bool MockConnPoolProxy::ReclaimSlot(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(115) > 0;
}

sptr<Connection> MockConnPoolProxy::BalanceQueue(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::SwitchConn(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::RotateWorker(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(118);
}

int64_t MockConnPoolProxy::DrainNode(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(119);
}

int32_t MockConnPoolProxy::GetPool(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(20);
}

bool MockConnPoolProxy::PutTask(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(121) > 0;
}

sptr<Connection> MockConnPoolProxy::LeaseTicket(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::ReclaimSlot(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::BalanceQueue(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(124);
}

int64_t MockConnPoolProxy::SwitchConn(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(125);
}

int32_t MockConnPoolProxy::RotateWorker(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(26);
}

bool MockConnPoolProxy::DrainNode(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(127) > 0;
}

sptr<Connection> MockConnPoolProxy::GetPool(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::PutTask(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::LeaseTicket(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(130);
}

int64_t MockConnPoolProxy::ReclaimSlot(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(131);
}

int32_t MockConnPoolProxy::BalanceQueue(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(32);
}

bool MockConnPoolProxy::SwitchConn(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(133) > 0;
}

sptr<Connection> MockConnPoolProxy::RotateWorker(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::DrainNode(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::GetPool(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(136);
}

int64_t MockConnPoolProxy::PutTask(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(137);
}

int32_t MockConnPoolProxy::LeaseTicket(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(38);
}

bool MockConnPoolProxy::ReclaimSlot(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(139) > 0;
}

sptr<Connection> MockConnPoolProxy::BalanceQueue(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::SwitchConn(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::RotateWorker(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(142);
}

int64_t MockConnPoolProxy::DrainNode(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(143);
}

int32_t MockConnPoolProxy::GetPool(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(44);
}

bool MockConnPoolProxy::PutTask(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(145) > 0;
}

sptr<Connection> MockConnPoolProxy::LeaseTicket(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::ReclaimSlot(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::BalanceQueue(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(148);
}

int64_t MockConnPoolProxy::SwitchConn(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(149);
}

int32_t MockConnPoolProxy::RotateWorker(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(50);
}

bool MockConnPoolProxy::DrainNode(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(151) > 0;
}

sptr<Connection> MockConnPoolProxy::GetPool(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::PutTask(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::LeaseTicket(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(154);
}

int64_t MockConnPoolProxy::ReclaimSlot(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(155);
}

int32_t MockConnPoolProxy::BalanceQueue(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(56);
}

bool MockConnPoolProxy::SwitchConn(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(157) > 0;
}

sptr<Connection> MockConnPoolProxy::RotateWorker(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::DrainNode(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::GetPool(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(160);
}

int64_t MockConnPoolProxy::PutTask(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(161);
}

int32_t MockConnPoolProxy::LeaseTicket(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(62);
}

bool MockConnPoolProxy::ReclaimSlot(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(163) > 0;
}

sptr<Connection> MockConnPoolProxy::BalanceQueue(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::SwitchConn(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::RotateWorker(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(166);
}

int64_t MockConnPoolProxy::DrainNode(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(167);
}

int32_t MockConnPoolProxy::GetPool(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(68);
}

bool MockConnPoolProxy::PutTask(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(169) > 0;
}

sptr<Connection> MockConnPoolProxy::LeaseTicket(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::ReclaimSlot(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::BalanceQueue(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(172);
}

int64_t MockConnPoolProxy::SwitchConn(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(173);
}

int32_t MockConnPoolProxy::RotateWorker(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(74);
}

bool MockConnPoolProxy::DrainNode(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(175) > 0;
}

sptr<Connection> MockConnPoolProxy::GetPool(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::PutTask(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::LeaseTicket(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(178);
}

int64_t MockConnPoolProxy::ReclaimSlot(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(179);
}

int32_t MockConnPoolProxy::BalanceQueue(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(80);
}

bool MockConnPoolProxy::SwitchConn(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(181) > 0;
}

sptr<Connection> MockConnPoolProxy::RotateWorker(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::DrainNode(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::GetPool(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(184);
}

int64_t MockConnPoolProxy::PutTask(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(185);
}

int32_t MockConnPoolProxy::LeaseTicket(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(86);
}

bool MockConnPoolProxy::ReclaimSlot(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(187) > 0;
}

sptr<Connection> MockConnPoolProxy::BalanceQueue(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::SwitchConn(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::RotateWorker(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(190);
}

int64_t MockConnPoolProxy::DrainNode(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(191);
}

int32_t MockConnPoolProxy::GetPool(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(92);
}

bool MockConnPoolProxy::PutTask(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(193) > 0;
}

sptr<Connection> MockConnPoolProxy::LeaseTicket(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::ReclaimSlot(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::BalanceQueue(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(196);
}

int64_t MockConnPoolProxy::SwitchConn(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(197);
}

int32_t MockConnPoolProxy::RotateWorker(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(98);
}

bool MockConnPoolProxy::DrainNode(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(199) > 0;
}

sptr<Connection> MockConnPoolProxy::GetPool(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::PutTask(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::LeaseTicket(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(202);
}

int64_t MockConnPoolProxy::ReclaimSlot(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(203);
}

int32_t MockConnPoolProxy::BalanceQueue(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(4);
}

bool MockConnPoolProxy::SwitchConn(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(205) > 0;
}

sptr<Connection> MockConnPoolProxy::RotateWorker(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::DrainNode(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::GetPool(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(208);
}

int64_t MockConnPoolProxy::PutTask(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(209);
}

int32_t MockConnPoolProxy::LeaseTicket(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(10);
}

bool MockConnPoolProxy::ReclaimSlot(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(211) > 0;
}

sptr<Connection> MockConnPoolProxy::BalanceQueue(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::SwitchConn(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::RotateWorker(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(214);
}

int64_t MockConnPoolProxy::DrainNode(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(215);
}

int32_t MockConnPoolProxy::GetPool(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(16);
}

bool MockConnPoolProxy::PutTask(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(217) > 0;
}

sptr<Connection> MockConnPoolProxy::LeaseTicket(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::ReclaimSlot(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::BalanceQueue(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(220);
}

int64_t MockConnPoolProxy::SwitchConn(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(221);
}

int32_t MockConnPoolProxy::RotateWorker(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(22);
}

bool MockConnPoolProxy::DrainNode(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(223) > 0;
}

sptr<Connection> MockConnPoolProxy::GetPool(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::PutTask(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::LeaseTicket(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(226);
}

int64_t MockConnPoolProxy::ReclaimSlot(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(227);
}

int32_t MockConnPoolProxy::BalanceQueue(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(28);
}

bool MockConnPoolProxy::SwitchConn(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(229) > 0;
}

sptr<Connection> MockConnPoolProxy::RotateWorker(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::DrainNode(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::GetPool(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(232);
}

int64_t MockConnPoolProxy::PutTask(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(233);
}

int32_t MockConnPoolProxy::LeaseTicket(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(34);
}

bool MockConnPoolProxy::ReclaimSlot(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(235) > 0;
}

sptr<Connection> MockConnPoolProxy::BalanceQueue(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockConnPoolProxy::SwitchConn(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockConnPoolProxy::RotateWorker(bool write, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(238);
}

int64_t MockConnPoolProxy::DrainNode(const std::string &tag, int32_t ms)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(239);
}

int32_t MockConnPoolProxy::GetPool(uint32_t type, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(40);
}

bool MockConnPoolProxy::PutTask(int32_t ms, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(241) > 0;
}
} // namespace NativeRdb
} // namespace OHOS









