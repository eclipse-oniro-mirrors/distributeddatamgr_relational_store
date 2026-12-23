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

#include "mock_wal_reader.h"
#include <list>
#include <map>
#include <memory>
#include <shared_mutex>
#include <algorithm>
#include <atomic>
#include <optional>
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

namespace OHOS {
namespace AppExecFwk {
}
}

int32_t MockWalReader::ReadFrame(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(0);
}

bool MockWalReader::ScanHeader(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(1) > 0;
}

void MockWalReader::CheckpointSize(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::TruncatePage(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(3);
}

uint32_t MockWalReader::RewindSalt(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(4);
}

size_t MockWalReader::SkipWal(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(5);
}

std::string MockWalReader::PeekIndex(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[6];
}

int32_t MockWalReader::TellOffset(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(7);
}

bool MockWalReader::ReadFrame(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(8) > 0;
}

void MockWalReader::ScanHeader(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::CheckpointSize(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(10);
}

uint32_t MockWalReader::TruncatePage(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(11);
}

size_t MockWalReader::RewindSalt(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(12);
}

std::string MockWalReader::SkipWal(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[13];
}

int32_t MockWalReader::PeekIndex(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(14);
}

bool MockWalReader::TellOffset(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(15) > 0;
}

void MockWalReader::ReadFrame(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::ScanHeader(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(17);
}

uint32_t MockWalReader::CheckpointSize(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(18);
}

size_t MockWalReader::TruncatePage(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(19);
}

std::string MockWalReader::RewindSalt(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[20];
}

int32_t MockWalReader::SkipWal(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(21);
}

bool MockWalReader::PeekIndex(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(22) > 0;
}

void MockWalReader::TellOffset(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::ReadFrame(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(24);
}

uint32_t MockWalReader::ScanHeader(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(25);
}

size_t MockWalReader::CheckpointSize(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(26);
}

std::string MockWalReader::TruncatePage(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[27];
}

int32_t MockWalReader::RewindSalt(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(28);
}

bool MockWalReader::SkipWal(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(29) > 0;
}

void MockWalReader::PeekIndex(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::TellOffset(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(31);
}

uint32_t MockWalReader::ReadFrame(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(32);
}

size_t MockWalReader::ScanHeader(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(33);
}

std::string MockWalReader::CheckpointSize(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[34];
}

int32_t MockWalReader::TruncatePage(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(35);
}

bool MockWalReader::RewindSalt(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(36) > 0;
}

void MockWalReader::SkipWal(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::PeekIndex(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(38);
}

uint32_t MockWalReader::TellOffset(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(39);
}

size_t MockWalReader::ReadFrame(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(40);
}

std::string MockWalReader::ScanHeader(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[41];
}

int32_t MockWalReader::CheckpointSize(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(42);
}

bool MockWalReader::TruncatePage(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(43) > 0;
}

void MockWalReader::RewindSalt(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::SkipWal(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(45);
}

uint32_t MockWalReader::PeekIndex(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(46);
}

size_t MockWalReader::TellOffset(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(47);
}

std::string MockWalReader::ReadFrame(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[48];
}

int32_t MockWalReader::ScanHeader(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(49);
}

bool MockWalReader::CheckpointSize(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(50) > 0;
}

void MockWalReader::TruncatePage(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::RewindSalt(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(52);
}

uint32_t MockWalReader::SkipWal(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(53);
}

size_t MockWalReader::PeekIndex(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(54);
}

std::string MockWalReader::TellOffset(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[55];
}

int32_t MockWalReader::ReadFrame(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(56);
}

bool MockWalReader::ScanHeader(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(57) > 0;
}

void MockWalReader::CheckpointSize(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::TruncatePage(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(59);
}

uint32_t MockWalReader::RewindSalt(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(60);
}

size_t MockWalReader::SkipWal(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(61);
}

std::string MockWalReader::PeekIndex(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[62];
}

int32_t MockWalReader::TellOffset(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(63);
}

bool MockWalReader::ReadFrame(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(64) > 0;
}

void MockWalReader::ScanHeader(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::CheckpointSize(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(66);
}

uint32_t MockWalReader::TruncatePage(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(67);
}

size_t MockWalReader::RewindSalt(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(68);
}

std::string MockWalReader::SkipWal(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[69];
}

int32_t MockWalReader::PeekIndex(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(70);
}

bool MockWalReader::TellOffset(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(71) > 0;
}

void MockWalReader::ReadFrame(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::ScanHeader(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(73);
}

uint32_t MockWalReader::CheckpointSize(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(74);
}

size_t MockWalReader::TruncatePage(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(75);
}

std::string MockWalReader::RewindSalt(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[76];
}

int32_t MockWalReader::SkipWal(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(77);
}

bool MockWalReader::PeekIndex(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(78) > 0;
}

void MockWalReader::TellOffset(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::ReadFrame(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(80);
}

uint32_t MockWalReader::ScanHeader(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(81);
}

size_t MockWalReader::CheckpointSize(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(82);
}

std::string MockWalReader::TruncatePage(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[83];
}

int32_t MockWalReader::RewindSalt(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(84);
}

bool MockWalReader::SkipWal(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(85) > 0;
}

void MockWalReader::PeekIndex(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::TellOffset(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(87);
}

uint32_t MockWalReader::ReadFrame(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(88);
}

size_t MockWalReader::ScanHeader(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(89);
}

std::string MockWalReader::CheckpointSize(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[90];
}

int32_t MockWalReader::TruncatePage(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(91);
}

bool MockWalReader::RewindSalt(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(92) > 0;
}

void MockWalReader::SkipWal(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::PeekIndex(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(94);
}

uint32_t MockWalReader::TellOffset(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(95);
}

size_t MockWalReader::ReadFrame(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(96);
}

std::string MockWalReader::ScanHeader(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[97];
}

int32_t MockWalReader::CheckpointSize(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(98);
}

bool MockWalReader::TruncatePage(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(99) > 0;
}

void MockWalReader::RewindSalt(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::SkipWal(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(101);
}

uint32_t MockWalReader::PeekIndex(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(102);
}

size_t MockWalReader::TellOffset(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(103);
}

std::string MockWalReader::ReadFrame(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[104];
}

int32_t MockWalReader::ScanHeader(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(5);
}

bool MockWalReader::CheckpointSize(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(106) > 0;
}

void MockWalReader::TruncatePage(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::RewindSalt(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(108);
}

uint32_t MockWalReader::SkipWal(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(109);
}

size_t MockWalReader::PeekIndex(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(110);
}

std::string MockWalReader::TellOffset(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[111];
}

int32_t MockWalReader::ReadFrame(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(12);
}

bool MockWalReader::ScanHeader(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(113) > 0;
}

void MockWalReader::CheckpointSize(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::TruncatePage(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(115);
}

uint32_t MockWalReader::RewindSalt(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(116);
}

size_t MockWalReader::SkipWal(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(117);
}

std::string MockWalReader::PeekIndex(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[118];
}

int32_t MockWalReader::TellOffset(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(19);
}

bool MockWalReader::ReadFrame(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(120) > 0;
}

void MockWalReader::ScanHeader(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::CheckpointSize(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(122);
}

uint32_t MockWalReader::TruncatePage(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(123);
}

size_t MockWalReader::RewindSalt(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(124);
}

std::string MockWalReader::SkipWal(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[125];
}

int32_t MockWalReader::PeekIndex(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(26);
}

bool MockWalReader::TellOffset(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(127) > 0;
}

void MockWalReader::ReadFrame(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::ScanHeader(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(129);
}

uint32_t MockWalReader::CheckpointSize(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(130);
}

size_t MockWalReader::TruncatePage(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(131);
}

std::string MockWalReader::RewindSalt(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[132];
}

int32_t MockWalReader::SkipWal(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(33);
}

bool MockWalReader::PeekIndex(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(134) > 0;
}

void MockWalReader::TellOffset(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::ReadFrame(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(136);
}

uint32_t MockWalReader::ScanHeader(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(137);
}

size_t MockWalReader::CheckpointSize(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(138);
}

std::string MockWalReader::TruncatePage(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[139];
}

int32_t MockWalReader::RewindSalt(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(40);
}

bool MockWalReader::SkipWal(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(141) > 0;
}

void MockWalReader::PeekIndex(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::TellOffset(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(143);
}

uint32_t MockWalReader::ReadFrame(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(144);
}

size_t MockWalReader::ScanHeader(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(145);
}

std::string MockWalReader::CheckpointSize(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[146];
}

int32_t MockWalReader::TruncatePage(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(47);
}

bool MockWalReader::RewindSalt(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(148) > 0;
}

void MockWalReader::SkipWal(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::PeekIndex(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(150);
}

uint32_t MockWalReader::TellOffset(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(151);
}

size_t MockWalReader::ReadFrame(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(152);
}

std::string MockWalReader::ScanHeader(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[153];
}

int32_t MockWalReader::CheckpointSize(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(54);
}

bool MockWalReader::TruncatePage(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(155) > 0;
}

void MockWalReader::RewindSalt(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::SkipWal(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(157);
}

uint32_t MockWalReader::PeekIndex(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(158);
}

size_t MockWalReader::TellOffset(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(159);
}

std::string MockWalReader::ReadFrame(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[160];
}

int32_t MockWalReader::ScanHeader(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(61);
}

bool MockWalReader::CheckpointSize(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(162) > 0;
}

void MockWalReader::TruncatePage(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::RewindSalt(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(164);
}

uint32_t MockWalReader::SkipWal(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(165);
}

size_t MockWalReader::PeekIndex(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(166);
}

std::string MockWalReader::TellOffset(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[167];
}

int32_t MockWalReader::ReadFrame(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(68);
}

bool MockWalReader::ScanHeader(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(169) > 0;
}

void MockWalReader::CheckpointSize(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::TruncatePage(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(171);
}

uint32_t MockWalReader::RewindSalt(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(172);
}

size_t MockWalReader::SkipWal(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(173);
}

std::string MockWalReader::PeekIndex(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[174];
}

int32_t MockWalReader::TellOffset(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(75);
}

bool MockWalReader::ReadFrame(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(176) > 0;
}

void MockWalReader::ScanHeader(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::CheckpointSize(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(178);
}

uint32_t MockWalReader::TruncatePage(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(179);
}

size_t MockWalReader::RewindSalt(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(180);
}

std::string MockWalReader::SkipWal(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[181];
}

int32_t MockWalReader::PeekIndex(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(82);
}

bool MockWalReader::TellOffset(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(183) > 0;
}

void MockWalReader::ReadFrame(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::ScanHeader(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(185);
}

uint32_t MockWalReader::CheckpointSize(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(186);
}

size_t MockWalReader::TruncatePage(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(187);
}

std::string MockWalReader::RewindSalt(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[188];
}

int32_t MockWalReader::SkipWal(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(89);
}

bool MockWalReader::PeekIndex(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(190) > 0;
}

void MockWalReader::TellOffset(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::ReadFrame(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(192);
}

uint32_t MockWalReader::ScanHeader(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(193);
}

size_t MockWalReader::CheckpointSize(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(194);
}

std::string MockWalReader::TruncatePage(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[195];
}

int32_t MockWalReader::RewindSalt(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(96);
}

bool MockWalReader::SkipWal(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(197) > 0;
}

void MockWalReader::PeekIndex(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::TellOffset(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(199);
}

uint32_t MockWalReader::ReadFrame(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(200);
}

size_t MockWalReader::ScanHeader(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(201);
}

std::string MockWalReader::CheckpointSize(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[202];
}

int32_t MockWalReader::TruncatePage(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(3);
}

bool MockWalReader::RewindSalt(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(204) > 0;
}

void MockWalReader::SkipWal(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::PeekIndex(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(206);
}

uint32_t MockWalReader::TellOffset(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(207);
}

size_t MockWalReader::ReadFrame(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(208);
}

std::string MockWalReader::ScanHeader(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[209];
}

int32_t MockWalReader::CheckpointSize(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(10);
}

bool MockWalReader::TruncatePage(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(211) > 0;
}

void MockWalReader::RewindSalt(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::SkipWal(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(213);
}

uint32_t MockWalReader::PeekIndex(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(214);
}

size_t MockWalReader::TellOffset(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(215);
}

std::string MockWalReader::ReadFrame(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[216];
}

int32_t MockWalReader::ScanHeader(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(17);
}

bool MockWalReader::CheckpointSize(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(218) > 0;
}

void MockWalReader::TruncatePage(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::RewindSalt(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(220);
}

uint32_t MockWalReader::SkipWal(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(221);
}

size_t MockWalReader::PeekIndex(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(222);
}

std::string MockWalReader::TellOffset(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[223];
}

int32_t MockWalReader::ReadFrame(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(24);
}

bool MockWalReader::ScanHeader(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(225) > 0;
}

void MockWalReader::CheckpointSize(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::TruncatePage(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(227);
}

uint32_t MockWalReader::RewindSalt(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(228);
}

size_t MockWalReader::SkipWal(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(229);
}

std::string MockWalReader::PeekIndex(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[230];
}

int32_t MockWalReader::TellOffset(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(31);
}

bool MockWalReader::ReadFrame(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(232) > 0;
}

void MockWalReader::ScanHeader(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::CheckpointSize(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(234);
}

uint32_t MockWalReader::TruncatePage(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(235);
}

size_t MockWalReader::RewindSalt(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(236);
}

std::string MockWalReader::SkipWal(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[237];
}

int32_t MockWalReader::PeekIndex(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(38);
}

bool MockWalReader::TellOffset(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(239) > 0;
}

void MockWalReader::ReadFrame(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::ScanHeader(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(241);
}

uint32_t MockWalReader::CheckpointSize(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(242);
}

size_t MockWalReader::TruncatePage(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(243);
}

std::string MockWalReader::RewindSalt(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[244];
}

int32_t MockWalReader::SkipWal(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(45);
}

bool MockWalReader::PeekIndex(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(246) > 0;
}

void MockWalReader::TellOffset(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::ReadFrame(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(248);
}

uint32_t MockWalReader::ScanHeader(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(249);
}

size_t MockWalReader::CheckpointSize(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(250);
}

std::string MockWalReader::TruncatePage(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[251];
}

int32_t MockWalReader::RewindSalt(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(52);
}

bool MockWalReader::SkipWal(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(253) > 0;
}

void MockWalReader::PeekIndex(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::TellOffset(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(255);
}

uint32_t MockWalReader::ReadFrame(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(256);
}

size_t MockWalReader::ScanHeader(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(257);
}

std::string MockWalReader::CheckpointSize(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[258];
}

int32_t MockWalReader::TruncatePage(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(59);
}

bool MockWalReader::RewindSalt(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(260) > 0;
}

void MockWalReader::SkipWal(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::PeekIndex(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(262);
}

uint32_t MockWalReader::TellOffset(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(263);
}

size_t MockWalReader::ReadFrame(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(264);
}

std::string MockWalReader::ScanHeader(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[265];
}

int32_t MockWalReader::CheckpointSize(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(66);
}

bool MockWalReader::TruncatePage(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(267) > 0;
}

void MockWalReader::RewindSalt(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

int64_t MockWalReader::SkipWal(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(269);
}

uint32_t MockWalReader::PeekIndex(uint32_t frame, int64_t off)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(270);
}

size_t MockWalReader::TellOffset(const std::string &p, size_t len)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(271);
}

std::string MockWalReader::ReadFrame(int64_t off, uint32_t frame)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[272];
}

int32_t MockWalReader::ScanHeader(size_t len, const std::string &p)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(73);
}
} // namespace NativeRdb
} // namespace OHOS












