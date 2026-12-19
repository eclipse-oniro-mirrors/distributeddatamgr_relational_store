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

#include <fcntl.h>
#include <gtest/gtest.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cstdint>
#include <string>

#include "rdb_audit_logger.h"
#include "rdb_audit_logger_manager.h"
#include "rdb_platform.h"

using namespace testing::ext;
using namespace OHOS::NativeRdb;

namespace {
// Real probe roots. The RdbAuditLoggerImpl constructor probes these once per process
// (before any Init). The other audit test binaries pre-Init the singleton in their
// SetUp, so the probe never executes there; this binary exists to exercise the
// constructor probe against the real directory layout.
constexpr const char *PROBE_TEST_SA_ROOT = "/data/log/hiaudit/rdb";
constexpr const char *PROBE_TEST_HIAUDIT_DIR = "/data/log/hiaudit";
constexpr const char *PROBE_TEST_APP_ROOT = "/data/storage/el2/log";

std::string ProbeSaDir()
{
    return std::string(PROBE_TEST_SA_ROOT) + "/" + std::to_string(GetAppUid()) + "/";
}

bool FileExists(const std::string &path)
{
    struct stat st;
    return stat(path.c_str(), &st) == 0;
}

bool MakeDirRecursive(const std::string &path, mode_t mode)
{
    if (path.empty()) {
        return false;
    }
    struct stat st;
    if (stat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode)) {
        return true;
    }
    size_t pos = 1;
    while ((pos = path.find('/', pos)) != std::string::npos) {
        std::string sub = path.substr(0, pos);
        if (stat(sub.c_str(), &st) != 0) {
            mkdir(sub.c_str(), mode);
        }
        pos++;
    }
    if (stat(path.c_str(), &st) != 0) {
        return mkdir(path.c_str(), mode) == 0 || errno == EEXIST;
    }
    return true;
}

// Remove an empty directory layer; a non-empty (pre-existing) layer stays put.
void RemoveDirIfEmpty(const std::string &path)
{
    rmdir(path.c_str());
}
} // namespace

// Fixture without any Init: the constructor probe must run for real. Case 001
// (disabled probe) must execute before 002 (pre-created SA directory): within one
// process the first successful Init wins, and 001 leaves the manager uninitialized
// so 002 probes again.
class RdbAuditProbeTest : public testing::Test {
};

/**
 * @tc.name: Rdb_ProbeAuditDir_NoRootsDisabled_001
 * @tc.desc: With neither a pre-created SA audit directory nor an app sandbox log root,
 *           the constructor probe disables audit and the manager stays uninitialized.
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditProbeTest, Rdb_ProbeAuditDir_NoRootsDisabled_001, TestSize.Level1)
{
    // 1. Arrange: no real audit root exists (skip when the device happens to have
    //    either, or when another case already initialized the singleton)
    if (RdbAuditLoggerManager::GetInstance().IsInitialized()) {
        GTEST_SKIP() << "manager already initialized; disabled-probe path not reachable";
    }
    if (FileExists(ProbeSaDir()) || FileExists(PROBE_TEST_APP_ROOT)) {
        GTEST_SKIP() << "device has real audit roots; disabled-probe path not testable";
    }

    // 2. Act: first audit-enabled construction runs the probe
    std::unique_ptr<RdbAuditLogger> logger = RdbAuditLogger::Create(true);

    // 3. Assert: the probe found no directory and audit stays disabled
    EXPECT_NE(logger, nullptr);
    EXPECT_FALSE(RdbAuditLoggerManager::GetInstance().IsInitialized());
}

/**
 * @tc.name: Rdb_ProbeAuditDir_SaDirPreCreated_002
 * @tc.desc: A pre-created SA audit directory is adopted by the constructor probe and
 *           initializes the manager with events.log inside it.
 * @tc.type: FUNC
 */
HWTEST_F(RdbAuditProbeTest, Rdb_ProbeAuditDir_SaDirPreCreated_002, TestSize.Level1)
{
    // 1. Arrange: pre-create the SA audit directory as the data management service
    //    would; remember which layers this case created so only they get removed
    std::string saDir = ProbeSaDir();
    bool saDirExisted = FileExists(saDir);
    bool saRootExisted = FileExists(PROBE_TEST_SA_ROOT);
    bool hiauditExisted = FileExists(PROBE_TEST_HIAUDIT_DIR);
    if (!saDirExisted && !MakeDirRecursive(saDir, AUDIT_DIR_MODE)) {
        GTEST_SKIP() << "cannot create " << saDir << " on this device";
    }

    // 2. Act: the probe (case 001 left the manager uninitialized) adopts the directory
    std::unique_ptr<RdbAuditLogger> logger = RdbAuditLogger::Create(true);

    // 3. Assert: the manager initialized with the SA directory and events.log lives
    //    there; cleanup removes only the layers this case created
    EXPECT_NE(logger, nullptr);
    EXPECT_TRUE(RdbAuditLoggerManager::GetInstance().IsInitialized());
    EXPECT_TRUE(FileExists(saDir + "events.log")) << "saDir=" << saDir;
    unlink((saDir + "events.log").c_str());
    unlink((saDir + "events.lock").c_str());
    if (!saDirExisted) {
        RemoveDirIfEmpty(saDir);
    }
    if (!saRootExisted) {
        RemoveDirIfEmpty(PROBE_TEST_SA_ROOT);
    }
    if (!hiauditExisted) {
        RemoveDirIfEmpty(PROBE_TEST_HIAUDIT_DIR);
    }
}
