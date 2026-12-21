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
#include <gtest/gtest.h>
#include <gtest/hwext/gtest-multithread.h>
#include <fcntl.h>
#include <spawn.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/time.h>
#include <unistd.h>
#include <sys/wait.h>

#include <cerrno>
#include <csignal>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <fstream>
#include <memory>
#include <string>
#include <iterator>
#include <vector>

#include "common.h"
#include "rdb_errno.h"
#include "rdb_helper.h"
#include "rdb_open_callback.h"
#include "rdb_security_manager.h"
#include "rdb_store.h"
#include "rdb_store_config.h"
#include "rdb_store_impl.h"

using namespace testing::ext;
using namespace testing::mt;
using namespace OHOS::NativeRdb;

// Constants for testing
static constexpr int32_t TEST_AGE = 18;
static constexpr double TEST_SALARY = 100.5;
static const std::vector<uint8_t> TEST_BLOB_DATA = { 1, 2, 3 };
static constexpr int CHILD_SYNC_FD = 3;
static constexpr char CHILD_PROCESS_ENV[] = "RDB_MULTIPROCESS_CHILD";

static constexpr unsigned int CHILD_TIMEOUT_SECONDS = 60;
// The parent owns sharding: inherited shard settings must not reach the child.
static constexpr const char *CHILD_EXCLUDED_ENV[] = {
    "RDB_MULTIPROCESS_CHILD=", "GTEST_TOTAL_SHARDS=", "GTEST_SHARD_INDEX=", "GTEST_SHARD_STATUS_FILE="
};

static bool IsChildProcess()
{
    const char *value = std::getenv(CHILD_PROCESS_ENV);
    return value != nullptr && std::string(value) == "1";
}

static bool SynchronizeProcesses(int fd, bool child)
{
    timeval timeout{5, 0};
    if (setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) != 0 ||
        setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout)) != 0) {
        return false;
    }
    char ready = 'R';
    auto sendReady = [&fd, &ready]() {
        ssize_t result;
        do {
            result = send(fd, &ready, sizeof(ready), MSG_NOSIGNAL);
        } while (result < 0 && errno == EINTR);
        return result == sizeof(ready);
    };
    auto waitReady = [&fd, &ready]() {
        ssize_t result;
        do {
            result = recv(fd, &ready, sizeof(ready), 0);
        } while (result < 0 && errno == EINTR);
        return result == sizeof(ready) && ready == 'R';
    };
    return child ? sendReady() && waitReady() : waitReady() && sendReady();
}

/**
 * @brief Database callback for table creation
 */
class DatabaseCallback : public RdbOpenCallback {
public:
    int OnCreate(RdbStore &rdbStore) override
    {
        return rdbStore.ExecuteSql(
            "CREATE TABLE IF NOT EXISTS test "
            "(id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT NOT NULL, age INTEGER, salary REAL, blobType BLOB)");
    }

    int OnUpgrade(RdbStore &rdbStore, int oldVersion, int newVersion) override
    {
        // Upgrade logic can be implemented here if needed
        return E_OK;
    }
};

static std::shared_ptr<RdbStore> OpenStoreWithBusyRetry(
    const RdbStoreConfig &config, RdbOpenCallback &callback, int &errCode)
{
    constexpr int maxAttempts = 5;
    std::shared_ptr<RdbStore> store;
    for (int attempt = 0; attempt < maxAttempts; ++attempt) {
        store = RdbHelper::GetRdbStore(config, 1, callback, errCode);
        if (store != nullptr || errCode != E_SQLITE_BUSY) {
            break;
        }
        // Start a new open after SQLite releases the locks from the failed attempt.
    }
    return store;
}

/**
 * @brief Helper class for multi-process testing
 */
struct TestDataConfig {
    std::string dataName;
    int age;
    double salary;
};

/**
 * @brief Database configuration
 */
struct DatabaseConfig {
    std::string dbName;
    std::string bundleName;
    std::string areaName;
};

/**
 * @brief Configuration data for database test
 */
struct TestConfig {
    std::string dbName;
    bool encryptStatus;
    std::string dataName;
    int age;
    double salary;
    std::string bundleName;
    std::string areaName;
    OHOS::NativeRdb::StorageMode storageMode;
    OHOS::NativeRdb::SecurityLevel securityLevel;
};

/**
 * @brief Helper class for database operations
 */
class DatabaseHelper {
public:
    static OHOS::NativeRdb::ValuesBucket CreateTestValues(const std::string& name, int age, double salary,
                                                          const std::vector<uint8_t>& blobData)
    {
        OHOS::NativeRdb::ValuesBucket values;
        values.Put("name", name);
        values.Put("age", age);
        values.Put("salary", salary);
        values.Put("blobType", blobData);
        return values;
    }

    static bool VerifyData(const std::shared_ptr<OHOS::NativeRdb::RdbStore>& store, const std::string& expectedName)
    {
        auto resultSet = store->QuerySql("SELECT * FROM test WHERE name = ?",
                                         std::vector<std::string>{expectedName});
        if (!resultSet) {
            return false;
        }

        if (resultSet->GoToFirstRow() != E_OK) {
            return false;
        }

        int columnIndex;
        std::string strVal;

        if (resultSet->GetColumnIndex("name", columnIndex) != E_OK) {
            return false;
        }
        if (resultSet->GetString(columnIndex, strVal) != E_OK) {
            return false;
        }

        return strVal == expectedName;
    }

    static void InsertTestData(const std::shared_ptr<OHOS::NativeRdb::RdbStore>& store,
                               const OHOS::NativeRdb::ValuesBucket& values, const std::string& tableName = "test")
    {
        int64_t id = 0;
        int ret = store->Insert(id, tableName, values);
        EXPECT_EQ(ret, E_OK);
        EXPECT_GT(id, 0);
    }
};

/**
 * @brief Process test configuration and execution
 */
class ProcessTest {
private:
    TestConfig config;

public:
    // Constructor with 3 parameters (G.FUN.01-CPP compliant)
    ProcessTest(const DatabaseConfig& dbConfig, const TestDataConfig& dataConfig, bool encryptStatus = true)
        : config{dbConfig.dbName, encryptStatus, dataConfig.dataName, dataConfig.age, dataConfig.salary,
                 dbConfig.bundleName, dbConfig.areaName, OHOS::NativeRdb::StorageMode::MODE_DISK,
                 OHOS::NativeRdb::SecurityLevel::S1} {}

    // Constructor with 1 parameter (G.FUN.01-CPP compliant)
    explicit ProcessTest(const TestConfig& testConfig) : config(testConfig) {}

    void RunProcess() const
    {
        auto store = CreateStore();
        EXPECT_NE(store, nullptr) << "Failed to create store";
        if (!store) {
            return;
        }
        // Insert and verify test data
        OHOS::NativeRdb::ValuesBucket values = DatabaseHelper::CreateTestValues(config.dataName, config.age,
                                                                                config.salary, TEST_BLOB_DATA);
        DatabaseHelper::InsertTestData(store, values);
        EXPECT_TRUE(DatabaseHelper::VerifyData(store, config.dataName));
    }

    void RunProcessWithMemoryConfig()
    {
        config.storageMode = OHOS::NativeRdb::StorageMode::MODE_MEMORY;
        RunProcess();
    }

private:
    std::shared_ptr<OHOS::NativeRdb::RdbStore> CreateStore() const
    {
        int errCode = E_OK;
        OHOS::NativeRdb::RdbStoreConfig storeConfig(RDB_TEST_PATH + config.dbName);
        storeConfig.SetEncryptStatus(config.encryptStatus);
        storeConfig.SetBundleName(config.bundleName);
        storeConfig.SetStorageMode(config.storageMode);
        storeConfig.SetSecurityLevel(config.securityLevel);

        if (!config.areaName.empty()) {
            storeConfig.SetArea(std::stoi(config.areaName));
        }

        DatabaseCallback helper;
        auto store = OpenStoreWithBusyRetry(storeConfig, helper, errCode);
        if (store == nullptr || (errCode != E_OK && errCode != E_SQLITE_BUSY)) {
            ADD_FAILURE() << "Open " << config.dbName << " failed, err=" << errCode;
            return nullptr;
        }

        return store;
    }
};

class RdbMultiProcessCreateDBTest : public testing::Test {
public:
    static void SetUpTestCase(){};
    static void TearDownTestCase(){};
    void SetUp() override
    {
        if (IsChildProcess()) {
            // Keep the alarm active through child teardown and process exit.
            ASSERT_NE(std::signal(SIGALRM, SIG_DFL), SIG_ERR);
            alarm(CHILD_TIMEOUT_SECONDS);
            return;
        }
        auto info = testing::UnitTest::GetInstance()->current_test_info();
        childLogPath_ = RDB_TEST_PATH + info->name() + ".child.log";
    }

    void TearDown() override
    {
        if (childPid_ > 0) {
            EXPECT_TRUE(WaitChildProcess(childPid_));
        }
        RdbHelper::ClearCache();
        if (!IsChildProcess()) {
            CleanupDatabases();
            std::remove(childLogPath_.c_str());
        }
    }

    // Start a fresh process so the child initializes its own Binder state.
    pid_t StartChildProcess(const std::vector<std::string> &databases = {})
    {
        if (IsChildProcess()) {
            bool ready = SynchronizeProcesses(CHILD_SYNC_FD, true);
            fdsan_close_with_tag(CHILD_SYNC_FD, 0);
            EXPECT_TRUE(ready) << "Child failed to synchronize with parent, errno=" << errno;
            return ready ? 0 : -1;
        }
        if (!databases.empty()) {
            databases_ = databases;
            CleanupDatabases();
        }
        int sockets[2];
        if (socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, sockets) != 0) {
            ADD_FAILURE() << "socketpair failed, errno=" << errno;
            return -1;
        }
        auto tag = reinterpret_cast<uint64_t>(this);
        fdsan_exchange_owner_tag(sockets[0], 0, tag);
        fdsan_exchange_owner_tag(sockets[1], 0, tag);
        childPid_ = SpawnChild(sockets);
        fdsan_close_with_tag(sockets[1], tag);
        bool ready = childPid_ > 0 && SynchronizeProcesses(sockets[0], false);
        fdsan_close_with_tag(sockets[0], tag);
        return ready ? childPid_ : -1;
    }

    testing::AssertionResult WaitChildProcess(pid_t childPid)
    {
        int status = 0;
        pid_t result;
        do {
            result = waitpid(childPid, &status, 0);
        } while (result < 0 && errno == EINTR);
        childPid_ = -1;
        if (result != childPid) {
            return testing::AssertionFailure() << "waitpid failed, errno=" << errno;
        }
        std::ifstream log(childLogPath_);
        std::string output{std::istreambuf_iterator<char>(log), std::istreambuf_iterator<char>()};
        RecordProperty("child_stdout", output);
        RecordProperty("child_exit_status", status);
        if (!WIFEXITED(status)) {
            return testing::AssertionFailure() << "Child terminated by signal "
                << (WIFSIGNALED(status) ? WTERMSIG(status) : 0) << '\n' << output;
        }
        if (WEXITSTATUS(status) != 0) {
            return testing::AssertionFailure() << "Child exit code=" << WEXITSTATUS(status) << '\n' << output;
        }
        return testing::AssertionSuccess();
    }

    static const std::string memoryDbName;
    static const std::string notEncryptedDbName;
    static const std::string areaDbName;
    static const std::string sharedEncryptedLibName;
    static const std::string encryptedLib1Name;
    static const std::string encryptedLib2Name;
    static const std::string bundleTestDbName;
    static const std::string sameBundleTestDbName;
    static const std::string sharedNotEncryptedLibName;

protected:
    testing::AssertionResult CheckEncryptionMismatch(const std::string &dbName, bool encrypted,
        const std::string &parentBundle, const std::string &childBundle)
    {
        DatabaseCallback helper;
        RdbStoreConfig config(RDB_TEST_PATH + dbName);
        config.SetEncryptStatus(IsChildProcess() ? !encrypted : encrypted);
        config.SetAllowRebuild(false);
        config.SetBundleName(IsChildProcess() ? childBundle : parentBundle);
        int errCode = E_OK;
        std::shared_ptr<RdbStore> store;
        if (!IsChildProcess()) {
            // Create the original file before spawning the child, so cleanup must happen here.
            databases_ = { dbName };
            CleanupDatabases();
            store = OpenStoreWithBusyRetry(config, helper, errCode);
            if (errCode != E_OK || store == nullptr) {
                return testing::AssertionFailure() << "Create original database failed, err=" << errCode;
            }
            auto values = DatabaseHelper::CreateTestValues("original", TEST_AGE, TEST_SALARY, TEST_BLOB_DATA);
            DatabaseHelper::InsertTestData(store, values);
        }

        config.SetCreateNecessary(false);
        pid_t childPid = StartChildProcess();
        if (childPid < 0) {
            return testing::AssertionFailure() << "Failed to start or synchronize child";
        }
        if (childPid == 0) {
            auto rejected = OpenStoreWithBusyRetry(config, helper, errCode);
            if (errCode != E_SQLITE_CORRUPT || rejected != nullptr) {
                return testing::AssertionFailure() << "Expected encryption mismatch, err=" << errCode;
            }
            return testing::AssertionSuccess();
        }

        auto result = WaitChildProcess(childPid);
        store.reset();
        RdbHelper::ClearCache();
        store = OpenStoreWithBusyRetry(config, helper, errCode);
        if (errCode != E_OK || store == nullptr) {
            return testing::AssertionFailure() << "Reopen original database failed, err=" << errCode;
        }
        VerifyOriginalData(store, "original");
        return result;
    }

    void VerifyOriginalData(const std::shared_ptr<RdbStore> &store, const std::string &expectedName)
    {
        constexpr int columnName = 0;
        constexpr int columnAge = 1;
        constexpr int columnSalary = 2;
        constexpr int columnBlob = 3;
        auto rows = store->QuerySql("SELECT name, age, salary, blobType FROM test");
        ASSERT_NE(rows, nullptr) << "Query original data after the rejected open";
        int count = 0;
        ASSERT_EQ(rows->GetRowCount(count), E_OK);
        ASSERT_EQ(count, 1) << "The rejected open must preserve the original row count";
        ASSERT_EQ(rows->GoToFirstRow(), E_OK);
        std::string name;
        int age = 0;
        double salary = 0;
        std::vector<uint8_t> blob;
        EXPECT_EQ(rows->GetString(columnName, name), E_OK);
        EXPECT_EQ(rows->GetInt(columnAge, age), E_OK);
        EXPECT_EQ(rows->GetDouble(columnSalary, salary), E_OK);
        EXPECT_EQ(rows->GetBlob(columnBlob, blob), E_OK);
        EXPECT_EQ(name, expectedName);
        EXPECT_EQ(age, TEST_AGE);
        EXPECT_DOUBLE_EQ(salary, TEST_SALARY);
        EXPECT_EQ(blob, TEST_BLOB_DATA);
        EXPECT_EQ(rows->Close(), E_OK);
    }

private:
    pid_t SpawnChild(const int (&sockets)[2])
    {
        posix_spawn_file_actions_t actions;
        int error = posix_spawn_file_actions_init(&actions);
        EXPECT_EQ(error, 0) << "posix_spawn_file_actions_init failed";
        if (error != 0) {
            return -1;
        }
        std::vector<int> errors = {
            posix_spawn_file_actions_addclose(&actions, sockets[0]),
            posix_spawn_file_actions_adddup2(&actions, sockets[1], CHILD_SYNC_FD),
            sockets[1] == CHILD_SYNC_FD ? 0 : posix_spawn_file_actions_addclose(&actions, sockets[1]),
            posix_spawn_file_actions_addopen(&actions, STDOUT_FILENO, childLogPath_.c_str(),
                O_WRONLY | O_CREAT | O_TRUNC, 0600),
            posix_spawn_file_actions_adddup2(&actions, STDOUT_FILENO, STDERR_FILENO),
        };
        for (int result : errors) {
            EXPECT_EQ(result, 0) << "Configuring child file actions failed";
            error = result == 0 ? error : result;
        }
        auto info = testing::UnitTest::GetInstance()->current_test_info();
        std::string filter = std::string("--gtest_filter=") + info->test_suite_name() + "." + info->name();
        char executable[] = "/proc/self/exe";
        char output[] = "--gtest_output=";
        char repeat[] = "--gtest_repeat=1";
        char *args[] = { executable, filter.data(), repeat, output, nullptr };
        std::vector<char *> env;
        for (char **entry = environ; *entry != nullptr; ++entry) {
            // Only the parent participates in gtest sharding.
            bool excluded = false;
            for (const char *setting : CHILD_EXCLUDED_ENV) {
                if (strncmp(*entry, setting, strlen(setting)) == 0) {
                    excluded = true;
                    break;
                }
            }
            if (!excluded) {
                env.push_back(*entry);
            }
        }
        char childEnv[] = "RDB_MULTIPROCESS_CHILD=1";
        env.insert(env.end(), {childEnv, nullptr});
        pid_t pid = -1;
        if (error == 0) {
            error = posix_spawn(&pid, executable, &actions, nullptr, args, env.data());
            EXPECT_EQ(error, 0) << "posix_spawn failed";
        }
        posix_spawn_file_actions_destroy(&actions);
        return error == 0 ? pid : -1;
    }

    void CleanupDatabases()
    {
        for (const auto &name : databases_) {
            EXPECT_EQ(RdbHelper::DeleteRdbStore(RDB_TEST_PATH + name), E_OK) << "Failed to clean " << name;
        }
    }

    std::vector<std::string> databases_;
    pid_t childPid_ = -1;
    std::string childLogPath_;
};

const std::string RdbMultiProcessCreateDBTest::memoryDbName = "shared_memory_test";
const std::string RdbMultiProcessCreateDBTest::notEncryptedDbName = "not_encrypted_test.db";
const std::string RdbMultiProcessCreateDBTest::areaDbName = "area_test.db";
const std::string RdbMultiProcessCreateDBTest::sharedEncryptedLibName = "shared_encrypted_lib.db";
const std::string RdbMultiProcessCreateDBTest::encryptedLib1Name = "encrypted_lib1.db";
const std::string RdbMultiProcessCreateDBTest::encryptedLib2Name = "encrypted_lib2.db";
const std::string RdbMultiProcessCreateDBTest::bundleTestDbName = "bundle_shared.db";
const std::string RdbMultiProcessCreateDBTest::sameBundleTestDbName = "same_bundle_shared.db";
const std::string RdbMultiProcessCreateDBTest::sharedNotEncryptedLibName = "shared_not_encrypted_lib.db";

/**
 * @tc.name: Rdb_ConcurrentCreate_Plaintext_001
 * @tc.desc: Both processes create the same plaintext database and verify their own rows.
 * @tc.type: FUNC
 */
HWTEST_F(RdbMultiProcessCreateDBTest, Rdb_ConcurrentCreate_Plaintext_001, TestSize.Level1)
{
    pid_t childPid = StartChildProcess({ notEncryptedDbName });

    if (childPid == 0) {
        DatabaseConfig childDbConfig{notEncryptedDbName, "com.example.child.notencrypt", ""};
        TestDataConfig childDataConfig{"not_encrypted_child", TEST_AGE + 3, TEST_SALARY + 30.0};
        ProcessTest childTest(childDbConfig, childDataConfig, false);
        childTest.RunProcess();
    } else if (childPid > 0) {
        DatabaseConfig parentDbConfig{notEncryptedDbName, "com.example.parent.notencrypt", ""};
        TestDataConfig parentDataConfig{"not_encrypted_parent", TEST_AGE, TEST_SALARY};
        ProcessTest parentTest(parentDbConfig, parentDataConfig, false);
        parentTest.RunProcess();
        EXPECT_TRUE(WaitChildProcess(childPid));
    } else {
        FAIL() << "Failed to create child process";
    }
}

/**
 * @tc.name: Rdb_ConcurrentCreate_EncryptedSameBundle_002
 * @tc.desc: Both processes use the same bundle name to create and use one encrypted database.
 * @tc.type: FUNC
 */
HWTEST_F(RdbMultiProcessCreateDBTest, Rdb_ConcurrentCreate_EncryptedSameBundle_002, TestSize.Level1)
{
    DatabaseConfig dbConfig{sameBundleTestDbName, "com.example.same.bundle", ""};
    EXPECT_EQ(RdbSecurityManager::GetInstance().Init(dbConfig.bundleName), E_OK);
    pid_t childPid = StartChildProcess({ sameBundleTestDbName });
    ASSERT_GE(childPid, 0) << "Failed to create child process";

    TestDataConfig data = childPid == 0 ? TestDataConfig{"same_bundle_child", TEST_AGE + 1, TEST_SALARY + 10.0}
                                        : TestDataConfig{"same_bundle_parent", TEST_AGE, TEST_SALARY};
    ProcessTest test(dbConfig, data, true);
    test.RunProcess();
    if (childPid > 0) {
        EXPECT_TRUE(WaitChildProcess(childPid));
    }
}

/**
 * @tc.name: Rdb_ConcurrentCreate_EncryptedDifferentBundles_003
 * @tc.desc: Both processes use different bundle names to create and use one encrypted database.
 * @tc.type: FUNC
 */
HWTEST_F(RdbMultiProcessCreateDBTest, Rdb_ConcurrentCreate_EncryptedDifferentBundles_003, TestSize.Level1)
{
    int32_t initRet = RdbSecurityManager::GetInstance().Init("com.example.parent.bundle");
    EXPECT_EQ(initRet, E_OK);
    pid_t childPid = StartChildProcess({ bundleTestDbName });

    if (childPid == 0) {
        DatabaseConfig childDbConfig{bundleTestDbName, "com.example.child.bundle", ""};
        TestDataConfig childDataConfig{"child_bundle", TEST_AGE + 9, TEST_SALARY + 90.0};
        ProcessTest childTest(childDbConfig, childDataConfig, true);
        childTest.RunProcess();
    } else if (childPid > 0) {
        DatabaseConfig parentDbConfig{bundleTestDbName, "com.example.parent.bundle", ""};
        TestDataConfig parentDataConfig{"parent_bundle", TEST_AGE, TEST_SALARY};
        ProcessTest parentTest(parentDbConfig, parentDataConfig, true);
        parentTest.RunProcess();
        EXPECT_TRUE(WaitChildProcess(childPid));
    } else {
        FAIL() << "Failed to create child process";
    }
}

/**
 * @tc.name: Rdb_ConcurrentCreate_EncryptedDifferentAreas_004
 * @tc.desc: Both processes use different area settings to create and use one encrypted database.
 * @tc.type: FUNC
 */
HWTEST_F(RdbMultiProcessCreateDBTest, Rdb_ConcurrentCreate_EncryptedDifferentAreas_004, TestSize.Level1)
{
    int32_t initRet = RdbSecurityManager::GetInstance().Init("com.example.parent.area");
    EXPECT_EQ(initRet, E_OK);
    pid_t childPid = StartChildProcess({ areaDbName });

    if (childPid == 0) {
        DatabaseConfig childDbConfig{areaDbName, "com.example.child.area", "2"};
        TestDataConfig childDataConfig{"area_child", TEST_AGE + 4, TEST_SALARY + 40.0};
        ProcessTest childTest(childDbConfig, childDataConfig, true);
        childTest.RunProcess();
    } else if (childPid > 0) {
        DatabaseConfig parentDbConfig{areaDbName, "com.example.parent.area", "1"};
        TestDataConfig parentDataConfig{"area_parent", TEST_AGE, TEST_SALARY};
        ProcessTest parentTest(parentDbConfig, parentDataConfig, true);
        parentTest.RunProcess();
        EXPECT_TRUE(WaitChildProcess(childPid));
    } else {
        FAIL() << "Failed to create child process";
    }
}

/**
 * @tc.name: Rdb_ConcurrentCreate_SeparateEncryptedDatabases_005
 * @tc.desc: Each process creates a separate encrypted database and verifies its own row.
 * @tc.type: FUNC
 */
HWTEST_F(RdbMultiProcessCreateDBTest, Rdb_ConcurrentCreate_SeparateEncryptedDatabases_005, TestSize.Level1)
{
    int32_t initRet = RdbSecurityManager::GetInstance().Init("com.example.parent.encrypt1");
    EXPECT_EQ(initRet, E_OK);
    pid_t childPid = StartChildProcess({ encryptedLib1Name, encryptedLib2Name });

    if (childPid == 0) {
        DatabaseConfig childDbConfig{encryptedLib2Name, "com.example.child.encrypt2", ""};
        TestDataConfig childDataConfig{"child_encrypted2", TEST_AGE + 8, TEST_SALARY + 80.0};
        ProcessTest childTest(childDbConfig, childDataConfig, true);
        childTest.RunProcess();
    } else if (childPid > 0) {
        DatabaseConfig parentDbConfig{encryptedLib1Name, "com.example.parent.encrypt1", ""};
        TestDataConfig parentDataConfig{"parent_encrypted1", TEST_AGE, TEST_SALARY};
        ProcessTest parentTest(parentDbConfig, parentDataConfig, true);
        parentTest.RunProcess();
        EXPECT_TRUE(WaitChildProcess(childPid));
    } else {
        FAIL() << "Failed to create child process";
    }
}

/**
 * @tc.name: Rdb_ConcurrentCreate_InMemory_006
 * @tc.desc: Each process creates an in-memory database and verifies its own row.
 * @tc.type: FUNC
 */
HWTEST_F(RdbMultiProcessCreateDBTest, Rdb_ConcurrentCreate_InMemory_006, TestSize.Level1)
{
    pid_t childPid = StartChildProcess();

    if (childPid == 0) {
        DatabaseConfig childDbConfig{memoryDbName, "com.example.child.memory", ""};
        TestDataConfig childDataConfig{"memory_child", TEST_AGE + 6, TEST_SALARY + 60.0};
        ProcessTest childTest(childDbConfig, childDataConfig, false);
        childTest.RunProcessWithMemoryConfig();
    } else if (childPid > 0) {
        DatabaseConfig parentDbConfig{memoryDbName, "com.example.parent.memory", ""};
        TestDataConfig parentDataConfig{"memory_parent", TEST_AGE, TEST_SALARY};
        ProcessTest parentTest(parentDbConfig, parentDataConfig, false);
        parentTest.RunProcessWithMemoryConfig();
        EXPECT_TRUE(WaitChildProcess(childPid));
    } else {
        FAIL() << "Failed to create child process";
    }
}

/**
 * @tc.name: Rdb_OpenEncrypted_RejectPlaintextAccess_007
 * @tc.desc: Reject a plaintext open of an encrypted database and preserve the original data.
 * @tc.type: FUNC
 */
HWTEST_F(RdbMultiProcessCreateDBTest, Rdb_OpenEncrypted_RejectPlaintextAccess_007, TestSize.Level1)
{
    EXPECT_EQ(RdbSecurityManager::GetInstance().Init("com.example.parent.encdec"), E_OK);
    EXPECT_TRUE(CheckEncryptionMismatch(sharedEncryptedLibName, true,
        "com.example.parent.encdec", "com.example.child.encdec"));
}

/**
 * @tc.name: Rdb_OpenPlaintext_RejectEncryptedAccess_008
 * @tc.desc: Reject an encrypted open of a plaintext database and preserve the original data.
 * @tc.type: FUNC
 */
HWTEST_F(RdbMultiProcessCreateDBTest, Rdb_OpenPlaintext_RejectEncryptedAccess_008, TestSize.Level1)
{
    EXPECT_EQ(RdbSecurityManager::GetInstance().Init("com.example.parent.noenc"), E_OK);
    EXPECT_TRUE(CheckEncryptionMismatch(sharedNotEncryptedLibName, false,
        "com.example.parent.noenc", "com.example.child.enc"));
}
