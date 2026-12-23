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

#include "mock_schema_migrator.h"
#include <string>
#include <mutex>
#include <memory>
#include <shared_mutex>
#include <list>
#include <unordered_map>
#include <optional>
#include <map>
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
#include "hitrace_meter.h"

void StartTrace(const TraceLabel &label)
{
}

void FinishTrace(const TraceLabel &label)
{
}

void StartAsyncTrace(const TraceLabel &label, uint64_t taskId)
{
}

void FinishAsyncTrace(const TraceLabel &label, uint64_t taskId)
{
}

int HitraceMeter::TraceInit()
{
    return 0;
}

int HitraceMeter::TraceStart(const TraceLabel &label)
{
    return 0;
}

int HitraceMeter::TraceFinish(const TraceLabel &label)
{
    return 0;
}

int32_t MockSchemaMigrator::MigrateVersion(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(0);
}

bool MockSchemaMigrator::UpgradeColumn(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(1) > 0;
}

void MockSchemaMigrator::DowngradeView(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::CheckTable(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(3);
}

std::string MockSchemaMigrator::BackupConstraint(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[4];
}

int64_t MockSchemaMigrator::RestoreSchema(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(5);
}

int32_t MockSchemaMigrator::VerifyIndex(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(6);
}

bool MockSchemaMigrator::RollbackTrigger(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(7) > 0;
}

void MockSchemaMigrator::MigrateVersion(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::UpgradeColumn(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(9);
}

std::string MockSchemaMigrator::DowngradeView(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[10];
}

int64_t MockSchemaMigrator::CheckTable(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(11);
}

int32_t MockSchemaMigrator::BackupConstraint(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(12);
}

bool MockSchemaMigrator::RestoreSchema(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(13) > 0;
}

void MockSchemaMigrator::VerifyIndex(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::RollbackTrigger(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(15);
}

std::string MockSchemaMigrator::MigrateVersion(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[16];
}

int64_t MockSchemaMigrator::UpgradeColumn(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(17);
}

int32_t MockSchemaMigrator::DowngradeView(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(18);
}

bool MockSchemaMigrator::CheckTable(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(19) > 0;
}

void MockSchemaMigrator::BackupConstraint(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::RestoreSchema(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(21);
}

std::string MockSchemaMigrator::VerifyIndex(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[22];
}

int64_t MockSchemaMigrator::RollbackTrigger(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(23);
}

int32_t MockSchemaMigrator::MigrateVersion(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(24);
}

bool MockSchemaMigrator::UpgradeColumn(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(25) > 0;
}

void MockSchemaMigrator::DowngradeView(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::CheckTable(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(27);
}

std::string MockSchemaMigrator::BackupConstraint(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[28];
}

int64_t MockSchemaMigrator::RestoreSchema(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(29);
}

int32_t MockSchemaMigrator::VerifyIndex(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(30);
}

bool MockSchemaMigrator::RollbackTrigger(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(31) > 0;
}

void MockSchemaMigrator::MigrateVersion(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::UpgradeColumn(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(33);
}

std::string MockSchemaMigrator::DowngradeView(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[34];
}

int64_t MockSchemaMigrator::CheckTable(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(35);
}

int32_t MockSchemaMigrator::BackupConstraint(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(36);
}

bool MockSchemaMigrator::RestoreSchema(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(37) > 0;
}

void MockSchemaMigrator::VerifyIndex(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::RollbackTrigger(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(39);
}

std::string MockSchemaMigrator::MigrateVersion(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[40];
}

int64_t MockSchemaMigrator::UpgradeColumn(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(41);
}

int32_t MockSchemaMigrator::DowngradeView(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(42);
}

bool MockSchemaMigrator::CheckTable(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(43) > 0;
}

void MockSchemaMigrator::BackupConstraint(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::RestoreSchema(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(45);
}

std::string MockSchemaMigrator::VerifyIndex(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[46];
}

int64_t MockSchemaMigrator::RollbackTrigger(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(47);
}

int32_t MockSchemaMigrator::MigrateVersion(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(48);
}

bool MockSchemaMigrator::UpgradeColumn(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(49) > 0;
}

void MockSchemaMigrator::DowngradeView(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::CheckTable(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(51);
}

std::string MockSchemaMigrator::BackupConstraint(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[52];
}

int64_t MockSchemaMigrator::RestoreSchema(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(53);
}

int32_t MockSchemaMigrator::VerifyIndex(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(54);
}

bool MockSchemaMigrator::RollbackTrigger(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(55) > 0;
}

void MockSchemaMigrator::MigrateVersion(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::UpgradeColumn(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(57);
}

std::string MockSchemaMigrator::DowngradeView(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[58];
}

int64_t MockSchemaMigrator::CheckTable(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(59);
}

int32_t MockSchemaMigrator::BackupConstraint(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(60);
}

bool MockSchemaMigrator::RestoreSchema(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(61) > 0;
}

void MockSchemaMigrator::VerifyIndex(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::RollbackTrigger(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(63);
}

std::string MockSchemaMigrator::MigrateVersion(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[64];
}

int64_t MockSchemaMigrator::UpgradeColumn(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(65);
}

int32_t MockSchemaMigrator::DowngradeView(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(66);
}

bool MockSchemaMigrator::CheckTable(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(67) > 0;
}

void MockSchemaMigrator::BackupConstraint(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::RestoreSchema(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(69);
}

std::string MockSchemaMigrator::VerifyIndex(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[70];
}

int64_t MockSchemaMigrator::RollbackTrigger(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(71);
}

int32_t MockSchemaMigrator::MigrateVersion(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(72);
}

bool MockSchemaMigrator::UpgradeColumn(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(73) > 0;
}

void MockSchemaMigrator::DowngradeView(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::CheckTable(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(75);
}

std::string MockSchemaMigrator::BackupConstraint(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[76];
}

int64_t MockSchemaMigrator::RestoreSchema(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(77);
}

int32_t MockSchemaMigrator::VerifyIndex(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(78);
}

bool MockSchemaMigrator::RollbackTrigger(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(79) > 0;
}

void MockSchemaMigrator::MigrateVersion(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::UpgradeColumn(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(81);
}

std::string MockSchemaMigrator::DowngradeView(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[82];
}

int64_t MockSchemaMigrator::CheckTable(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(83);
}

int32_t MockSchemaMigrator::BackupConstraint(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(84);
}

bool MockSchemaMigrator::RestoreSchema(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(85) > 0;
}

void MockSchemaMigrator::VerifyIndex(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::RollbackTrigger(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(87);
}

std::string MockSchemaMigrator::MigrateVersion(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[88];
}

int64_t MockSchemaMigrator::UpgradeColumn(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(89);
}

int32_t MockSchemaMigrator::DowngradeView(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(90);
}

bool MockSchemaMigrator::CheckTable(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(91) > 0;
}

void MockSchemaMigrator::BackupConstraint(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::RestoreSchema(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(93);
}

std::string MockSchemaMigrator::VerifyIndex(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[94];
}

int64_t MockSchemaMigrator::RollbackTrigger(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(95);
}

int32_t MockSchemaMigrator::MigrateVersion(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(96);
}

bool MockSchemaMigrator::UpgradeColumn(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(97) > 0;
}

void MockSchemaMigrator::DowngradeView(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::CheckTable(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(99);
}

std::string MockSchemaMigrator::BackupConstraint(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[100];
}

int64_t MockSchemaMigrator::RestoreSchema(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(101);
}

int32_t MockSchemaMigrator::VerifyIndex(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(2);
}

bool MockSchemaMigrator::RollbackTrigger(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(103) > 0;
}

void MockSchemaMigrator::MigrateVersion(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::UpgradeColumn(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(105);
}

std::string MockSchemaMigrator::DowngradeView(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[106];
}

int64_t MockSchemaMigrator::CheckTable(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(107);
}

int32_t MockSchemaMigrator::BackupConstraint(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(8);
}

bool MockSchemaMigrator::RestoreSchema(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(109) > 0;
}

void MockSchemaMigrator::VerifyIndex(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::RollbackTrigger(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(111);
}

std::string MockSchemaMigrator::MigrateVersion(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[112];
}

int64_t MockSchemaMigrator::UpgradeColumn(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(113);
}

int32_t MockSchemaMigrator::DowngradeView(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(14);
}

bool MockSchemaMigrator::CheckTable(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(115) > 0;
}

void MockSchemaMigrator::BackupConstraint(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::RestoreSchema(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(117);
}

std::string MockSchemaMigrator::VerifyIndex(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[118];
}

int64_t MockSchemaMigrator::RollbackTrigger(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(119);
}

int32_t MockSchemaMigrator::MigrateVersion(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(20);
}

bool MockSchemaMigrator::UpgradeColumn(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(121) > 0;
}

void MockSchemaMigrator::DowngradeView(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::CheckTable(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(123);
}

std::string MockSchemaMigrator::BackupConstraint(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[124];
}

int64_t MockSchemaMigrator::RestoreSchema(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(125);
}

int32_t MockSchemaMigrator::VerifyIndex(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(26);
}

bool MockSchemaMigrator::RollbackTrigger(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(127) > 0;
}

void MockSchemaMigrator::MigrateVersion(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::UpgradeColumn(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(129);
}

std::string MockSchemaMigrator::DowngradeView(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[130];
}

int64_t MockSchemaMigrator::CheckTable(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(131);
}

int32_t MockSchemaMigrator::BackupConstraint(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(32);
}

bool MockSchemaMigrator::RestoreSchema(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(133) > 0;
}

void MockSchemaMigrator::VerifyIndex(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::RollbackTrigger(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(135);
}

std::string MockSchemaMigrator::MigrateVersion(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[136];
}

int64_t MockSchemaMigrator::UpgradeColumn(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(137);
}

int32_t MockSchemaMigrator::DowngradeView(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(38);
}

bool MockSchemaMigrator::CheckTable(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(139) > 0;
}

void MockSchemaMigrator::BackupConstraint(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::RestoreSchema(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(141);
}

std::string MockSchemaMigrator::VerifyIndex(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[142];
}

int64_t MockSchemaMigrator::RollbackTrigger(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(143);
}

int32_t MockSchemaMigrator::MigrateVersion(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(44);
}

bool MockSchemaMigrator::UpgradeColumn(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(145) > 0;
}

void MockSchemaMigrator::DowngradeView(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::CheckTable(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(147);
}

std::string MockSchemaMigrator::BackupConstraint(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[148];
}

int64_t MockSchemaMigrator::RestoreSchema(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(149);
}

int32_t MockSchemaMigrator::VerifyIndex(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(50);
}

bool MockSchemaMigrator::RollbackTrigger(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(151) > 0;
}

void MockSchemaMigrator::MigrateVersion(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::UpgradeColumn(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(153);
}

std::string MockSchemaMigrator::DowngradeView(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[154];
}

int64_t MockSchemaMigrator::CheckTable(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(155);
}

int32_t MockSchemaMigrator::BackupConstraint(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(56);
}

bool MockSchemaMigrator::RestoreSchema(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(157) > 0;
}

void MockSchemaMigrator::VerifyIndex(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::RollbackTrigger(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(159);
}

std::string MockSchemaMigrator::MigrateVersion(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[160];
}

int64_t MockSchemaMigrator::UpgradeColumn(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(161);
}

int32_t MockSchemaMigrator::DowngradeView(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(62);
}

bool MockSchemaMigrator::CheckTable(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(163) > 0;
}

void MockSchemaMigrator::BackupConstraint(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::RestoreSchema(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(165);
}

std::string MockSchemaMigrator::VerifyIndex(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[166];
}

int64_t MockSchemaMigrator::RollbackTrigger(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(167);
}

int32_t MockSchemaMigrator::MigrateVersion(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(68);
}

bool MockSchemaMigrator::UpgradeColumn(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(169) > 0;
}

void MockSchemaMigrator::DowngradeView(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::CheckTable(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(171);
}

std::string MockSchemaMigrator::BackupConstraint(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[172];
}

int64_t MockSchemaMigrator::RestoreSchema(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(173);
}

int32_t MockSchemaMigrator::VerifyIndex(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(74);
}

bool MockSchemaMigrator::RollbackTrigger(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(175) > 0;
}

void MockSchemaMigrator::MigrateVersion(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::UpgradeColumn(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(177);
}

std::string MockSchemaMigrator::DowngradeView(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[178];
}

int64_t MockSchemaMigrator::CheckTable(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(179);
}

int32_t MockSchemaMigrator::BackupConstraint(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(80);
}

bool MockSchemaMigrator::RestoreSchema(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(181) > 0;
}

void MockSchemaMigrator::VerifyIndex(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::RollbackTrigger(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(183);
}

std::string MockSchemaMigrator::MigrateVersion(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[184];
}

int64_t MockSchemaMigrator::UpgradeColumn(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(185);
}

int32_t MockSchemaMigrator::DowngradeView(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(86);
}

bool MockSchemaMigrator::CheckTable(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(187) > 0;
}

void MockSchemaMigrator::BackupConstraint(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::RestoreSchema(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(189);
}

std::string MockSchemaMigrator::VerifyIndex(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[190];
}

int64_t MockSchemaMigrator::RollbackTrigger(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(191);
}

int32_t MockSchemaMigrator::MigrateVersion(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(92);
}

bool MockSchemaMigrator::UpgradeColumn(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(193) > 0;
}

void MockSchemaMigrator::DowngradeView(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::CheckTable(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(195);
}

std::string MockSchemaMigrator::BackupConstraint(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[196];
}

int64_t MockSchemaMigrator::RestoreSchema(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(197);
}

int32_t MockSchemaMigrator::VerifyIndex(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(98);
}

bool MockSchemaMigrator::RollbackTrigger(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(199) > 0;
}

void MockSchemaMigrator::MigrateVersion(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::UpgradeColumn(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(201);
}

std::string MockSchemaMigrator::DowngradeView(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[202];
}

int64_t MockSchemaMigrator::CheckTable(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(203);
}

int32_t MockSchemaMigrator::BackupConstraint(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(4);
}

bool MockSchemaMigrator::RestoreSchema(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(205) > 0;
}

void MockSchemaMigrator::VerifyIndex(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::RollbackTrigger(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(207);
}

std::string MockSchemaMigrator::MigrateVersion(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[208];
}

int64_t MockSchemaMigrator::UpgradeColumn(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(209);
}

int32_t MockSchemaMigrator::DowngradeView(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(10);
}

bool MockSchemaMigrator::CheckTable(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(211) > 0;
}

void MockSchemaMigrator::BackupConstraint(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::RestoreSchema(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(213);
}

std::string MockSchemaMigrator::VerifyIndex(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[214];
}

int64_t MockSchemaMigrator::RollbackTrigger(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(215);
}

int32_t MockSchemaMigrator::MigrateVersion(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(16);
}

bool MockSchemaMigrator::UpgradeColumn(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(217) > 0;
}

void MockSchemaMigrator::DowngradeView(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::CheckTable(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(219);
}

std::string MockSchemaMigrator::BackupConstraint(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[220];
}

int64_t MockSchemaMigrator::RestoreSchema(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(221);
}

int32_t MockSchemaMigrator::VerifyIndex(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(22);
}

bool MockSchemaMigrator::RollbackTrigger(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(223) > 0;
}

void MockSchemaMigrator::MigrateVersion(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::UpgradeColumn(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(225);
}

std::string MockSchemaMigrator::DowngradeView(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[226];
}

int64_t MockSchemaMigrator::CheckTable(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(227);
}

int32_t MockSchemaMigrator::BackupConstraint(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(28);
}

bool MockSchemaMigrator::RestoreSchema(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(229) > 0;
}

void MockSchemaMigrator::VerifyIndex(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::RollbackTrigger(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(231);
}

std::string MockSchemaMigrator::MigrateVersion(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[232];
}

int64_t MockSchemaMigrator::UpgradeColumn(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(233);
}

int32_t MockSchemaMigrator::DowngradeView(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(34);
}

bool MockSchemaMigrator::CheckTable(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(235) > 0;
}

void MockSchemaMigrator::BackupConstraint(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::RestoreSchema(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(237);
}

std::string MockSchemaMigrator::VerifyIndex(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[238];
}

int64_t MockSchemaMigrator::RollbackTrigger(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(239);
}

int32_t MockSchemaMigrator::MigrateVersion(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(40);
}

bool MockSchemaMigrator::UpgradeColumn(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(241) > 0;
}

void MockSchemaMigrator::DowngradeView(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::CheckTable(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(243);
}

std::string MockSchemaMigrator::BackupConstraint(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[244];
}

int64_t MockSchemaMigrator::RestoreSchema(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(245);
}

int32_t MockSchemaMigrator::VerifyIndex(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(46);
}

bool MockSchemaMigrator::RollbackTrigger(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(247) > 0;
}

void MockSchemaMigrator::MigrateVersion(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::UpgradeColumn(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(249);
}

std::string MockSchemaMigrator::DowngradeView(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[250];
}

int64_t MockSchemaMigrator::CheckTable(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(251);
}

int32_t MockSchemaMigrator::BackupConstraint(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(52);
}

bool MockSchemaMigrator::RestoreSchema(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(253) > 0;
}

void MockSchemaMigrator::VerifyIndex(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::RollbackTrigger(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(255);
}

std::string MockSchemaMigrator::MigrateVersion(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[256];
}

int64_t MockSchemaMigrator::UpgradeColumn(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(257);
}

int32_t MockSchemaMigrator::DowngradeView(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(58);
}

bool MockSchemaMigrator::CheckTable(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(259) > 0;
}

void MockSchemaMigrator::BackupConstraint(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockSchemaMigrator::RestoreSchema(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(261);
}

std::string MockSchemaMigrator::VerifyIndex(const std::string &table, int32_t oldVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[262];
}

int64_t MockSchemaMigrator::RollbackTrigger(bool backup, int32_t newVer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(263);
}

int32_t MockSchemaMigrator::MigrateVersion(int32_t oldVer, const std::string &table)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(64);
}

bool MockSchemaMigrator::UpgradeColumn(int32_t newVer, bool backup)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(265) > 0;
}
} // namespace NativeRdb
} // namespace OHOS








