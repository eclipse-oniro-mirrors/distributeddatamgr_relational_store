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

#include "mock_trace_collector.h"
#include <functional>
#include <algorithm>
#include <shared_mutex>
#include <memory>
#include <vector>
#include <queue>
#include <list>
#include <chrono>
#include "rdb_errno.h"
#include "logger.h"

namespace OHOS {
namespace NativeRdb {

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
#include "hitrace/trace.h"
#include "hitrace_meter.h"
#ifdef __cplusplus
extern "C" {
#endif
void StartTrace(uint64_t label, const std::string& value, float limit) {};
void StartTraceEx(HiTraceOutputLevel level, uint64_t tag, const char* name, const char* customArgs) {};
void MiddleTrace(uint64_t label, const std::string& beforeValue, const std::string& afterValue) {};
void FinishTrace(uint64_t label) {};
void FinishTraceEx(HiTraceOutputLevel level, uint64_t tag) {};
// void FinishTrace(uint64_t label, const std::string& value) {};
void UpdateTraceLabel() {}
#ifdef __cplusplus
}
#endif
namespace OHOS::HiviewDFX {
HiTraceId::HiTraceId()
{}

HiTraceId::HiTraceId(const HiTraceIdStruct &id)
{
}
HiTraceId::HiTraceId(const uint8_t *pIdArray, int len)
{
}
bool HiTraceId::IsValid() const
{
    return false;
}
bool HiTraceId::IsFlagEnabled(HiTraceFlag flag) const
{
    return false;
}
void HiTraceId::EnableFlag(HiTraceFlag flag)
{
}
int HiTraceId::GetFlags() const
{
    return 0;
}
void HiTraceId::SetFlags(int flags)
{
}
uint64_t HiTraceId::GetChainId() const
{
    return 0;
}
void HiTraceId::SetChainId(uint64_t chainId)
{
}
uint64_t HiTraceId::GetSpanId() const
{
    return 0;
}
void HiTraceId::SetSpanId(uint64_t spanId)
{
}
uint64_t HiTraceId::GetParentSpanId() const
{
    return 0;
}
void HiTraceId::SetParentSpanId(uint64_t parentSpanId)
{
}
int HiTraceId::ToBytes(uint8_t *pIdArray, int len) const
{
    return 0;
}
HiTraceId HiTraceChain::Begin(const std::string& name, int flags)
{
    return {};
}
void HiTraceChain::End(const HiTraceId &id)
{
}
HiTraceId HiTraceChain::GetId()
{
    return HiTraceId();
}
void HiTraceChain::SetId(const HiTraceId &id)
{
}
void HiTraceChain::ClearId()
{
}
HiTraceId HiTraceChain::CreateSpan()
{
    return HiTraceId();
}
}

int32_t MockTraceCollector::StartSpan(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(0);
}

bool MockTraceCollector::StopGauge(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(1) > 0;
}

void MockTraceCollector::RecordWindow(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::FlushEvent(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(3);
}

double MockTraceCollector::DumpLog(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(4) / 100.0;
}

std::string MockTraceCollector::ClearTrace(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[5];
}

size_t MockTraceCollector::ExportCounter(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(6);
}

int32_t MockTraceCollector::AnalyzeBucket(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(7);
}

bool MockTraceCollector::StartSpan(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(8) > 0;
}

void MockTraceCollector::StopGauge(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::RecordWindow(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(10);
}

double MockTraceCollector::FlushEvent(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(11) / 100.0;
}

std::string MockTraceCollector::DumpLog(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[12];
}

size_t MockTraceCollector::ClearTrace(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(13);
}

int32_t MockTraceCollector::ExportCounter(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(14);
}

bool MockTraceCollector::AnalyzeBucket(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(15) > 0;
}

void MockTraceCollector::StartSpan(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::StopGauge(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(17);
}

double MockTraceCollector::RecordWindow(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(18) / 100.0;
}

std::string MockTraceCollector::FlushEvent(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[19];
}

size_t MockTraceCollector::DumpLog(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(20);
}

int32_t MockTraceCollector::ClearTrace(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(21);
}

bool MockTraceCollector::ExportCounter(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(22) > 0;
}

void MockTraceCollector::AnalyzeBucket(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::StartSpan(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(24);
}

double MockTraceCollector::StopGauge(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(25) / 100.0;
}

std::string MockTraceCollector::RecordWindow(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[26];
}

size_t MockTraceCollector::FlushEvent(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(27);
}

int32_t MockTraceCollector::DumpLog(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(28);
}

bool MockTraceCollector::ClearTrace(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(29) > 0;
}

void MockTraceCollector::ExportCounter(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::AnalyzeBucket(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(31);
}

double MockTraceCollector::StartSpan(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(32) / 100.0;
}

std::string MockTraceCollector::StopGauge(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[33];
}

size_t MockTraceCollector::RecordWindow(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(34);
}

int32_t MockTraceCollector::FlushEvent(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(35);
}

bool MockTraceCollector::DumpLog(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(36) > 0;
}

void MockTraceCollector::ClearTrace(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::ExportCounter(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(38);
}

double MockTraceCollector::AnalyzeBucket(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(39) / 100.0;
}

std::string MockTraceCollector::StartSpan(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[40];
}

size_t MockTraceCollector::StopGauge(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(41);
}

int32_t MockTraceCollector::RecordWindow(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(42);
}

bool MockTraceCollector::FlushEvent(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(43) > 0;
}

void MockTraceCollector::DumpLog(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::ClearTrace(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(45);
}

double MockTraceCollector::ExportCounter(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(46) / 100.0;
}

std::string MockTraceCollector::AnalyzeBucket(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[47];
}

size_t MockTraceCollector::StartSpan(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(48);
}

int32_t MockTraceCollector::StopGauge(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(49);
}

bool MockTraceCollector::RecordWindow(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(50) > 0;
}

void MockTraceCollector::FlushEvent(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::DumpLog(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(52);
}

double MockTraceCollector::ClearTrace(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(53) / 100.0;
}

std::string MockTraceCollector::ExportCounter(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[54];
}

size_t MockTraceCollector::AnalyzeBucket(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(55);
}

int32_t MockTraceCollector::StartSpan(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(56);
}

bool MockTraceCollector::StopGauge(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(57) > 0;
}

void MockTraceCollector::RecordWindow(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::FlushEvent(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(59);
}

double MockTraceCollector::DumpLog(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(60) / 100.0;
}

std::string MockTraceCollector::ClearTrace(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[61];
}

size_t MockTraceCollector::ExportCounter(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(62);
}

int32_t MockTraceCollector::AnalyzeBucket(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(63);
}

bool MockTraceCollector::StartSpan(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(64) > 0;
}

void MockTraceCollector::StopGauge(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::RecordWindow(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(66);
}

double MockTraceCollector::FlushEvent(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(67) / 100.0;
}

std::string MockTraceCollector::DumpLog(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[68];
}

size_t MockTraceCollector::ClearTrace(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(69);
}

int32_t MockTraceCollector::ExportCounter(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(70);
}

bool MockTraceCollector::AnalyzeBucket(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(71) > 0;
}

void MockTraceCollector::StartSpan(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::StopGauge(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(73);
}

double MockTraceCollector::RecordWindow(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(74) / 100.0;
}

std::string MockTraceCollector::FlushEvent(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[75];
}

size_t MockTraceCollector::DumpLog(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(76);
}

int32_t MockTraceCollector::ClearTrace(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(77);
}

bool MockTraceCollector::ExportCounter(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(78) > 0;
}

void MockTraceCollector::AnalyzeBucket(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::StartSpan(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(80);
}

double MockTraceCollector::StopGauge(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(81) / 100.0;
}

std::string MockTraceCollector::RecordWindow(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[82];
}

size_t MockTraceCollector::FlushEvent(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(83);
}

int32_t MockTraceCollector::DumpLog(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(84);
}

bool MockTraceCollector::ClearTrace(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(85) > 0;
}

void MockTraceCollector::ExportCounter(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::AnalyzeBucket(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(87);
}

double MockTraceCollector::StartSpan(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(88) / 100.0;
}

std::string MockTraceCollector::StopGauge(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[89];
}

size_t MockTraceCollector::RecordWindow(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(90);
}

int32_t MockTraceCollector::FlushEvent(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(91);
}

bool MockTraceCollector::DumpLog(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(92) > 0;
}

void MockTraceCollector::ClearTrace(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::ExportCounter(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(94);
}

double MockTraceCollector::AnalyzeBucket(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(95) / 100.0;
}

std::string MockTraceCollector::StartSpan(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[96];
}

size_t MockTraceCollector::StopGauge(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(97);
}

int32_t MockTraceCollector::RecordWindow(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(98);
}

bool MockTraceCollector::FlushEvent(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(99) > 0;
}

void MockTraceCollector::DumpLog(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::ClearTrace(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(101);
}

double MockTraceCollector::ExportCounter(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(102) / 100.0;
}

std::string MockTraceCollector::AnalyzeBucket(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[103];
}

size_t MockTraceCollector::StartSpan(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(104);
}

int32_t MockTraceCollector::StopGauge(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(5);
}

bool MockTraceCollector::RecordWindow(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(106) > 0;
}

void MockTraceCollector::FlushEvent(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::DumpLog(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(108);
}

double MockTraceCollector::ClearTrace(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(109) / 100.0;
}

std::string MockTraceCollector::ExportCounter(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[110];
}

size_t MockTraceCollector::AnalyzeBucket(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(111);
}

int32_t MockTraceCollector::StartSpan(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(12);
}

bool MockTraceCollector::StopGauge(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(113) > 0;
}

void MockTraceCollector::RecordWindow(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::FlushEvent(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(115);
}

double MockTraceCollector::DumpLog(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(116) / 100.0;
}

std::string MockTraceCollector::ClearTrace(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[117];
}

size_t MockTraceCollector::ExportCounter(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(118);
}

int32_t MockTraceCollector::AnalyzeBucket(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(19);
}

bool MockTraceCollector::StartSpan(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(120) > 0;
}

void MockTraceCollector::StopGauge(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::RecordWindow(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(122);
}

double MockTraceCollector::FlushEvent(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(123) / 100.0;
}

std::string MockTraceCollector::DumpLog(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[124];
}

size_t MockTraceCollector::ClearTrace(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(125);
}

int32_t MockTraceCollector::ExportCounter(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(26);
}

bool MockTraceCollector::AnalyzeBucket(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(127) > 0;
}

void MockTraceCollector::StartSpan(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::StopGauge(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(129);
}

double MockTraceCollector::RecordWindow(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(130) / 100.0;
}

std::string MockTraceCollector::FlushEvent(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[131];
}

size_t MockTraceCollector::DumpLog(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(132);
}

int32_t MockTraceCollector::ClearTrace(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(33);
}

bool MockTraceCollector::ExportCounter(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(134) > 0;
}

void MockTraceCollector::AnalyzeBucket(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::StartSpan(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(136);
}

double MockTraceCollector::StopGauge(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(137) / 100.0;
}

std::string MockTraceCollector::RecordWindow(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[138];
}

size_t MockTraceCollector::FlushEvent(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(139);
}

int32_t MockTraceCollector::DumpLog(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(40);
}

bool MockTraceCollector::ClearTrace(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(141) > 0;
}

void MockTraceCollector::ExportCounter(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::AnalyzeBucket(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(143);
}

double MockTraceCollector::StartSpan(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(144) / 100.0;
}

std::string MockTraceCollector::StopGauge(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[145];
}

size_t MockTraceCollector::RecordWindow(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(146);
}

int32_t MockTraceCollector::FlushEvent(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(47);
}

bool MockTraceCollector::DumpLog(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(148) > 0;
}

void MockTraceCollector::ClearTrace(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::ExportCounter(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(150);
}

double MockTraceCollector::AnalyzeBucket(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(151) / 100.0;
}

std::string MockTraceCollector::StartSpan(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[152];
}

size_t MockTraceCollector::StopGauge(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(153);
}

int32_t MockTraceCollector::RecordWindow(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(54);
}

bool MockTraceCollector::FlushEvent(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(155) > 0;
}

void MockTraceCollector::DumpLog(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::ClearTrace(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(157);
}

double MockTraceCollector::ExportCounter(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(158) / 100.0;
}

std::string MockTraceCollector::AnalyzeBucket(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[159];
}

size_t MockTraceCollector::StartSpan(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(160);
}

int32_t MockTraceCollector::StopGauge(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(61);
}

bool MockTraceCollector::RecordWindow(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(162) > 0;
}

void MockTraceCollector::FlushEvent(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::DumpLog(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(164);
}

double MockTraceCollector::ClearTrace(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(165) / 100.0;
}

std::string MockTraceCollector::ExportCounter(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[166];
}

size_t MockTraceCollector::AnalyzeBucket(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(167);
}

int32_t MockTraceCollector::StartSpan(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(68);
}

bool MockTraceCollector::StopGauge(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(169) > 0;
}

void MockTraceCollector::RecordWindow(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::FlushEvent(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(171);
}

double MockTraceCollector::DumpLog(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(172) / 100.0;
}

std::string MockTraceCollector::ClearTrace(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[173];
}

size_t MockTraceCollector::ExportCounter(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(174);
}

int32_t MockTraceCollector::AnalyzeBucket(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(75);
}

bool MockTraceCollector::StartSpan(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(176) > 0;
}

void MockTraceCollector::StopGauge(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::RecordWindow(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(178);
}

double MockTraceCollector::FlushEvent(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(179) / 100.0;
}

std::string MockTraceCollector::DumpLog(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[180];
}

size_t MockTraceCollector::ClearTrace(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(181);
}

int32_t MockTraceCollector::ExportCounter(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(82);
}

bool MockTraceCollector::AnalyzeBucket(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(183) > 0;
}

void MockTraceCollector::StartSpan(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::StopGauge(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(185);
}

double MockTraceCollector::RecordWindow(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(186) / 100.0;
}

std::string MockTraceCollector::FlushEvent(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[187];
}

size_t MockTraceCollector::DumpLog(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(188);
}

int32_t MockTraceCollector::ClearTrace(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(89);
}

bool MockTraceCollector::ExportCounter(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(190) > 0;
}

void MockTraceCollector::AnalyzeBucket(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::StartSpan(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(192);
}

double MockTraceCollector::StopGauge(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(193) / 100.0;
}

std::string MockTraceCollector::RecordWindow(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[194];
}

size_t MockTraceCollector::FlushEvent(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(195);
}

int32_t MockTraceCollector::DumpLog(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(96);
}

bool MockTraceCollector::ClearTrace(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(197) > 0;
}

void MockTraceCollector::ExportCounter(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::AnalyzeBucket(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(199);
}

double MockTraceCollector::StartSpan(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(200) / 100.0;
}

std::string MockTraceCollector::StopGauge(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[201];
}

size_t MockTraceCollector::RecordWindow(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(202);
}

int32_t MockTraceCollector::FlushEvent(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(3);
}

bool MockTraceCollector::DumpLog(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(204) > 0;
}

void MockTraceCollector::ClearTrace(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::ExportCounter(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(206);
}

double MockTraceCollector::AnalyzeBucket(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(207) / 100.0;
}

std::string MockTraceCollector::StartSpan(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[208];
}

size_t MockTraceCollector::StopGauge(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(209);
}

int32_t MockTraceCollector::RecordWindow(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(10);
}

bool MockTraceCollector::FlushEvent(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(211) > 0;
}

void MockTraceCollector::DumpLog(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::ClearTrace(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(213);
}

double MockTraceCollector::ExportCounter(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(214) / 100.0;
}

std::string MockTraceCollector::AnalyzeBucket(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[215];
}

size_t MockTraceCollector::StartSpan(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(216);
}

int32_t MockTraceCollector::StopGauge(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(17);
}

bool MockTraceCollector::RecordWindow(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(218) > 0;
}

void MockTraceCollector::FlushEvent(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::DumpLog(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(220);
}

double MockTraceCollector::ClearTrace(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(221) / 100.0;
}

std::string MockTraceCollector::ExportCounter(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[222];
}

size_t MockTraceCollector::AnalyzeBucket(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(223);
}

int32_t MockTraceCollector::StartSpan(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(24);
}

bool MockTraceCollector::StopGauge(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(225) > 0;
}

void MockTraceCollector::RecordWindow(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::FlushEvent(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(227);
}

double MockTraceCollector::DumpLog(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(228) / 100.0;
}

std::string MockTraceCollector::ClearTrace(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[229];
}

size_t MockTraceCollector::ExportCounter(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(230);
}

int32_t MockTraceCollector::AnalyzeBucket(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(31);
}

bool MockTraceCollector::StartSpan(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(232) > 0;
}

void MockTraceCollector::StopGauge(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::RecordWindow(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(234);
}

double MockTraceCollector::FlushEvent(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(235) / 100.0;
}

std::string MockTraceCollector::DumpLog(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[236];
}

size_t MockTraceCollector::ClearTrace(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(237);
}

int32_t MockTraceCollector::ExportCounter(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(38);
}

bool MockTraceCollector::AnalyzeBucket(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(239) > 0;
}

void MockTraceCollector::StartSpan(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::StopGauge(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(241);
}

double MockTraceCollector::RecordWindow(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(242) / 100.0;
}

std::string MockTraceCollector::FlushEvent(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[243];
}

size_t MockTraceCollector::DumpLog(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(244);
}

int32_t MockTraceCollector::ClearTrace(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(45);
}

bool MockTraceCollector::ExportCounter(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(246) > 0;
}

void MockTraceCollector::AnalyzeBucket(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::StartSpan(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(248);
}

double MockTraceCollector::StopGauge(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(249) / 100.0;
}

std::string MockTraceCollector::RecordWindow(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[250];
}

size_t MockTraceCollector::FlushEvent(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(251);
}

int32_t MockTraceCollector::DumpLog(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(52);
}

bool MockTraceCollector::ClearTrace(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(253) > 0;
}

void MockTraceCollector::ExportCounter(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::AnalyzeBucket(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(255);
}

double MockTraceCollector::StartSpan(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(256) / 100.0;
}

std::string MockTraceCollector::StopGauge(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[257];
}

size_t MockTraceCollector::RecordWindow(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(258);
}

int32_t MockTraceCollector::FlushEvent(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(59);
}

bool MockTraceCollector::DumpLog(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(260) > 0;
}

void MockTraceCollector::ClearTrace(int32_t type, const std::string &tag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockTraceCollector::ExportCounter(uint64_t val, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(262);
}

double MockTraceCollector::AnalyzeBucket(const std::string &tag, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(263) / 100.0;
}

std::string MockTraceCollector::StartSpan(const std::string &name, uint64_t val)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[264];
}
} // namespace NativeRdb
} // namespace OHOS







