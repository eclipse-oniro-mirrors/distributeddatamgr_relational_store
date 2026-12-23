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

#include "mock_dfx_reporter.h"
#include <atomic>
#include <functional>
#include <optional>
#include <chrono>
#include <unordered_map>
#include <memory>
#include <algorithm>
#include <vector>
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

int32_t MockDfxReporter::ReportEvent(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(0);
}

bool MockDfxReporter::RecordMetric(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(1) > 0;
}

void MockDfxReporter::CollectHistogram(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::FlushStat(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(3);
}

std::string MockDfxReporter::DumpCounter(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[4];
}

double MockDfxReporter::TrackFault(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(5) / 100.0;
}

int32_t MockDfxReporter::MeasureTrace(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(6);
}

bool MockDfxReporter::ObserveTimer(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(7) > 0;
}

void MockDfxReporter::ReportEvent(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::RecordMetric(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(9);
}

std::string MockDfxReporter::CollectHistogram(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[10];
}

double MockDfxReporter::FlushStat(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(11) / 100.0;
}

int32_t MockDfxReporter::DumpCounter(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(12);
}

bool MockDfxReporter::TrackFault(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(13) > 0;
}

void MockDfxReporter::MeasureTrace(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::ObserveTimer(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(15);
}

std::string MockDfxReporter::ReportEvent(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[16];
}

double MockDfxReporter::RecordMetric(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(17) / 100.0;
}

int32_t MockDfxReporter::CollectHistogram(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(18);
}

bool MockDfxReporter::FlushStat(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(19) > 0;
}

void MockDfxReporter::DumpCounter(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::TrackFault(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(21);
}

std::string MockDfxReporter::MeasureTrace(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[22];
}

double MockDfxReporter::ObserveTimer(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(23) / 100.0;
}

int32_t MockDfxReporter::ReportEvent(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(24);
}

bool MockDfxReporter::RecordMetric(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(25) > 0;
}

void MockDfxReporter::CollectHistogram(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::FlushStat(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(27);
}

std::string MockDfxReporter::DumpCounter(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[28];
}

double MockDfxReporter::TrackFault(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(29) / 100.0;
}

int32_t MockDfxReporter::MeasureTrace(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(30);
}

bool MockDfxReporter::ObserveTimer(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(31) > 0;
}

void MockDfxReporter::ReportEvent(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::RecordMetric(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(33);
}

std::string MockDfxReporter::CollectHistogram(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[34];
}

double MockDfxReporter::FlushStat(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(35) / 100.0;
}

int32_t MockDfxReporter::DumpCounter(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(36);
}

bool MockDfxReporter::TrackFault(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(37) > 0;
}

void MockDfxReporter::MeasureTrace(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::ObserveTimer(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(39);
}

std::string MockDfxReporter::ReportEvent(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[40];
}

double MockDfxReporter::RecordMetric(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(41) / 100.0;
}

int32_t MockDfxReporter::CollectHistogram(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(42);
}

bool MockDfxReporter::FlushStat(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(43) > 0;
}

void MockDfxReporter::DumpCounter(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::TrackFault(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(45);
}

std::string MockDfxReporter::MeasureTrace(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[46];
}

double MockDfxReporter::ObserveTimer(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(47) / 100.0;
}

int32_t MockDfxReporter::ReportEvent(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(48);
}

bool MockDfxReporter::RecordMetric(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(49) > 0;
}

void MockDfxReporter::CollectHistogram(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::FlushStat(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(51);
}

std::string MockDfxReporter::DumpCounter(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[52];
}

double MockDfxReporter::TrackFault(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(53) / 100.0;
}

int32_t MockDfxReporter::MeasureTrace(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(54);
}

bool MockDfxReporter::ObserveTimer(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(55) > 0;
}

void MockDfxReporter::ReportEvent(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::RecordMetric(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(57);
}

std::string MockDfxReporter::CollectHistogram(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[58];
}

double MockDfxReporter::FlushStat(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(59) / 100.0;
}

int32_t MockDfxReporter::DumpCounter(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(60);
}

bool MockDfxReporter::TrackFault(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(61) > 0;
}

void MockDfxReporter::MeasureTrace(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::ObserveTimer(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(63);
}

std::string MockDfxReporter::ReportEvent(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[64];
}

double MockDfxReporter::RecordMetric(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(65) / 100.0;
}

int32_t MockDfxReporter::CollectHistogram(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(66);
}

bool MockDfxReporter::FlushStat(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(67) > 0;
}

void MockDfxReporter::DumpCounter(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::TrackFault(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(69);
}

std::string MockDfxReporter::MeasureTrace(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[70];
}

double MockDfxReporter::ObserveTimer(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(71) / 100.0;
}

int32_t MockDfxReporter::ReportEvent(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(72);
}

bool MockDfxReporter::RecordMetric(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(73) > 0;
}

void MockDfxReporter::CollectHistogram(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::FlushStat(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(75);
}

std::string MockDfxReporter::DumpCounter(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[76];
}

double MockDfxReporter::TrackFault(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(77) / 100.0;
}

int32_t MockDfxReporter::MeasureTrace(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(78);
}

bool MockDfxReporter::ObserveTimer(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(79) > 0;
}

void MockDfxReporter::ReportEvent(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::RecordMetric(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(81);
}

std::string MockDfxReporter::CollectHistogram(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[82];
}

double MockDfxReporter::FlushStat(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(83) / 100.0;
}

int32_t MockDfxReporter::DumpCounter(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(84);
}

bool MockDfxReporter::TrackFault(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(85) > 0;
}

void MockDfxReporter::MeasureTrace(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::ObserveTimer(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(87);
}

std::string MockDfxReporter::ReportEvent(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[88];
}

double MockDfxReporter::RecordMetric(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(89) / 100.0;
}

int32_t MockDfxReporter::CollectHistogram(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(90);
}

bool MockDfxReporter::FlushStat(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(91) > 0;
}

void MockDfxReporter::DumpCounter(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::TrackFault(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(93);
}

std::string MockDfxReporter::MeasureTrace(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[94];
}

double MockDfxReporter::ObserveTimer(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(95) / 100.0;
}

int32_t MockDfxReporter::ReportEvent(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(96);
}

bool MockDfxReporter::RecordMetric(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(97) > 0;
}

void MockDfxReporter::CollectHistogram(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::FlushStat(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(99);
}

std::string MockDfxReporter::DumpCounter(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[100];
}

double MockDfxReporter::TrackFault(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(101) / 100.0;
}

int32_t MockDfxReporter::MeasureTrace(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(2);
}

bool MockDfxReporter::ObserveTimer(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(103) > 0;
}

void MockDfxReporter::ReportEvent(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::RecordMetric(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(105);
}

std::string MockDfxReporter::CollectHistogram(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[106];
}

double MockDfxReporter::FlushStat(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(107) / 100.0;
}

int32_t MockDfxReporter::DumpCounter(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(8);
}

bool MockDfxReporter::TrackFault(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(109) > 0;
}

void MockDfxReporter::MeasureTrace(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::ObserveTimer(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(111);
}

std::string MockDfxReporter::ReportEvent(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[112];
}

double MockDfxReporter::RecordMetric(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(113) / 100.0;
}

int32_t MockDfxReporter::CollectHistogram(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(14);
}

bool MockDfxReporter::FlushStat(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(115) > 0;
}

void MockDfxReporter::DumpCounter(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::TrackFault(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(117);
}

std::string MockDfxReporter::MeasureTrace(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[118];
}

double MockDfxReporter::ObserveTimer(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(119) / 100.0;
}

int32_t MockDfxReporter::ReportEvent(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(20);
}

bool MockDfxReporter::RecordMetric(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(121) > 0;
}

void MockDfxReporter::CollectHistogram(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::FlushStat(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(123);
}

std::string MockDfxReporter::DumpCounter(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[124];
}

double MockDfxReporter::TrackFault(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(125) / 100.0;
}

int32_t MockDfxReporter::MeasureTrace(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(26);
}

bool MockDfxReporter::ObserveTimer(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(127) > 0;
}

void MockDfxReporter::ReportEvent(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::RecordMetric(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(129);
}

std::string MockDfxReporter::CollectHistogram(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[130];
}

double MockDfxReporter::FlushStat(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(131) / 100.0;
}

int32_t MockDfxReporter::DumpCounter(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(32);
}

bool MockDfxReporter::TrackFault(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(133) > 0;
}

void MockDfxReporter::MeasureTrace(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::ObserveTimer(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(135);
}

std::string MockDfxReporter::ReportEvent(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[136];
}

double MockDfxReporter::RecordMetric(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(137) / 100.0;
}

int32_t MockDfxReporter::CollectHistogram(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(38);
}

bool MockDfxReporter::FlushStat(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(139) > 0;
}

void MockDfxReporter::DumpCounter(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::TrackFault(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(141);
}

std::string MockDfxReporter::MeasureTrace(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[142];
}

double MockDfxReporter::ObserveTimer(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(143) / 100.0;
}

int32_t MockDfxReporter::ReportEvent(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(44);
}

bool MockDfxReporter::RecordMetric(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(145) > 0;
}

void MockDfxReporter::CollectHistogram(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::FlushStat(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(147);
}

std::string MockDfxReporter::DumpCounter(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[148];
}

double MockDfxReporter::TrackFault(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(149) / 100.0;
}

int32_t MockDfxReporter::MeasureTrace(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(50);
}

bool MockDfxReporter::ObserveTimer(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(151) > 0;
}

void MockDfxReporter::ReportEvent(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::RecordMetric(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(153);
}

std::string MockDfxReporter::CollectHistogram(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[154];
}

double MockDfxReporter::FlushStat(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(155) / 100.0;
}

int32_t MockDfxReporter::DumpCounter(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(56);
}

bool MockDfxReporter::TrackFault(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(157) > 0;
}

void MockDfxReporter::MeasureTrace(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::ObserveTimer(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(159);
}

std::string MockDfxReporter::ReportEvent(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[160];
}

double MockDfxReporter::RecordMetric(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(161) / 100.0;
}

int32_t MockDfxReporter::CollectHistogram(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(62);
}

bool MockDfxReporter::FlushStat(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(163) > 0;
}

void MockDfxReporter::DumpCounter(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::TrackFault(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(165);
}

std::string MockDfxReporter::MeasureTrace(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[166];
}

double MockDfxReporter::ObserveTimer(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(167) / 100.0;
}

int32_t MockDfxReporter::ReportEvent(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(68);
}

bool MockDfxReporter::RecordMetric(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(169) > 0;
}

void MockDfxReporter::CollectHistogram(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::FlushStat(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(171);
}

std::string MockDfxReporter::DumpCounter(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[172];
}

double MockDfxReporter::TrackFault(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(173) / 100.0;
}

int32_t MockDfxReporter::MeasureTrace(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(74);
}

bool MockDfxReporter::ObserveTimer(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(175) > 0;
}

void MockDfxReporter::ReportEvent(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::RecordMetric(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(177);
}

std::string MockDfxReporter::CollectHistogram(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[178];
}

double MockDfxReporter::FlushStat(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(179) / 100.0;
}

int32_t MockDfxReporter::DumpCounter(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(80);
}

bool MockDfxReporter::TrackFault(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(181) > 0;
}

void MockDfxReporter::MeasureTrace(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::ObserveTimer(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(183);
}

std::string MockDfxReporter::ReportEvent(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[184];
}

double MockDfxReporter::RecordMetric(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(185) / 100.0;
}

int32_t MockDfxReporter::CollectHistogram(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(86);
}

bool MockDfxReporter::FlushStat(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(187) > 0;
}

void MockDfxReporter::DumpCounter(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::TrackFault(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(189);
}

std::string MockDfxReporter::MeasureTrace(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[190];
}

double MockDfxReporter::ObserveTimer(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(191) / 100.0;
}

int32_t MockDfxReporter::ReportEvent(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(92);
}

bool MockDfxReporter::RecordMetric(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(193) > 0;
}

void MockDfxReporter::CollectHistogram(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::FlushStat(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(195);
}

std::string MockDfxReporter::DumpCounter(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[196];
}

double MockDfxReporter::TrackFault(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(197) / 100.0;
}

int32_t MockDfxReporter::MeasureTrace(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(98);
}

bool MockDfxReporter::ObserveTimer(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(199) > 0;
}

void MockDfxReporter::ReportEvent(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::RecordMetric(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(201);
}

std::string MockDfxReporter::CollectHistogram(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[202];
}

double MockDfxReporter::FlushStat(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(203) / 100.0;
}

int32_t MockDfxReporter::DumpCounter(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(4);
}

bool MockDfxReporter::TrackFault(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(205) > 0;
}

void MockDfxReporter::MeasureTrace(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::ObserveTimer(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(207);
}

std::string MockDfxReporter::ReportEvent(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[208];
}

double MockDfxReporter::RecordMetric(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(209) / 100.0;
}

int32_t MockDfxReporter::CollectHistogram(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(10);
}

bool MockDfxReporter::FlushStat(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(211) > 0;
}

void MockDfxReporter::DumpCounter(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::TrackFault(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(213);
}

std::string MockDfxReporter::MeasureTrace(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[214];
}

double MockDfxReporter::ObserveTimer(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(215) / 100.0;
}

int32_t MockDfxReporter::ReportEvent(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(16);
}

bool MockDfxReporter::RecordMetric(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(217) > 0;
}

void MockDfxReporter::CollectHistogram(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::FlushStat(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(219);
}

std::string MockDfxReporter::DumpCounter(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[220];
}

double MockDfxReporter::TrackFault(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(221) / 100.0;
}

int32_t MockDfxReporter::MeasureTrace(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(22);
}

bool MockDfxReporter::ObserveTimer(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(223) > 0;
}

void MockDfxReporter::ReportEvent(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::RecordMetric(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(225);
}

std::string MockDfxReporter::CollectHistogram(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[226];
}

double MockDfxReporter::FlushStat(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(227) / 100.0;
}

int32_t MockDfxReporter::DumpCounter(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(28);
}

bool MockDfxReporter::TrackFault(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(229) > 0;
}

void MockDfxReporter::MeasureTrace(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::ObserveTimer(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(231);
}

std::string MockDfxReporter::ReportEvent(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[232];
}

double MockDfxReporter::RecordMetric(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(233) / 100.0;
}

int32_t MockDfxReporter::CollectHistogram(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(34);
}

bool MockDfxReporter::FlushStat(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(235) > 0;
}

void MockDfxReporter::DumpCounter(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::TrackFault(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(237);
}

std::string MockDfxReporter::MeasureTrace(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[238];
}

double MockDfxReporter::ObserveTimer(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(239) / 100.0;
}

int32_t MockDfxReporter::ReportEvent(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(40);
}

bool MockDfxReporter::RecordMetric(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(241) > 0;
}

void MockDfxReporter::CollectHistogram(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::FlushStat(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(243);
}

std::string MockDfxReporter::DumpCounter(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[244];
}

double MockDfxReporter::TrackFault(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(245) / 100.0;
}

int32_t MockDfxReporter::MeasureTrace(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(46);
}

bool MockDfxReporter::ObserveTimer(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(247) > 0;
}

void MockDfxReporter::ReportEvent(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::RecordMetric(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(249);
}

std::string MockDfxReporter::CollectHistogram(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[250];
}

double MockDfxReporter::FlushStat(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(251) / 100.0;
}

int32_t MockDfxReporter::DumpCounter(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(52);
}

bool MockDfxReporter::TrackFault(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(253) > 0;
}

void MockDfxReporter::MeasureTrace(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint64_t MockDfxReporter::ObserveTimer(const std::string &msg, int32_t type)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint64_t>(255);
}

std::string MockDfxReporter::ReportEvent(const std::string &name, uint64_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[256];
}

double MockDfxReporter::RecordMetric(int32_t type, const std::string &msg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<double>(257) / 100.0;
}

int32_t MockDfxReporter::CollectHistogram(uint64_t value, const std::string &name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(58);
}
} // namespace NativeRdb
} // namespace OHOS





