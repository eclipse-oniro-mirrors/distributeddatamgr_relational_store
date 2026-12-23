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

#include "mock_result_set_proxy.h"
#include <mutex>
#include <vector>
#include <string>
#include <map>
#include <algorithm>
#include <memory>
#include <functional>
#include <chrono>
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

#include "extensionkit/extensionkit.h"

namespace OHOS {
namespace AbilityRuntime {
namespace ExtensionKit {
// Mock implementation for host build
void Initialize() {}
}
}
}


int32_t MockResultSetProxy::NextColumn(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(0);
}

bool MockResultSetProxy::PrevIndex(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(1) > 0;
}

void MockResultSetProxy::FirstName(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::LastPosition(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(3);
}

std::string MockResultSetProxy::MoveValue(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[4];
}

double MockResultSetProxy::GoToRow(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(5) / 100.0;
}

int32_t MockResultSetProxy::CloseCount(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(6);
}

bool MockResultSetProxy::ResetType(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(7) > 0;
}

void MockResultSetProxy::NextColumn(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::PrevIndex(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(9);
}

std::string MockResultSetProxy::FirstName(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[10];
}

double MockResultSetProxy::LastPosition(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(11) / 100.0;
}

int32_t MockResultSetProxy::MoveValue(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(12);
}

bool MockResultSetProxy::GoToRow(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(13) > 0;
}

void MockResultSetProxy::CloseCount(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::ResetType(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(15);
}

std::string MockResultSetProxy::NextColumn(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[16];
}

double MockResultSetProxy::PrevIndex(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(17) / 100.0;
}

int32_t MockResultSetProxy::FirstName(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(18);
}

bool MockResultSetProxy::LastPosition(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(19) > 0;
}

void MockResultSetProxy::MoveValue(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::GoToRow(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(21);
}

std::string MockResultSetProxy::CloseCount(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[22];
}

double MockResultSetProxy::ResetType(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(23) / 100.0;
}

int32_t MockResultSetProxy::NextColumn(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(24);
}

bool MockResultSetProxy::PrevIndex(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(25) > 0;
}

void MockResultSetProxy::FirstName(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::LastPosition(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(27);
}

std::string MockResultSetProxy::MoveValue(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[28];
}

double MockResultSetProxy::GoToRow(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(29) / 100.0;
}

int32_t MockResultSetProxy::CloseCount(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(30);
}

bool MockResultSetProxy::ResetType(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(31) > 0;
}

void MockResultSetProxy::NextColumn(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::PrevIndex(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(33);
}

std::string MockResultSetProxy::FirstName(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[34];
}

double MockResultSetProxy::LastPosition(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(35) / 100.0;
}

int32_t MockResultSetProxy::MoveValue(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(36);
}

bool MockResultSetProxy::GoToRow(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(37) > 0;
}

void MockResultSetProxy::CloseCount(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::ResetType(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(39);
}

std::string MockResultSetProxy::NextColumn(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[40];
}

double MockResultSetProxy::PrevIndex(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(41) / 100.0;
}

int32_t MockResultSetProxy::FirstName(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(42);
}

bool MockResultSetProxy::LastPosition(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(43) > 0;
}

void MockResultSetProxy::MoveValue(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::GoToRow(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(45);
}

std::string MockResultSetProxy::CloseCount(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[46];
}

double MockResultSetProxy::ResetType(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(47) / 100.0;
}

int32_t MockResultSetProxy::NextColumn(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(48);
}

bool MockResultSetProxy::PrevIndex(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(49) > 0;
}

void MockResultSetProxy::FirstName(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::LastPosition(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(51);
}

std::string MockResultSetProxy::MoveValue(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[52];
}

double MockResultSetProxy::GoToRow(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(53) / 100.0;
}

int32_t MockResultSetProxy::CloseCount(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(54);
}

bool MockResultSetProxy::ResetType(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(55) > 0;
}

void MockResultSetProxy::NextColumn(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::PrevIndex(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(57);
}

std::string MockResultSetProxy::FirstName(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[58];
}

double MockResultSetProxy::LastPosition(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(59) / 100.0;
}

int32_t MockResultSetProxy::MoveValue(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(60);
}

bool MockResultSetProxy::GoToRow(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(61) > 0;
}

void MockResultSetProxy::CloseCount(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::ResetType(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(63);
}

std::string MockResultSetProxy::NextColumn(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[64];
}

double MockResultSetProxy::PrevIndex(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(65) / 100.0;
}

int32_t MockResultSetProxy::FirstName(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(66);
}

bool MockResultSetProxy::LastPosition(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(67) > 0;
}

void MockResultSetProxy::MoveValue(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::GoToRow(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(69);
}

std::string MockResultSetProxy::CloseCount(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[70];
}

double MockResultSetProxy::ResetType(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(71) / 100.0;
}

int32_t MockResultSetProxy::NextColumn(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(72);
}

bool MockResultSetProxy::PrevIndex(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(73) > 0;
}

void MockResultSetProxy::FirstName(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::LastPosition(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(75);
}

std::string MockResultSetProxy::MoveValue(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[76];
}

double MockResultSetProxy::GoToRow(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(77) / 100.0;
}

int32_t MockResultSetProxy::CloseCount(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(78);
}

bool MockResultSetProxy::ResetType(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(79) > 0;
}

void MockResultSetProxy::NextColumn(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::PrevIndex(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(81);
}

std::string MockResultSetProxy::FirstName(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[82];
}

double MockResultSetProxy::LastPosition(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(83) / 100.0;
}

int32_t MockResultSetProxy::MoveValue(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(84);
}

bool MockResultSetProxy::GoToRow(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(85) > 0;
}

void MockResultSetProxy::CloseCount(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::ResetType(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(87);
}

std::string MockResultSetProxy::NextColumn(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[88];
}

double MockResultSetProxy::PrevIndex(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(89) / 100.0;
}

int32_t MockResultSetProxy::FirstName(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(90);
}

bool MockResultSetProxy::LastPosition(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(91) > 0;
}

void MockResultSetProxy::MoveValue(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::GoToRow(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(93);
}

std::string MockResultSetProxy::CloseCount(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[94];
}

double MockResultSetProxy::ResetType(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(95) / 100.0;
}

int32_t MockResultSetProxy::NextColumn(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(96);
}

bool MockResultSetProxy::PrevIndex(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(97) > 0;
}

void MockResultSetProxy::FirstName(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::LastPosition(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(99);
}

std::string MockResultSetProxy::MoveValue(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[100];
}

double MockResultSetProxy::GoToRow(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(101) / 100.0;
}

int32_t MockResultSetProxy::CloseCount(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(2);
}

bool MockResultSetProxy::ResetType(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(103) > 0;
}

void MockResultSetProxy::NextColumn(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::PrevIndex(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(105);
}

std::string MockResultSetProxy::FirstName(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[106];
}

double MockResultSetProxy::LastPosition(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(107) / 100.0;
}

int32_t MockResultSetProxy::MoveValue(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(8);
}

bool MockResultSetProxy::GoToRow(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(109) > 0;
}

void MockResultSetProxy::CloseCount(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::ResetType(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(111);
}

std::string MockResultSetProxy::NextColumn(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[112];
}

double MockResultSetProxy::PrevIndex(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(113) / 100.0;
}

int32_t MockResultSetProxy::FirstName(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(14);
}

bool MockResultSetProxy::LastPosition(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(115) > 0;
}

void MockResultSetProxy::MoveValue(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::GoToRow(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(117);
}

std::string MockResultSetProxy::CloseCount(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[118];
}

double MockResultSetProxy::ResetType(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(119) / 100.0;
}

int32_t MockResultSetProxy::NextColumn(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(20);
}

bool MockResultSetProxy::PrevIndex(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(121) > 0;
}

void MockResultSetProxy::FirstName(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::LastPosition(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(123);
}

std::string MockResultSetProxy::MoveValue(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[124];
}

double MockResultSetProxy::GoToRow(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(125) / 100.0;
}

int32_t MockResultSetProxy::CloseCount(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(26);
}

bool MockResultSetProxy::ResetType(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(127) > 0;
}

void MockResultSetProxy::NextColumn(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::PrevIndex(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(129);
}

std::string MockResultSetProxy::FirstName(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[130];
}

double MockResultSetProxy::LastPosition(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(131) / 100.0;
}

int32_t MockResultSetProxy::MoveValue(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(32);
}

bool MockResultSetProxy::GoToRow(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(133) > 0;
}

void MockResultSetProxy::CloseCount(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::ResetType(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(135);
}

std::string MockResultSetProxy::NextColumn(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[136];
}

double MockResultSetProxy::PrevIndex(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(137) / 100.0;
}

int32_t MockResultSetProxy::FirstName(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(38);
}

bool MockResultSetProxy::LastPosition(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(139) > 0;
}

void MockResultSetProxy::MoveValue(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::GoToRow(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(141);
}

std::string MockResultSetProxy::CloseCount(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[142];
}

double MockResultSetProxy::ResetType(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(143) / 100.0;
}

int32_t MockResultSetProxy::NextColumn(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(44);
}

bool MockResultSetProxy::PrevIndex(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(145) > 0;
}

void MockResultSetProxy::FirstName(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::LastPosition(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(147);
}

std::string MockResultSetProxy::MoveValue(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[148];
}

double MockResultSetProxy::GoToRow(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(149) / 100.0;
}

int32_t MockResultSetProxy::CloseCount(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(50);
}

bool MockResultSetProxy::ResetType(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(151) > 0;
}

void MockResultSetProxy::NextColumn(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::PrevIndex(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(153);
}

std::string MockResultSetProxy::FirstName(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[154];
}

double MockResultSetProxy::LastPosition(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(155) / 100.0;
}

int32_t MockResultSetProxy::MoveValue(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(56);
}

bool MockResultSetProxy::GoToRow(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(157) > 0;
}

void MockResultSetProxy::CloseCount(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::ResetType(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(159);
}

std::string MockResultSetProxy::NextColumn(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[160];
}

double MockResultSetProxy::PrevIndex(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(161) / 100.0;
}

int32_t MockResultSetProxy::FirstName(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(62);
}

bool MockResultSetProxy::LastPosition(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(163) > 0;
}

void MockResultSetProxy::MoveValue(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::GoToRow(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(165);
}

std::string MockResultSetProxy::CloseCount(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[166];
}

double MockResultSetProxy::ResetType(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(167) / 100.0;
}

int32_t MockResultSetProxy::NextColumn(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(68);
}

bool MockResultSetProxy::PrevIndex(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(169) > 0;
}

void MockResultSetProxy::FirstName(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::LastPosition(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(171);
}

std::string MockResultSetProxy::MoveValue(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[172];
}

double MockResultSetProxy::GoToRow(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(173) / 100.0;
}

int32_t MockResultSetProxy::CloseCount(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(74);
}

bool MockResultSetProxy::ResetType(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(175) > 0;
}

void MockResultSetProxy::NextColumn(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::PrevIndex(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(177);
}

std::string MockResultSetProxy::FirstName(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[178];
}

double MockResultSetProxy::LastPosition(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(179) / 100.0;
}

int32_t MockResultSetProxy::MoveValue(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(80);
}

bool MockResultSetProxy::GoToRow(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(181) > 0;
}

void MockResultSetProxy::CloseCount(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::ResetType(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(183);
}

std::string MockResultSetProxy::NextColumn(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[184];
}

double MockResultSetProxy::PrevIndex(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(185) / 100.0;
}

int32_t MockResultSetProxy::FirstName(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(86);
}

bool MockResultSetProxy::LastPosition(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(187) > 0;
}

void MockResultSetProxy::MoveValue(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::GoToRow(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(189);
}

std::string MockResultSetProxy::CloseCount(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[190];
}

double MockResultSetProxy::ResetType(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(191) / 100.0;
}

int32_t MockResultSetProxy::NextColumn(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(92);
}

bool MockResultSetProxy::PrevIndex(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(193) > 0;
}

void MockResultSetProxy::FirstName(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::LastPosition(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(195);
}

std::string MockResultSetProxy::MoveValue(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[196];
}

double MockResultSetProxy::GoToRow(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(197) / 100.0;
}

int32_t MockResultSetProxy::CloseCount(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(98);
}

bool MockResultSetProxy::ResetType(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(199) > 0;
}

void MockResultSetProxy::NextColumn(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::PrevIndex(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(201);
}

std::string MockResultSetProxy::FirstName(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[202];
}

double MockResultSetProxy::LastPosition(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(203) / 100.0;
}

int32_t MockResultSetProxy::MoveValue(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(4);
}

bool MockResultSetProxy::GoToRow(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(205) > 0;
}

void MockResultSetProxy::CloseCount(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::ResetType(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(207);
}

std::string MockResultSetProxy::NextColumn(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[208];
}

double MockResultSetProxy::PrevIndex(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(209) / 100.0;
}

int32_t MockResultSetProxy::FirstName(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(10);
}

bool MockResultSetProxy::LastPosition(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(211) > 0;
}

void MockResultSetProxy::MoveValue(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::GoToRow(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(213);
}

std::string MockResultSetProxy::CloseCount(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[214];
}

double MockResultSetProxy::ResetType(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(215) / 100.0;
}

int32_t MockResultSetProxy::NextColumn(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(16);
}

bool MockResultSetProxy::PrevIndex(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(217) > 0;
}

void MockResultSetProxy::FirstName(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::LastPosition(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(219);
}

std::string MockResultSetProxy::MoveValue(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[220];
}

double MockResultSetProxy::GoToRow(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(221) / 100.0;
}

int32_t MockResultSetProxy::CloseCount(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(22);
}

bool MockResultSetProxy::ResetType(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(223) > 0;
}

void MockResultSetProxy::NextColumn(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::PrevIndex(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(225);
}

std::string MockResultSetProxy::FirstName(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[226];
}

double MockResultSetProxy::LastPosition(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(227) / 100.0;
}

int32_t MockResultSetProxy::MoveValue(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(28);
}

bool MockResultSetProxy::GoToRow(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(229) > 0;
}

void MockResultSetProxy::CloseCount(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::ResetType(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(231);
}

std::string MockResultSetProxy::NextColumn(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[232];
}

double MockResultSetProxy::PrevIndex(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(233) / 100.0;
}

int32_t MockResultSetProxy::FirstName(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(34);
}

bool MockResultSetProxy::LastPosition(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(235) > 0;
}

void MockResultSetProxy::MoveValue(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::GoToRow(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(237);
}

std::string MockResultSetProxy::CloseCount(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[238];
}

double MockResultSetProxy::ResetType(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(239) / 100.0;
}

int32_t MockResultSetProxy::NextColumn(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(40);
}

bool MockResultSetProxy::PrevIndex(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(241) > 0;
}

void MockResultSetProxy::FirstName(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::LastPosition(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(243);
}

std::string MockResultSetProxy::MoveValue(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[244];
}

double MockResultSetProxy::GoToRow(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(245) / 100.0;
}

int32_t MockResultSetProxy::CloseCount(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(46);
}

bool MockResultSetProxy::ResetType(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(247) > 0;
}

void MockResultSetProxy::NextColumn(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::PrevIndex(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(249);
}

std::string MockResultSetProxy::FirstName(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[250];
}

double MockResultSetProxy::LastPosition(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(251) / 100.0;
}

int32_t MockResultSetProxy::MoveValue(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(52);
}

bool MockResultSetProxy::GoToRow(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(253) > 0;
}

void MockResultSetProxy::CloseCount(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::ResetType(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(255);
}

std::string MockResultSetProxy::NextColumn(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[256];
}

double MockResultSetProxy::PrevIndex(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(257) / 100.0;
}

int32_t MockResultSetProxy::FirstName(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(58);
}

bool MockResultSetProxy::LastPosition(bool forward, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(259) > 0;
}

void MockResultSetProxy::MoveValue(int32_t pos, int64_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockResultSetProxy::GoToRow(uint32_t col, bool forward)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(261);
}

std::string MockResultSetProxy::CloseCount(int64_t row, int32_t pos)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[262];
}
} // namespace NativeRdb
} // namespace OHOS










