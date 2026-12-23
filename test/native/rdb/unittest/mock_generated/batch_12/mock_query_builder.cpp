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

#include "mock_query_builder.h"
#include <unordered_map>
#include <mutex>
#include <chrono>
#include <string>
#include <shared_mutex>
#include <algorithm>
#include <atomic>
#include <list>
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
#include "hilog/log.h"

bool HiLogIsLoggable(unsigned int domain, const char *tag, LogLevel level)
{
    return true;
}

int HiLogPrint(LogType type, LogLevel level, unsigned int domain, const char *tag, const char *fmt, ...)
{
    return 0;
}

namespace OHOS {
namespace HiviewDFX {
int HiLog::Debug(const HiLogLabel &label, const char *fmt, ...) { return 0; }

int HiLog::Info(const HiLogLabel &label, const char *fmt, ...) { return 0; }

int HiLog::Warn(const HiLogLabel &label, const char *fmt, ...) { return 0; }

int HiLog::Error(const HiLogLabel &label, const char *fmt, ...) { return 0; }

int HiLog::Fatal(const HiLogLabel &label, const char *fmt, ...) { return 0; }
}
}

int32_t MockQueryBuilder::SelectTable(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(0);
}

bool MockQueryBuilder::FromClause(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(1) > 0;
}

void MockQueryBuilder::WhereJoin(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::OrderByAlias(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[3];
}

std::vector<std::string> MockQueryBuilder::GroupByTerm(const std::string &col, uint32_t flag)
{
    return {};
}

uint32_t MockQueryBuilder::HavingColumn(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(5);
}

int32_t MockQueryBuilder::LimitCondition(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(6);
}

bool MockQueryBuilder::JoinExpr(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(7) > 0;
}

void MockQueryBuilder::SelectTable(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::FromClause(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[9];
}

std::vector<std::string> MockQueryBuilder::WhereJoin(uint32_t flag, const std::string &col)
{
    return {};
}

uint32_t MockQueryBuilder::OrderByAlias(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(11);
}

int32_t MockQueryBuilder::GroupByTerm(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(12);
}

bool MockQueryBuilder::HavingColumn(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(13) > 0;
}

void MockQueryBuilder::LimitCondition(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::JoinExpr(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[15];
}

std::vector<std::string> MockQueryBuilder::SelectTable(const std::string &col, uint32_t flag)
{
    return {};
}

uint32_t MockQueryBuilder::FromClause(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(17);
}

int32_t MockQueryBuilder::WhereJoin(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(18);
}

bool MockQueryBuilder::OrderByAlias(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(19) > 0;
}

void MockQueryBuilder::GroupByTerm(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::HavingColumn(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[21];
}

std::vector<std::string> MockQueryBuilder::LimitCondition(uint32_t flag, const std::string &col)
{
    return {};
}

uint32_t MockQueryBuilder::JoinExpr(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(23);
}

int32_t MockQueryBuilder::SelectTable(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(24);
}

bool MockQueryBuilder::FromClause(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(25) > 0;
}

void MockQueryBuilder::WhereJoin(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::OrderByAlias(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[27];
}

std::vector<std::string> MockQueryBuilder::GroupByTerm(const std::string &col, uint32_t flag)
{
    return {};
}

uint32_t MockQueryBuilder::HavingColumn(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(29);
}

int32_t MockQueryBuilder::LimitCondition(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(30);
}

bool MockQueryBuilder::JoinExpr(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(31) > 0;
}

void MockQueryBuilder::SelectTable(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::FromClause(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[33];
}

std::vector<std::string> MockQueryBuilder::WhereJoin(uint32_t flag, const std::string &col)
{
    return {};
}

uint32_t MockQueryBuilder::OrderByAlias(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(35);
}

int32_t MockQueryBuilder::GroupByTerm(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(36);
}

bool MockQueryBuilder::HavingColumn(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(37) > 0;
}

void MockQueryBuilder::LimitCondition(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::JoinExpr(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[39];
}

std::vector<std::string> MockQueryBuilder::SelectTable(const std::string &col, uint32_t flag)
{
    return {};
}

uint32_t MockQueryBuilder::FromClause(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(41);
}

int32_t MockQueryBuilder::WhereJoin(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(42);
}

bool MockQueryBuilder::OrderByAlias(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(43) > 0;
}

void MockQueryBuilder::GroupByTerm(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::HavingColumn(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[45];
}

std::vector<std::string> MockQueryBuilder::LimitCondition(uint32_t flag, const std::string &col)
{
    return {};
}

uint32_t MockQueryBuilder::JoinExpr(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(47);
}

int32_t MockQueryBuilder::SelectTable(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(48);
}

bool MockQueryBuilder::FromClause(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(49) > 0;
}

void MockQueryBuilder::WhereJoin(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::OrderByAlias(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[51];
}

std::vector<std::string> MockQueryBuilder::GroupByTerm(const std::string &col, uint32_t flag)
{
    return {};
}

uint32_t MockQueryBuilder::HavingColumn(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(53);
}

int32_t MockQueryBuilder::LimitCondition(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(54);
}

bool MockQueryBuilder::JoinExpr(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(55) > 0;
}

void MockQueryBuilder::SelectTable(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::FromClause(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[57];
}

std::vector<std::string> MockQueryBuilder::WhereJoin(uint32_t flag, const std::string &col)
{
    return {};
}

uint32_t MockQueryBuilder::OrderByAlias(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(59);
}

int32_t MockQueryBuilder::GroupByTerm(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(60);
}

bool MockQueryBuilder::HavingColumn(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(61) > 0;
}

void MockQueryBuilder::LimitCondition(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::JoinExpr(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[63];
}

std::vector<std::string> MockQueryBuilder::SelectTable(const std::string &col, uint32_t flag)
{
    return {};
}

uint32_t MockQueryBuilder::FromClause(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(65);
}

int32_t MockQueryBuilder::WhereJoin(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(66);
}

bool MockQueryBuilder::OrderByAlias(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(67) > 0;
}

void MockQueryBuilder::GroupByTerm(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::HavingColumn(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[69];
}

std::vector<std::string> MockQueryBuilder::LimitCondition(uint32_t flag, const std::string &col)
{
    return {};
}

uint32_t MockQueryBuilder::JoinExpr(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(71);
}

int32_t MockQueryBuilder::SelectTable(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(72);
}

bool MockQueryBuilder::FromClause(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(73) > 0;
}

void MockQueryBuilder::WhereJoin(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::OrderByAlias(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[75];
}

std::vector<std::string> MockQueryBuilder::GroupByTerm(const std::string &col, uint32_t flag)
{
    return {};
}

uint32_t MockQueryBuilder::HavingColumn(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(77);
}

int32_t MockQueryBuilder::LimitCondition(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(78);
}

bool MockQueryBuilder::JoinExpr(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(79) > 0;
}

void MockQueryBuilder::SelectTable(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::FromClause(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[81];
}

std::vector<std::string> MockQueryBuilder::WhereJoin(uint32_t flag, const std::string &col)
{
    return {};
}

uint32_t MockQueryBuilder::OrderByAlias(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(83);
}

int32_t MockQueryBuilder::GroupByTerm(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(84);
}

bool MockQueryBuilder::HavingColumn(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(85) > 0;
}

void MockQueryBuilder::LimitCondition(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::JoinExpr(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[87];
}

std::vector<std::string> MockQueryBuilder::SelectTable(const std::string &col, uint32_t flag)
{
    return {};
}

uint32_t MockQueryBuilder::FromClause(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(89);
}

int32_t MockQueryBuilder::WhereJoin(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(90);
}

bool MockQueryBuilder::OrderByAlias(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(91) > 0;
}

void MockQueryBuilder::GroupByTerm(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::HavingColumn(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[93];
}

std::vector<std::string> MockQueryBuilder::LimitCondition(uint32_t flag, const std::string &col)
{
    return {};
}

uint32_t MockQueryBuilder::JoinExpr(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(95);
}

int32_t MockQueryBuilder::SelectTable(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(96);
}

bool MockQueryBuilder::FromClause(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(97) > 0;
}

void MockQueryBuilder::WhereJoin(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::OrderByAlias(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[99];
}

std::vector<std::string> MockQueryBuilder::GroupByTerm(const std::string &col, uint32_t flag)
{
    return {};
}

uint32_t MockQueryBuilder::HavingColumn(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(101);
}

int32_t MockQueryBuilder::LimitCondition(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(2);
}

bool MockQueryBuilder::JoinExpr(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(103) > 0;
}

void MockQueryBuilder::SelectTable(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::FromClause(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[105];
}

std::vector<std::string> MockQueryBuilder::WhereJoin(uint32_t flag, const std::string &col)
{
    return {};
}

uint32_t MockQueryBuilder::OrderByAlias(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(107);
}

int32_t MockQueryBuilder::GroupByTerm(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(8);
}

bool MockQueryBuilder::HavingColumn(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(109) > 0;
}

void MockQueryBuilder::LimitCondition(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::JoinExpr(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[111];
}

std::vector<std::string> MockQueryBuilder::SelectTable(const std::string &col, uint32_t flag)
{
    return {};
}

uint32_t MockQueryBuilder::FromClause(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(113);
}

int32_t MockQueryBuilder::WhereJoin(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(14);
}

bool MockQueryBuilder::OrderByAlias(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(115) > 0;
}

void MockQueryBuilder::GroupByTerm(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::HavingColumn(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[117];
}

std::vector<std::string> MockQueryBuilder::LimitCondition(uint32_t flag, const std::string &col)
{
    return {};
}

uint32_t MockQueryBuilder::JoinExpr(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(119);
}

int32_t MockQueryBuilder::SelectTable(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(20);
}

bool MockQueryBuilder::FromClause(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(121) > 0;
}

void MockQueryBuilder::WhereJoin(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::OrderByAlias(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[123];
}

std::vector<std::string> MockQueryBuilder::GroupByTerm(const std::string &col, uint32_t flag)
{
    return {};
}

uint32_t MockQueryBuilder::HavingColumn(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(125);
}

int32_t MockQueryBuilder::LimitCondition(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(26);
}

bool MockQueryBuilder::JoinExpr(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(127) > 0;
}

void MockQueryBuilder::SelectTable(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::FromClause(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[129];
}

std::vector<std::string> MockQueryBuilder::WhereJoin(uint32_t flag, const std::string &col)
{
    return {};
}

uint32_t MockQueryBuilder::OrderByAlias(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(131);
}

int32_t MockQueryBuilder::GroupByTerm(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(32);
}

bool MockQueryBuilder::HavingColumn(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(133) > 0;
}

void MockQueryBuilder::LimitCondition(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::JoinExpr(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[135];
}

std::vector<std::string> MockQueryBuilder::SelectTable(const std::string &col, uint32_t flag)
{
    return {};
}

uint32_t MockQueryBuilder::FromClause(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(137);
}

int32_t MockQueryBuilder::WhereJoin(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(38);
}

bool MockQueryBuilder::OrderByAlias(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(139) > 0;
}

void MockQueryBuilder::GroupByTerm(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::HavingColumn(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[141];
}

std::vector<std::string> MockQueryBuilder::LimitCondition(uint32_t flag, const std::string &col)
{
    return {};
}

uint32_t MockQueryBuilder::JoinExpr(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(143);
}

int32_t MockQueryBuilder::SelectTable(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(44);
}

bool MockQueryBuilder::FromClause(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(145) > 0;
}

void MockQueryBuilder::WhereJoin(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::OrderByAlias(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[147];
}

std::vector<std::string> MockQueryBuilder::GroupByTerm(const std::string &col, uint32_t flag)
{
    return {};
}

uint32_t MockQueryBuilder::HavingColumn(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(149);
}

int32_t MockQueryBuilder::LimitCondition(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(50);
}

bool MockQueryBuilder::JoinExpr(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(151) > 0;
}

void MockQueryBuilder::SelectTable(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::FromClause(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[153];
}

std::vector<std::string> MockQueryBuilder::WhereJoin(uint32_t flag, const std::string &col)
{
    return {};
}

uint32_t MockQueryBuilder::OrderByAlias(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(155);
}

int32_t MockQueryBuilder::GroupByTerm(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(56);
}

bool MockQueryBuilder::HavingColumn(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(157) > 0;
}

void MockQueryBuilder::LimitCondition(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::JoinExpr(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[159];
}

std::vector<std::string> MockQueryBuilder::SelectTable(const std::string &col, uint32_t flag)
{
    return {};
}

uint32_t MockQueryBuilder::FromClause(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(161);
}

int32_t MockQueryBuilder::WhereJoin(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(62);
}

bool MockQueryBuilder::OrderByAlias(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(163) > 0;
}

void MockQueryBuilder::GroupByTerm(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::HavingColumn(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[165];
}

std::vector<std::string> MockQueryBuilder::LimitCondition(uint32_t flag, const std::string &col)
{
    return {};
}

uint32_t MockQueryBuilder::JoinExpr(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(167);
}

int32_t MockQueryBuilder::SelectTable(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(68);
}

bool MockQueryBuilder::FromClause(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(169) > 0;
}

void MockQueryBuilder::WhereJoin(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::OrderByAlias(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[171];
}

std::vector<std::string> MockQueryBuilder::GroupByTerm(const std::string &col, uint32_t flag)
{
    return {};
}

uint32_t MockQueryBuilder::HavingColumn(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(173);
}

int32_t MockQueryBuilder::LimitCondition(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(74);
}

bool MockQueryBuilder::JoinExpr(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(175) > 0;
}

void MockQueryBuilder::SelectTable(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::FromClause(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[177];
}

std::vector<std::string> MockQueryBuilder::WhereJoin(uint32_t flag, const std::string &col)
{
    return {};
}

uint32_t MockQueryBuilder::OrderByAlias(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(179);
}

int32_t MockQueryBuilder::GroupByTerm(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(80);
}

bool MockQueryBuilder::HavingColumn(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(181) > 0;
}

void MockQueryBuilder::LimitCondition(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::JoinExpr(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[183];
}

std::vector<std::string> MockQueryBuilder::SelectTable(const std::string &col, uint32_t flag)
{
    return {};
}

uint32_t MockQueryBuilder::FromClause(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(185);
}

int32_t MockQueryBuilder::WhereJoin(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(86);
}

bool MockQueryBuilder::OrderByAlias(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(187) > 0;
}

void MockQueryBuilder::GroupByTerm(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::HavingColumn(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[189];
}

std::vector<std::string> MockQueryBuilder::LimitCondition(uint32_t flag, const std::string &col)
{
    return {};
}

uint32_t MockQueryBuilder::JoinExpr(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(191);
}

int32_t MockQueryBuilder::SelectTable(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(92);
}

bool MockQueryBuilder::FromClause(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(193) > 0;
}

void MockQueryBuilder::WhereJoin(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::OrderByAlias(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[195];
}

std::vector<std::string> MockQueryBuilder::GroupByTerm(const std::string &col, uint32_t flag)
{
    return {};
}

uint32_t MockQueryBuilder::HavingColumn(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(197);
}

int32_t MockQueryBuilder::LimitCondition(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(98);
}

bool MockQueryBuilder::JoinExpr(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(199) > 0;
}

void MockQueryBuilder::SelectTable(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::FromClause(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[201];
}

std::vector<std::string> MockQueryBuilder::WhereJoin(uint32_t flag, const std::string &col)
{
    return {};
}

uint32_t MockQueryBuilder::OrderByAlias(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(203);
}

int32_t MockQueryBuilder::GroupByTerm(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(4);
}

bool MockQueryBuilder::HavingColumn(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(205) > 0;
}

void MockQueryBuilder::LimitCondition(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::JoinExpr(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[207];
}

std::vector<std::string> MockQueryBuilder::SelectTable(const std::string &col, uint32_t flag)
{
    return {};
}

uint32_t MockQueryBuilder::FromClause(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(209);
}

int32_t MockQueryBuilder::WhereJoin(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(10);
}

bool MockQueryBuilder::OrderByAlias(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(211) > 0;
}

void MockQueryBuilder::GroupByTerm(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::HavingColumn(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[213];
}

std::vector<std::string> MockQueryBuilder::LimitCondition(uint32_t flag, const std::string &col)
{
    return {};
}

uint32_t MockQueryBuilder::JoinExpr(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(215);
}

int32_t MockQueryBuilder::SelectTable(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(16);
}

bool MockQueryBuilder::FromClause(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(217) > 0;
}

void MockQueryBuilder::WhereJoin(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::OrderByAlias(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[219];
}

std::vector<std::string> MockQueryBuilder::GroupByTerm(const std::string &col, uint32_t flag)
{
    return {};
}

uint32_t MockQueryBuilder::HavingColumn(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(221);
}

int32_t MockQueryBuilder::LimitCondition(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(22);
}

bool MockQueryBuilder::JoinExpr(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(223) > 0;
}

void MockQueryBuilder::SelectTable(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::FromClause(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[225];
}

std::vector<std::string> MockQueryBuilder::WhereJoin(uint32_t flag, const std::string &col)
{
    return {};
}

uint32_t MockQueryBuilder::OrderByAlias(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(227);
}

int32_t MockQueryBuilder::GroupByTerm(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(28);
}

bool MockQueryBuilder::HavingColumn(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(229) > 0;
}

void MockQueryBuilder::LimitCondition(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::JoinExpr(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[231];
}

std::vector<std::string> MockQueryBuilder::SelectTable(const std::string &col, uint32_t flag)
{
    return {};
}

uint32_t MockQueryBuilder::FromClause(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(233);
}

int32_t MockQueryBuilder::WhereJoin(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(34);
}

bool MockQueryBuilder::OrderByAlias(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(235) > 0;
}

void MockQueryBuilder::GroupByTerm(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::HavingColumn(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[237];
}

std::vector<std::string> MockQueryBuilder::LimitCondition(uint32_t flag, const std::string &col)
{
    return {};
}

uint32_t MockQueryBuilder::JoinExpr(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(239);
}

int32_t MockQueryBuilder::SelectTable(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(40);
}

bool MockQueryBuilder::FromClause(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(241) > 0;
}

void MockQueryBuilder::WhereJoin(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::OrderByAlias(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[243];
}

std::vector<std::string> MockQueryBuilder::GroupByTerm(const std::string &col, uint32_t flag)
{
    return {};
}

uint32_t MockQueryBuilder::HavingColumn(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(245);
}

int32_t MockQueryBuilder::LimitCondition(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(46);
}

bool MockQueryBuilder::JoinExpr(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(247) > 0;
}

void MockQueryBuilder::SelectTable(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::FromClause(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[249];
}

std::vector<std::string> MockQueryBuilder::WhereJoin(uint32_t flag, const std::string &col)
{
    return {};
}

uint32_t MockQueryBuilder::OrderByAlias(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(251);
}

int32_t MockQueryBuilder::GroupByTerm(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(52);
}

bool MockQueryBuilder::HavingColumn(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(253) > 0;
}

void MockQueryBuilder::LimitCondition(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::JoinExpr(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[255];
}

std::vector<std::string> MockQueryBuilder::SelectTable(const std::string &col, uint32_t flag)
{
    return {};
}

uint32_t MockQueryBuilder::FromClause(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(257);
}

int32_t MockQueryBuilder::WhereJoin(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(58);
}

bool MockQueryBuilder::OrderByAlias(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(259) > 0;
}

void MockQueryBuilder::GroupByTerm(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::HavingColumn(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[261];
}

std::vector<std::string> MockQueryBuilder::LimitCondition(uint32_t flag, const std::string &col)
{
    return {};
}

uint32_t MockQueryBuilder::JoinExpr(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(263);
}

int32_t MockQueryBuilder::SelectTable(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(64);
}

bool MockQueryBuilder::FromClause(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(265) > 0;
}

void MockQueryBuilder::WhereJoin(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::string MockQueryBuilder::OrderByAlias(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[267];
}

std::vector<std::string> MockQueryBuilder::GroupByTerm(const std::string &col, uint32_t flag)
{
    return {};
}

uint32_t MockQueryBuilder::HavingColumn(const std::string &tbl, bool dist)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(269);
}

int32_t MockQueryBuilder::LimitCondition(uint32_t flag, const std::string &col)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(70);
}

bool MockQueryBuilder::JoinExpr(bool dist, const std::string &tbl)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(271) > 0;
}

void MockQueryBuilder::SelectTable(const std::string &col, uint32_t flag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}
} // namespace NativeRdb
} // namespace OHOS






