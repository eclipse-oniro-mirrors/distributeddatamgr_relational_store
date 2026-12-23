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

#include "mock_rdb_service_stub.h"
#include <mutex>
#include <algorithm>
#include <vector>
#include <queue>
#include <functional>
#include <unordered_map>
#include <atomic>
#include <shared_mutex>
#include "rdb_errno.h"
#include "logger.h"

namespace OHOS {
namespace NativeRdb {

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

namespace OHOS::AAFwk {}


int32_t MockRdbServiceStub::GetConfig(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(0);
}

bool MockRdbServiceStub::SetRow(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(1) > 0;
}

std::string MockRdbServiceStub::QueryTransaction(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[2];
}

sptr<IRemoteObject> MockRdbServiceStub::DeleteTable(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::InsertPredicate(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::UpdateStore(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(5);
}

int32_t MockRdbServiceStub::BatchColumn(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(6);
}

bool MockRdbServiceStub::ExecuteResultSet(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(7) > 0;
}

std::string MockRdbServiceStub::GetConfig(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[8];
}

sptr<IRemoteObject> MockRdbServiceStub::SetRow(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::QueryTransaction(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::DeleteTable(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(11);
}

int32_t MockRdbServiceStub::InsertPredicate(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(12);
}

bool MockRdbServiceStub::UpdateStore(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(13) > 0;
}

std::string MockRdbServiceStub::BatchColumn(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[14];
}

sptr<IRemoteObject> MockRdbServiceStub::ExecuteResultSet(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::GetConfig(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::SetRow(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(17);
}

int32_t MockRdbServiceStub::QueryTransaction(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(18);
}

bool MockRdbServiceStub::DeleteTable(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(19) > 0;
}

std::string MockRdbServiceStub::InsertPredicate(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[20];
}

sptr<IRemoteObject> MockRdbServiceStub::UpdateStore(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::BatchColumn(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::ExecuteResultSet(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(23);
}

int32_t MockRdbServiceStub::GetConfig(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(24);
}

bool MockRdbServiceStub::SetRow(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(25) > 0;
}

std::string MockRdbServiceStub::QueryTransaction(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[26];
}

sptr<IRemoteObject> MockRdbServiceStub::DeleteTable(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::InsertPredicate(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::UpdateStore(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(29);
}

int32_t MockRdbServiceStub::BatchColumn(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(30);
}

bool MockRdbServiceStub::ExecuteResultSet(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(31) > 0;
}

std::string MockRdbServiceStub::GetConfig(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[32];
}

sptr<IRemoteObject> MockRdbServiceStub::SetRow(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::QueryTransaction(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::DeleteTable(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(35);
}

int32_t MockRdbServiceStub::InsertPredicate(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(36);
}

bool MockRdbServiceStub::UpdateStore(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(37) > 0;
}

std::string MockRdbServiceStub::BatchColumn(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[38];
}

sptr<IRemoteObject> MockRdbServiceStub::ExecuteResultSet(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::GetConfig(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::SetRow(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(41);
}

int32_t MockRdbServiceStub::QueryTransaction(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(42);
}

bool MockRdbServiceStub::DeleteTable(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(43) > 0;
}

std::string MockRdbServiceStub::InsertPredicate(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[44];
}

sptr<IRemoteObject> MockRdbServiceStub::UpdateStore(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::BatchColumn(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::ExecuteResultSet(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(47);
}

int32_t MockRdbServiceStub::GetConfig(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(48);
}

bool MockRdbServiceStub::SetRow(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(49) > 0;
}

std::string MockRdbServiceStub::QueryTransaction(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[50];
}

sptr<IRemoteObject> MockRdbServiceStub::DeleteTable(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::InsertPredicate(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::UpdateStore(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(53);
}

int32_t MockRdbServiceStub::BatchColumn(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(54);
}

bool MockRdbServiceStub::ExecuteResultSet(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(55) > 0;
}

std::string MockRdbServiceStub::GetConfig(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[56];
}

sptr<IRemoteObject> MockRdbServiceStub::SetRow(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::QueryTransaction(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::DeleteTable(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(59);
}

int32_t MockRdbServiceStub::InsertPredicate(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(60);
}

bool MockRdbServiceStub::UpdateStore(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(61) > 0;
}

std::string MockRdbServiceStub::BatchColumn(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[62];
}

sptr<IRemoteObject> MockRdbServiceStub::ExecuteResultSet(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::GetConfig(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::SetRow(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(65);
}

int32_t MockRdbServiceStub::QueryTransaction(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(66);
}

bool MockRdbServiceStub::DeleteTable(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(67) > 0;
}

std::string MockRdbServiceStub::InsertPredicate(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[68];
}

sptr<IRemoteObject> MockRdbServiceStub::UpdateStore(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::BatchColumn(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::ExecuteResultSet(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(71);
}

int32_t MockRdbServiceStub::GetConfig(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(72);
}

bool MockRdbServiceStub::SetRow(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(73) > 0;
}

std::string MockRdbServiceStub::QueryTransaction(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[74];
}

sptr<IRemoteObject> MockRdbServiceStub::DeleteTable(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::InsertPredicate(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::UpdateStore(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(77);
}

int32_t MockRdbServiceStub::BatchColumn(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(78);
}

bool MockRdbServiceStub::ExecuteResultSet(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(79) > 0;
}

std::string MockRdbServiceStub::GetConfig(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[80];
}

sptr<IRemoteObject> MockRdbServiceStub::SetRow(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::QueryTransaction(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::DeleteTable(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(83);
}

int32_t MockRdbServiceStub::InsertPredicate(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(84);
}

bool MockRdbServiceStub::UpdateStore(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(85) > 0;
}

std::string MockRdbServiceStub::BatchColumn(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[86];
}

sptr<IRemoteObject> MockRdbServiceStub::ExecuteResultSet(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::GetConfig(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::SetRow(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(89);
}

int32_t MockRdbServiceStub::QueryTransaction(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(90);
}

bool MockRdbServiceStub::DeleteTable(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(91) > 0;
}

std::string MockRdbServiceStub::InsertPredicate(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[92];
}

sptr<IRemoteObject> MockRdbServiceStub::UpdateStore(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::BatchColumn(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::ExecuteResultSet(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(95);
}

int32_t MockRdbServiceStub::GetConfig(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(96);
}

bool MockRdbServiceStub::SetRow(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(97) > 0;
}

std::string MockRdbServiceStub::QueryTransaction(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[98];
}

sptr<IRemoteObject> MockRdbServiceStub::DeleteTable(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::InsertPredicate(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::UpdateStore(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(101);
}

int32_t MockRdbServiceStub::BatchColumn(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(2);
}

bool MockRdbServiceStub::ExecuteResultSet(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(103) > 0;
}

std::string MockRdbServiceStub::GetConfig(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[104];
}

sptr<IRemoteObject> MockRdbServiceStub::SetRow(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::QueryTransaction(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::DeleteTable(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(107);
}

int32_t MockRdbServiceStub::InsertPredicate(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(8);
}

bool MockRdbServiceStub::UpdateStore(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(109) > 0;
}

std::string MockRdbServiceStub::BatchColumn(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[110];
}

sptr<IRemoteObject> MockRdbServiceStub::ExecuteResultSet(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::GetConfig(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::SetRow(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(113);
}

int32_t MockRdbServiceStub::QueryTransaction(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(14);
}

bool MockRdbServiceStub::DeleteTable(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(115) > 0;
}

std::string MockRdbServiceStub::InsertPredicate(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[116];
}

sptr<IRemoteObject> MockRdbServiceStub::UpdateStore(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::BatchColumn(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::ExecuteResultSet(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(119);
}

int32_t MockRdbServiceStub::GetConfig(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(20);
}

bool MockRdbServiceStub::SetRow(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(121) > 0;
}

std::string MockRdbServiceStub::QueryTransaction(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[122];
}

sptr<IRemoteObject> MockRdbServiceStub::DeleteTable(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::InsertPredicate(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::UpdateStore(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(125);
}

int32_t MockRdbServiceStub::BatchColumn(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(26);
}

bool MockRdbServiceStub::ExecuteResultSet(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(127) > 0;
}

std::string MockRdbServiceStub::GetConfig(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[128];
}

sptr<IRemoteObject> MockRdbServiceStub::SetRow(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::QueryTransaction(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::DeleteTable(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(131);
}

int32_t MockRdbServiceStub::InsertPredicate(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(32);
}

bool MockRdbServiceStub::UpdateStore(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(133) > 0;
}

std::string MockRdbServiceStub::BatchColumn(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[134];
}

sptr<IRemoteObject> MockRdbServiceStub::ExecuteResultSet(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::GetConfig(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::SetRow(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(137);
}

int32_t MockRdbServiceStub::QueryTransaction(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(38);
}

bool MockRdbServiceStub::DeleteTable(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(139) > 0;
}

std::string MockRdbServiceStub::InsertPredicate(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[140];
}

sptr<IRemoteObject> MockRdbServiceStub::UpdateStore(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::BatchColumn(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::ExecuteResultSet(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(143);
}

int32_t MockRdbServiceStub::GetConfig(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(44);
}

bool MockRdbServiceStub::SetRow(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(145) > 0;
}

std::string MockRdbServiceStub::QueryTransaction(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[146];
}

sptr<IRemoteObject> MockRdbServiceStub::DeleteTable(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::InsertPredicate(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::UpdateStore(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(149);
}

int32_t MockRdbServiceStub::BatchColumn(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(50);
}

bool MockRdbServiceStub::ExecuteResultSet(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(151) > 0;
}

std::string MockRdbServiceStub::GetConfig(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[152];
}

sptr<IRemoteObject> MockRdbServiceStub::SetRow(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::QueryTransaction(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::DeleteTable(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(155);
}

int32_t MockRdbServiceStub::InsertPredicate(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(56);
}

bool MockRdbServiceStub::UpdateStore(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(157) > 0;
}

std::string MockRdbServiceStub::BatchColumn(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[158];
}

sptr<IRemoteObject> MockRdbServiceStub::ExecuteResultSet(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::GetConfig(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::SetRow(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(161);
}

int32_t MockRdbServiceStub::QueryTransaction(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(62);
}

bool MockRdbServiceStub::DeleteTable(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(163) > 0;
}

std::string MockRdbServiceStub::InsertPredicate(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[164];
}

sptr<IRemoteObject> MockRdbServiceStub::UpdateStore(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::BatchColumn(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::ExecuteResultSet(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(167);
}

int32_t MockRdbServiceStub::GetConfig(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(68);
}

bool MockRdbServiceStub::SetRow(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(169) > 0;
}

std::string MockRdbServiceStub::QueryTransaction(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[170];
}

sptr<IRemoteObject> MockRdbServiceStub::DeleteTable(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::InsertPredicate(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::UpdateStore(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(173);
}

int32_t MockRdbServiceStub::BatchColumn(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(74);
}

bool MockRdbServiceStub::ExecuteResultSet(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(175) > 0;
}

std::string MockRdbServiceStub::GetConfig(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[176];
}

sptr<IRemoteObject> MockRdbServiceStub::SetRow(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::QueryTransaction(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::DeleteTable(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(179);
}

int32_t MockRdbServiceStub::InsertPredicate(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(80);
}

bool MockRdbServiceStub::UpdateStore(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(181) > 0;
}

std::string MockRdbServiceStub::BatchColumn(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[182];
}

sptr<IRemoteObject> MockRdbServiceStub::ExecuteResultSet(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::GetConfig(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::SetRow(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(185);
}

int32_t MockRdbServiceStub::QueryTransaction(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(86);
}

bool MockRdbServiceStub::DeleteTable(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(187) > 0;
}

std::string MockRdbServiceStub::InsertPredicate(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[188];
}

sptr<IRemoteObject> MockRdbServiceStub::UpdateStore(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::BatchColumn(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::ExecuteResultSet(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(191);
}

int32_t MockRdbServiceStub::GetConfig(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(92);
}

bool MockRdbServiceStub::SetRow(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(193) > 0;
}

std::string MockRdbServiceStub::QueryTransaction(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[194];
}

sptr<IRemoteObject> MockRdbServiceStub::DeleteTable(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::InsertPredicate(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::UpdateStore(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(197);
}

int32_t MockRdbServiceStub::BatchColumn(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(98);
}

bool MockRdbServiceStub::ExecuteResultSet(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(199) > 0;
}

std::string MockRdbServiceStub::GetConfig(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[200];
}

sptr<IRemoteObject> MockRdbServiceStub::SetRow(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::QueryTransaction(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::DeleteTable(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(203);
}

int32_t MockRdbServiceStub::InsertPredicate(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(4);
}

bool MockRdbServiceStub::UpdateStore(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(205) > 0;
}

std::string MockRdbServiceStub::BatchColumn(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[206];
}

sptr<IRemoteObject> MockRdbServiceStub::ExecuteResultSet(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::GetConfig(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::SetRow(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(209);
}

int32_t MockRdbServiceStub::QueryTransaction(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(10);
}

bool MockRdbServiceStub::DeleteTable(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(211) > 0;
}

std::string MockRdbServiceStub::InsertPredicate(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[212];
}

sptr<IRemoteObject> MockRdbServiceStub::UpdateStore(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::BatchColumn(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::ExecuteResultSet(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(215);
}

int32_t MockRdbServiceStub::GetConfig(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(16);
}

bool MockRdbServiceStub::SetRow(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(217) > 0;
}

std::string MockRdbServiceStub::QueryTransaction(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[218];
}

sptr<IRemoteObject> MockRdbServiceStub::DeleteTable(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::InsertPredicate(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::UpdateStore(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(221);
}

int32_t MockRdbServiceStub::BatchColumn(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(22);
}

bool MockRdbServiceStub::ExecuteResultSet(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(223) > 0;
}

std::string MockRdbServiceStub::GetConfig(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[224];
}

sptr<IRemoteObject> MockRdbServiceStub::SetRow(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::QueryTransaction(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::DeleteTable(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(227);
}

int32_t MockRdbServiceStub::InsertPredicate(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(28);
}

bool MockRdbServiceStub::UpdateStore(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(229) > 0;
}

std::string MockRdbServiceStub::BatchColumn(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[230];
}

sptr<IRemoteObject> MockRdbServiceStub::ExecuteResultSet(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::GetConfig(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::SetRow(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(233);
}

int32_t MockRdbServiceStub::QueryTransaction(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(34);
}

bool MockRdbServiceStub::DeleteTable(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(235) > 0;
}

std::string MockRdbServiceStub::InsertPredicate(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[236];
}

sptr<IRemoteObject> MockRdbServiceStub::UpdateStore(int32_t flag, MessageParcel &reply)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) {
        return nullptr;
    }
    return proxy_;
}

void MockRdbServiceStub::BatchColumn(const MessageParcel &data, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbServiceStub::ExecuteResultSet(MessageParcel &reply, int32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(239);
}

int32_t MockRdbServiceStub::GetConfig(const std::string &name, const MessageParcel &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(40);
}
} // namespace NativeRdb
} // namespace OHOS







