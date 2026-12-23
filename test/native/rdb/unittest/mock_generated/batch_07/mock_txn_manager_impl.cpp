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

#include "mock_txn_manager_impl.h"
#include <string>
#include <atomic>
#include <functional>
#include <algorithm>
#include <optional>
#include <unordered_map>
#include <map>
#include <mutex>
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
#include "mock_napi_base_context.h"
#include "napi_base_context/napi_base_context.h"
#include "appkit/ability_runtime/context/context.h"

namespace OHOS {
namespace AbilityRuntime {
MockNapiBaseContext::MockNapiBaseContext() {}

MockNapiBaseContext::~MockNapiBaseContext() {}

napi_status IsStageContext(napi_env env, napi_value value, bool &mode)
{
    mode = false;
    return napi_ok;
}

std::shared_ptr<Context> GetStageModeContext(napi_env env, napi_value value)
{
    return nullptr;
}

std::shared_ptr<AppExecFwk::Ability> GetCurrentAbility(napi_env env)
{
    return nullptr;
}
}
}

int32_t MockTxnManagerImpl::StartPoint(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(0);
}

bool MockTxnManagerImpl::EndJournal(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(1) > 0;
}

void MockTxnManagerImpl::SaveDepth(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::RollState(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(3);
}

int64_t MockTxnManagerImpl::LockQueue(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(4);
}

std::string MockTxnManagerImpl::UnlockTxn(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[5];
}

int32_t MockTxnManagerImpl::MarkLock(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(6);
}

bool MockTxnManagerImpl::CheckStack(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(7) > 0;
}

void MockTxnManagerImpl::StartPoint(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::EndJournal(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(9);
}

int64_t MockTxnManagerImpl::SaveDepth(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(10);
}

std::string MockTxnManagerImpl::RollState(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[11];
}

int32_t MockTxnManagerImpl::LockQueue(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(12);
}

bool MockTxnManagerImpl::UnlockTxn(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(13) > 0;
}

void MockTxnManagerImpl::MarkLock(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::CheckStack(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(15);
}

int64_t MockTxnManagerImpl::StartPoint(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(16);
}

std::string MockTxnManagerImpl::EndJournal(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[17];
}

int32_t MockTxnManagerImpl::SaveDepth(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(18);
}

bool MockTxnManagerImpl::RollState(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(19) > 0;
}

void MockTxnManagerImpl::LockQueue(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::UnlockTxn(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(21);
}

int64_t MockTxnManagerImpl::MarkLock(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(22);
}

std::string MockTxnManagerImpl::CheckStack(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[23];
}

int32_t MockTxnManagerImpl::StartPoint(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(24);
}

bool MockTxnManagerImpl::EndJournal(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(25) > 0;
}

void MockTxnManagerImpl::SaveDepth(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::RollState(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(27);
}

int64_t MockTxnManagerImpl::LockQueue(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(28);
}

std::string MockTxnManagerImpl::UnlockTxn(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[29];
}

int32_t MockTxnManagerImpl::MarkLock(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(30);
}

bool MockTxnManagerImpl::CheckStack(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(31) > 0;
}

void MockTxnManagerImpl::StartPoint(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::EndJournal(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(33);
}

int64_t MockTxnManagerImpl::SaveDepth(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(34);
}

std::string MockTxnManagerImpl::RollState(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[35];
}

int32_t MockTxnManagerImpl::LockQueue(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(36);
}

bool MockTxnManagerImpl::UnlockTxn(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(37) > 0;
}

void MockTxnManagerImpl::MarkLock(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::CheckStack(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(39);
}

int64_t MockTxnManagerImpl::StartPoint(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(40);
}

std::string MockTxnManagerImpl::EndJournal(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[41];
}

int32_t MockTxnManagerImpl::SaveDepth(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(42);
}

bool MockTxnManagerImpl::RollState(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(43) > 0;
}

void MockTxnManagerImpl::LockQueue(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::UnlockTxn(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(45);
}

int64_t MockTxnManagerImpl::MarkLock(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(46);
}

std::string MockTxnManagerImpl::CheckStack(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[47];
}

int32_t MockTxnManagerImpl::StartPoint(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(48);
}

bool MockTxnManagerImpl::EndJournal(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(49) > 0;
}

void MockTxnManagerImpl::SaveDepth(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::RollState(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(51);
}

int64_t MockTxnManagerImpl::LockQueue(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(52);
}

std::string MockTxnManagerImpl::UnlockTxn(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[53];
}

int32_t MockTxnManagerImpl::MarkLock(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(54);
}

bool MockTxnManagerImpl::CheckStack(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(55) > 0;
}

void MockTxnManagerImpl::StartPoint(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::EndJournal(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(57);
}

int64_t MockTxnManagerImpl::SaveDepth(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(58);
}

std::string MockTxnManagerImpl::RollState(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[59];
}

int32_t MockTxnManagerImpl::LockQueue(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(60);
}

bool MockTxnManagerImpl::UnlockTxn(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(61) > 0;
}

void MockTxnManagerImpl::MarkLock(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::CheckStack(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(63);
}

int64_t MockTxnManagerImpl::StartPoint(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(64);
}

std::string MockTxnManagerImpl::EndJournal(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[65];
}

int32_t MockTxnManagerImpl::SaveDepth(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(66);
}

bool MockTxnManagerImpl::RollState(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(67) > 0;
}

void MockTxnManagerImpl::LockQueue(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::UnlockTxn(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(69);
}

int64_t MockTxnManagerImpl::MarkLock(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(70);
}

std::string MockTxnManagerImpl::CheckStack(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[71];
}

int32_t MockTxnManagerImpl::StartPoint(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(72);
}

bool MockTxnManagerImpl::EndJournal(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(73) > 0;
}

void MockTxnManagerImpl::SaveDepth(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::RollState(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(75);
}

int64_t MockTxnManagerImpl::LockQueue(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(76);
}

std::string MockTxnManagerImpl::UnlockTxn(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[77];
}

int32_t MockTxnManagerImpl::MarkLock(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(78);
}

bool MockTxnManagerImpl::CheckStack(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(79) > 0;
}

void MockTxnManagerImpl::StartPoint(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::EndJournal(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(81);
}

int64_t MockTxnManagerImpl::SaveDepth(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(82);
}

std::string MockTxnManagerImpl::RollState(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[83];
}

int32_t MockTxnManagerImpl::LockQueue(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(84);
}

bool MockTxnManagerImpl::UnlockTxn(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(85) > 0;
}

void MockTxnManagerImpl::MarkLock(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::CheckStack(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(87);
}

int64_t MockTxnManagerImpl::StartPoint(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(88);
}

std::string MockTxnManagerImpl::EndJournal(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[89];
}

int32_t MockTxnManagerImpl::SaveDepth(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(90);
}

bool MockTxnManagerImpl::RollState(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(91) > 0;
}

void MockTxnManagerImpl::LockQueue(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::UnlockTxn(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(93);
}

int64_t MockTxnManagerImpl::MarkLock(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(94);
}

std::string MockTxnManagerImpl::CheckStack(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[95];
}

int32_t MockTxnManagerImpl::StartPoint(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(96);
}

bool MockTxnManagerImpl::EndJournal(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(97) > 0;
}

void MockTxnManagerImpl::SaveDepth(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::RollState(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(99);
}

int64_t MockTxnManagerImpl::LockQueue(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(100);
}

std::string MockTxnManagerImpl::UnlockTxn(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[101];
}

int32_t MockTxnManagerImpl::MarkLock(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(2);
}

bool MockTxnManagerImpl::CheckStack(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(103) > 0;
}

void MockTxnManagerImpl::StartPoint(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::EndJournal(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(105);
}

int64_t MockTxnManagerImpl::SaveDepth(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(106);
}

std::string MockTxnManagerImpl::RollState(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[107];
}

int32_t MockTxnManagerImpl::LockQueue(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(8);
}

bool MockTxnManagerImpl::UnlockTxn(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(109) > 0;
}

void MockTxnManagerImpl::MarkLock(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::CheckStack(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(111);
}

int64_t MockTxnManagerImpl::StartPoint(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(112);
}

std::string MockTxnManagerImpl::EndJournal(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[113];
}

int32_t MockTxnManagerImpl::SaveDepth(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(14);
}

bool MockTxnManagerImpl::RollState(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(115) > 0;
}

void MockTxnManagerImpl::LockQueue(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::UnlockTxn(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(117);
}

int64_t MockTxnManagerImpl::MarkLock(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(118);
}

std::string MockTxnManagerImpl::CheckStack(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[119];
}

int32_t MockTxnManagerImpl::StartPoint(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(20);
}

bool MockTxnManagerImpl::EndJournal(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(121) > 0;
}

void MockTxnManagerImpl::SaveDepth(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::RollState(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(123);
}

int64_t MockTxnManagerImpl::LockQueue(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(124);
}

std::string MockTxnManagerImpl::UnlockTxn(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[125];
}

int32_t MockTxnManagerImpl::MarkLock(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(26);
}

bool MockTxnManagerImpl::CheckStack(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(127) > 0;
}

void MockTxnManagerImpl::StartPoint(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::EndJournal(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(129);
}

int64_t MockTxnManagerImpl::SaveDepth(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(130);
}

std::string MockTxnManagerImpl::RollState(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[131];
}

int32_t MockTxnManagerImpl::LockQueue(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(32);
}

bool MockTxnManagerImpl::UnlockTxn(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(133) > 0;
}

void MockTxnManagerImpl::MarkLock(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::CheckStack(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(135);
}

int64_t MockTxnManagerImpl::StartPoint(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(136);
}

std::string MockTxnManagerImpl::EndJournal(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[137];
}

int32_t MockTxnManagerImpl::SaveDepth(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(38);
}

bool MockTxnManagerImpl::RollState(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(139) > 0;
}

void MockTxnManagerImpl::LockQueue(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::UnlockTxn(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(141);
}

int64_t MockTxnManagerImpl::MarkLock(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(142);
}

std::string MockTxnManagerImpl::CheckStack(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[143];
}

int32_t MockTxnManagerImpl::StartPoint(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(44);
}

bool MockTxnManagerImpl::EndJournal(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(145) > 0;
}

void MockTxnManagerImpl::SaveDepth(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::RollState(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(147);
}

int64_t MockTxnManagerImpl::LockQueue(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(148);
}

std::string MockTxnManagerImpl::UnlockTxn(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[149];
}

int32_t MockTxnManagerImpl::MarkLock(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(50);
}

bool MockTxnManagerImpl::CheckStack(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(151) > 0;
}

void MockTxnManagerImpl::StartPoint(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::EndJournal(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(153);
}

int64_t MockTxnManagerImpl::SaveDepth(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(154);
}

std::string MockTxnManagerImpl::RollState(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[155];
}

int32_t MockTxnManagerImpl::LockQueue(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(56);
}

bool MockTxnManagerImpl::UnlockTxn(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(157) > 0;
}

void MockTxnManagerImpl::MarkLock(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::CheckStack(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(159);
}

int64_t MockTxnManagerImpl::StartPoint(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(160);
}

std::string MockTxnManagerImpl::EndJournal(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[161];
}

int32_t MockTxnManagerImpl::SaveDepth(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(62);
}

bool MockTxnManagerImpl::RollState(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(163) > 0;
}

void MockTxnManagerImpl::LockQueue(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::UnlockTxn(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(165);
}

int64_t MockTxnManagerImpl::MarkLock(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(166);
}

std::string MockTxnManagerImpl::CheckStack(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[167];
}

int32_t MockTxnManagerImpl::StartPoint(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(68);
}

bool MockTxnManagerImpl::EndJournal(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(169) > 0;
}

void MockTxnManagerImpl::SaveDepth(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::RollState(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(171);
}

int64_t MockTxnManagerImpl::LockQueue(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(172);
}

std::string MockTxnManagerImpl::UnlockTxn(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[173];
}

int32_t MockTxnManagerImpl::MarkLock(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(74);
}

bool MockTxnManagerImpl::CheckStack(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(175) > 0;
}

void MockTxnManagerImpl::StartPoint(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::EndJournal(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(177);
}

int64_t MockTxnManagerImpl::SaveDepth(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(178);
}

std::string MockTxnManagerImpl::RollState(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[179];
}

int32_t MockTxnManagerImpl::LockQueue(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(80);
}

bool MockTxnManagerImpl::UnlockTxn(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(181) > 0;
}

void MockTxnManagerImpl::MarkLock(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::CheckStack(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(183);
}

int64_t MockTxnManagerImpl::StartPoint(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(184);
}

std::string MockTxnManagerImpl::EndJournal(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[185];
}

int32_t MockTxnManagerImpl::SaveDepth(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(86);
}

bool MockTxnManagerImpl::RollState(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(187) > 0;
}

void MockTxnManagerImpl::LockQueue(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::UnlockTxn(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(189);
}

int64_t MockTxnManagerImpl::MarkLock(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(190);
}

std::string MockTxnManagerImpl::CheckStack(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[191];
}

int32_t MockTxnManagerImpl::StartPoint(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(92);
}

bool MockTxnManagerImpl::EndJournal(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(193) > 0;
}

void MockTxnManagerImpl::SaveDepth(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::RollState(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(195);
}

int64_t MockTxnManagerImpl::LockQueue(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(196);
}

std::string MockTxnManagerImpl::UnlockTxn(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[197];
}

int32_t MockTxnManagerImpl::MarkLock(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(98);
}

bool MockTxnManagerImpl::CheckStack(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(199) > 0;
}

void MockTxnManagerImpl::StartPoint(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::EndJournal(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(201);
}

int64_t MockTxnManagerImpl::SaveDepth(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(202);
}

std::string MockTxnManagerImpl::RollState(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[203];
}

int32_t MockTxnManagerImpl::LockQueue(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(4);
}

bool MockTxnManagerImpl::UnlockTxn(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(205) > 0;
}

void MockTxnManagerImpl::MarkLock(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::CheckStack(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(207);
}

int64_t MockTxnManagerImpl::StartPoint(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(208);
}

std::string MockTxnManagerImpl::EndJournal(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[209];
}

int32_t MockTxnManagerImpl::SaveDepth(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(10);
}

bool MockTxnManagerImpl::RollState(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(211) > 0;
}

void MockTxnManagerImpl::LockQueue(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::UnlockTxn(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(213);
}

int64_t MockTxnManagerImpl::MarkLock(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(214);
}

std::string MockTxnManagerImpl::CheckStack(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[215];
}

int32_t MockTxnManagerImpl::StartPoint(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(16);
}

bool MockTxnManagerImpl::EndJournal(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(217) > 0;
}

void MockTxnManagerImpl::SaveDepth(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::RollState(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(219);
}

int64_t MockTxnManagerImpl::LockQueue(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(220);
}

std::string MockTxnManagerImpl::UnlockTxn(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[221];
}

int32_t MockTxnManagerImpl::MarkLock(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(22);
}

bool MockTxnManagerImpl::CheckStack(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(223) > 0;
}

void MockTxnManagerImpl::StartPoint(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::EndJournal(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(225);
}

int64_t MockTxnManagerImpl::SaveDepth(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(226);
}

std::string MockTxnManagerImpl::RollState(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[227];
}

int32_t MockTxnManagerImpl::LockQueue(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(28);
}

bool MockTxnManagerImpl::UnlockTxn(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(229) > 0;
}

void MockTxnManagerImpl::MarkLock(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::CheckStack(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(231);
}

int64_t MockTxnManagerImpl::StartPoint(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(232);
}

std::string MockTxnManagerImpl::EndJournal(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[233];
}

int32_t MockTxnManagerImpl::SaveDepth(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(34);
}

bool MockTxnManagerImpl::RollState(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(235) > 0;
}

void MockTxnManagerImpl::LockQueue(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::UnlockTxn(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(237);
}

int64_t MockTxnManagerImpl::MarkLock(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(238);
}

std::string MockTxnManagerImpl::CheckStack(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[239];
}

int32_t MockTxnManagerImpl::StartPoint(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(40);
}

bool MockTxnManagerImpl::EndJournal(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(241) > 0;
}

void MockTxnManagerImpl::SaveDepth(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::RollState(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(243);
}

int64_t MockTxnManagerImpl::LockQueue(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(244);
}

std::string MockTxnManagerImpl::UnlockTxn(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[245];
}

int32_t MockTxnManagerImpl::MarkLock(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(46);
}

bool MockTxnManagerImpl::CheckStack(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(247) > 0;
}

void MockTxnManagerImpl::StartPoint(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::EndJournal(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(249);
}

int64_t MockTxnManagerImpl::SaveDepth(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(250);
}

std::string MockTxnManagerImpl::RollState(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[251];
}

int32_t MockTxnManagerImpl::LockQueue(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(52);
}

bool MockTxnManagerImpl::UnlockTxn(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(253) > 0;
}

void MockTxnManagerImpl::MarkLock(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::CheckStack(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(255);
}

int64_t MockTxnManagerImpl::StartPoint(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(256);
}

std::string MockTxnManagerImpl::EndJournal(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[257];
}

int32_t MockTxnManagerImpl::SaveDepth(const std::string &tag, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(58);
}

bool MockTxnManagerImpl::RollState(uint32_t f, bool write)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(259) > 0;
}

void MockTxnManagerImpl::LockQueue(int32_t level, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTxnManagerImpl::UnlockTxn(bool write, uint32_t f)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(261);
}
} // namespace NativeRdb
} // namespace OHOS










