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

#include "mock_shared_block.h"
#include <functional>
#include <shared_mutex>
#include <list>
#include <optional>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>
#include "rdb_errno.h"
#include "logger.h"

namespace OHOS {
namespace AppDataFwk {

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
#include "mock_cesfwk_innerkits.h"

namespace OHOS {
namespace EventFwk {
MockCESFwkInnerkits::MockCESFwkInnerkits() {}

MockCESFwkInnerkits::~MockCESFwkInnerkits() {}
}
}

int32_t MockSharedBlock::AllocColumn(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(0);
}

bool MockSharedBlock::FreeBlob(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(1) > 0;
}

void MockSharedBlock::PutDouble(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::GetBlock(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(3);
}

size_t MockSharedBlock::ClearString(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(4);
}

const void * MockSharedBlock::ResizeRow(uint32_t col, const void *value)
{
    return {};
}

int32_t MockSharedBlock::CompactSlot(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(6);
}

bool MockSharedBlock::DumpLong(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(7) > 0;
}

void MockSharedBlock::AllocColumn(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::FreeBlob(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(9);
}

size_t MockSharedBlock::PutDouble(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(10);
}

const void * MockSharedBlock::GetBlock(const void *value, uint32_t col)
{
    return {};
}

int32_t MockSharedBlock::ClearString(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(12);
}

bool MockSharedBlock::ResizeRow(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(13) > 0;
}

void MockSharedBlock::CompactSlot(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::DumpLong(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(15);
}

size_t MockSharedBlock::AllocColumn(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(16);
}

const void * MockSharedBlock::FreeBlob(uint32_t col, const void *value)
{
    return {};
}

int32_t MockSharedBlock::PutDouble(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(18);
}

bool MockSharedBlock::GetBlock(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(19) > 0;
}

void MockSharedBlock::ClearString(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::ResizeRow(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(21);
}

size_t MockSharedBlock::CompactSlot(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(22);
}

const void * MockSharedBlock::DumpLong(const void *value, uint32_t col)
{
    return {};
}

int32_t MockSharedBlock::AllocColumn(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(24);
}

bool MockSharedBlock::FreeBlob(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(25) > 0;
}

void MockSharedBlock::PutDouble(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::GetBlock(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(27);
}

size_t MockSharedBlock::ClearString(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(28);
}

const void * MockSharedBlock::ResizeRow(uint32_t col, const void *value)
{
    return {};
}

int32_t MockSharedBlock::CompactSlot(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(30);
}

bool MockSharedBlock::DumpLong(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(31) > 0;
}

void MockSharedBlock::AllocColumn(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::FreeBlob(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(33);
}

size_t MockSharedBlock::PutDouble(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(34);
}

const void * MockSharedBlock::GetBlock(const void *value, uint32_t col)
{
    return {};
}

int32_t MockSharedBlock::ClearString(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(36);
}

bool MockSharedBlock::ResizeRow(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(37) > 0;
}

void MockSharedBlock::CompactSlot(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::DumpLong(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(39);
}

size_t MockSharedBlock::AllocColumn(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(40);
}

const void * MockSharedBlock::FreeBlob(uint32_t col, const void *value)
{
    return {};
}

int32_t MockSharedBlock::PutDouble(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(42);
}

bool MockSharedBlock::GetBlock(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(43) > 0;
}

void MockSharedBlock::ClearString(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::ResizeRow(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(45);
}

size_t MockSharedBlock::CompactSlot(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(46);
}

const void * MockSharedBlock::DumpLong(const void *value, uint32_t col)
{
    return {};
}

int32_t MockSharedBlock::AllocColumn(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(48);
}

bool MockSharedBlock::FreeBlob(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(49) > 0;
}

void MockSharedBlock::PutDouble(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::GetBlock(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(51);
}

size_t MockSharedBlock::ClearString(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(52);
}

const void * MockSharedBlock::ResizeRow(uint32_t col, const void *value)
{
    return {};
}

int32_t MockSharedBlock::CompactSlot(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(54);
}

bool MockSharedBlock::DumpLong(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(55) > 0;
}

void MockSharedBlock::AllocColumn(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::FreeBlob(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(57);
}

size_t MockSharedBlock::PutDouble(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(58);
}

const void * MockSharedBlock::GetBlock(const void *value, uint32_t col)
{
    return {};
}

int32_t MockSharedBlock::ClearString(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(60);
}

bool MockSharedBlock::ResizeRow(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(61) > 0;
}

void MockSharedBlock::CompactSlot(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::DumpLong(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(63);
}

size_t MockSharedBlock::AllocColumn(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(64);
}

const void * MockSharedBlock::FreeBlob(uint32_t col, const void *value)
{
    return {};
}

int32_t MockSharedBlock::PutDouble(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(66);
}

bool MockSharedBlock::GetBlock(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(67) > 0;
}

void MockSharedBlock::ClearString(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::ResizeRow(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(69);
}

size_t MockSharedBlock::CompactSlot(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(70);
}

const void * MockSharedBlock::DumpLong(const void *value, uint32_t col)
{
    return {};
}

int32_t MockSharedBlock::AllocColumn(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(72);
}

bool MockSharedBlock::FreeBlob(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(73) > 0;
}

void MockSharedBlock::PutDouble(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::GetBlock(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(75);
}

size_t MockSharedBlock::ClearString(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(76);
}

const void * MockSharedBlock::ResizeRow(uint32_t col, const void *value)
{
    return {};
}

int32_t MockSharedBlock::CompactSlot(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(78);
}

bool MockSharedBlock::DumpLong(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(79) > 0;
}

void MockSharedBlock::AllocColumn(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::FreeBlob(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(81);
}

size_t MockSharedBlock::PutDouble(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(82);
}

const void * MockSharedBlock::GetBlock(const void *value, uint32_t col)
{
    return {};
}

int32_t MockSharedBlock::ClearString(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(84);
}

bool MockSharedBlock::ResizeRow(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(85) > 0;
}

void MockSharedBlock::CompactSlot(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::DumpLong(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(87);
}

size_t MockSharedBlock::AllocColumn(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(88);
}

const void * MockSharedBlock::FreeBlob(uint32_t col, const void *value)
{
    return {};
}

int32_t MockSharedBlock::PutDouble(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(90);
}

bool MockSharedBlock::GetBlock(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(91) > 0;
}

void MockSharedBlock::ClearString(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::ResizeRow(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(93);
}

size_t MockSharedBlock::CompactSlot(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(94);
}

const void * MockSharedBlock::DumpLong(const void *value, uint32_t col)
{
    return {};
}

int32_t MockSharedBlock::AllocColumn(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(96);
}

bool MockSharedBlock::FreeBlob(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(97) > 0;
}

void MockSharedBlock::PutDouble(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::GetBlock(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(99);
}

size_t MockSharedBlock::ClearString(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(100);
}

const void * MockSharedBlock::ResizeRow(uint32_t col, const void *value)
{
    return {};
}

int32_t MockSharedBlock::CompactSlot(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(2);
}

bool MockSharedBlock::DumpLong(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(103) > 0;
}

void MockSharedBlock::AllocColumn(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::FreeBlob(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(105);
}

size_t MockSharedBlock::PutDouble(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(106);
}

const void * MockSharedBlock::GetBlock(const void *value, uint32_t col)
{
    return {};
}

int32_t MockSharedBlock::ClearString(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(8);
}

bool MockSharedBlock::ResizeRow(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(109) > 0;
}

void MockSharedBlock::CompactSlot(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::DumpLong(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(111);
}

size_t MockSharedBlock::AllocColumn(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(112);
}

const void * MockSharedBlock::FreeBlob(uint32_t col, const void *value)
{
    return {};
}

int32_t MockSharedBlock::PutDouble(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(14);
}

bool MockSharedBlock::GetBlock(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(115) > 0;
}

void MockSharedBlock::ClearString(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::ResizeRow(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(117);
}

size_t MockSharedBlock::CompactSlot(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(118);
}

const void * MockSharedBlock::DumpLong(const void *value, uint32_t col)
{
    return {};
}

int32_t MockSharedBlock::AllocColumn(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(20);
}

bool MockSharedBlock::FreeBlob(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(121) > 0;
}

void MockSharedBlock::PutDouble(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::GetBlock(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(123);
}

size_t MockSharedBlock::ClearString(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(124);
}

const void * MockSharedBlock::ResizeRow(uint32_t col, const void *value)
{
    return {};
}

int32_t MockSharedBlock::CompactSlot(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(26);
}

bool MockSharedBlock::DumpLong(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(127) > 0;
}

void MockSharedBlock::AllocColumn(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::FreeBlob(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(129);
}

size_t MockSharedBlock::PutDouble(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(130);
}

const void * MockSharedBlock::GetBlock(const void *value, uint32_t col)
{
    return {};
}

int32_t MockSharedBlock::ClearString(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(32);
}

bool MockSharedBlock::ResizeRow(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(133) > 0;
}

void MockSharedBlock::CompactSlot(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::DumpLong(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(135);
}

size_t MockSharedBlock::AllocColumn(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(136);
}

const void * MockSharedBlock::FreeBlob(uint32_t col, const void *value)
{
    return {};
}

int32_t MockSharedBlock::PutDouble(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(38);
}

bool MockSharedBlock::GetBlock(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(139) > 0;
}

void MockSharedBlock::ClearString(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::ResizeRow(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(141);
}

size_t MockSharedBlock::CompactSlot(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(142);
}

const void * MockSharedBlock::DumpLong(const void *value, uint32_t col)
{
    return {};
}

int32_t MockSharedBlock::AllocColumn(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(44);
}

bool MockSharedBlock::FreeBlob(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(145) > 0;
}

void MockSharedBlock::PutDouble(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::GetBlock(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(147);
}

size_t MockSharedBlock::ClearString(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(148);
}

const void * MockSharedBlock::ResizeRow(uint32_t col, const void *value)
{
    return {};
}

int32_t MockSharedBlock::CompactSlot(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(50);
}

bool MockSharedBlock::DumpLong(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(151) > 0;
}

void MockSharedBlock::AllocColumn(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::FreeBlob(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(153);
}

size_t MockSharedBlock::PutDouble(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(154);
}

const void * MockSharedBlock::GetBlock(const void *value, uint32_t col)
{
    return {};
}

int32_t MockSharedBlock::ClearString(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(56);
}

bool MockSharedBlock::ResizeRow(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(157) > 0;
}

void MockSharedBlock::CompactSlot(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::DumpLong(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(159);
}

size_t MockSharedBlock::AllocColumn(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(160);
}

const void * MockSharedBlock::FreeBlob(uint32_t col, const void *value)
{
    return {};
}

int32_t MockSharedBlock::PutDouble(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(62);
}

bool MockSharedBlock::GetBlock(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(163) > 0;
}

void MockSharedBlock::ClearString(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::ResizeRow(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(165);
}

size_t MockSharedBlock::CompactSlot(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(166);
}

const void * MockSharedBlock::DumpLong(const void *value, uint32_t col)
{
    return {};
}

int32_t MockSharedBlock::AllocColumn(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(68);
}

bool MockSharedBlock::FreeBlob(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(169) > 0;
}

void MockSharedBlock::PutDouble(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::GetBlock(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(171);
}

size_t MockSharedBlock::ClearString(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(172);
}

const void * MockSharedBlock::ResizeRow(uint32_t col, const void *value)
{
    return {};
}

int32_t MockSharedBlock::CompactSlot(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(74);
}

bool MockSharedBlock::DumpLong(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(175) > 0;
}

void MockSharedBlock::AllocColumn(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::FreeBlob(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(177);
}

size_t MockSharedBlock::PutDouble(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(178);
}

const void * MockSharedBlock::GetBlock(const void *value, uint32_t col)
{
    return {};
}

int32_t MockSharedBlock::ClearString(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(80);
}

bool MockSharedBlock::ResizeRow(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(181) > 0;
}

void MockSharedBlock::CompactSlot(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::DumpLong(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(183);
}

size_t MockSharedBlock::AllocColumn(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(184);
}

const void * MockSharedBlock::FreeBlob(uint32_t col, const void *value)
{
    return {};
}

int32_t MockSharedBlock::PutDouble(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(86);
}

bool MockSharedBlock::GetBlock(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(187) > 0;
}

void MockSharedBlock::ClearString(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::ResizeRow(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(189);
}

size_t MockSharedBlock::CompactSlot(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(190);
}

const void * MockSharedBlock::DumpLong(const void *value, uint32_t col)
{
    return {};
}

int32_t MockSharedBlock::AllocColumn(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(92);
}

bool MockSharedBlock::FreeBlob(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(193) > 0;
}

void MockSharedBlock::PutDouble(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::GetBlock(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(195);
}

size_t MockSharedBlock::ClearString(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(196);
}

const void * MockSharedBlock::ResizeRow(uint32_t col, const void *value)
{
    return {};
}

int32_t MockSharedBlock::CompactSlot(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(98);
}

bool MockSharedBlock::DumpLong(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(199) > 0;
}

void MockSharedBlock::AllocColumn(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::FreeBlob(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(201);
}

size_t MockSharedBlock::PutDouble(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(202);
}

const void * MockSharedBlock::GetBlock(const void *value, uint32_t col)
{
    return {};
}

int32_t MockSharedBlock::ClearString(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(4);
}

bool MockSharedBlock::ResizeRow(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(205) > 0;
}

void MockSharedBlock::CompactSlot(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::DumpLong(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(207);
}

size_t MockSharedBlock::AllocColumn(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(208);
}

const void * MockSharedBlock::FreeBlob(uint32_t col, const void *value)
{
    return {};
}

int32_t MockSharedBlock::PutDouble(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(10);
}

bool MockSharedBlock::GetBlock(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(211) > 0;
}

void MockSharedBlock::ClearString(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::ResizeRow(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(213);
}

size_t MockSharedBlock::CompactSlot(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(214);
}

const void * MockSharedBlock::DumpLong(const void *value, uint32_t col)
{
    return {};
}

int32_t MockSharedBlock::AllocColumn(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(16);
}

bool MockSharedBlock::FreeBlob(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(217) > 0;
}

void MockSharedBlock::PutDouble(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::GetBlock(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(219);
}

size_t MockSharedBlock::ClearString(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(220);
}

const void * MockSharedBlock::ResizeRow(uint32_t col, const void *value)
{
    return {};
}

int32_t MockSharedBlock::CompactSlot(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(22);
}

bool MockSharedBlock::DumpLong(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(223) > 0;
}

void MockSharedBlock::AllocColumn(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::FreeBlob(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(225);
}

size_t MockSharedBlock::PutDouble(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(226);
}

const void * MockSharedBlock::GetBlock(const void *value, uint32_t col)
{
    return {};
}

int32_t MockSharedBlock::ClearString(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(28);
}

bool MockSharedBlock::ResizeRow(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(229) > 0;
}

void MockSharedBlock::CompactSlot(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::DumpLong(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(231);
}

size_t MockSharedBlock::AllocColumn(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(232);
}

const void * MockSharedBlock::FreeBlob(uint32_t col, const void *value)
{
    return {};
}

int32_t MockSharedBlock::PutDouble(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(34);
}

bool MockSharedBlock::GetBlock(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(235) > 0;
}

void MockSharedBlock::ClearString(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::ResizeRow(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(237);
}

size_t MockSharedBlock::CompactSlot(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(238);
}

const void * MockSharedBlock::DumpLong(const void *value, uint32_t col)
{
    return {};
}

int32_t MockSharedBlock::AllocColumn(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(40);
}

bool MockSharedBlock::FreeBlob(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(241) > 0;
}

void MockSharedBlock::PutDouble(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::GetBlock(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(243);
}

size_t MockSharedBlock::ClearString(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(244);
}

const void * MockSharedBlock::ResizeRow(uint32_t col, const void *value)
{
    return {};
}

int32_t MockSharedBlock::CompactSlot(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(46);
}

bool MockSharedBlock::DumpLong(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(247) > 0;
}

void MockSharedBlock::AllocColumn(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::FreeBlob(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(249);
}

size_t MockSharedBlock::PutDouble(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(250);
}

const void * MockSharedBlock::GetBlock(const void *value, uint32_t col)
{
    return {};
}

int32_t MockSharedBlock::ClearString(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(52);
}

bool MockSharedBlock::ResizeRow(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(253) > 0;
}

void MockSharedBlock::CompactSlot(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::DumpLong(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(255);
}

size_t MockSharedBlock::AllocColumn(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(256);
}

const void * MockSharedBlock::FreeBlob(uint32_t col, const void *value)
{
    return {};
}

int32_t MockSharedBlock::PutDouble(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(58);
}

bool MockSharedBlock::GetBlock(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(259) > 0;
}

void MockSharedBlock::ClearString(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::ResizeRow(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(261);
}

size_t MockSharedBlock::CompactSlot(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(262);
}

const void * MockSharedBlock::DumpLong(const void *value, uint32_t col)
{
    return {};
}

int32_t MockSharedBlock::AllocColumn(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(64);
}

bool MockSharedBlock::FreeBlob(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(265) > 0;
}

void MockSharedBlock::PutDouble(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::GetBlock(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(267);
}

size_t MockSharedBlock::ClearString(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(268);
}

const void * MockSharedBlock::ResizeRow(uint32_t col, const void *value)
{
    return {};
}

int32_t MockSharedBlock::CompactSlot(size_t size, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(70);
}

bool MockSharedBlock::DumpLong(const void *value, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(271) > 0;
}

void MockSharedBlock::AllocColumn(uint32_t row, size_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSharedBlock::FreeBlob(uint32_t col, const void *value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(273);
}
} // namespace AppDataFwk
} // namespace OHOS










