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

#include "mock_value_bucket_serializer.h"
#include <atomic>
#include <algorithm>
#include <optional>
#include <functional>
#include <vector>
#include <map>
#include <unordered_map>
#include <list>
#include "rdb_errno.h"
#include "logger.h"

namespace OHOS {
namespace NativeRdb {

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
#include "hisysevent_c.h"
#include "hisysevent.h"

int HiSysEvent_Write(const char* func, int64_t line, const char *domain, const char *name,
    HiSysEventEventType type, const HiSysEventParam params[], size_t size)
{
    return 0;
}

namespace OHOS {
namespace HiviewDFX {
void HiSysEvent::AppendHexData(EventBase &eventBase, const std::string &key, uint64_t value) {}

int HiSysEvent::CheckArraySize(unsigned long size) { return 0; }

int HiSysEvent::CheckKey(const std::string &key) { return 0; }

int HiSysEvent::CheckValue(const std::string &value) { return 0; }

void HiSysEvent::InnerWrite(EventBase &eventBase) {}

bool HiSysEvent::IsError(EventBase &eventBase) { return false; }

bool HiSysEvent::IsErrorAndUpdate(int retCode, EventBase &eventBase) { return false; }

bool HiSysEvent::IsWarnAndUpdate(int retCode, EventBase &eventBase) { return false; }

void HiSysEvent::SendSysEvent(EventBase &eventBase) {}

void HiSysEvent::WritebaseInfo(EventBase &eventBase) {}

bool HiSysEvent::UpdateAndCheckKeyNumIsOver(HiSysEvent::EventBase &eventBase) { return false; }

int HiSysEvent::ExplainThenReturnRetCode(const int retCode) { return retCode; }

uint64_t WriteController::GetCurrentTimeMills() { return 0; }

uint64_t WriteController::CheckLimitWritingEvent(const ControlParam& param, const char *domain,
    const char *eventName, const char *func, int64_t line) { return 0; }
}
}

int32_t MockValueBucketSerializer::SerializeValue(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(0);
}

bool MockValueBucketSerializer::DeserializeBigInt(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(1) > 0;
}

void MockValueBucketSerializer::MarshalType(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::UnmarshalAsset(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(3);
}

std::vector<uint8_t> MockValueBucketSerializer::PackBlob(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::UnpackBucket(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[5];
}

int32_t MockValueBucketSerializer::EncodeFloats(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(6);
}

bool MockValueBucketSerializer::DecodeArray(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(7) > 0;
}

void MockValueBucketSerializer::SerializeValue(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::DeserializeBigInt(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(9);
}

std::vector<uint8_t> MockValueBucketSerializer::MarshalType(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::UnmarshalAsset(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[11];
}

int32_t MockValueBucketSerializer::PackBlob(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(12);
}

bool MockValueBucketSerializer::UnpackBucket(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(13) > 0;
}

void MockValueBucketSerializer::EncodeFloats(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::DecodeArray(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(15);
}

std::vector<uint8_t> MockValueBucketSerializer::SerializeValue(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::DeserializeBigInt(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[17];
}

int32_t MockValueBucketSerializer::MarshalType(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(18);
}

bool MockValueBucketSerializer::UnmarshalAsset(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(19) > 0;
}

void MockValueBucketSerializer::PackBlob(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::UnpackBucket(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(21);
}

std::vector<uint8_t> MockValueBucketSerializer::EncodeFloats(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::DecodeArray(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[23];
}

int32_t MockValueBucketSerializer::SerializeValue(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(24);
}

bool MockValueBucketSerializer::DeserializeBigInt(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(25) > 0;
}

void MockValueBucketSerializer::MarshalType(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::UnmarshalAsset(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(27);
}

std::vector<uint8_t> MockValueBucketSerializer::PackBlob(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::UnpackBucket(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[29];
}

int32_t MockValueBucketSerializer::EncodeFloats(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(30);
}

bool MockValueBucketSerializer::DecodeArray(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(31) > 0;
}

void MockValueBucketSerializer::SerializeValue(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::DeserializeBigInt(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(33);
}

std::vector<uint8_t> MockValueBucketSerializer::MarshalType(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::UnmarshalAsset(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[35];
}

int32_t MockValueBucketSerializer::PackBlob(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(36);
}

bool MockValueBucketSerializer::UnpackBucket(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(37) > 0;
}

void MockValueBucketSerializer::EncodeFloats(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::DecodeArray(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(39);
}

std::vector<uint8_t> MockValueBucketSerializer::SerializeValue(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::DeserializeBigInt(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[41];
}

int32_t MockValueBucketSerializer::MarshalType(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(42);
}

bool MockValueBucketSerializer::UnmarshalAsset(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(43) > 0;
}

void MockValueBucketSerializer::PackBlob(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::UnpackBucket(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(45);
}

std::vector<uint8_t> MockValueBucketSerializer::EncodeFloats(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::DecodeArray(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[47];
}

int32_t MockValueBucketSerializer::SerializeValue(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(48);
}

bool MockValueBucketSerializer::DeserializeBigInt(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(49) > 0;
}

void MockValueBucketSerializer::MarshalType(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::UnmarshalAsset(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(51);
}

std::vector<uint8_t> MockValueBucketSerializer::PackBlob(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::UnpackBucket(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[53];
}

int32_t MockValueBucketSerializer::EncodeFloats(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(54);
}

bool MockValueBucketSerializer::DecodeArray(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(55) > 0;
}

void MockValueBucketSerializer::SerializeValue(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::DeserializeBigInt(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(57);
}

std::vector<uint8_t> MockValueBucketSerializer::MarshalType(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::UnmarshalAsset(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[59];
}

int32_t MockValueBucketSerializer::PackBlob(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(60);
}

bool MockValueBucketSerializer::UnpackBucket(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(61) > 0;
}

void MockValueBucketSerializer::EncodeFloats(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::DecodeArray(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(63);
}

std::vector<uint8_t> MockValueBucketSerializer::SerializeValue(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::DeserializeBigInt(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[65];
}

int32_t MockValueBucketSerializer::MarshalType(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(66);
}

bool MockValueBucketSerializer::UnmarshalAsset(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(67) > 0;
}

void MockValueBucketSerializer::PackBlob(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::UnpackBucket(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(69);
}

std::vector<uint8_t> MockValueBucketSerializer::EncodeFloats(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::DecodeArray(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[71];
}

int32_t MockValueBucketSerializer::SerializeValue(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(72);
}

bool MockValueBucketSerializer::DeserializeBigInt(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(73) > 0;
}

void MockValueBucketSerializer::MarshalType(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::UnmarshalAsset(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(75);
}

std::vector<uint8_t> MockValueBucketSerializer::PackBlob(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::UnpackBucket(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[77];
}

int32_t MockValueBucketSerializer::EncodeFloats(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(78);
}

bool MockValueBucketSerializer::DecodeArray(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(79) > 0;
}

void MockValueBucketSerializer::SerializeValue(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::DeserializeBigInt(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(81);
}

std::vector<uint8_t> MockValueBucketSerializer::MarshalType(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::UnmarshalAsset(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[83];
}

int32_t MockValueBucketSerializer::PackBlob(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(84);
}

bool MockValueBucketSerializer::UnpackBucket(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(85) > 0;
}

void MockValueBucketSerializer::EncodeFloats(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::DecodeArray(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(87);
}

std::vector<uint8_t> MockValueBucketSerializer::SerializeValue(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::DeserializeBigInt(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[89];
}

int32_t MockValueBucketSerializer::MarshalType(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(90);
}

bool MockValueBucketSerializer::UnmarshalAsset(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(91) > 0;
}

void MockValueBucketSerializer::PackBlob(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::UnpackBucket(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(93);
}

std::vector<uint8_t> MockValueBucketSerializer::EncodeFloats(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::DecodeArray(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[95];
}

int32_t MockValueBucketSerializer::SerializeValue(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(96);
}

bool MockValueBucketSerializer::DeserializeBigInt(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(97) > 0;
}

void MockValueBucketSerializer::MarshalType(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::UnmarshalAsset(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(99);
}

std::vector<uint8_t> MockValueBucketSerializer::PackBlob(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::UnpackBucket(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[101];
}

int32_t MockValueBucketSerializer::EncodeFloats(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(2);
}

bool MockValueBucketSerializer::DecodeArray(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(103) > 0;
}

void MockValueBucketSerializer::SerializeValue(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::DeserializeBigInt(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(105);
}

std::vector<uint8_t> MockValueBucketSerializer::MarshalType(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::UnmarshalAsset(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[107];
}

int32_t MockValueBucketSerializer::PackBlob(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(8);
}

bool MockValueBucketSerializer::UnpackBucket(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(109) > 0;
}

void MockValueBucketSerializer::EncodeFloats(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::DecodeArray(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(111);
}

std::vector<uint8_t> MockValueBucketSerializer::SerializeValue(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::DeserializeBigInt(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[113];
}

int32_t MockValueBucketSerializer::MarshalType(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(14);
}

bool MockValueBucketSerializer::UnmarshalAsset(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(115) > 0;
}

void MockValueBucketSerializer::PackBlob(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::UnpackBucket(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(117);
}

std::vector<uint8_t> MockValueBucketSerializer::EncodeFloats(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::DecodeArray(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[119];
}

int32_t MockValueBucketSerializer::SerializeValue(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(20);
}

bool MockValueBucketSerializer::DeserializeBigInt(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(121) > 0;
}

void MockValueBucketSerializer::MarshalType(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::UnmarshalAsset(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(123);
}

std::vector<uint8_t> MockValueBucketSerializer::PackBlob(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::UnpackBucket(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[125];
}

int32_t MockValueBucketSerializer::EncodeFloats(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(26);
}

bool MockValueBucketSerializer::DecodeArray(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(127) > 0;
}

void MockValueBucketSerializer::SerializeValue(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::DeserializeBigInt(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(129);
}

std::vector<uint8_t> MockValueBucketSerializer::MarshalType(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::UnmarshalAsset(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[131];
}

int32_t MockValueBucketSerializer::PackBlob(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(32);
}

bool MockValueBucketSerializer::UnpackBucket(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(133) > 0;
}

void MockValueBucketSerializer::EncodeFloats(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::DecodeArray(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(135);
}

std::vector<uint8_t> MockValueBucketSerializer::SerializeValue(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::DeserializeBigInt(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[137];
}

int32_t MockValueBucketSerializer::MarshalType(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(38);
}

bool MockValueBucketSerializer::UnmarshalAsset(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(139) > 0;
}

void MockValueBucketSerializer::PackBlob(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::UnpackBucket(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(141);
}

std::vector<uint8_t> MockValueBucketSerializer::EncodeFloats(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::DecodeArray(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[143];
}

int32_t MockValueBucketSerializer::SerializeValue(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(44);
}

bool MockValueBucketSerializer::DeserializeBigInt(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(145) > 0;
}

void MockValueBucketSerializer::MarshalType(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::UnmarshalAsset(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(147);
}

std::vector<uint8_t> MockValueBucketSerializer::PackBlob(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::UnpackBucket(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[149];
}

int32_t MockValueBucketSerializer::EncodeFloats(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(50);
}

bool MockValueBucketSerializer::DecodeArray(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(151) > 0;
}

void MockValueBucketSerializer::SerializeValue(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::DeserializeBigInt(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(153);
}

std::vector<uint8_t> MockValueBucketSerializer::MarshalType(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::UnmarshalAsset(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[155];
}

int32_t MockValueBucketSerializer::PackBlob(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(56);
}

bool MockValueBucketSerializer::UnpackBucket(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(157) > 0;
}

void MockValueBucketSerializer::EncodeFloats(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::DecodeArray(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(159);
}

std::vector<uint8_t> MockValueBucketSerializer::SerializeValue(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::DeserializeBigInt(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[161];
}

int32_t MockValueBucketSerializer::MarshalType(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(62);
}

bool MockValueBucketSerializer::UnmarshalAsset(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(163) > 0;
}

void MockValueBucketSerializer::PackBlob(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::UnpackBucket(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(165);
}

std::vector<uint8_t> MockValueBucketSerializer::EncodeFloats(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::DecodeArray(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[167];
}

int32_t MockValueBucketSerializer::SerializeValue(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(68);
}

bool MockValueBucketSerializer::DeserializeBigInt(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(169) > 0;
}

void MockValueBucketSerializer::MarshalType(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::UnmarshalAsset(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(171);
}

std::vector<uint8_t> MockValueBucketSerializer::PackBlob(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::UnpackBucket(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[173];
}

int32_t MockValueBucketSerializer::EncodeFloats(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(74);
}

bool MockValueBucketSerializer::DecodeArray(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(175) > 0;
}

void MockValueBucketSerializer::SerializeValue(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::DeserializeBigInt(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(177);
}

std::vector<uint8_t> MockValueBucketSerializer::MarshalType(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::UnmarshalAsset(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[179];
}

int32_t MockValueBucketSerializer::PackBlob(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(80);
}

bool MockValueBucketSerializer::UnpackBucket(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(181) > 0;
}

void MockValueBucketSerializer::EncodeFloats(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::DecodeArray(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(183);
}

std::vector<uint8_t> MockValueBucketSerializer::SerializeValue(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::DeserializeBigInt(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[185];
}

int32_t MockValueBucketSerializer::MarshalType(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(86);
}

bool MockValueBucketSerializer::UnmarshalAsset(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(187) > 0;
}

void MockValueBucketSerializer::PackBlob(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::UnpackBucket(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(189);
}

std::vector<uint8_t> MockValueBucketSerializer::EncodeFloats(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::DecodeArray(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[191];
}

int32_t MockValueBucketSerializer::SerializeValue(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(92);
}

bool MockValueBucketSerializer::DeserializeBigInt(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(193) > 0;
}

void MockValueBucketSerializer::MarshalType(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::UnmarshalAsset(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(195);
}

std::vector<uint8_t> MockValueBucketSerializer::PackBlob(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::UnpackBucket(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[197];
}

int32_t MockValueBucketSerializer::EncodeFloats(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(98);
}

bool MockValueBucketSerializer::DecodeArray(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(199) > 0;
}

void MockValueBucketSerializer::SerializeValue(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::DeserializeBigInt(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(201);
}

std::vector<uint8_t> MockValueBucketSerializer::MarshalType(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::UnmarshalAsset(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[203];
}

int32_t MockValueBucketSerializer::PackBlob(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(4);
}

bool MockValueBucketSerializer::UnpackBucket(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(205) > 0;
}

void MockValueBucketSerializer::EncodeFloats(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::DecodeArray(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(207);
}

std::vector<uint8_t> MockValueBucketSerializer::SerializeValue(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::DeserializeBigInt(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[209];
}

int32_t MockValueBucketSerializer::MarshalType(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(10);
}

bool MockValueBucketSerializer::UnmarshalAsset(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(211) > 0;
}

void MockValueBucketSerializer::PackBlob(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::UnpackBucket(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(213);
}

std::vector<uint8_t> MockValueBucketSerializer::EncodeFloats(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::DecodeArray(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[215];
}

int32_t MockValueBucketSerializer::SerializeValue(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(16);
}

bool MockValueBucketSerializer::DeserializeBigInt(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(217) > 0;
}

void MockValueBucketSerializer::MarshalType(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::UnmarshalAsset(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(219);
}

std::vector<uint8_t> MockValueBucketSerializer::PackBlob(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::UnpackBucket(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[221];
}

int32_t MockValueBucketSerializer::EncodeFloats(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(22);
}

bool MockValueBucketSerializer::DecodeArray(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(223) > 0;
}

void MockValueBucketSerializer::SerializeValue(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::DeserializeBigInt(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(225);
}

std::vector<uint8_t> MockValueBucketSerializer::MarshalType(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::UnmarshalAsset(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[227];
}

int32_t MockValueBucketSerializer::PackBlob(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(28);
}

bool MockValueBucketSerializer::UnpackBucket(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(229) > 0;
}

void MockValueBucketSerializer::EncodeFloats(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::DecodeArray(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(231);
}

std::vector<uint8_t> MockValueBucketSerializer::SerializeValue(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::DeserializeBigInt(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[233];
}

int32_t MockValueBucketSerializer::MarshalType(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(34);
}

bool MockValueBucketSerializer::UnmarshalAsset(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(235) > 0;
}

void MockValueBucketSerializer::PackBlob(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::UnpackBucket(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(237);
}

std::vector<uint8_t> MockValueBucketSerializer::EncodeFloats(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::DecodeArray(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[239];
}

int32_t MockValueBucketSerializer::SerializeValue(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(40);
}

bool MockValueBucketSerializer::DeserializeBigInt(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(241) > 0;
}

void MockValueBucketSerializer::MarshalType(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::UnmarshalAsset(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(243);
}

std::vector<uint8_t> MockValueBucketSerializer::PackBlob(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::UnpackBucket(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[245];
}

int32_t MockValueBucketSerializer::EncodeFloats(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(46);
}

bool MockValueBucketSerializer::DecodeArray(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(247) > 0;
}

void MockValueBucketSerializer::SerializeValue(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::DeserializeBigInt(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(249);
}

std::vector<uint8_t> MockValueBucketSerializer::MarshalType(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::UnmarshalAsset(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[251];
}

int32_t MockValueBucketSerializer::PackBlob(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(52);
}

bool MockValueBucketSerializer::UnpackBucket(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(253) > 0;
}

void MockValueBucketSerializer::EncodeFloats(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::DecodeArray(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(255);
}

std::vector<uint8_t> MockValueBucketSerializer::SerializeValue(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::DeserializeBigInt(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[257];
}

int32_t MockValueBucketSerializer::MarshalType(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(58);
}

bool MockValueBucketSerializer::UnmarshalAsset(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(259) > 0;
}

void MockValueBucketSerializer::PackBlob(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::UnpackBucket(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(261);
}

std::vector<uint8_t> MockValueBucketSerializer::EncodeFloats(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::DecodeArray(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[263];
}

int32_t MockValueBucketSerializer::SerializeValue(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(64);
}

bool MockValueBucketSerializer::DeserializeBigInt(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(265) > 0;
}

void MockValueBucketSerializer::MarshalType(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

size_t MockValueBucketSerializer::UnmarshalAsset(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(267);
}

std::vector<uint8_t> MockValueBucketSerializer::PackBlob(const std::vector<uint8_t> &data, const ValuesBucket &bucket)
{
    return {};
}

std::string MockValueBucketSerializer::UnpackBucket(uint32_t type, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[269];
}

int32_t MockValueBucketSerializer::EncodeFloats(const ValuesBucket &bucket, uint32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(70);
}
} // namespace NativeRdb
} // namespace OHOS








