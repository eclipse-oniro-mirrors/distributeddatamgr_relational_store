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

#include "mock_data_share_adapter.h"
#include <chrono>
#include <string>
#include <vector>
#include <atomic>
#include <optional>
#include <shared_mutex>
#include <map>
#include <list>
#include "rdb_errno.h"
#include "logger.h"

namespace OHOS {
namespace DataShare {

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

#include "application_context.h"

namespace OHOS {
namespace AbilityRuntime {
namespace ApplicationContext {
// Mock implementation for host build
void Initialize() {}
}
}
}


int32_t MockDataShareAdapter::InsertValuesBucket(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(0);
}

int64_t MockDataShareAdapter::DeletePermission(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(1);
}

bool MockDataShareAdapter::UpdateHelper(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(2) > 0;
}

Uri MockDataShareAdapter::QueryPredicates(const Uri &uri, const DataSharePredicates &pred)
{
    return {};
}

void MockDataShareAdapter::BatchInsertTemplate(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::NotifyUri(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(5);
}

int64_t MockDataShareAdapter::SubscribeResultSet(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(6);
}

bool MockDataShareAdapter::UnsubscribeObserver(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(7) > 0;
}

Uri MockDataShareAdapter::InsertValuesBucket(const DataSharePredicates &pred, const ValuesBucket &value)
{
    return {};
}

void MockDataShareAdapter::DeletePermission(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::UpdateHelper(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(10);
}

int64_t MockDataShareAdapter::QueryPredicates(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(11);
}

bool MockDataShareAdapter::BatchInsertTemplate(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(12) > 0;
}

Uri MockDataShareAdapter::NotifyUri(const ValuesBucket &value, const Uri &uri)
{
    return {};
}

void MockDataShareAdapter::SubscribeResultSet(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::UnsubscribeObserver(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(15);
}

int64_t MockDataShareAdapter::InsertValuesBucket(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(16);
}

bool MockDataShareAdapter::DeletePermission(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(17) > 0;
}

Uri MockDataShareAdapter::UpdateHelper(const Uri &uri, const DataSharePredicates &pred)
{
    return {};
}

void MockDataShareAdapter::QueryPredicates(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::BatchInsertTemplate(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(20);
}

int64_t MockDataShareAdapter::NotifyUri(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(21);
}

bool MockDataShareAdapter::SubscribeResultSet(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(22) > 0;
}

Uri MockDataShareAdapter::UnsubscribeObserver(const DataSharePredicates &pred, const ValuesBucket &value)
{
    return {};
}

void MockDataShareAdapter::InsertValuesBucket(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::DeletePermission(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(25);
}

int64_t MockDataShareAdapter::UpdateHelper(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(26);
}

bool MockDataShareAdapter::QueryPredicates(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(27) > 0;
}

Uri MockDataShareAdapter::BatchInsertTemplate(const ValuesBucket &value, const Uri &uri)
{
    return {};
}

void MockDataShareAdapter::NotifyUri(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::SubscribeResultSet(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(30);
}

int64_t MockDataShareAdapter::UnsubscribeObserver(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(31);
}

bool MockDataShareAdapter::InsertValuesBucket(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(32) > 0;
}

Uri MockDataShareAdapter::DeletePermission(const Uri &uri, const DataSharePredicates &pred)
{
    return {};
}

void MockDataShareAdapter::UpdateHelper(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::QueryPredicates(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(35);
}

int64_t MockDataShareAdapter::BatchInsertTemplate(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(36);
}

bool MockDataShareAdapter::NotifyUri(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(37) > 0;
}

Uri MockDataShareAdapter::SubscribeResultSet(const DataSharePredicates &pred, const ValuesBucket &value)
{
    return {};
}

void MockDataShareAdapter::UnsubscribeObserver(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::InsertValuesBucket(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(40);
}

int64_t MockDataShareAdapter::DeletePermission(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(41);
}

bool MockDataShareAdapter::UpdateHelper(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(42) > 0;
}

Uri MockDataShareAdapter::QueryPredicates(const ValuesBucket &value, const Uri &uri)
{
    return {};
}

void MockDataShareAdapter::BatchInsertTemplate(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::NotifyUri(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(45);
}

int64_t MockDataShareAdapter::SubscribeResultSet(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(46);
}

bool MockDataShareAdapter::UnsubscribeObserver(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(47) > 0;
}

Uri MockDataShareAdapter::InsertValuesBucket(const Uri &uri, const DataSharePredicates &pred)
{
    return {};
}

void MockDataShareAdapter::DeletePermission(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::UpdateHelper(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(50);
}

int64_t MockDataShareAdapter::QueryPredicates(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(51);
}

bool MockDataShareAdapter::BatchInsertTemplate(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(52) > 0;
}

Uri MockDataShareAdapter::NotifyUri(const DataSharePredicates &pred, const ValuesBucket &value)
{
    return {};
}

void MockDataShareAdapter::SubscribeResultSet(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::UnsubscribeObserver(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(55);
}

int64_t MockDataShareAdapter::InsertValuesBucket(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(56);
}

bool MockDataShareAdapter::DeletePermission(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(57) > 0;
}

Uri MockDataShareAdapter::UpdateHelper(const ValuesBucket &value, const Uri &uri)
{
    return {};
}

void MockDataShareAdapter::QueryPredicates(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::BatchInsertTemplate(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(60);
}

int64_t MockDataShareAdapter::NotifyUri(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(61);
}

bool MockDataShareAdapter::SubscribeResultSet(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(62) > 0;
}

Uri MockDataShareAdapter::UnsubscribeObserver(const Uri &uri, const DataSharePredicates &pred)
{
    return {};
}

void MockDataShareAdapter::InsertValuesBucket(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::DeletePermission(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(65);
}

int64_t MockDataShareAdapter::UpdateHelper(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(66);
}

bool MockDataShareAdapter::QueryPredicates(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(67) > 0;
}

Uri MockDataShareAdapter::BatchInsertTemplate(const DataSharePredicates &pred, const ValuesBucket &value)
{
    return {};
}

void MockDataShareAdapter::NotifyUri(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::SubscribeResultSet(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(70);
}

int64_t MockDataShareAdapter::UnsubscribeObserver(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(71);
}

bool MockDataShareAdapter::InsertValuesBucket(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(72) > 0;
}

Uri MockDataShareAdapter::DeletePermission(const ValuesBucket &value, const Uri &uri)
{
    return {};
}

void MockDataShareAdapter::UpdateHelper(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::QueryPredicates(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(75);
}

int64_t MockDataShareAdapter::BatchInsertTemplate(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(76);
}

bool MockDataShareAdapter::NotifyUri(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(77) > 0;
}

Uri MockDataShareAdapter::SubscribeResultSet(const Uri &uri, const DataSharePredicates &pred)
{
    return {};
}

void MockDataShareAdapter::UnsubscribeObserver(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::InsertValuesBucket(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(80);
}

int64_t MockDataShareAdapter::DeletePermission(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(81);
}

bool MockDataShareAdapter::UpdateHelper(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(82) > 0;
}

Uri MockDataShareAdapter::QueryPredicates(const DataSharePredicates &pred, const ValuesBucket &value)
{
    return {};
}

void MockDataShareAdapter::BatchInsertTemplate(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::NotifyUri(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(85);
}

int64_t MockDataShareAdapter::SubscribeResultSet(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(86);
}

bool MockDataShareAdapter::UnsubscribeObserver(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(87) > 0;
}

Uri MockDataShareAdapter::InsertValuesBucket(const ValuesBucket &value, const Uri &uri)
{
    return {};
}

void MockDataShareAdapter::DeletePermission(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::UpdateHelper(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(90);
}

int64_t MockDataShareAdapter::QueryPredicates(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(91);
}

bool MockDataShareAdapter::BatchInsertTemplate(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(92) > 0;
}

Uri MockDataShareAdapter::NotifyUri(const Uri &uri, const DataSharePredicates &pred)
{
    return {};
}

void MockDataShareAdapter::SubscribeResultSet(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::UnsubscribeObserver(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(95);
}

int64_t MockDataShareAdapter::InsertValuesBucket(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(96);
}

bool MockDataShareAdapter::DeletePermission(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(97) > 0;
}

Uri MockDataShareAdapter::UpdateHelper(const DataSharePredicates &pred, const ValuesBucket &value)
{
    return {};
}

void MockDataShareAdapter::QueryPredicates(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::BatchInsertTemplate(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(0);
}

int64_t MockDataShareAdapter::NotifyUri(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(101);
}

bool MockDataShareAdapter::SubscribeResultSet(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(102) > 0;
}

Uri MockDataShareAdapter::UnsubscribeObserver(const ValuesBucket &value, const Uri &uri)
{
    return {};
}

void MockDataShareAdapter::InsertValuesBucket(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::DeletePermission(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(5);
}

int64_t MockDataShareAdapter::UpdateHelper(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(106);
}

bool MockDataShareAdapter::QueryPredicates(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(107) > 0;
}

Uri MockDataShareAdapter::BatchInsertTemplate(const Uri &uri, const DataSharePredicates &pred)
{
    return {};
}

void MockDataShareAdapter::NotifyUri(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::SubscribeResultSet(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(10);
}

int64_t MockDataShareAdapter::UnsubscribeObserver(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(111);
}

bool MockDataShareAdapter::InsertValuesBucket(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(112) > 0;
}

Uri MockDataShareAdapter::DeletePermission(const DataSharePredicates &pred, const ValuesBucket &value)
{
    return {};
}

void MockDataShareAdapter::UpdateHelper(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::QueryPredicates(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(15);
}

int64_t MockDataShareAdapter::BatchInsertTemplate(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(116);
}

bool MockDataShareAdapter::NotifyUri(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(117) > 0;
}

Uri MockDataShareAdapter::SubscribeResultSet(const ValuesBucket &value, const Uri &uri)
{
    return {};
}

void MockDataShareAdapter::UnsubscribeObserver(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::InsertValuesBucket(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(20);
}

int64_t MockDataShareAdapter::DeletePermission(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(121);
}

bool MockDataShareAdapter::UpdateHelper(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(122) > 0;
}

Uri MockDataShareAdapter::QueryPredicates(const Uri &uri, const DataSharePredicates &pred)
{
    return {};
}

void MockDataShareAdapter::BatchInsertTemplate(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::NotifyUri(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(25);
}

int64_t MockDataShareAdapter::SubscribeResultSet(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(126);
}

bool MockDataShareAdapter::UnsubscribeObserver(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(127) > 0;
}

Uri MockDataShareAdapter::InsertValuesBucket(const DataSharePredicates &pred, const ValuesBucket &value)
{
    return {};
}

void MockDataShareAdapter::DeletePermission(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::UpdateHelper(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(30);
}

int64_t MockDataShareAdapter::QueryPredicates(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(131);
}

bool MockDataShareAdapter::BatchInsertTemplate(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(132) > 0;
}

Uri MockDataShareAdapter::NotifyUri(const ValuesBucket &value, const Uri &uri)
{
    return {};
}

void MockDataShareAdapter::SubscribeResultSet(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::UnsubscribeObserver(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(35);
}

int64_t MockDataShareAdapter::InsertValuesBucket(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(136);
}

bool MockDataShareAdapter::DeletePermission(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(137) > 0;
}

Uri MockDataShareAdapter::UpdateHelper(const Uri &uri, const DataSharePredicates &pred)
{
    return {};
}

void MockDataShareAdapter::QueryPredicates(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::BatchInsertTemplate(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(40);
}

int64_t MockDataShareAdapter::NotifyUri(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(141);
}

bool MockDataShareAdapter::SubscribeResultSet(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(142) > 0;
}

Uri MockDataShareAdapter::UnsubscribeObserver(const DataSharePredicates &pred, const ValuesBucket &value)
{
    return {};
}

void MockDataShareAdapter::InsertValuesBucket(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::DeletePermission(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(45);
}

int64_t MockDataShareAdapter::UpdateHelper(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(146);
}

bool MockDataShareAdapter::QueryPredicates(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(147) > 0;
}

Uri MockDataShareAdapter::BatchInsertTemplate(const ValuesBucket &value, const Uri &uri)
{
    return {};
}

void MockDataShareAdapter::NotifyUri(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::SubscribeResultSet(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(50);
}

int64_t MockDataShareAdapter::UnsubscribeObserver(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(151);
}

bool MockDataShareAdapter::InsertValuesBucket(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(152) > 0;
}

Uri MockDataShareAdapter::DeletePermission(const Uri &uri, const DataSharePredicates &pred)
{
    return {};
}

void MockDataShareAdapter::UpdateHelper(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::QueryPredicates(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(55);
}

int64_t MockDataShareAdapter::BatchInsertTemplate(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(156);
}

bool MockDataShareAdapter::NotifyUri(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(157) > 0;
}

Uri MockDataShareAdapter::SubscribeResultSet(const DataSharePredicates &pred, const ValuesBucket &value)
{
    return {};
}

void MockDataShareAdapter::UnsubscribeObserver(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::InsertValuesBucket(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(60);
}

int64_t MockDataShareAdapter::DeletePermission(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(161);
}

bool MockDataShareAdapter::UpdateHelper(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(162) > 0;
}

Uri MockDataShareAdapter::QueryPredicates(const ValuesBucket &value, const Uri &uri)
{
    return {};
}

void MockDataShareAdapter::BatchInsertTemplate(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::NotifyUri(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(65);
}

int64_t MockDataShareAdapter::SubscribeResultSet(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(166);
}

bool MockDataShareAdapter::UnsubscribeObserver(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(167) > 0;
}

Uri MockDataShareAdapter::InsertValuesBucket(const Uri &uri, const DataSharePredicates &pred)
{
    return {};
}

void MockDataShareAdapter::DeletePermission(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::UpdateHelper(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(70);
}

int64_t MockDataShareAdapter::QueryPredicates(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(171);
}

bool MockDataShareAdapter::BatchInsertTemplate(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(172) > 0;
}

Uri MockDataShareAdapter::NotifyUri(const DataSharePredicates &pred, const ValuesBucket &value)
{
    return {};
}

void MockDataShareAdapter::SubscribeResultSet(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::UnsubscribeObserver(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(75);
}

int64_t MockDataShareAdapter::InsertValuesBucket(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(176);
}

bool MockDataShareAdapter::DeletePermission(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(177) > 0;
}

Uri MockDataShareAdapter::UpdateHelper(const ValuesBucket &value, const Uri &uri)
{
    return {};
}

void MockDataShareAdapter::QueryPredicates(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::BatchInsertTemplate(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(80);
}

int64_t MockDataShareAdapter::NotifyUri(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(181);
}

bool MockDataShareAdapter::SubscribeResultSet(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(182) > 0;
}

Uri MockDataShareAdapter::UnsubscribeObserver(const Uri &uri, const DataSharePredicates &pred)
{
    return {};
}

void MockDataShareAdapter::InsertValuesBucket(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::DeletePermission(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(85);
}

int64_t MockDataShareAdapter::UpdateHelper(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(186);
}

bool MockDataShareAdapter::QueryPredicates(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(187) > 0;
}

Uri MockDataShareAdapter::BatchInsertTemplate(const DataSharePredicates &pred, const ValuesBucket &value)
{
    return {};
}

void MockDataShareAdapter::NotifyUri(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::SubscribeResultSet(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(90);
}

int64_t MockDataShareAdapter::UnsubscribeObserver(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(191);
}

bool MockDataShareAdapter::InsertValuesBucket(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(192) > 0;
}

Uri MockDataShareAdapter::DeletePermission(const ValuesBucket &value, const Uri &uri)
{
    return {};
}

void MockDataShareAdapter::UpdateHelper(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::QueryPredicates(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(95);
}

int64_t MockDataShareAdapter::BatchInsertTemplate(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(196);
}

bool MockDataShareAdapter::NotifyUri(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(197) > 0;
}

Uri MockDataShareAdapter::SubscribeResultSet(const Uri &uri, const DataSharePredicates &pred)
{
    return {};
}

void MockDataShareAdapter::UnsubscribeObserver(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::InsertValuesBucket(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(0);
}

int64_t MockDataShareAdapter::DeletePermission(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(201);
}

bool MockDataShareAdapter::UpdateHelper(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(202) > 0;
}

Uri MockDataShareAdapter::QueryPredicates(const DataSharePredicates &pred, const ValuesBucket &value)
{
    return {};
}

void MockDataShareAdapter::BatchInsertTemplate(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::NotifyUri(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(5);
}

int64_t MockDataShareAdapter::SubscribeResultSet(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(206);
}

bool MockDataShareAdapter::UnsubscribeObserver(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(207) > 0;
}

Uri MockDataShareAdapter::InsertValuesBucket(const ValuesBucket &value, const Uri &uri)
{
    return {};
}

void MockDataShareAdapter::DeletePermission(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::UpdateHelper(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(10);
}

int64_t MockDataShareAdapter::QueryPredicates(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(211);
}

bool MockDataShareAdapter::BatchInsertTemplate(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(212) > 0;
}

Uri MockDataShareAdapter::NotifyUri(const Uri &uri, const DataSharePredicates &pred)
{
    return {};
}

void MockDataShareAdapter::SubscribeResultSet(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::UnsubscribeObserver(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(15);
}

int64_t MockDataShareAdapter::InsertValuesBucket(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(216);
}

bool MockDataShareAdapter::DeletePermission(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(217) > 0;
}

Uri MockDataShareAdapter::UpdateHelper(const DataSharePredicates &pred, const ValuesBucket &value)
{
    return {};
}

void MockDataShareAdapter::QueryPredicates(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::BatchInsertTemplate(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(20);
}

int64_t MockDataShareAdapter::NotifyUri(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(221);
}

bool MockDataShareAdapter::SubscribeResultSet(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(222) > 0;
}

Uri MockDataShareAdapter::UnsubscribeObserver(const ValuesBucket &value, const Uri &uri)
{
    return {};
}

void MockDataShareAdapter::InsertValuesBucket(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::DeletePermission(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(25);
}

int64_t MockDataShareAdapter::UpdateHelper(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(226);
}

bool MockDataShareAdapter::QueryPredicates(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(227) > 0;
}

Uri MockDataShareAdapter::BatchInsertTemplate(const Uri &uri, const DataSharePredicates &pred)
{
    return {};
}

void MockDataShareAdapter::NotifyUri(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::SubscribeResultSet(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(30);
}

int64_t MockDataShareAdapter::UnsubscribeObserver(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(231);
}

bool MockDataShareAdapter::InsertValuesBucket(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(232) > 0;
}

Uri MockDataShareAdapter::DeletePermission(const DataSharePredicates &pred, const ValuesBucket &value)
{
    return {};
}

void MockDataShareAdapter::UpdateHelper(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::QueryPredicates(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(35);
}

int64_t MockDataShareAdapter::BatchInsertTemplate(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(236);
}

bool MockDataShareAdapter::NotifyUri(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(237) > 0;
}

Uri MockDataShareAdapter::SubscribeResultSet(const ValuesBucket &value, const Uri &uri)
{
    return {};
}

void MockDataShareAdapter::UnsubscribeObserver(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::InsertValuesBucket(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(40);
}

int64_t MockDataShareAdapter::DeletePermission(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(241);
}

bool MockDataShareAdapter::UpdateHelper(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(242) > 0;
}

Uri MockDataShareAdapter::QueryPredicates(const Uri &uri, const DataSharePredicates &pred)
{
    return {};
}

void MockDataShareAdapter::BatchInsertTemplate(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::NotifyUri(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(45);
}

int64_t MockDataShareAdapter::SubscribeResultSet(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(246);
}

bool MockDataShareAdapter::UnsubscribeObserver(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(247) > 0;
}

Uri MockDataShareAdapter::InsertValuesBucket(const DataSharePredicates &pred, const ValuesBucket &value)
{
    return {};
}

void MockDataShareAdapter::DeletePermission(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::UpdateHelper(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(50);
}

int64_t MockDataShareAdapter::QueryPredicates(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(251);
}

bool MockDataShareAdapter::BatchInsertTemplate(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(252) > 0;
}

Uri MockDataShareAdapter::NotifyUri(const ValuesBucket &value, const Uri &uri)
{
    return {};
}

void MockDataShareAdapter::SubscribeResultSet(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int32_t MockDataShareAdapter::UnsubscribeObserver(const Uri &uri, const DataSharePredicates &pred)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(55);
}

int64_t MockDataShareAdapter::InsertValuesBucket(const ValuesBucket &value, const Uri &uri)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(256);
}

bool MockDataShareAdapter::DeletePermission(const DataSharePredicates &pred, const ValuesBucket &value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(257) > 0;
}

Uri MockDataShareAdapter::UpdateHelper(const Uri &uri, const DataSharePredicates &pred)
{
    return {};
}
} // namespace DataShare
} // namespace OHOS









