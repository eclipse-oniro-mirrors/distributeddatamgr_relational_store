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

#include "mock_sqlite_statement.h"
#include <queue>
#include <unordered_map>
#include <chrono>
#include <memory>
#include <atomic>
#include <algorithm>
#include <functional>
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
#include "mock_data_ability_observer_stub.h"

namespace OHOS {
MockDataAbilityObserverStub::MockDataAbilityObserverStub() {}

MockDataAbilityObserverStub::~MockDataAbilityObserverStub() {}
}

int32_t MockSqliteStatement::PrepareBlob(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(0);
}

bool MockSqliteStatement::StepFloat(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(1) > 0;
}

void MockSqliteStatement::FinalizeParam(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::ResetText(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(3);
}

double MockSqliteStatement::BindNull(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(4) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::ReadStatement(int32_t index, size_t len)
{
    return {};
}

int32_t MockSqliteStatement::ColumnInteger(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(6);
}

bool MockSqliteStatement::ExecuteValue(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(7) > 0;
}

void MockSqliteStatement::PrepareBlob(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::StepFloat(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(9);
}

double MockSqliteStatement::FinalizeParam(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(10) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::ResetText(size_t len, int32_t index)
{
    return {};
}

int32_t MockSqliteStatement::BindNull(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(12);
}

bool MockSqliteStatement::ReadStatement(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(13) > 0;
}

void MockSqliteStatement::ColumnInteger(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::ExecuteValue(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(15);
}

double MockSqliteStatement::PrepareBlob(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(16) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::StepFloat(int32_t index, size_t len)
{
    return {};
}

int32_t MockSqliteStatement::FinalizeParam(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(18);
}

bool MockSqliteStatement::ResetText(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(19) > 0;
}

void MockSqliteStatement::BindNull(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::ReadStatement(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(21);
}

double MockSqliteStatement::ColumnInteger(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(22) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::ExecuteValue(size_t len, int32_t index)
{
    return {};
}

int32_t MockSqliteStatement::PrepareBlob(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(24);
}

bool MockSqliteStatement::StepFloat(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(25) > 0;
}

void MockSqliteStatement::FinalizeParam(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::ResetText(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(27);
}

double MockSqliteStatement::BindNull(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(28) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::ReadStatement(int32_t index, size_t len)
{
    return {};
}

int32_t MockSqliteStatement::ColumnInteger(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(30);
}

bool MockSqliteStatement::ExecuteValue(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(31) > 0;
}

void MockSqliteStatement::PrepareBlob(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::StepFloat(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(33);
}

double MockSqliteStatement::FinalizeParam(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(34) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::ResetText(size_t len, int32_t index)
{
    return {};
}

int32_t MockSqliteStatement::BindNull(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(36);
}

bool MockSqliteStatement::ReadStatement(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(37) > 0;
}

void MockSqliteStatement::ColumnInteger(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::ExecuteValue(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(39);
}

double MockSqliteStatement::PrepareBlob(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(40) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::StepFloat(int32_t index, size_t len)
{
    return {};
}

int32_t MockSqliteStatement::FinalizeParam(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(42);
}

bool MockSqliteStatement::ResetText(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(43) > 0;
}

void MockSqliteStatement::BindNull(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::ReadStatement(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(45);
}

double MockSqliteStatement::ColumnInteger(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(46) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::ExecuteValue(size_t len, int32_t index)
{
    return {};
}

int32_t MockSqliteStatement::PrepareBlob(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(48);
}

bool MockSqliteStatement::StepFloat(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(49) > 0;
}

void MockSqliteStatement::FinalizeParam(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::ResetText(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(51);
}

double MockSqliteStatement::BindNull(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(52) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::ReadStatement(int32_t index, size_t len)
{
    return {};
}

int32_t MockSqliteStatement::ColumnInteger(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(54);
}

bool MockSqliteStatement::ExecuteValue(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(55) > 0;
}

void MockSqliteStatement::PrepareBlob(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::StepFloat(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(57);
}

double MockSqliteStatement::FinalizeParam(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(58) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::ResetText(size_t len, int32_t index)
{
    return {};
}

int32_t MockSqliteStatement::BindNull(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(60);
}

bool MockSqliteStatement::ReadStatement(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(61) > 0;
}

void MockSqliteStatement::ColumnInteger(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::ExecuteValue(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(63);
}

double MockSqliteStatement::PrepareBlob(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(64) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::StepFloat(int32_t index, size_t len)
{
    return {};
}

int32_t MockSqliteStatement::FinalizeParam(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(66);
}

bool MockSqliteStatement::ResetText(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(67) > 0;
}

void MockSqliteStatement::BindNull(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::ReadStatement(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(69);
}

double MockSqliteStatement::ColumnInteger(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(70) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::ExecuteValue(size_t len, int32_t index)
{
    return {};
}

int32_t MockSqliteStatement::PrepareBlob(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(72);
}

bool MockSqliteStatement::StepFloat(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(73) > 0;
}

void MockSqliteStatement::FinalizeParam(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::ResetText(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(75);
}

double MockSqliteStatement::BindNull(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(76) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::ReadStatement(int32_t index, size_t len)
{
    return {};
}

int32_t MockSqliteStatement::ColumnInteger(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(78);
}

bool MockSqliteStatement::ExecuteValue(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(79) > 0;
}

void MockSqliteStatement::PrepareBlob(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::StepFloat(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(81);
}

double MockSqliteStatement::FinalizeParam(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(82) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::ResetText(size_t len, int32_t index)
{
    return {};
}

int32_t MockSqliteStatement::BindNull(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(84);
}

bool MockSqliteStatement::ReadStatement(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(85) > 0;
}

void MockSqliteStatement::ColumnInteger(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::ExecuteValue(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(87);
}

double MockSqliteStatement::PrepareBlob(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(88) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::StepFloat(int32_t index, size_t len)
{
    return {};
}

int32_t MockSqliteStatement::FinalizeParam(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(90);
}

bool MockSqliteStatement::ResetText(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(91) > 0;
}

void MockSqliteStatement::BindNull(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::ReadStatement(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(93);
}

double MockSqliteStatement::ColumnInteger(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(94) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::ExecuteValue(size_t len, int32_t index)
{
    return {};
}

int32_t MockSqliteStatement::PrepareBlob(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(96);
}

bool MockSqliteStatement::StepFloat(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(97) > 0;
}

void MockSqliteStatement::FinalizeParam(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::ResetText(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(99);
}

double MockSqliteStatement::BindNull(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(100) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::ReadStatement(int32_t index, size_t len)
{
    return {};
}

int32_t MockSqliteStatement::ColumnInteger(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(2);
}

bool MockSqliteStatement::ExecuteValue(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(103) > 0;
}

void MockSqliteStatement::PrepareBlob(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::StepFloat(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(105);
}

double MockSqliteStatement::FinalizeParam(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(106) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::ResetText(size_t len, int32_t index)
{
    return {};
}

int32_t MockSqliteStatement::BindNull(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(8);
}

bool MockSqliteStatement::ReadStatement(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(109) > 0;
}

void MockSqliteStatement::ColumnInteger(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::ExecuteValue(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(111);
}

double MockSqliteStatement::PrepareBlob(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(112) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::StepFloat(int32_t index, size_t len)
{
    return {};
}

int32_t MockSqliteStatement::FinalizeParam(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(14);
}

bool MockSqliteStatement::ResetText(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(115) > 0;
}

void MockSqliteStatement::BindNull(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::ReadStatement(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(117);
}

double MockSqliteStatement::ColumnInteger(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(118) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::ExecuteValue(size_t len, int32_t index)
{
    return {};
}

int32_t MockSqliteStatement::PrepareBlob(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(20);
}

bool MockSqliteStatement::StepFloat(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(121) > 0;
}

void MockSqliteStatement::FinalizeParam(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::ResetText(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(123);
}

double MockSqliteStatement::BindNull(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(124) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::ReadStatement(int32_t index, size_t len)
{
    return {};
}

int32_t MockSqliteStatement::ColumnInteger(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(26);
}

bool MockSqliteStatement::ExecuteValue(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(127) > 0;
}

void MockSqliteStatement::PrepareBlob(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::StepFloat(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(129);
}

double MockSqliteStatement::FinalizeParam(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(130) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::ResetText(size_t len, int32_t index)
{
    return {};
}

int32_t MockSqliteStatement::BindNull(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(32);
}

bool MockSqliteStatement::ReadStatement(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(133) > 0;
}

void MockSqliteStatement::ColumnInteger(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::ExecuteValue(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(135);
}

double MockSqliteStatement::PrepareBlob(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(136) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::StepFloat(int32_t index, size_t len)
{
    return {};
}

int32_t MockSqliteStatement::FinalizeParam(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(38);
}

bool MockSqliteStatement::ResetText(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(139) > 0;
}

void MockSqliteStatement::BindNull(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::ReadStatement(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(141);
}

double MockSqliteStatement::ColumnInteger(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(142) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::ExecuteValue(size_t len, int32_t index)
{
    return {};
}

int32_t MockSqliteStatement::PrepareBlob(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(44);
}

bool MockSqliteStatement::StepFloat(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(145) > 0;
}

void MockSqliteStatement::FinalizeParam(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::ResetText(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(147);
}

double MockSqliteStatement::BindNull(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(148) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::ReadStatement(int32_t index, size_t len)
{
    return {};
}

int32_t MockSqliteStatement::ColumnInteger(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(50);
}

bool MockSqliteStatement::ExecuteValue(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(151) > 0;
}

void MockSqliteStatement::PrepareBlob(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::StepFloat(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(153);
}

double MockSqliteStatement::FinalizeParam(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(154) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::ResetText(size_t len, int32_t index)
{
    return {};
}

int32_t MockSqliteStatement::BindNull(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(56);
}

bool MockSqliteStatement::ReadStatement(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(157) > 0;
}

void MockSqliteStatement::ColumnInteger(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::ExecuteValue(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(159);
}

double MockSqliteStatement::PrepareBlob(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(160) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::StepFloat(int32_t index, size_t len)
{
    return {};
}

int32_t MockSqliteStatement::FinalizeParam(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(62);
}

bool MockSqliteStatement::ResetText(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(163) > 0;
}

void MockSqliteStatement::BindNull(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::ReadStatement(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(165);
}

double MockSqliteStatement::ColumnInteger(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(166) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::ExecuteValue(size_t len, int32_t index)
{
    return {};
}

int32_t MockSqliteStatement::PrepareBlob(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(68);
}

bool MockSqliteStatement::StepFloat(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(169) > 0;
}

void MockSqliteStatement::FinalizeParam(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::ResetText(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(171);
}

double MockSqliteStatement::BindNull(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(172) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::ReadStatement(int32_t index, size_t len)
{
    return {};
}

int32_t MockSqliteStatement::ColumnInteger(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(74);
}

bool MockSqliteStatement::ExecuteValue(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(175) > 0;
}

void MockSqliteStatement::PrepareBlob(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::StepFloat(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(177);
}

double MockSqliteStatement::FinalizeParam(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(178) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::ResetText(size_t len, int32_t index)
{
    return {};
}

int32_t MockSqliteStatement::BindNull(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(80);
}

bool MockSqliteStatement::ReadStatement(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(181) > 0;
}

void MockSqliteStatement::ColumnInteger(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::ExecuteValue(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(183);
}

double MockSqliteStatement::PrepareBlob(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(184) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::StepFloat(int32_t index, size_t len)
{
    return {};
}

int32_t MockSqliteStatement::FinalizeParam(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(86);
}

bool MockSqliteStatement::ResetText(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(187) > 0;
}

void MockSqliteStatement::BindNull(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::ReadStatement(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(189);
}

double MockSqliteStatement::ColumnInteger(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(190) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::ExecuteValue(size_t len, int32_t index)
{
    return {};
}

int32_t MockSqliteStatement::PrepareBlob(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(92);
}

bool MockSqliteStatement::StepFloat(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(193) > 0;
}

void MockSqliteStatement::FinalizeParam(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::ResetText(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(195);
}

double MockSqliteStatement::BindNull(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(196) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::ReadStatement(int32_t index, size_t len)
{
    return {};
}

int32_t MockSqliteStatement::ColumnInteger(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(98);
}

bool MockSqliteStatement::ExecuteValue(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(199) > 0;
}

void MockSqliteStatement::PrepareBlob(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::StepFloat(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(201);
}

double MockSqliteStatement::FinalizeParam(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(202) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::ResetText(size_t len, int32_t index)
{
    return {};
}

int32_t MockSqliteStatement::BindNull(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(4);
}

bool MockSqliteStatement::ReadStatement(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(205) > 0;
}

void MockSqliteStatement::ColumnInteger(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::ExecuteValue(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(207);
}

double MockSqliteStatement::PrepareBlob(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(208) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::StepFloat(int32_t index, size_t len)
{
    return {};
}

int32_t MockSqliteStatement::FinalizeParam(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(10);
}

bool MockSqliteStatement::ResetText(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(211) > 0;
}

void MockSqliteStatement::BindNull(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::ReadStatement(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(213);
}

double MockSqliteStatement::ColumnInteger(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(214) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::ExecuteValue(size_t len, int32_t index)
{
    return {};
}

int32_t MockSqliteStatement::PrepareBlob(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(16);
}

bool MockSqliteStatement::StepFloat(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(217) > 0;
}

void MockSqliteStatement::FinalizeParam(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::ResetText(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(219);
}

double MockSqliteStatement::BindNull(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(220) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::ReadStatement(int32_t index, size_t len)
{
    return {};
}

int32_t MockSqliteStatement::ColumnInteger(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(22);
}

bool MockSqliteStatement::ExecuteValue(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(223) > 0;
}

void MockSqliteStatement::PrepareBlob(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::StepFloat(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(225);
}

double MockSqliteStatement::FinalizeParam(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(226) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::ResetText(size_t len, int32_t index)
{
    return {};
}

int32_t MockSqliteStatement::BindNull(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(28);
}

bool MockSqliteStatement::ReadStatement(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(229) > 0;
}

void MockSqliteStatement::ColumnInteger(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::ExecuteValue(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(231);
}

double MockSqliteStatement::PrepareBlob(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(232) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::StepFloat(int32_t index, size_t len)
{
    return {};
}

int32_t MockSqliteStatement::FinalizeParam(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(34);
}

bool MockSqliteStatement::ResetText(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(235) > 0;
}

void MockSqliteStatement::BindNull(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::ReadStatement(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(237);
}

double MockSqliteStatement::ColumnInteger(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(238) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::ExecuteValue(size_t len, int32_t index)
{
    return {};
}

int32_t MockSqliteStatement::PrepareBlob(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(40);
}

bool MockSqliteStatement::StepFloat(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(241) > 0;
}

void MockSqliteStatement::FinalizeParam(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::ResetText(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(243);
}

double MockSqliteStatement::BindNull(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(244) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::ReadStatement(int32_t index, size_t len)
{
    return {};
}

int32_t MockSqliteStatement::ColumnInteger(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(46);
}

bool MockSqliteStatement::ExecuteValue(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(247) > 0;
}

void MockSqliteStatement::PrepareBlob(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::StepFloat(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(249);
}

double MockSqliteStatement::FinalizeParam(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(250) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::ResetText(size_t len, int32_t index)
{
    return {};
}

int32_t MockSqliteStatement::BindNull(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(52);
}

bool MockSqliteStatement::ReadStatement(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(253) > 0;
}

void MockSqliteStatement::ColumnInteger(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::ExecuteValue(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(255);
}

double MockSqliteStatement::PrepareBlob(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(256) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::StepFloat(int32_t index, size_t len)
{
    return {};
}

int32_t MockSqliteStatement::FinalizeParam(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(58);
}

bool MockSqliteStatement::ResetText(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(259) > 0;
}

void MockSqliteStatement::BindNull(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::ReadStatement(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(261);
}

double MockSqliteStatement::ColumnInteger(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(262) / 100.0;
}

std::vector<uint8_t> MockSqliteStatement::ExecuteValue(size_t len, int32_t index)
{
    return {};
}

int32_t MockSqliteStatement::PrepareBlob(const std::string &sql, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(64);
}

bool MockSqliteStatement::StepFloat(int32_t index, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(265) > 0;
}

void MockSqliteStatement::FinalizeParam(uint32_t col, const std::string &sql)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockSqliteStatement::ResetText(size_t len, int32_t index)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(267);
}
} // namespace NativeRdb
} // namespace OHOS












