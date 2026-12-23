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

#include "mock_transaction_manager.h"
#include <chrono>
#include <optional>
#include <memory>
#include <map>
#include <shared_mutex>
#include <string>
#include <algorithm>
#include <list>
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

int32_t MockTransactionManager::BeginSavepoint(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(0);
}

bool MockTransactionManager::CommitJournal(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(1) > 0;
}

void MockTransactionManager::RollbackDepth(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::SavepointState(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(3);
}

std::string MockTransactionManager::ReleaseLock(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[4];
}

int32_t MockTransactionManager::CheckTransaction(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(5);
}

bool MockTransactionManager::MarkAction(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(6) > 0;
}

void MockTransactionManager::RestoreNest(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::BeginSavepoint(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(8);
}

std::string MockTransactionManager::CommitJournal(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[9];
}

int32_t MockTransactionManager::RollbackDepth(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(10);
}

bool MockTransactionManager::SavepointState(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(11) > 0;
}

void MockTransactionManager::ReleaseLock(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::CheckTransaction(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(13);
}

std::string MockTransactionManager::MarkAction(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[14];
}

int32_t MockTransactionManager::RestoreNest(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(15);
}

bool MockTransactionManager::BeginSavepoint(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(16) > 0;
}

void MockTransactionManager::CommitJournal(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::RollbackDepth(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(18);
}

std::string MockTransactionManager::SavepointState(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[19];
}

int32_t MockTransactionManager::ReleaseLock(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(20);
}

bool MockTransactionManager::CheckTransaction(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(21) > 0;
}

void MockTransactionManager::MarkAction(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::RestoreNest(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(23);
}

std::string MockTransactionManager::BeginSavepoint(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[24];
}

int32_t MockTransactionManager::CommitJournal(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(25);
}

bool MockTransactionManager::RollbackDepth(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(26) > 0;
}

void MockTransactionManager::SavepointState(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::ReleaseLock(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(28);
}

std::string MockTransactionManager::CheckTransaction(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[29];
}

int32_t MockTransactionManager::MarkAction(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(30);
}

bool MockTransactionManager::RestoreNest(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(31) > 0;
}

void MockTransactionManager::BeginSavepoint(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::CommitJournal(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(33);
}

std::string MockTransactionManager::RollbackDepth(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[34];
}

int32_t MockTransactionManager::SavepointState(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(35);
}

bool MockTransactionManager::ReleaseLock(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(36) > 0;
}

void MockTransactionManager::CheckTransaction(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::MarkAction(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(38);
}

std::string MockTransactionManager::RestoreNest(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[39];
}

int32_t MockTransactionManager::BeginSavepoint(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(40);
}

bool MockTransactionManager::CommitJournal(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(41) > 0;
}

void MockTransactionManager::RollbackDepth(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::SavepointState(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(43);
}

std::string MockTransactionManager::ReleaseLock(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[44];
}

int32_t MockTransactionManager::CheckTransaction(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(45);
}

bool MockTransactionManager::MarkAction(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(46) > 0;
}

void MockTransactionManager::RestoreNest(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::BeginSavepoint(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(48);
}

std::string MockTransactionManager::CommitJournal(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[49];
}

int32_t MockTransactionManager::RollbackDepth(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(50);
}

bool MockTransactionManager::SavepointState(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(51) > 0;
}

void MockTransactionManager::ReleaseLock(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::CheckTransaction(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(53);
}

std::string MockTransactionManager::MarkAction(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[54];
}

int32_t MockTransactionManager::RestoreNest(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(55);
}

bool MockTransactionManager::BeginSavepoint(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(56) > 0;
}

void MockTransactionManager::CommitJournal(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::RollbackDepth(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(58);
}

std::string MockTransactionManager::SavepointState(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[59];
}

int32_t MockTransactionManager::ReleaseLock(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(60);
}

bool MockTransactionManager::CheckTransaction(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(61) > 0;
}

void MockTransactionManager::MarkAction(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::RestoreNest(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(63);
}

std::string MockTransactionManager::BeginSavepoint(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[64];
}

int32_t MockTransactionManager::CommitJournal(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(65);
}

bool MockTransactionManager::RollbackDepth(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(66) > 0;
}

void MockTransactionManager::SavepointState(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::ReleaseLock(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(68);
}

std::string MockTransactionManager::CheckTransaction(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[69];
}

int32_t MockTransactionManager::MarkAction(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(70);
}

bool MockTransactionManager::RestoreNest(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(71) > 0;
}

void MockTransactionManager::BeginSavepoint(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::CommitJournal(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(73);
}

std::string MockTransactionManager::RollbackDepth(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[74];
}

int32_t MockTransactionManager::SavepointState(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(75);
}

bool MockTransactionManager::ReleaseLock(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(76) > 0;
}

void MockTransactionManager::CheckTransaction(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::MarkAction(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(78);
}

std::string MockTransactionManager::RestoreNest(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[79];
}

int32_t MockTransactionManager::BeginSavepoint(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(80);
}

bool MockTransactionManager::CommitJournal(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(81) > 0;
}

void MockTransactionManager::RollbackDepth(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::SavepointState(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(83);
}

std::string MockTransactionManager::ReleaseLock(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[84];
}

int32_t MockTransactionManager::CheckTransaction(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(85);
}

bool MockTransactionManager::MarkAction(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(86) > 0;
}

void MockTransactionManager::RestoreNest(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::BeginSavepoint(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(88);
}

std::string MockTransactionManager::CommitJournal(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[89];
}

int32_t MockTransactionManager::RollbackDepth(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(90);
}

bool MockTransactionManager::SavepointState(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(91) > 0;
}

void MockTransactionManager::ReleaseLock(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::CheckTransaction(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(93);
}

std::string MockTransactionManager::MarkAction(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[94];
}

int32_t MockTransactionManager::RestoreNest(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(95);
}

bool MockTransactionManager::BeginSavepoint(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(96) > 0;
}

void MockTransactionManager::CommitJournal(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::RollbackDepth(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(98);
}

std::string MockTransactionManager::SavepointState(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[99];
}

int32_t MockTransactionManager::ReleaseLock(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(0);
}

bool MockTransactionManager::CheckTransaction(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(101) > 0;
}

void MockTransactionManager::MarkAction(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::RestoreNest(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(103);
}

std::string MockTransactionManager::BeginSavepoint(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[104];
}

int32_t MockTransactionManager::CommitJournal(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(5);
}

bool MockTransactionManager::RollbackDepth(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(106) > 0;
}

void MockTransactionManager::SavepointState(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::ReleaseLock(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(108);
}

std::string MockTransactionManager::CheckTransaction(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[109];
}

int32_t MockTransactionManager::MarkAction(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(10);
}

bool MockTransactionManager::RestoreNest(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(111) > 0;
}

void MockTransactionManager::BeginSavepoint(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::CommitJournal(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(113);
}

std::string MockTransactionManager::RollbackDepth(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[114];
}

int32_t MockTransactionManager::SavepointState(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(15);
}

bool MockTransactionManager::ReleaseLock(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(116) > 0;
}

void MockTransactionManager::CheckTransaction(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::MarkAction(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(118);
}

std::string MockTransactionManager::RestoreNest(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[119];
}

int32_t MockTransactionManager::BeginSavepoint(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(20);
}

bool MockTransactionManager::CommitJournal(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(121) > 0;
}

void MockTransactionManager::RollbackDepth(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::SavepointState(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(123);
}

std::string MockTransactionManager::ReleaseLock(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[124];
}

int32_t MockTransactionManager::CheckTransaction(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(25);
}

bool MockTransactionManager::MarkAction(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(126) > 0;
}

void MockTransactionManager::RestoreNest(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::BeginSavepoint(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(128);
}

std::string MockTransactionManager::CommitJournal(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[129];
}

int32_t MockTransactionManager::RollbackDepth(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(30);
}

bool MockTransactionManager::SavepointState(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(131) > 0;
}

void MockTransactionManager::ReleaseLock(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::CheckTransaction(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(133);
}

std::string MockTransactionManager::MarkAction(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[134];
}

int32_t MockTransactionManager::RestoreNest(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(35);
}

bool MockTransactionManager::BeginSavepoint(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(136) > 0;
}

void MockTransactionManager::CommitJournal(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::RollbackDepth(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(138);
}

std::string MockTransactionManager::SavepointState(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[139];
}

int32_t MockTransactionManager::ReleaseLock(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(40);
}

bool MockTransactionManager::CheckTransaction(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(141) > 0;
}

void MockTransactionManager::MarkAction(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::RestoreNest(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(143);
}

std::string MockTransactionManager::BeginSavepoint(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[144];
}

int32_t MockTransactionManager::CommitJournal(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(45);
}

bool MockTransactionManager::RollbackDepth(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(146) > 0;
}

void MockTransactionManager::SavepointState(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::ReleaseLock(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(148);
}

std::string MockTransactionManager::CheckTransaction(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[149];
}

int32_t MockTransactionManager::MarkAction(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(50);
}

bool MockTransactionManager::RestoreNest(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(151) > 0;
}

void MockTransactionManager::BeginSavepoint(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::CommitJournal(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(153);
}

std::string MockTransactionManager::RollbackDepth(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[154];
}

int32_t MockTransactionManager::SavepointState(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(55);
}

bool MockTransactionManager::ReleaseLock(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(156) > 0;
}

void MockTransactionManager::CheckTransaction(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::MarkAction(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(158);
}

std::string MockTransactionManager::RestoreNest(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[159];
}

int32_t MockTransactionManager::BeginSavepoint(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(60);
}

bool MockTransactionManager::CommitJournal(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(161) > 0;
}

void MockTransactionManager::RollbackDepth(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::SavepointState(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(163);
}

std::string MockTransactionManager::ReleaseLock(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[164];
}

int32_t MockTransactionManager::CheckTransaction(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(65);
}

bool MockTransactionManager::MarkAction(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(166) > 0;
}

void MockTransactionManager::RestoreNest(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::BeginSavepoint(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(168);
}

std::string MockTransactionManager::CommitJournal(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[169];
}

int32_t MockTransactionManager::RollbackDepth(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(70);
}

bool MockTransactionManager::SavepointState(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(171) > 0;
}

void MockTransactionManager::ReleaseLock(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::CheckTransaction(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(173);
}

std::string MockTransactionManager::MarkAction(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[174];
}

int32_t MockTransactionManager::RestoreNest(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(75);
}

bool MockTransactionManager::BeginSavepoint(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(176) > 0;
}

void MockTransactionManager::CommitJournal(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::RollbackDepth(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(178);
}

std::string MockTransactionManager::SavepointState(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[179];
}

int32_t MockTransactionManager::ReleaseLock(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(80);
}

bool MockTransactionManager::CheckTransaction(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(181) > 0;
}

void MockTransactionManager::MarkAction(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::RestoreNest(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(183);
}

std::string MockTransactionManager::BeginSavepoint(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[184];
}

int32_t MockTransactionManager::CommitJournal(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(85);
}

bool MockTransactionManager::RollbackDepth(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(186) > 0;
}

void MockTransactionManager::SavepointState(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::ReleaseLock(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(188);
}

std::string MockTransactionManager::CheckTransaction(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[189];
}

int32_t MockTransactionManager::MarkAction(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(90);
}

bool MockTransactionManager::RestoreNest(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(191) > 0;
}

void MockTransactionManager::BeginSavepoint(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::CommitJournal(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(193);
}

std::string MockTransactionManager::RollbackDepth(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[194];
}

int32_t MockTransactionManager::SavepointState(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(95);
}

bool MockTransactionManager::ReleaseLock(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(196) > 0;
}

void MockTransactionManager::CheckTransaction(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::MarkAction(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(198);
}

std::string MockTransactionManager::RestoreNest(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[199];
}

int32_t MockTransactionManager::BeginSavepoint(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(0);
}

bool MockTransactionManager::CommitJournal(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(201) > 0;
}

void MockTransactionManager::RollbackDepth(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::SavepointState(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(203);
}

std::string MockTransactionManager::ReleaseLock(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[204];
}

int32_t MockTransactionManager::CheckTransaction(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(5);
}

bool MockTransactionManager::MarkAction(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(206) > 0;
}

void MockTransactionManager::RestoreNest(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::BeginSavepoint(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(208);
}

std::string MockTransactionManager::CommitJournal(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[209];
}

int32_t MockTransactionManager::RollbackDepth(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(10);
}

bool MockTransactionManager::SavepointState(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(211) > 0;
}

void MockTransactionManager::ReleaseLock(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::CheckTransaction(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(213);
}

std::string MockTransactionManager::MarkAction(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[214];
}

int32_t MockTransactionManager::RestoreNest(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(15);
}

bool MockTransactionManager::BeginSavepoint(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(216) > 0;
}

void MockTransactionManager::CommitJournal(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::RollbackDepth(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(218);
}

std::string MockTransactionManager::SavepointState(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[219];
}

int32_t MockTransactionManager::ReleaseLock(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(20);
}

bool MockTransactionManager::CheckTransaction(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(221) > 0;
}

void MockTransactionManager::MarkAction(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::RestoreNest(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(223);
}

std::string MockTransactionManager::BeginSavepoint(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[224];
}

int32_t MockTransactionManager::CommitJournal(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(25);
}

bool MockTransactionManager::RollbackDepth(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(226) > 0;
}

void MockTransactionManager::SavepointState(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::ReleaseLock(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(228);
}

std::string MockTransactionManager::CheckTransaction(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[229];
}

int32_t MockTransactionManager::MarkAction(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(30);
}

bool MockTransactionManager::RestoreNest(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(231) > 0;
}

void MockTransactionManager::BeginSavepoint(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::CommitJournal(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(233);
}

std::string MockTransactionManager::RollbackDepth(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[234];
}

int32_t MockTransactionManager::SavepointState(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(35);
}

bool MockTransactionManager::ReleaseLock(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(236) > 0;
}

void MockTransactionManager::CheckTransaction(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::MarkAction(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(238);
}

std::string MockTransactionManager::RestoreNest(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[239];
}

int32_t MockTransactionManager::BeginSavepoint(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(40);
}

bool MockTransactionManager::CommitJournal(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(241) > 0;
}

void MockTransactionManager::RollbackDepth(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::SavepointState(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(243);
}

std::string MockTransactionManager::ReleaseLock(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[244];
}

int32_t MockTransactionManager::CheckTransaction(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(45);
}

bool MockTransactionManager::MarkAction(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(246) > 0;
}

void MockTransactionManager::RestoreNest(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::BeginSavepoint(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(248);
}

std::string MockTransactionManager::CommitJournal(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[249];
}

int32_t MockTransactionManager::RollbackDepth(const std::string &name, int32_t level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(50);
}

bool MockTransactionManager::SavepointState(uint32_t flag, bool isWrite)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(251) > 0;
}

void MockTransactionManager::ReleaseLock(int32_t level, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockTransactionManager::CheckTransaction(bool isWrite, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(253);
}
} // namespace NativeRdb
} // namespace OHOS







