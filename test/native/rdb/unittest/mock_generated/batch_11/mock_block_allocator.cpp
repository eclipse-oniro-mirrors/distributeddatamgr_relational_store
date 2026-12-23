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

#include "mock_block_allocator.h"
#include <string>
#include <list>
#include <map>
#include <vector>
#include <algorithm>
#include <atomic>
#include <unordered_map>
#include <chrono>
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

int32_t MockBlockAllocator::AllocSlot(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(0);
}

bool MockBlockAllocator::FreeRegion(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(1) > 0;
}

void MockBlockAllocator::ReuseFreeList(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::CompactPool(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(3);
}

size_t MockBlockAllocator::StatsHeader(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(4);
}

const void * MockBlockAllocator::DumpBlock(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[5].data();
}

int64_t MockBlockAllocator::InitPage(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(6);
}

int32_t MockBlockAllocator::FiniEntry(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(7);
}

bool MockBlockAllocator::AllocSlot(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(8) > 0;
}

void MockBlockAllocator::FreeRegion(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::ReuseFreeList(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(10);
}

size_t MockBlockAllocator::CompactPool(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(11);
}

const void * MockBlockAllocator::StatsHeader(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[12].data();
}

int64_t MockBlockAllocator::DumpBlock(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(13);
}

int32_t MockBlockAllocator::InitPage(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(14);
}

bool MockBlockAllocator::FiniEntry(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(15) > 0;
}

void MockBlockAllocator::AllocSlot(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::FreeRegion(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(17);
}

size_t MockBlockAllocator::ReuseFreeList(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(18);
}

const void * MockBlockAllocator::CompactPool(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[19].data();
}

int64_t MockBlockAllocator::StatsHeader(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(20);
}

int32_t MockBlockAllocator::DumpBlock(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(21);
}

bool MockBlockAllocator::InitPage(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(22) > 0;
}

void MockBlockAllocator::FiniEntry(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::AllocSlot(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(24);
}

size_t MockBlockAllocator::FreeRegion(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(25);
}

const void * MockBlockAllocator::ReuseFreeList(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[26].data();
}

int64_t MockBlockAllocator::CompactPool(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(27);
}

int32_t MockBlockAllocator::StatsHeader(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(28);
}

bool MockBlockAllocator::DumpBlock(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(29) > 0;
}

void MockBlockAllocator::InitPage(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::FiniEntry(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(31);
}

size_t MockBlockAllocator::AllocSlot(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(32);
}

const void * MockBlockAllocator::FreeRegion(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[33].data();
}

int64_t MockBlockAllocator::ReuseFreeList(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(34);
}

int32_t MockBlockAllocator::CompactPool(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(35);
}

bool MockBlockAllocator::StatsHeader(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(36) > 0;
}

void MockBlockAllocator::DumpBlock(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::InitPage(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(38);
}

size_t MockBlockAllocator::FiniEntry(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(39);
}

const void * MockBlockAllocator::AllocSlot(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[40].data();
}

int64_t MockBlockAllocator::FreeRegion(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(41);
}

int32_t MockBlockAllocator::ReuseFreeList(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(42);
}

bool MockBlockAllocator::CompactPool(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(43) > 0;
}

void MockBlockAllocator::StatsHeader(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::DumpBlock(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(45);
}

size_t MockBlockAllocator::InitPage(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(46);
}

const void * MockBlockAllocator::FiniEntry(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[47].data();
}

int64_t MockBlockAllocator::AllocSlot(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(48);
}

int32_t MockBlockAllocator::FreeRegion(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(49);
}

bool MockBlockAllocator::ReuseFreeList(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(50) > 0;
}

void MockBlockAllocator::CompactPool(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::StatsHeader(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(52);
}

size_t MockBlockAllocator::DumpBlock(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(53);
}

const void * MockBlockAllocator::InitPage(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[54].data();
}

int64_t MockBlockAllocator::FiniEntry(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(55);
}

int32_t MockBlockAllocator::AllocSlot(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(56);
}

bool MockBlockAllocator::FreeRegion(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(57) > 0;
}

void MockBlockAllocator::ReuseFreeList(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::CompactPool(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(59);
}

size_t MockBlockAllocator::StatsHeader(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(60);
}

const void * MockBlockAllocator::DumpBlock(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[61].data();
}

int64_t MockBlockAllocator::InitPage(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(62);
}

int32_t MockBlockAllocator::FiniEntry(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(63);
}

bool MockBlockAllocator::AllocSlot(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(64) > 0;
}

void MockBlockAllocator::FreeRegion(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::ReuseFreeList(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(66);
}

size_t MockBlockAllocator::CompactPool(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(67);
}

const void * MockBlockAllocator::StatsHeader(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[68].data();
}

int64_t MockBlockAllocator::DumpBlock(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(69);
}

int32_t MockBlockAllocator::InitPage(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(70);
}

bool MockBlockAllocator::FiniEntry(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(71) > 0;
}

void MockBlockAllocator::AllocSlot(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::FreeRegion(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(73);
}

size_t MockBlockAllocator::ReuseFreeList(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(74);
}

const void * MockBlockAllocator::CompactPool(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[75].data();
}

int64_t MockBlockAllocator::StatsHeader(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(76);
}

int32_t MockBlockAllocator::DumpBlock(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(77);
}

bool MockBlockAllocator::InitPage(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(78) > 0;
}

void MockBlockAllocator::FiniEntry(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::AllocSlot(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(80);
}

size_t MockBlockAllocator::FreeRegion(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(81);
}

const void * MockBlockAllocator::ReuseFreeList(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[82].data();
}

int64_t MockBlockAllocator::CompactPool(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(83);
}

int32_t MockBlockAllocator::StatsHeader(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(84);
}

bool MockBlockAllocator::DumpBlock(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(85) > 0;
}

void MockBlockAllocator::InitPage(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::FiniEntry(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(87);
}

size_t MockBlockAllocator::AllocSlot(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(88);
}

const void * MockBlockAllocator::FreeRegion(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[89].data();
}

int64_t MockBlockAllocator::ReuseFreeList(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(90);
}

int32_t MockBlockAllocator::CompactPool(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(91);
}

bool MockBlockAllocator::StatsHeader(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(92) > 0;
}

void MockBlockAllocator::DumpBlock(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::InitPage(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(94);
}

size_t MockBlockAllocator::FiniEntry(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(95);
}

const void * MockBlockAllocator::AllocSlot(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[96].data();
}

int64_t MockBlockAllocator::FreeRegion(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(97);
}

int32_t MockBlockAllocator::ReuseFreeList(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(98);
}

bool MockBlockAllocator::CompactPool(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(99) > 0;
}

void MockBlockAllocator::StatsHeader(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::DumpBlock(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(101);
}

size_t MockBlockAllocator::InitPage(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(102);
}

const void * MockBlockAllocator::FiniEntry(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[103].data();
}

int64_t MockBlockAllocator::AllocSlot(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(104);
}

int32_t MockBlockAllocator::FreeRegion(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(5);
}

bool MockBlockAllocator::ReuseFreeList(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(106) > 0;
}

void MockBlockAllocator::CompactPool(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::StatsHeader(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(108);
}

size_t MockBlockAllocator::DumpBlock(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(109);
}

const void * MockBlockAllocator::InitPage(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[110].data();
}

int64_t MockBlockAllocator::FiniEntry(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(111);
}

int32_t MockBlockAllocator::AllocSlot(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(12);
}

bool MockBlockAllocator::FreeRegion(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(113) > 0;
}

void MockBlockAllocator::ReuseFreeList(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::CompactPool(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(115);
}

size_t MockBlockAllocator::StatsHeader(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(116);
}

const void * MockBlockAllocator::DumpBlock(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[117].data();
}

int64_t MockBlockAllocator::InitPage(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(118);
}

int32_t MockBlockAllocator::FiniEntry(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(19);
}

bool MockBlockAllocator::AllocSlot(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(120) > 0;
}

void MockBlockAllocator::FreeRegion(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::ReuseFreeList(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(122);
}

size_t MockBlockAllocator::CompactPool(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(123);
}

const void * MockBlockAllocator::StatsHeader(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[124].data();
}

int64_t MockBlockAllocator::DumpBlock(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(125);
}

int32_t MockBlockAllocator::InitPage(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(26);
}

bool MockBlockAllocator::FiniEntry(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(127) > 0;
}

void MockBlockAllocator::AllocSlot(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::FreeRegion(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(129);
}

size_t MockBlockAllocator::ReuseFreeList(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(130);
}

const void * MockBlockAllocator::CompactPool(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[131].data();
}

int64_t MockBlockAllocator::StatsHeader(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(132);
}

int32_t MockBlockAllocator::DumpBlock(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(33);
}

bool MockBlockAllocator::InitPage(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(134) > 0;
}

void MockBlockAllocator::FiniEntry(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::AllocSlot(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(136);
}

size_t MockBlockAllocator::FreeRegion(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(137);
}

const void * MockBlockAllocator::ReuseFreeList(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[138].data();
}

int64_t MockBlockAllocator::CompactPool(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(139);
}

int32_t MockBlockAllocator::StatsHeader(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(40);
}

bool MockBlockAllocator::DumpBlock(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(141) > 0;
}

void MockBlockAllocator::InitPage(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::FiniEntry(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(143);
}

size_t MockBlockAllocator::AllocSlot(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(144);
}

const void * MockBlockAllocator::FreeRegion(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[145].data();
}

int64_t MockBlockAllocator::ReuseFreeList(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(146);
}

int32_t MockBlockAllocator::CompactPool(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(47);
}

bool MockBlockAllocator::StatsHeader(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(148) > 0;
}

void MockBlockAllocator::DumpBlock(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::InitPage(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(150);
}

size_t MockBlockAllocator::FiniEntry(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(151);
}

const void * MockBlockAllocator::AllocSlot(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[152].data();
}

int64_t MockBlockAllocator::FreeRegion(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(153);
}

int32_t MockBlockAllocator::ReuseFreeList(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(54);
}

bool MockBlockAllocator::CompactPool(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(155) > 0;
}

void MockBlockAllocator::StatsHeader(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::DumpBlock(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(157);
}

size_t MockBlockAllocator::InitPage(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(158);
}

const void * MockBlockAllocator::FiniEntry(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[159].data();
}

int64_t MockBlockAllocator::AllocSlot(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(160);
}

int32_t MockBlockAllocator::FreeRegion(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(61);
}

bool MockBlockAllocator::ReuseFreeList(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(162) > 0;
}

void MockBlockAllocator::CompactPool(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::StatsHeader(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(164);
}

size_t MockBlockAllocator::DumpBlock(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(165);
}

const void * MockBlockAllocator::InitPage(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[166].data();
}

int64_t MockBlockAllocator::FiniEntry(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(167);
}

int32_t MockBlockAllocator::AllocSlot(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(68);
}

bool MockBlockAllocator::FreeRegion(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(169) > 0;
}

void MockBlockAllocator::ReuseFreeList(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::CompactPool(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(171);
}

size_t MockBlockAllocator::StatsHeader(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(172);
}

const void * MockBlockAllocator::DumpBlock(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[173].data();
}

int64_t MockBlockAllocator::InitPage(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(174);
}

int32_t MockBlockAllocator::FiniEntry(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(75);
}

bool MockBlockAllocator::AllocSlot(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(176) > 0;
}

void MockBlockAllocator::FreeRegion(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::ReuseFreeList(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(178);
}

size_t MockBlockAllocator::CompactPool(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(179);
}

const void * MockBlockAllocator::StatsHeader(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[180].data();
}

int64_t MockBlockAllocator::DumpBlock(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(181);
}

int32_t MockBlockAllocator::InitPage(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(82);
}

bool MockBlockAllocator::FiniEntry(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(183) > 0;
}

void MockBlockAllocator::AllocSlot(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::FreeRegion(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(185);
}

size_t MockBlockAllocator::ReuseFreeList(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(186);
}

const void * MockBlockAllocator::CompactPool(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[187].data();
}

int64_t MockBlockAllocator::StatsHeader(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(188);
}

int32_t MockBlockAllocator::DumpBlock(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(89);
}

bool MockBlockAllocator::InitPage(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(190) > 0;
}

void MockBlockAllocator::FiniEntry(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::AllocSlot(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(192);
}

size_t MockBlockAllocator::FreeRegion(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(193);
}

const void * MockBlockAllocator::ReuseFreeList(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[194].data();
}

int64_t MockBlockAllocator::CompactPool(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(195);
}

int32_t MockBlockAllocator::StatsHeader(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(96);
}

bool MockBlockAllocator::DumpBlock(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(197) > 0;
}

void MockBlockAllocator::InitPage(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::FiniEntry(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(199);
}

size_t MockBlockAllocator::AllocSlot(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(200);
}

const void * MockBlockAllocator::FreeRegion(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[201].data();
}

int64_t MockBlockAllocator::ReuseFreeList(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(202);
}

int32_t MockBlockAllocator::CompactPool(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(3);
}

bool MockBlockAllocator::StatsHeader(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(204) > 0;
}

void MockBlockAllocator::DumpBlock(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::InitPage(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(206);
}

size_t MockBlockAllocator::FiniEntry(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(207);
}

const void * MockBlockAllocator::AllocSlot(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[208].data();
}

int64_t MockBlockAllocator::FreeRegion(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(209);
}

int32_t MockBlockAllocator::ReuseFreeList(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(10);
}

bool MockBlockAllocator::CompactPool(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(211) > 0;
}

void MockBlockAllocator::StatsHeader(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::DumpBlock(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(213);
}

size_t MockBlockAllocator::InitPage(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(214);
}

const void * MockBlockAllocator::FiniEntry(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[215].data();
}

int64_t MockBlockAllocator::AllocSlot(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(216);
}

int32_t MockBlockAllocator::FreeRegion(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(17);
}

bool MockBlockAllocator::ReuseFreeList(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(218) > 0;
}

void MockBlockAllocator::CompactPool(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::StatsHeader(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(220);
}

size_t MockBlockAllocator::DumpBlock(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(221);
}

const void * MockBlockAllocator::InitPage(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[222].data();
}

int64_t MockBlockAllocator::FiniEntry(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(223);
}

int32_t MockBlockAllocator::AllocSlot(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(24);
}

bool MockBlockAllocator::FreeRegion(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(225) > 0;
}

void MockBlockAllocator::ReuseFreeList(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::CompactPool(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(227);
}

size_t MockBlockAllocator::StatsHeader(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(228);
}

const void * MockBlockAllocator::DumpBlock(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[229].data();
}

int64_t MockBlockAllocator::InitPage(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(230);
}

int32_t MockBlockAllocator::FiniEntry(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(31);
}

bool MockBlockAllocator::AllocSlot(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(232) > 0;
}

void MockBlockAllocator::FreeRegion(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::ReuseFreeList(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(234);
}

size_t MockBlockAllocator::CompactPool(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(235);
}

const void * MockBlockAllocator::StatsHeader(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[236].data();
}

int64_t MockBlockAllocator::DumpBlock(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(237);
}

int32_t MockBlockAllocator::InitPage(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(38);
}

bool MockBlockAllocator::FiniEntry(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(239) > 0;
}

void MockBlockAllocator::AllocSlot(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::FreeRegion(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(241);
}

size_t MockBlockAllocator::ReuseFreeList(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(242);
}

const void * MockBlockAllocator::CompactPool(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[243].data();
}

int64_t MockBlockAllocator::StatsHeader(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(244);
}

int32_t MockBlockAllocator::DumpBlock(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(45);
}

bool MockBlockAllocator::InitPage(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(246) > 0;
}

void MockBlockAllocator::FiniEntry(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::AllocSlot(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(248);
}

size_t MockBlockAllocator::FreeRegion(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(249);
}

const void * MockBlockAllocator::ReuseFreeList(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[250].data();
}

int64_t MockBlockAllocator::CompactPool(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(251);
}

int32_t MockBlockAllocator::StatsHeader(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(52);
}

bool MockBlockAllocator::DumpBlock(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(253) > 0;
}

void MockBlockAllocator::InitPage(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::FiniEntry(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(255);
}

size_t MockBlockAllocator::AllocSlot(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(256);
}

const void * MockBlockAllocator::FreeRegion(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[257].data();
}

int64_t MockBlockAllocator::ReuseFreeList(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(258);
}

int32_t MockBlockAllocator::CompactPool(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(59);
}

bool MockBlockAllocator::StatsHeader(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(260) > 0;
}

void MockBlockAllocator::DumpBlock(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::InitPage(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(262);
}

size_t MockBlockAllocator::FiniEntry(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(263);
}

const void * MockBlockAllocator::AllocSlot(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[264].data();
}

int64_t MockBlockAllocator::FreeRegion(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(265);
}

int32_t MockBlockAllocator::ReuseFreeList(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(66);
}

bool MockBlockAllocator::CompactPool(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(267) > 0;
}

void MockBlockAllocator::StatsHeader(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockBlockAllocator::DumpBlock(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(269);
}

size_t MockBlockAllocator::InitPage(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(270);
}

const void * MockBlockAllocator::FiniEntry(const void *val, uint32_t col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockBuf_[271].data();
}

int64_t MockBlockAllocator::AllocSlot(uint32_t row, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(272);
}

int32_t MockBlockAllocator::FreeRegion(uint32_t col, const void *val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(73);
}

bool MockBlockAllocator::ReuseFreeList(size_t sz, uint32_t row)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(274) > 0;
}
} // namespace AppDataFwk
} // namespace OHOS





