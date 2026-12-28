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

#include "rdb_store_impl.h"

#include <dlfcn.h>
#include <fstream>
#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <sqlite3.h>

#include "common.h"
#include "connection_mock.h"
#include "connection_pool.h"
#include "dataobs_mgr_client_mock.h"
#include "delay_notify.h"
#include "grd_api_manager.h"
#include "knowledge_schema_helper.h"
#include "rdb_errno.h"
#include "rdb_helper.h"
#include "rdb_predicates.h"
#include "rdb_manager_mock.h"
#include "rdb_open_callback.h"
#include "rdb_security_manager.h"
#include "rdb_service_mock.h"
#include "rdb_sql_statistic.h"
#include "rdb_store_config.h"
#include "rdb_types.h"
#include "sqlite_utils.h"
#include "statement_mock.h"
#include "task_executor.h"
#include "trans_db.h"
#include "values_bucket.h"

using namespace testing::ext;
using namespace testing;
using namespace OHOS::NativeRdb;
using namespace OHOS::DistributedRdb;
using namespace OHOS::AAFwk;
using Asset = ValueObject::Asset;
using Assets = ValueObject::Assets;
using Blob = ValueObject::Blob;
using Nil = ValueObject::Nil;
using CheckOnChangeFunc = std::function<void(RdbStoreObserver::ChangeInfo &changeInfo)>;
using ValueObjects = std::vector<ValueObject>;
namespace {
constexpr int32_t MAX_VARIABLE_NUM = 999;
} // namespace
class SubObserver : public RdbStoreObserver {
public:
    virtual ~SubObserver()
    {
    }
    void OnChange(const std::vector<std::string> &devices){};
    void OnChange(const Origin &origin, const PrimaryFields &fields, RdbStoreObserver::ChangeInfo &&changeInfo){};
    void OnChange(){};
    void RegisterCallback(const CheckOnChangeFunc &callback);
    uint32_t count = 0;

private:
    CheckOnChangeFunc checkOnChangeFunc_;
};
class RdbStoreImplConditionTest : public testing::Test {
public:
    static void SetUpTestCase(void);
    static void TearDownTestCase(void);
    void SetUp();
    void TearDown();
    static std::shared_ptr<SubObserver> observer_;
    static const std::string databaseName;
    static const std::string databaseBackupName;
    static const std::string defaultDatabaseName;
    static inline std::shared_ptr<MockRdbManager> mockRdbManagerImpl = nullptr;
    static inline std::shared_ptr<MockDataObsMgrClient> mockDataObsMgrClient = nullptr;
    std::shared_ptr<MockStatement> mockStatement = std::make_shared<MockStatement>();
    std::shared_ptr<MockConnection> mockConnection = std::make_shared<MockConnection>();

protected:
    std::shared_ptr<RdbStore> store_;
    std::string openedPath_;
    void InstallMockWriter(RdbStoreImpl &store);
    std::shared_ptr<RdbStore> OpenRealStore(const std::string &path);
};

const std::string RdbStoreImplConditionTest::databaseName = RDB_TEST_PATH + "rdb_store_impl_condition_test.db";
const std::string RdbStoreImplConditionTest::databaseBackupName =
    RDB_TEST_PATH + "rdb_store_impl_condition_test_backup.db";
const std::string RdbStoreImplConditionTest::defaultDatabaseName = RDB_TEST_PATH + "default_condition_test.db";

std::shared_ptr<SubObserver> RdbStoreImplConditionTest::observer_ = nullptr;

class RdbStoreImplConditionTestOpenCallback : public RdbOpenCallback {
public:
    int OnCreate(RdbStore &store) override;
    int OnUpgrade(RdbStore &store, int oldVersion, int newVersion) override;
    static const std::string createTableTest;
};

const std::string RdbStoreImplConditionTestOpenCallback::createTableTest =
    std::string("CREATE TABLE IF NOT EXISTS employee ") + std::string("(id INTEGER PRIMARY KEY AUTOINCREMENT, "
                                                                      "name TEXT NOT NULL, age INTEGER, salary "
                                                                      "REAL, blobType BLOB)");

int RdbStoreImplConditionTestOpenCallback::OnCreate(RdbStore &store)
{
    return store.ExecuteSql(createTableTest);
}

int RdbStoreImplConditionTestOpenCallback::OnUpgrade(RdbStore &store, int oldVersion, int newVersion)
{
    return E_OK;
}

void RdbStoreImplConditionTest::SetUpTestCase(void)
{
    if (observer_ == nullptr) {
        observer_ = std::make_shared<SubObserver>();
    }
    mockRdbManagerImpl = std::make_shared<MockRdbManager>();
    BRdbManager::rdbManager = mockRdbManagerImpl;
    mockDataObsMgrClient = std::make_shared<MockDataObsMgrClient>();
    IDataObsMgrClient::dataObsMgrClient = mockDataObsMgrClient;
}

void RdbStoreImplConditionTest::TearDownTestCase(void)
{
    mockRdbManagerImpl = nullptr;
    BRdbManager::rdbManager = nullptr;
    mockDataObsMgrClient = nullptr;
    IDataObsMgrClient::dataObsMgrClient = nullptr;
}

void RdbStoreImplConditionTest::InstallMockWriter(RdbStoreImpl &store)
{
    ON_CALL(*mockConnection, IsWriter()).WillByDefault(Return(true));
    auto pool = std::make_shared<ConnectionPool>(nullptr, store.config_);
    pool->writers_.InitMembers(nullptr, 1, 1, true);
    ASSERT_EQ(pool->writers_.AddNode(E_OK, mockConnection), E_OK);
    store.connectionPool_ = pool;
}

void RdbStoreImplConditionTest::SetUp(void)
{
    ON_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillByDefault(Return(std::make_pair(E_NOT_SUPPORT, nullptr)));
    ON_CALL(*mockConnection, GetDBType()).WillByDefault(Return(DB_SQLITE));
    ON_CALL(*mockConnection, GetMaxVariable()).WillByDefault(Return(MAX_VARIABLE_NUM));
    int errCode;
    RdbStoreConfig config(RdbStoreImplConditionTest::defaultDatabaseName);
    RdbStoreImplConditionTestOpenCallback helper;
    store_ = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    EXPECT_NE(store_, nullptr);
    EXPECT_EQ(errCode, E_OK);
}

void RdbStoreImplConditionTest::TearDown(void)
{
    store_ = nullptr;
    RdbHelper::ClearCache();
    if (!openedPath_.empty()) {
        RdbHelper::DeleteRdbStore(openedPath_);
    }
    int errCode = RdbHelper::DeleteRdbStore(defaultDatabaseName);
    EXPECT_EQ(E_OK, errCode);
    errCode = RdbHelper::DeleteRdbStore(databaseName);
    EXPECT_EQ(E_OK, errCode);
}

/* *
 * @tc.name: Rdb_RemoteQueryTest_003
 * @tc.desc: Abnormal testCase for RemoteQuery
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, Rdb_RemoteQueryTest_003, TestSize.Level2)
{
    int errCode = E_OK;
    AbsRdbPredicates predicates("test");
    predicates.EqualTo("id", 1);

    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetName("RdbStore_impl_test.db");
    config.SetBundleName("com.example.distributed.rdb");
    config.SetDBType(DB_SQLITE);
    config.SetStorageMode(StorageMode::MODE_MEMORY);
    RdbStoreImplConditionTestOpenCallback helper;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    EXPECT_EQ(E_OK, errCode);

    // GetRdbService succeeded if configuration file has already been configured
    auto ret = store->RemoteQuery("", predicates, {}, errCode);
    ASSERT_EQ(nullptr, ret);

    store = nullptr;
    RdbHelper::DeleteRdbStore(RdbStoreImplConditionTest::databaseName);
}

/* *
 * @tc.name: Rdb_RemoteQueryTest_005
 * @tc.desc: Abnormal testCase for RemoteQuery
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, Rdb_RemoteQueryTest_005, TestSize.Level2)
{
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_))
        .WillRepeatedly(Return(std::make_pair(E_NOT_SUPPORT, mockRdbService)));
    int errCode = E_OK;
    AbsRdbPredicates predicates("test");
    predicates.EqualTo("id", 1);

    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetName("RdbStore_impl_test.db");
    config.SetBundleName("com.example.distributed.rdb");
    config.SetDBType(DB_SQLITE);
    config.SetStorageMode(StorageMode::MODE_DISK);
    RdbStoreImplConditionTestOpenCallback helper;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(nullptr, store);
    EXPECT_EQ(E_OK, errCode);
    // GetRdbService succeeded if configuration file has already been configured
    auto ret = store->RemoteQuery("", predicates, {}, errCode);
    ASSERT_EQ(nullptr, ret);

    store = nullptr;
    RdbHelper::DeleteRdbStore(RdbStoreImplConditionTest::databaseName);
}

/* *
 * @tc.name: NotifyDataChangeTest_005
 * @tc.desc: Abnormal testCase for NotifyDataChange
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, NotifyDataChangeTest_005, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetDBType(DB_SQLITE);
    config.SetRegisterInfo(RegisterType::CLIENT_OBSERVER, true);
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    storeImpl->NotifyDataChange();
    EXPECT_EQ(storeImpl->config_.GetRegisterInfo(RegisterType::CLIENT_OBSERVER), true)
        << "CLIENT_OBSERVER should remain true when RegisterDataChangeCallback fails on closed pool";
}

/* *
 * @tc.name: NotifyDataChangeTest_006
 * @tc.desc: Abnormal testCase for NotifyDataChange
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, NotifyDataChangeTest_006, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(true);
    config.SetDBType(DB_SQLITE);
    config.SetRegisterInfo(RegisterType::CLIENT_OBSERVER, true);
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    storeImpl->NotifyDataChange();
    EXPECT_EQ(storeImpl->config_.GetRegisterInfo(RegisterType::CLIENT_OBSERVER), true);
}

/* *
 * @tc.name: NotifyDataChangeTest_007
 * @tc.desc: Abnormal testCase for NotifyDataChange
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, NotifyDataChangeTest_007, TestSize.Level2)
{
    if (!IsUsingArkData()) {
        GTEST_SKIP() << "Current testcase is not compatible from current rdb";
    }
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(true);
    config.SetDBType(DB_VECTOR);
    config.SetRegisterInfo(RegisterType::CLIENT_OBSERVER, true);
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    storeImpl->NotifyDataChange();
    EXPECT_EQ(storeImpl->config_.GetRegisterInfo(RegisterType::CLIENT_OBSERVER), true);
}

/* *
 * @tc.name: NotifyDataChangeTest_009
 * @tc.desc: Abnormal testCase for NotifyDataChange
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, NotifyDataChangeTest_009, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(true);
    config.SetDBType(DB_SQLITE);
    config.SetRegisterInfo(RegisterType::OBSERVER_END, true);
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    storeImpl->NotifyDataChange();
    EXPECT_EQ(storeImpl->config_.GetRegisterInfo(RegisterType::CLIENT_OBSERVER), false)
        << "out-of-range OBSERVER_END must not fold into CLIENT_OBSERVER";
}

/* *
 * @tc.name: ObtainDistributedTableNameTest_003
 * @tc.desc: Abnormal testCase for ObtainDistributedTableName
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, ObtainDistributedTableNameTest_003, TestSize.Level2)
{
    int errCode = E_OK;
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetDBType(DB_SQLITE);
    config.SetStorageMode(StorageMode::MODE_MEMORY);
    RdbStoreImplConditionTestOpenCallback helper;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr);
    EXPECT_EQ(errCode, E_OK);
    auto tableName = store->ObtainDistributedTableName("123", "test", errCode);
    EXPECT_EQ(tableName, "");
}

/* *
 * @tc.name: GetUriTest_001
 * @tc.desc: Abnormal testCase for GetUri
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, GetUriTest_001, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetDataGroupId("123");
    auto storeImlp = std::make_shared<RdbStoreImpl>(config);
    auto uri = storeImlp->GetUri("test");
    EXPECT_EQ(uri, "rdb://123//data/test/rdb_store_impl_condition_test.db/test");
}

/* *
 * @tc.name: Rdb_QuerySharingResourceTest_004
 * @tc.desc: QuerySharingResource testCase
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, Rdb_QuerySharingResourceTest_004, TestSize.Level2)
{
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));
    EXPECT_CALL(*mockRdbService, QuerySharingResource(_, _, _)).WillOnce(Return(std::make_pair(E_ERROR, nullptr)));
    int errCode = E_OK;
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetName("RdbStore_impl_test.db");
    config.SetBundleName("com.example.distributed.rdb");
    RdbStoreImplConditionTestOpenCallback helper;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr);
    EXPECT_EQ(errCode, E_OK);
    AbsRdbPredicates predicates("test");
    predicates.EqualTo("id", 1);

    auto ret = store->QuerySharingResource(predicates, {});
    EXPECT_EQ(E_ERROR, ret.first);
    EXPECT_EQ(nullptr, ret.second);
}

/* *
 * @tc.name: Rdb_QuerySharingResourceTest_005
 * @tc.desc: QuerySharingResource testCase
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, Rdb_QuerySharingResourceTest_005, TestSize.Level2)
{
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));
    EXPECT_CALL(*mockRdbService, QuerySharingResource(_, _, _)).WillOnce(Return(std::make_pair(E_OK, nullptr)));
    int errCode = E_OK;
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetName("RdbStore_impl_test.db");
    config.SetBundleName("com.example.distributed.rdb");
    RdbStoreImplConditionTestOpenCallback helper;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr);
    EXPECT_EQ(errCode, E_OK);
    AbsRdbPredicates predicates("test");
    predicates.EqualTo("id", 1);

    auto ret = store->QuerySharingResource(predicates, {});
    EXPECT_EQ(E_OK, ret.first);
    EXPECT_EQ(nullptr, ret.second);
}

/* *
 * @tc.name: CleanDirtyDataTest_002
 * @tc.desc: Abnormal testCase for CleanDirtyData
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, Abnormal_CleanDirtyDataTest_002, TestSize.Level2)
{
    int errCode = E_OK;
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetDBType(DB_SQLITE);
    config.SetStorageMode(StorageMode::MODE_DISK);
    RdbStoreImplConditionTestOpenCallback helper;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(nullptr, store);
    EXPECT_EQ(E_OK, errCode);
    std::string table = "";
    uint64_t cursor = UINT64_MAX;
    errCode = store->CleanDirtyData(table, cursor);
    EXPECT_EQ(E_INVALID_ARGS, errCode);
}

/* *
 * @tc.name: CleanDirtyDataTest_003
 * @tc.desc: Abnormal testCase for CleanDirtyData
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, Abnormal_CleanDirtyDataTest_003, TestSize.Level2)
{
    if (!IsUsingArkData()) {
        GTEST_SKIP() << "Current testcase is not compatible from current rdb";
    }
    int errCode = E_OK;
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(true);
    config.SetDBType(DB_VECTOR);
    config.SetStorageMode(StorageMode::MODE_DISK);
    RdbStoreImplConditionTestOpenCallback helper;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(nullptr, store);
    EXPECT_EQ(E_OK, errCode);
    std::string table = "";
    uint64_t cursor = UINT64_MAX;
    errCode = store->CleanDirtyData(table, cursor);
    EXPECT_EQ(E_NOT_SUPPORT, errCode);
}

/* *
 * @tc.name: CleanDirtyDataTest_006
 * @tc.desc: Abnormal testCase for CleanDirtyData
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, Abnormal_CleanDirtyDataTest_006, TestSize.Level2)
{
    if (!IsUsingArkData()) {
        GTEST_SKIP() << "Current testcase is not compatible from current rdb";
    }
    int errCode = E_OK;
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetDBType(DB_VECTOR);
    config.SetStorageMode(StorageMode::MODE_DISK);
    RdbStoreImplConditionTestOpenCallback helper;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(nullptr, store);
    EXPECT_EQ(E_OK, errCode);
    std::string table = "";
    uint64_t cursor = UINT64_MAX;
    errCode = store->CleanDirtyData(table, cursor);
    EXPECT_EQ(E_NOT_SUPPORT, errCode);
}

/* *
 * @tc.name: CleanDirtyDataTest_007
 * @tc.desc: Abnormal testCase for CleanDirtyData
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, Abnormal_CleanDirtyDataTest_007, TestSize.Level2)
{
    if (!IsUsingArkData()) {
        GTEST_SKIP() << "Current testcase is not compatible from current rdb";
    }
    int errCode = E_OK;
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(true);
    config.SetDBType(DB_VECTOR);
    config.SetStorageMode(StorageMode::MODE_DISK);
    RdbStoreImplConditionTestOpenCallback helper;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(nullptr, store);
    EXPECT_EQ(E_OK, errCode);
    std::string table = "";
    uint64_t cursor = UINT64_MAX;
    errCode = store->CleanDirtyData(table, cursor);
    EXPECT_EQ(E_NOT_SUPPORT, errCode);
}

/* *
 * @tc.name: CleanDirtyDataTest_009
 * @tc.desc: Abnormal testCase for CleanDirtyData
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, Abnormal_CleanDirtyDataTest_009, TestSize.Level2)
{
    if (!IsUsingArkData()) {
        GTEST_SKIP() << "Current testcase is not compatible from current rdb";
    }
    int errCode = E_OK;
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetDBType(DB_VECTOR);
    config.SetStorageMode(StorageMode::MODE_DISK);
    RdbStoreImplConditionTestOpenCallback helper;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(nullptr, store);
    EXPECT_EQ(E_OK, errCode);
    std::string table = "";
    uint64_t cursor = UINT64_MAX;
    errCode = store->CleanDirtyData(table, cursor);
    EXPECT_EQ(E_NOT_SUPPORT, errCode);
}

/* *
 * @tc.name: CleanDirtyDataTest_010
 * @tc.desc: Abnormal testCase for CleanDirtyData
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, Abnormal_CleanDirtyDataTest_010, TestSize.Level2)
{
    int errCode = E_OK;
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetDBType(DB_SQLITE);
    config.SetStorageMode(StorageMode::MODE_MEMORY);
    RdbStoreImplConditionTestOpenCallback helper;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(nullptr, store);
    EXPECT_EQ(E_OK, errCode);
    std::string table = "";
    uint64_t cursor = UINT64_MAX;
    errCode = store->CleanDirtyData(table, cursor);
    EXPECT_EQ(E_NOT_SUPPORT, errCode);
}

/**
 * @tc.name: RdbStoreSubscribeRemote_001
 * @tc.desc: RdbStoreSubscribe
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RdbStoreSubscribeRemote_001, TestSize.Level2)
{
    if (!IsUsingArkData()) {
        GTEST_SKIP() << "Current testcase is not compatible from current rdb";
    }
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetDBType(DB_VECTOR);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    ASSERT_NE(observer_, nullptr) << "observer is null";
    auto status = store->Subscribe({ SubscribeMode::REMOTE, "observer" }, observer_);
    EXPECT_EQ(status, E_NOT_SUPPORT);
    status = store->UnSubscribe({ SubscribeMode::REMOTE, "observer" }, observer_);
    EXPECT_EQ(status, E_NOT_SUPPORT);
}

/**
 * @tc.name: RdbStoreSubscribeRemote_002
 * @tc.desc: RdbStoreSubscribe
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RdbStoreSubscribeRemote_002, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetDBType(DB_SQLITE);
    config.SetStorageMode(StorageMode::MODE_MEMORY);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    ASSERT_NE(observer_, nullptr) << "observer is null";
    auto status = store->Subscribe({ SubscribeMode::REMOTE, "observer" }, observer_);
    EXPECT_EQ(status, E_NOT_SUPPORT);
    status = store->UnSubscribe({ SubscribeMode::REMOTE, "observer" }, observer_);
    EXPECT_EQ(status, E_NOT_SUPPORT);
}

/**
 * @tc.name: SetDistributedTables_Test_001
 * @tc.desc: Abnormal testCase of SetDistributedTables
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, SetDistributedTables_Test_001, TestSize.Level2)
{
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));
    EXPECT_CALL(*mockRdbService, SetDistributedTables(_, _, _, _, _)).WillOnce(Return(E_OK));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    config.SetRegisterInfo(RegisterType::STORE_OBSERVER, true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::vector<std::string> tables;
    OHOS::DistributedRdb::DistributedConfig distributedConfig;

    tables.push_back("employee");
    errCode = store->SetDistributedTables(tables, DISTRIBUTED_DEVICE, distributedConfig);
    EXPECT_EQ(E_OK, errCode);
}

/**
 * @tc.name: RdbStore_Distributed_Test_002
 * @tc.desc: Abnormal testCase of SetDistributedTables
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, SetDistributedTables_Test_002, TestSize.Level2)
{
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));
    EXPECT_CALL(*mockRdbService, SetDistributedTables(_, _, _, _, _)).WillOnce(Return(E_OK));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    config.SetRegisterInfo(RegisterType::CLIENT_OBSERVER, true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::vector<std::string> tables;
    OHOS::DistributedRdb::DistributedConfig distributedConfig;

    tables.push_back("employee");
    errCode = store->SetDistributedTables(tables, DISTRIBUTED_DEVICE, distributedConfig);
    EXPECT_EQ(E_OK, errCode);
}

/**
 * @tc.name: SetDistributedTables_Test_003
 * @tc.desc: Abnormal testCase of SetDistributedTables
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, SetDistributedTables_Test_003, TestSize.Level2)
{
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));
    EXPECT_CALL(*mockRdbService, SetDistributedTables(_, _, _, _, _)).WillOnce(Return(E_OK));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    config.SetRegisterInfo(RegisterType::CLIENT_OBSERVER, true);
    config.SetAllowRebuild(true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::vector<std::string> tables;
    OHOS::DistributedRdb::DistributedConfig distributedConfig;
    distributedConfig.enableCloud = true;
    distributedConfig.autoSync = true;
    tables.push_back("employee");
    errCode = store->SetDistributedTables(tables, DISTRIBUTED_CLOUD, distributedConfig);
    EXPECT_EQ(E_OK, errCode);
}

/**
 * @tc.name: SetDistributedTables_Test_004
 * @tc.desc: Abnormal testCase of SetDistributedTables
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, SetDistributedTables_Test_004, TestSize.Level2)
{
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));
    EXPECT_CALL(*mockRdbService, SetDistributedTables(_, _, _, _, _)).WillOnce(Return(E_OK));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    config.SetRegisterInfo(RegisterType::CLIENT_OBSERVER, true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::vector<std::string> tables;
    OHOS::DistributedRdb::DistributedConfig distributedConfig;
    distributedConfig.enableCloud = true;
    distributedConfig.autoSync = true;
    tables.push_back("employee");
    errCode = store->SetDistributedTables(tables, DISTRIBUTED_CLOUD, distributedConfig);
    EXPECT_EQ(E_OK, errCode);
}

/**
 * @tc.name: SetDistributedTables_Test_005
 * @tc.desc: Abnormal testCase of SetDistributedTables
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, SetDistributedTables_Test_005, TestSize.Level2)
{
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));
    EXPECT_CALL(*mockRdbService, SetDistributedTables(_, _, _, _, _)).WillOnce(Return(E_OK));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    config.SetRegisterInfo(RegisterType::STORE_OBSERVER, true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::vector<std::string> tables;
    OHOS::DistributedRdb::DistributedConfig distributedConfig;
    distributedConfig.enableCloud = true;
    distributedConfig.autoSync = false;
    tables.push_back("employee");
    errCode = store->SetDistributedTables(tables, DISTRIBUTED_CLOUD, distributedConfig);
    EXPECT_EQ(E_OK, errCode);
}

/**
 * @tc.name: SetDistributedTables_Test_006
 * @tc.desc: Abnormal testCase of SetDistributedTables
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, SetDistributedTables_Test_006, TestSize.Level2)
{
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));
    EXPECT_CALL(*mockRdbService, SetDistributedTables(_, _, _, _, _)).WillOnce(Return(E_OK));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    config.SetRegisterInfo(RegisterType::STORE_OBSERVER, true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::vector<std::string> tables;
    OHOS::DistributedRdb::DistributedConfig distributedConfig;
    distributedConfig.enableCloud = false;
    distributedConfig.autoSync = false;
    tables.push_back("employee");
    errCode = store->SetDistributedTables(tables, DISTRIBUTED_CLOUD, distributedConfig);
    EXPECT_EQ(E_OK, errCode);
}

/**
 * @tc.name: SetDistributedTables_Test_007
 * @tc.desc: Abnormal testCase of SetDistributedTables
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, SetDistributedTables_Test_007, TestSize.Level2)
{
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));
    EXPECT_CALL(*mockRdbService, SetDistributedTables(_, _, _, _, _)).WillOnce(Return(E_OK));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    config.SetRegisterInfo(RegisterType::STORE_OBSERVER, true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::vector<std::string> tables;
    OHOS::DistributedRdb::DistributedConfig distributedConfig;
    distributedConfig.enableCloud = false;
    distributedConfig.autoSync = true;
    tables.push_back("employee");
    errCode = store->SetDistributedTables(tables, DISTRIBUTED_CLOUD, distributedConfig);
    EXPECT_EQ(E_OK, errCode);
}

/**
 * @tc.name: SetDistributedTables_Test_008
 * @tc.desc: Abnormal testCase of SetDistributedTables
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, SetDistributedTables_Test_008, TestSize.Level2)
{
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));
    EXPECT_CALL(*mockRdbService, SetDistributedTables(_, _, _, _, _)).WillOnce(Return(E_OK));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    config.SetRegisterInfo(RegisterType::STORE_OBSERVER, true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::vector<std::string> tables;
    OHOS::DistributedRdb::DistributedConfig distributedConfig;
    distributedConfig.enableCloud = false;
    distributedConfig.autoSync = true;
    distributedConfig.autoSyncSwitch = false;
    tables.push_back("employee");
    errCode = store->SetDistributedTables(tables, DISTRIBUTED_CLOUD, distributedConfig);
    EXPECT_EQ(E_OK, errCode);
}

/**
 * @tc.name: SetDistributedTables_Test_009
 * @tc.desc: Test SetDistributedTables with DISTRIBUTED_SEARCH type, RegisterDataChangeCallback not called.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, SetDistributedTables_Test_009, TestSize.Level2)
{
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));
    EXPECT_CALL(*mockRdbService, SetDistributedTables(_, _, _, _, _)).WillOnce(Return(E_OK));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    config.SetRegisterInfo(RegisterType::STORE_OBSERVER, true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::vector<std::string> tables;
    OHOS::DistributedRdb::DistributedConfig distributedConfig;
    tables.push_back("employee");
    EXPECT_CALL(*mockConnection, SubscribeTableChanges(_)).Times(0);
    errCode = store->SetDistributedTables(tables, DISTRIBUTED_SEARCH, distributedConfig);
    EXPECT_EQ(E_OK, errCode);
}

/**
 * @tc.name: RetainDeviceData_Test_001
 * @tc.desc: Abnormal testCase of RetainDeviceData file service return RDB_DB_NOT_EXIST
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RetainDeviceData_Test_001, TestSize.Level2)
{
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));
    EXPECT_CALL(*mockRdbService, RetainDeviceData(_, _)).WillOnce(
        Return(std::make_pair(RdbStatus::RDB_DB_NOT_EXIST, 0)));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    config.SetRegisterInfo(RegisterType::STORE_OBSERVER, true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::map<std::string, std::vector<std::string>> map;
    std::vector<std::string> vec;
    vec.push_back("localDeviceId");
    map["employee"] = vec;
    errCode = store->RetainDeviceData(map);
    EXPECT_EQ(E_DB_NOT_EXIST, errCode);
}

/**
 * @tc.name: RetainDeviceData_Test_002
 * @tc.desc: Abnormal testCase of RetainDeviceData remove fial due to vector db.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RetainDeviceData_Test_002, TestSize.Level2)
{
    if (!IsUsingArkData()) {
        GTEST_SKIP() << "Current testcase is not compatible from current rdb";
    }
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_VECTOR);
    config.SetRegisterInfo(RegisterType::STORE_OBSERVER, true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::map<std::string, std::vector<std::string>> map;
    std::vector<std::string> vec;
    vec.push_back("localDeviceId");
    map["employee"] = vec;
    errCode = store->RetainDeviceData(map);
    EXPECT_EQ(E_NOT_SUPPORT_NEW, errCode);
}

/**
 * @tc.name: RetainDeviceData_Test_003
 * @tc.desc: Abnormal testCase of RetainDeviceData  remove fial due to mem db.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RetainDeviceData_Test_003, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetStorageMode(StorageMode::MODE_MEMORY);
    config.SetDBType(DB_SQLITE);
    config.SetRegisterInfo(RegisterType::STORE_OBSERVER, true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::map<std::string, std::vector<std::string>> map;
    std::vector<std::string> vec;
    vec.push_back("localDeviceId");
    map["employee"] = vec;
    errCode = store->RetainDeviceData(map);
    EXPECT_EQ(E_NOT_SUPPORT_NEW, errCode);
}

/**
 * @tc.name: RetainDeviceData_Test_004
 * @tc.desc: Abnormal testCase of RetainDeviceData  remove fial due to service return error.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RetainDeviceData_Test_004, TestSize.Level2)
{
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_))
        .WillRepeatedly(Return(std::make_pair(E_SQLITE_ERROR, mockRdbService)));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    config.SetRegisterInfo(RegisterType::STORE_OBSERVER, true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::map<std::string, std::vector<std::string>> map;
    std::vector<std::string> vec;
    vec.push_back("localDeviceId");
    map["employee"] = vec;
    errCode = store->RetainDeviceData(map);
    EXPECT_EQ(E_SQLITE_ERROR, errCode);
}

/**
 * @tc.name: RetainDeviceData_Test_005
 * @tc.desc: Abnormal testCase of RetainDeviceData map is empty
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RetainDeviceData_Test_005, TestSize.Level2)
{
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    config.SetRegisterInfo(RegisterType::STORE_OBSERVER, true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::map<std::string, std::vector<std::string>> map;
    errCode = store->RetainDeviceData(map);
    EXPECT_EQ(E_OK, errCode);
}

/**
 * @tc.name: RetainDeviceData_Test_006
 * @tc.desc: Abnormal testCase of RetainDeviceData device vector is empty
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RetainDeviceData_Test_006, TestSize.Level2)
{
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    config.SetRegisterInfo(RegisterType::STORE_OBSERVER, true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::map<std::string, std::vector<std::string>> map;
    std::vector<std::string> vec;
    map["employee"] = vec;
    errCode = store->RetainDeviceData(map);
    EXPECT_EQ(E_OK, errCode);
}

/**
 * @tc.name: RetainDeviceData_Test_007
 * @tc.desc: Abnormal testCase of RetainDeviceData tableName is empty string
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RetainDeviceData_Test_007, TestSize.Level2)
{
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    config.SetRegisterInfo(RegisterType::STORE_OBSERVER, true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::map<std::string, std::vector<std::string>> map;
    std::vector<std::string> vec;
    vec.push_back("localDeviceId");
    map[""] = vec;
    errCode = store->RetainDeviceData(map);
    EXPECT_EQ(E_INVALID_ARGS, errCode);
}

/**
 * @tc.name: RetainDeviceData_Test_008
 * @tc.desc: Abnormal testCase of RetainDeviceData device vector contain empty string
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RetainDeviceData_Test_008, TestSize.Level2)
{
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    config.SetRegisterInfo(RegisterType::STORE_OBSERVER, true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::map<std::string, std::vector<std::string>> map;
    std::vector<std::string> vec;
    vec.push_back("");
    vec.push_back("localDeviceId");
    map["employee"] = vec;
    errCode = store->RetainDeviceData(map);
    EXPECT_EQ(E_INVALID_ARGS, errCode);
}

/**
 * @tc.name: RetainDeviceData_Test_009
 * @tc.desc: Abnormal testCase of RetainDeviceData success service return OK
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RetainDeviceData_Test_009, TestSize.Level2)
{
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));
    EXPECT_CALL(*mockRdbService, RetainDeviceData(_, _)).WillOnce(Return(std::make_pair(RdbStatus::RDB_OK, 0)));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    config.SetRegisterInfo(RegisterType::STORE_OBSERVER, true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::map<std::string, std::vector<std::string>> map;
    std::vector<std::string> vec;
    vec.push_back("localDeviceId");
    map["employee"] = vec;
    errCode = store->RetainDeviceData(map);
    EXPECT_EQ(E_OK, errCode);
}

/**
 * @tc.name: RetainDeviceData_Test_010
 * @tc.desc: Abnormal testCase of RetainDeviceData fail service return null
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RetainDeviceData_Test_010, TestSize.Level2)
{
    auto mockRdbService = nullptr;
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    config.SetRegisterInfo(RegisterType::STORE_OBSERVER, true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::map<std::string, std::vector<std::string>> map;
    errCode = store->RetainDeviceData(map);
    EXPECT_EQ(E_ERROR, errCode);
}

/**
 * @tc.name: UpdateDistributedInfo_Test_001
 * @tc.desc: Abnormal testCase of SetDistributedInf fial due to vector db.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, UpdateDistributedInfo_Test_001, TestSize.Level2)
{
    if (!IsUsingArkData()) {
        GTEST_SKIP() << "Current testcase is not compatible from current rdb";
    }
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_VECTOR);
    config.SetRegisterInfo(RegisterType::STORE_OBSERVER, true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    OHOS::DistributedRdb::DistributedInfo distributedInfo;
    AbsRdbPredicates predicates("test");
    auto [ret, result] = store->UpdateDistributedInfo(distributedInfo, predicates);
    EXPECT_EQ(E_NOT_SUPPORT_NEW, ret);
    EXPECT_EQ(-1, result);
}

/**
 * @tc.name: UpdateDistributedInfo_Test_002
 * @tc.desc: Abnormal testCase of UpdateDistributedInfo fial due to mem db.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, UpdateDistributedInfo_Test_002, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetStorageMode(StorageMode::MODE_MEMORY);
    config.SetDBType(DB_SQLITE);
    config.SetRegisterInfo(RegisterType::STORE_OBSERVER, true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    OHOS::DistributedRdb::DistributedInfo distributedInfo;
    AbsRdbPredicates predicates("test");
    auto [ret, result] = store->UpdateDistributedInfo(distributedInfo, predicates);
    EXPECT_EQ(E_NOT_SUPPORT_NEW, ret);
    EXPECT_EQ(-1, result);
}

/**
 * @tc.name: UpdateDistributedInfo_Test_003
 * @tc.desc: Abnormal testCase of UpdateDistributedInfo fail service null
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, UpdateDistributedInfo_Test_003, TestSize.Level2)
{
    auto mockRdbService = nullptr;
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    config.SetRegisterInfo(RegisterType::STORE_OBSERVER, true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    OHOS::DistributedRdb::DistributedInfo distributedInfo;
    distributedInfo.oriDevice = "test";
    AbsRdbPredicates predicates("test");
    auto [ret, result] = store->UpdateDistributedInfo(distributedInfo, predicates);
    EXPECT_EQ(E_ERROR, ret);
    EXPECT_EQ(-1, result);
}

/**
 * @tc.name: UpdateDistributedInfo_Test_004
 * @tc.desc: Abnormal testCase of UpdateDistributedInfo fail service E_SERVICE_NOT_FOUND
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, UpdateDistributedInfo_Test_004, TestSize.Level2)
{
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_))
        .WillRepeatedly(Return(std::make_pair(E_SERVICE_NOT_FOUND, mockRdbService)));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    config.SetRegisterInfo(RegisterType::STORE_OBSERVER, true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    OHOS::DistributedRdb::DistributedInfo distributedInfo;
    distributedInfo.oriDevice = "test";
    AbsRdbPredicates predicates("test");
    auto [ret, result] = store->UpdateDistributedInfo(distributedInfo, predicates);
    EXPECT_EQ(E_SERVICE_NOT_FOUND, ret);
    EXPECT_EQ(-1, result);
}

/**
 * @tc.name: UpdateDistributedInfo_Test_005
 * @tc.desc: Abnormal testCase of UpdateDistributedInfo fail ObtainUuid return RDB_NON_SYSTEM_APP
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, UpdateDistributedInfo_Test_005, TestSize.Level2)
{
    std::vector<std::string> uuids;
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));
    EXPECT_CALL(*mockRdbService, ObtainUuid(_, _))
        .WillOnce(Return(std::make_pair(RdbStatus::RDB_NON_SYSTEM_APP, uuids)));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    config.SetRegisterInfo(RegisterType::STORE_OBSERVER, true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    OHOS::DistributedRdb::DistributedInfo distributedInfo;
    distributedInfo.oriDevice = "test";
    AbsRdbPredicates predicates("test");
    auto [ret, result] = store->UpdateDistributedInfo(distributedInfo, predicates);
    EXPECT_EQ(SqliteUtils::ConvertRdbStatusNative(RdbStatus::RDB_NON_SYSTEM_APP), ret);
    EXPECT_EQ(-1, result);
}

/**
 * @tc.name: UpdateDistributedInfo_Test_006
 * @tc.desc: Abnormal testCase of UpdateDistributedInfo fail uuids is empty
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, UpdateDistributedInfo_Test_006, TestSize.Level2)
{
    std::vector<std::string> uuids;
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));
    EXPECT_CALL(*mockRdbService, ObtainUuid(_, _)).WillOnce(Return(std::make_pair(E_OK, uuids)));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    config.SetRegisterInfo(RegisterType::STORE_OBSERVER, true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    OHOS::DistributedRdb::DistributedInfo distributedInfo;
    distributedInfo.oriDevice = "test";
    AbsRdbPredicates predicates("test");
    predicates.NotEqualTo(OHOS::DistributedRdb::DistributedField::ORIGIN_ORIDEVICE, "test");
    auto [ret, result] = store->UpdateDistributedInfo(distributedInfo, predicates);
    EXPECT_EQ(E_INVALID_ARGS, ret);
    EXPECT_EQ(-1, result);
}

/**
 * @tc.name: UpdateDistributedInfo_Test_007
 * @tc.desc: Abnormal testCase of UpdateDistributedInfo fail uuids length is 2
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, UpdateDistributedInfo_Test_007, TestSize.Level2)
{
    std::vector<std::string> uuids;
    uuids.push_back("test1");
    uuids.push_back("test2");
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));
    EXPECT_CALL(*mockRdbService, ObtainUuid(_, _)).WillOnce(Return(std::make_pair(E_OK, uuids)));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    config.SetRegisterInfo(RegisterType::STORE_OBSERVER, true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    OHOS::DistributedRdb::DistributedInfo distributedInfo;
    distributedInfo.oriDevice = "test";
    AbsRdbPredicates predicates("test");
    predicates.EqualTo(OHOS::DistributedRdb::DistributedField::ORIGIN_ORIDEVICE, "test");
    predicates.NotEqualTo(OHOS::DistributedRdb::DistributedField::ORIGIN_ORIDEVICE, "");
    auto [ret, result] = store->UpdateDistributedInfo(distributedInfo, predicates);
    EXPECT_EQ(E_INVALID_ARGS, ret);
    EXPECT_EQ(-1, result);
}

/**
 * @tc.name: UpdateDistributedInfo_EmptyUuid_Test_001
 * @tc.desc: Abnormal testCase of UpdateDistributedInfo fail the matched uuid is empty
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, UpdateDistributedInfo_EmptyUuid_Test_001, TestSize.Level2)
{
    std::vector<std::string> uuids{ "" };
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));
    EXPECT_CALL(*mockRdbService, ObtainUuid(_, _)).WillOnce(Return(std::make_pair(E_OK, uuids)));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    config.SetRegisterInfo(RegisterType::STORE_OBSERVER, true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    OHOS::DistributedRdb::DistributedInfo distributedInfo;
    distributedInfo.oriDevice = "test";
    AbsRdbPredicates predicates("test");
    auto [ret, result] = store->UpdateDistributedInfo(distributedInfo, predicates);
    EXPECT_EQ(E_INVALID_ARGS, ret);
    EXPECT_EQ(-1, result);
}

/**
 * @tc.name: UpdateDistributedInfo_Test_008
 * @tc.desc: Abnormal testCase of UpdateDistributedInfo fail flag is BUTT ORI_REMOTE
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, UpdateDistributedInfo_Test_008, TestSize.Level2)
{
    std::vector<std::string> uuids;
    uuids.push_back("test1");
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));
    EXPECT_CALL(*mockRdbService, ObtainUuid(_, _)).WillOnce(Return(std::make_pair(E_OK, uuids)));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    config.SetRegisterInfo(RegisterType::STORE_OBSERVER, true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    OHOS::DistributedRdb::DistributedInfo distributedInfo;
    AbsRdbPredicates predicates("test");
    predicates.EqualTo(OHOS::DistributedRdb::DistributedField::ORIGIN_ORIDEVICE, "");
    auto [ret, result] = store->UpdateDistributedInfo(distributedInfo, predicates);
    EXPECT_EQ(E_SQLITE_ERROR, ret);
    EXPECT_EQ(-1, result);
    distributedInfo.flag = OHOS::DistributedRdb::DistributedOrigin::BUTT;
    auto [ret1, result1] = store->UpdateDistributedInfo(distributedInfo, predicates);
    EXPECT_EQ(E_INVALID_ARGS, ret1);
    EXPECT_EQ(-1, result1);
    distributedInfo.flag = OHOS::DistributedRdb::DistributedOrigin::ORI_REMOTE;
    distributedInfo.oriDevice = "test";
    auto [ret2, result2] = store->UpdateDistributedInfo(distributedInfo, predicates);
    EXPECT_EQ(E_SQLITE_ERROR, ret2);
    EXPECT_EQ(-1, result2);
    distributedInfo.flag = OHOS::DistributedRdb::DistributedOrigin::ORI_REMOTE;
    distributedInfo.oriDevice = "";
    auto [ret3, result3] = store->UpdateDistributedInfo(distributedInfo, predicates);
    EXPECT_EQ(E_SQLITE_ERROR, ret3);
    EXPECT_EQ(-1, result3);
}

/**
 * @tc.name: UpdateDistributedInfo_Test_009
 * @tc.desc: Abnormal testCase of UpdateDistributedInfo fail table is empty
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, UpdateDistributedInfo_Test_009, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    config.SetRegisterInfo(RegisterType::STORE_OBSERVER, true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    OHOS::DistributedRdb::DistributedInfo distributedInfo;
    AbsRdbPredicates predicates("");
    auto [ret2, result2] = store->UpdateDistributedInfo(distributedInfo, predicates);
    EXPECT_EQ(E_INVALID_ARGS, ret2);
    EXPECT_EQ(-1, result2);
}

/**
 * @tc.name: Notify_Test_001
 * @tc.desc: Abnormal testCase of Notify
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, Notify_Test_001, TestSize.Level2)
{
    if (!IsUsingArkData()) {
        GTEST_SKIP() << "Current testcase is not compatible from current rdb";
    }
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_VECTOR);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::string event = "test";
    auto res = store->Notify(event);
    EXPECT_EQ(E_NOT_SUPPORT, res);
}

/**
 * @tc.name: Notify_Test_002
 * @tc.desc: Abnormal testCase of Notify
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, Notify_Test_002, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetStorageMode(StorageMode::MODE_MEMORY);
    config.SetDBType(DB_SQLITE);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::string event = "test";
    auto res = store->Notify(event);
    EXPECT_EQ(E_OK, res);
}

/**
 * @tc.name: Notify_Test_004
 * @tc.desc: Abnormal testCase of Notify
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, Notify_Test_004, TestSize.Level2)
{
    //mock client->NotifyChange(GetUri(event))
    auto dataObsMgrClient = std::make_shared<DataObsMgrClient>();
    EXPECT_CALL(*mockDataObsMgrClient, GetInstance()).WillOnce(Return(dataObsMgrClient));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::string event = "test";
    auto res = store->Notify(event);
    EXPECT_EQ(E_OK, res);
}

/**
 * @tc.name: SetSearchable_Test_001
 * @tc.desc: Abnormal testCase of SetSearchable
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, SetSearchable_Test_001, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetStorageMode(StorageMode::MODE_MEMORY);
    config.SetDBType(DB_SQLITE);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    auto res = store->SetSearchable(true);
    EXPECT_EQ(E_NOT_SUPPORT, res);
}

/**
 * @tc.name: SetSearchable_Test_002
 * @tc.desc: Abnormal testCase of SetSearchable
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, SetSearchable_Test_002, TestSize.Level2)
{
    if (!IsUsingArkData()) {
        GTEST_SKIP() << "Current testcase is not compatible from current rdb";
    }
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_VECTOR);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    auto res = store->SetSearchable(true);
    EXPECT_EQ(E_NOT_SUPPORT, res);
}

/**
 * @tc.name: RequestFullDataDonation_Test_001
 * @tc.desc: Memory rdb returns E_NOT_SUPPORT_NEW
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RequestFullDataDonation_Test_001, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetStorageMode(StorageMode::MODE_MEMORY);
    config.SetDBType(DB_SQLITE);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::vector<std::string> tables = { "employee" };
    auto res = store->RequestFullDataDonation(tables);
    EXPECT_EQ(E_NOT_SUPPORT_NEW, res);
}

/**
 * @tc.name: RequestFullDataDonation_Test_002
 * @tc.desc: Vector db returns E_NOT_SUPPORT_NEW
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RequestFullDataDonation_Test_002, TestSize.Level2)
{
    if (!IsUsingArkData()) {
        GTEST_SKIP() << "Current testcase is not compatible from current rdb";
    }
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_VECTOR);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::vector<std::string> tables = { "employee" };
    auto res = store->RequestFullDataDonation(tables);
    EXPECT_EQ(E_NOT_SUPPORT_NEW, res);
}

/**
 * @tc.name: RequestFullDataDonation_Test_003
 * @tc.desc: Read-only db returns E_NOT_SUPPORT_NEW
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RequestFullDataDonation_Test_003, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    store->ExecuteSql(RdbStoreImplConditionTestOpenCallback::createTableTest);
    store = nullptr;
    RdbHelper::ClearCache();
    config.SetReadOnly(true);
    store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "ROstore is null";
    std::vector<std::string> tables = { "employee" };
    auto res = store->RequestFullDataDonation(tables);
    EXPECT_EQ(E_NOT_SUPPORT_NEW, res);
}

/**
 * @tc.name: RequestFullDataDonation_Test_004
 * @tc.desc: Service unavailable returns error code
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RequestFullDataDonation_Test_004, TestSize.Level2)
{
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_ERROR, nullptr)));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::vector<std::string> tables = { "employee" };
    auto res = store->RequestFullDataDonation(tables);
    EXPECT_EQ(E_ERROR, res);
}

/**
 * @tc.name: RequestFullDataDonation_Test_005
 * @tc.desc: Service returns E_OK
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RequestFullDataDonation_Test_005, TestSize.Level2)
{
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));
    EXPECT_CALL(*mockRdbService, RequestFullDataDonation(_, _)).WillOnce(Return(E_OK));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::vector<std::string> tables = { "employee" };
    auto res = store->RequestFullDataDonation(tables);
    EXPECT_EQ(E_OK, res);
}

/**
 * @tc.name: RequestFullDataDonation_Test_006
 * @tc.desc: Service returns error, expect error propagated
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RequestFullDataDonation_Test_006, TestSize.Level2)
{
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));
    EXPECT_CALL(*mockRdbService, RequestFullDataDonation(_, _)).WillOnce(Return(E_DB_NOT_EXIST));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::vector<std::string> tables = { "employee" };
    auto res = store->RequestFullDataDonation(tables);
    EXPECT_EQ(E_DB_NOT_EXIST, res);
}

/**
 * @tc.name: IsProxy_SkipAcl_Test_001
 * @tc.desc: When IsProxy returns false (service process), ACL should be skipped even for searchable store
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, IsProxy_SkipAcl_Test_001, TestSize.Level2)
{
    constexpr int32_t serviceGid = 3012;
    EXPECT_CALL(*mockRdbManagerImpl, IsProxy()).WillRepeatedly(Return(false));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetBundleName("com.example.distributed.rdb");
    config.SetSearchable(true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    EXPECT_EQ(false, SqliteUtils::HasAccessAcl(RdbStoreImplConditionTest::databaseName, serviceGid));
    RdbHelper::DeleteRdbStore(RdbStoreImplConditionTest::databaseName);
}

/**
 * @tc.name: RegisterAutoSyncCallback_Test_001
 * @tc.desc: Abnormal testCase of RegisterAutoSyncCallback
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RegisterAutoSyncCallback_Test_001, TestSize.Level2)
{
    if (!IsUsingArkData()) {
        GTEST_SKIP() << "Current testcase is not compatible from current rdb";
    }
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_VECTOR);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::shared_ptr<DetailProgressObserver> observer;
    auto res = store->RegisterAutoSyncCallback(observer);
    EXPECT_EQ(E_NOT_SUPPORT, res);
}

/**
 * @tc.name: RegisterAutoSyncCallback_Test_002
 * @tc.desc: Abnormal testCase of RegisterAutoSyncCallback
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RegisterAutoSyncCallback_Test_002, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetStorageMode(StorageMode::MODE_MEMORY);
    config.SetDBType(DB_SQLITE);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::shared_ptr<DetailProgressObserver> observer;
    auto res = store->RegisterAutoSyncCallback(observer);
    EXPECT_EQ(E_NOT_SUPPORT, res);
}

/**
 * @tc.name: RegisterAutoSyncCallback_Test_003
 * @tc.desc: Abnormal testCase of RegisterAutoSyncCallback
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RegisterAutoSyncCallback_Test_003, TestSize.Level2)
{
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_ERROR, nullptr)));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::shared_ptr<DetailProgressObserver> observer;
    auto res = store->RegisterAutoSyncCallback(observer);
    EXPECT_EQ(E_ERROR, res);
}

/**
 * @tc.name: UnregisterAutoSyncCallback_Test_001
 * @tc.desc: Abnormal testCase of UnregisterAutoSyncCallback
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, UnregisterAutoSyncCallback_Test_001, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetStorageMode(StorageMode::MODE_MEMORY);
    config.SetDBType(DB_SQLITE);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::shared_ptr<DetailProgressObserver> observer;
    auto res = store->UnregisterAutoSyncCallback(observer);
    EXPECT_EQ(E_NOT_SUPPORT, res);
}

/**
 * @tc.name: UnregisterAutoSyncCallback_Test_002
 * @tc.desc: Abnormal testCase of UnregisterAutoSyncCallback
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, UnregisterAutoSyncCallback_Test_002, TestSize.Level2)
{
    if (!IsUsingArkData()) {
        GTEST_SKIP() << "Current testcase is not compatible from current rdb";
    }
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_VECTOR);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::shared_ptr<DetailProgressObserver> observer;
    auto res = store->UnregisterAutoSyncCallback(observer);
    EXPECT_EQ(E_NOT_SUPPORT, res);
}

/**
 * @tc.name: UnregisterAutoSyncCallback_Test_003
 * @tc.desc: Abnormal testCase of UnregisterAutoSyncCallback
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, UnregisterAutoSyncCallback_Test_003, TestSize.Level2)
{
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_ERROR, nullptr)));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::shared_ptr<DetailProgressObserver> observer;
    auto res = store->UnregisterAutoSyncCallback(observer);
    EXPECT_EQ(E_ERROR, res);
}

/**
 * @tc.name: RegisterDataChangeCallback_Test_001
 * @tc.desc: Abnormal testCase of RegisterDataChangeCallback
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RegisterDataChangeCallback_Test_001, TestSize.Level2)
{
    if (!IsUsingArkData()) {
        GTEST_SKIP() << "Current testcase is not compatible from current rdb";
    }
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_VECTOR);
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    storeImpl->connectionPool_ = nullptr;
    auto res = storeImpl->RegisterDataChangeCallback();
    EXPECT_EQ(E_ALREADY_CLOSED, res);
}

/**
 * @tc.name: GetStatementNullWithOk_Test_001
 * @tc.desc: GetStatement reports E_ERROR when CreateStatement reports
 *           success but no statement, exercising the defensive guard.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, GetStatementNullWithOk_Test_001, TestSize.Level2)
{
    RdbStoreImpl store{ RdbStoreConfig(databaseName) };
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _))
        .WillOnce(Return(std::make_pair(E_OK, nullptr)))
        .WillOnce(Return(std::make_pair(E_SQLITE_IOERR, mockStatement)));
    EXPECT_CALL(*mockConnection, GetLastErrorMsg()).Times(2).WillRepeatedly(Return("prepare failed"));
    auto missing = store.GetStatement("SELECT 1", mockConnection);
    EXPECT_EQ(missing.second, nullptr);
    EXPECT_EQ(missing.first.code, E_ERROR);
    EXPECT_EQ(missing.first.msg, "prepare failed");
    auto failed = store.GetStatement("SELECT 1", mockConnection);
    EXPECT_EQ(failed.second, nullptr);
    EXPECT_EQ(failed.first.code, E_SQLITE_IOERR);
    EXPECT_EQ(failed.first.msg, "prepare failed");
}

/**
 * @tc.name: ModifyLockStatus_Test_001
 * @tc.desc: Abnormal testCase of ModifyLockStatus
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, ModifyLockStatusk_Test_001, TestSize.Level2)
{
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    store = nullptr;
    store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    config.SetReadOnly(true);
    AbsRdbPredicates predicates("");
    auto res = store->ModifyLockStatus(predicates, false);
    EXPECT_EQ(E_EMPTY_TABLE_NAME, res);
}

/**
 * @tc.name: ModifyLockStatus_Test_002
 * @tc.desc: Abnormal testCase of ModifyLockStatus
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, ModifyLockStatusk_Test_002, TestSize.Level2)
{
    if (!IsUsingArkData()) {
        GTEST_SKIP() << "Current testcase is not compatible from current rdb";
    }
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_VECTOR);
    config.SetReadOnly(true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    AbsRdbPredicates predicates("");
    auto res = store->ModifyLockStatus(predicates, false);
    EXPECT_EQ(E_NOT_SUPPORT, res);
}

/**
 * @tc.name: ModifyLockStatus_Test_003
 * @tc.desc: Abnormal testCase of ModifyLockStatus
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, ModifyLockStatusk_Test_003, TestSize.Level2)
{
    if (!IsUsingArkData()) {
        GTEST_SKIP() << "Current testcase is not compatible from current rdb";
    }
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_VECTOR);
    config.SetReadOnly(false);
    config.SetIsVector(true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    AbsRdbPredicates predicates("");
    auto res = store->ModifyLockStatus(predicates, false);
    EXPECT_EQ(E_NOT_SUPPORT, res);
}

/**
 * @tc.name: ModifyLockStatus_Test_004
 * @tc.desc: Abnormal testCase of ModifyLockStatus
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, ModifyLockStatusk_Test_004, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetStorageMode(StorageMode::MODE_MEMORY);
    config.SetDBType(DB_SQLITE);
    config.SetReadOnly(false);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    AbsRdbPredicates predicates("");
    auto res = store->ModifyLockStatus(predicates, false);
    EXPECT_EQ(E_NOT_SUPPORT, res);
}

/**
 * @tc.name: ModifyLockStatus_Test_005
 * @tc.desc: Abnormal testCase of ModifyLockStatus
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, ModifyLockStatusk_Test_005, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    config.SetReadOnly(false);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    AbsRdbPredicates predicates("");
    auto res = store->ModifyLockStatus(predicates, false);
    EXPECT_EQ(E_EMPTY_TABLE_NAME, res);
}

/**
 * @tc.name: ModifyLockStatus_Test_006
 * @tc.desc: Abnormal testCase of ModifyLockStatus
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, ModifyLockStatusk_Test_006, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    config.SetReadOnly(false);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    AbsRdbPredicates predicates("test");
    auto res = store->ModifyLockStatus(predicates, false);
    EXPECT_EQ(E_NO_ROW_IN_QUERY, res);
}

/**
 * @tc.name: ModifyLockStatus_Test_007
 * @tc.desc: Abnormal testCase of ModifyLockStatus
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, ModifyLockStatusk_Test_007, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    config.SetReadOnly(false);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    AbsRdbPredicates predicates("test");
    auto res = store->ModifyLockStatus(predicates, false);
    EXPECT_EQ(E_NO_ROW_IN_QUERY, res);
}

/**
 * @tc.name: LockCloudContainer_Test_001
 * @tc.desc: Abnormal testCase of LockCloudContainer
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, LockCloudContainer_Test_001, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetStorageMode(StorageMode::MODE_MEMORY);
    config.SetDBType(DB_SQLITE);
    config.SetReadOnly(false);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    auto res1 = store->LockCloudContainer();
    EXPECT_EQ(E_NOT_SUPPORT, res1.first);
    auto res2 = store->UnlockCloudContainer();
    EXPECT_EQ(E_NOT_SUPPORT, res2);
}

/**
 * @tc.name: LockCloudContainer_Test_002
 * @tc.desc: Abnormal testCase of LockCloudContainer
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, LockCloudContainer_Test_002, TestSize.Level2)
{
    if (!IsUsingArkData()) {
        GTEST_SKIP() << "Current testcase is not compatible from current rdb";
    }
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_VECTOR);
    config.SetReadOnly(false);
    config.SetIsVector(true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    auto res1 = store->LockCloudContainer();
    EXPECT_EQ(E_NOT_SUPPORT, res1.first);
    auto res2 = store->UnlockCloudContainer();
    EXPECT_EQ(E_NOT_SUPPORT, res2);
}

/**
 * @tc.name: LockCloudContainer_Test_003
 * @tc.desc: Abnormal testCase of LockCloudContainer
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, LockCloudContainer_Test_003, TestSize.Level2)
{
    if (!IsUsingArkData()) {
        GTEST_SKIP() << "Current testcase is not compatible from current rdb";
    }
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_VECTOR);
    config.SetReadOnly(true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    auto res1 = store->LockCloudContainer();
    EXPECT_EQ(E_NOT_SUPPORT, res1.first);
    auto res2 = store->UnlockCloudContainer();
    EXPECT_EQ(E_NOT_SUPPORT, res2);
}

/**
 * @tc.name: LockCloudContainer_Test_004
 * @tc.desc: Abnormal testCase of LockCloudContainer
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, LockCloudContainer_Test_004, TestSize.Level2)
{
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    store = nullptr;
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    config.SetReadOnly(true);
    store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    auto res1 = store->LockCloudContainer();
    EXPECT_EQ(E_NOT_SUPPORT, res1.first);
    auto res2 = store->UnlockCloudContainer();
    EXPECT_EQ(E_NOT_SUPPORT, res2);
}

/**
 * @tc.name: LockCloudContainer_Test_005
 * @tc.desc: Abnormal testCase of LockCloudContainer
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, LockCloudContainer_Test_005, TestSize.Level2)
{
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_NOT_SUPPORT, nullptr)));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    config.SetReadOnly(false);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    auto res1 = store->LockCloudContainer();
    EXPECT_EQ(E_NOT_SUPPORT, res1.first);
    auto res2 = store->UnlockCloudContainer();
    EXPECT_EQ(E_NOT_SUPPORT, res2);
}

/**
 * @tc.name: Vector_Test_001
 * @tc.desc: Abnormal testCase of VectorDB
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, Vector_Test_001, TestSize.Level2)
{
    if (!IsUsingArkData()) {
        GTEST_SKIP() << "Current testcase is not compatible from current rdb";
    }
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetDBType(DB_VECTOR);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    const std::string sql;
    const ValueObjects bindArgs;
    auto res1 = store->QuerySql(sql, bindArgs);
    ASSERT_EQ(nullptr, res1);
    const AbsRdbPredicates predicates("test");
    int64_t outValue;
    std::string valueString;
    auto res2 = store->Count(outValue, predicates);
    EXPECT_EQ(E_NOT_SUPPORT, res2);
    auto res3 = store->ExecuteAndGetString(valueString, sql, bindArgs);
    EXPECT_EQ(E_NOT_SUPPORT, res3);
}

/**
 * @tc.name: ExecuteForChangedRowCount_Test_001
 * @tc.desc: Abnormal testCase of ExecuteForChangedRowCount
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, ExecuteForChangedRowCount_Test_001, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    store = nullptr;
    config.SetDBType(DB_SQLITE);
    config.SetReadOnly(true);
    store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    int64_t outValue;
    const std::string sql;
    const ValueObjects bindArgs;
    auto res = store->ExecuteForChangedRowCount(outValue, sql, bindArgs);
    EXPECT_EQ(E_NOT_SUPPORT, res);
}

/**
 * @tc.name: ExecuteForChangedRowCount_Test_002
 * @tc.desc: Abnormal testCase of ExecuteForChangedRowCount
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, ExecuteForChangedRowCount_Test_002, TestSize.Level2)
{
    if (!IsUsingArkData()) {
        GTEST_SKIP() << "Current testcase is not compatible from current rdb";
    }
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetDBType(DB_VECTOR);
    config.SetReadOnly(true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    int64_t outValue;
    const std::string sql;
    const ValueObjects bindArgs;
    auto res = store->ExecuteForChangedRowCount(outValue, sql, bindArgs);
    EXPECT_EQ(E_NOT_SUPPORT, res);
}

/**
 * @tc.name: ExecuteForChangedRowCount_Test_003
 * @tc.desc: Abnormal testCase of ExecuteForChangedRowCount
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, ExecuteForChangedRowCount_Test_003, TestSize.Level2)
{
    if (!IsUsingArkData()) {
        GTEST_SKIP() << "Current testcase is not compatible from current rdb";
    }
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetDBType(DB_VECTOR);
    config.SetReadOnly(false);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    int64_t outValue;
    const std::string sql;
    const ValueObjects bindArgs;
    auto res = store->ExecuteForChangedRowCount(outValue, sql, bindArgs);
    EXPECT_EQ(E_NOT_SUPPORT, res);
}

/**
 * @tc.name: SetDefaultEncryptSql_Test_001
 * @tc.desc: Abnormal testCase of SetDefaultEncryptSql
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, SetDefaultEncryptSql_Test_001, TestSize.Level2)
{
    EXPECT_CALL(*mockStatement, Prepare(_)).WillOnce(Return(E_ERROR));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    const std::string sql = "SELECT * FROM employee";
    auto res = storeImpl->SetDefaultEncryptSql(mockStatement, sql, config);
    EXPECT_EQ(E_ERROR, res.code);
}

/**
 * @tc.name: SetDefaultEncryptSql_Test_002
 * @tc.desc: Abnormal testCase of SetDefaultEncryptSql
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, SetDefaultEncryptSql_Test_002, TestSize.Level2)
{
    std::vector<ValueObject> args;
    EXPECT_CALL(*mockStatement, Prepare(_)).WillOnce(Return(E_OK));
    EXPECT_CALL(*mockStatement, Execute(args)).WillOnce(Return(E_SQLITE_BUSY));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    const std::string sql = "SELECT * FROM employee";
    auto res = storeImpl->SetDefaultEncryptSql(mockStatement, sql, config);
    EXPECT_EQ(E_SQLITE_BUSY, res.code);
}

/**
 * @tc.name: SetDefaultEncryptAlgo_Test_001
 * @tc.desc: Abnormal testCase of SetDefaultEncryptAlgo
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, SetDefaultEncryptAlgo_Test_001, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    auto res = storeImpl->SetDefaultEncryptAlgo(nullptr, config);
    EXPECT_EQ(E_DATABASE_BUSY, res.code);
}

/**
 * @tc.name: SetDefaultEncryptAlgo_Test_002
 * @tc.desc: Abnormal testCase of SetDefaultEncryptAlgo
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, SetDefaultEncryptAlgo_Test_002, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    RdbStoreConfig::CryptoParam cryptoParam;
    config.SetCryptoParam(cryptoParam);
    config.SetIter(-1);
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    auto res = storeImpl->SetDefaultEncryptAlgo(mockConnection, config);
    EXPECT_EQ(E_INVALID_ARGS, res.code);
}

/**
 * @tc.name: SetDefaultEncryptAlgo_Test_003
 * @tc.desc: Abnormal testCase of SetDefaultEncryptAlgo
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, SetDefaultEncryptAlgo_Test_003, TestSize.Level2)
{
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_OK, mockStatement)));
    EXPECT_CALL(*mockStatement, Prepare(_)).WillOnce(Return(E_ERROR));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    RdbStoreConfig::CryptoParam cryptoParam;
    config.SetCryptoParam(cryptoParam);
    config.SetIter(1);
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    auto res = storeImpl->SetDefaultEncryptAlgo(mockConnection, config);
    EXPECT_EQ(E_ERROR, res.code);
}

/**
 * @tc.name: SetDefaultEncryptAlgo_Test_004
 * @tc.desc: Abnormal testCase of SetDefaultEncryptAlgo
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, SetDefaultEncryptAlgo_Test_004, TestSize.Level2)
{
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_OK, mockStatement)));
    std::vector<ValueObject> args;
    EXPECT_CALL(*mockStatement, Prepare(_)).WillOnce(Return(E_OK)).WillOnce(Return(E_ERROR));
    EXPECT_CALL(*mockStatement, Execute(args)).WillOnce(Return(E_OK));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    RdbStoreConfig::CryptoParam cryptoParam;
    config.SetCryptoParam(cryptoParam);
    config.SetIter(1);
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    auto res = storeImpl->SetDefaultEncryptAlgo(mockConnection, config);
    EXPECT_EQ(E_ERROR, res.code);
}

/**
 * @tc.name: SetDefaultEncryptAlgo_Test_005
 * @tc.desc: Abnormal testCase of SetDefaultEncryptAlgo
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, SetDefaultEncryptAlgo_Test_005, TestSize.Level2)
{
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_OK, mockStatement)));
    std::vector<ValueObject> args;
    EXPECT_CALL(*mockStatement, Prepare(_)).WillOnce(Return(E_OK)).WillOnce(Return(E_OK)).WillOnce(Return(E_ERROR));
    EXPECT_CALL(*mockStatement, Execute(args)).WillOnce(Return(E_OK)).WillOnce(Return(E_OK));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    RdbStoreConfig::CryptoParam cryptoParam;
    config.SetCryptoParam(cryptoParam);
    config.SetIter(1);
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    auto res = storeImpl->SetDefaultEncryptAlgo(mockConnection, config);
    EXPECT_EQ(E_ERROR, res.code);
}

/**
 * @tc.name: SetDefaultEncryptAlgo_Test_006
 * @tc.desc: Abnormal testCase of SetDefaultEncryptAlgo
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, SetDefaultEncryptAlgo_Test_006, TestSize.Level2)
{
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_OK, mockStatement)));
    std::vector<ValueObject> args;
    EXPECT_CALL(*mockStatement, Prepare(_))
        .WillOnce(Return(E_OK))
        .WillOnce(Return(E_OK))
        .WillOnce(Return(E_OK))
        .WillOnce(Return(E_ERROR));
    EXPECT_CALL(*mockStatement, Execute(args)).WillOnce(Return(E_OK)).WillOnce(Return(E_OK)).WillOnce(Return(E_OK));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    RdbStoreConfig::CryptoParam cryptoParam;
    config.SetCryptoParam(cryptoParam);
    config.SetIter(1);
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    auto res = storeImpl->SetDefaultEncryptAlgo(mockConnection, config);
    EXPECT_EQ(E_ERROR, res.code);
}

/**
 * @tc.name: Backup_Test_001
 * @tc.desc: Abnormal testCase of Backup
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, Backup_Test_001, TestSize.Level2)
{
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetReadOnly(false);
    config.SetHaMode(HAMode::SINGLE);
    config.SetIter(1);
    config.SetEncryptStatus(true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::vector<uint8_t> encryptKey;
    auto res = store->Backup(RdbStoreImplConditionTest::databaseBackupName, encryptKey);
    EXPECT_EQ(E_OK, res);
}

/**
 * @tc.name: Backup_Test_002
 * @tc.desc: Abnormal testCase of Backup
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, Backup_Test_002, TestSize.Level2)
{
    std::vector<ValueObject> args;
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetReadOnly(false);
    config.SetHaMode(HAMode::SINGLE);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::vector<uint8_t> encryptKey;
    auto res = store->Backup(RdbStoreImplConditionTest::databaseBackupName, encryptKey);
    EXPECT_EQ(E_OK, res);
}

/**
 * @tc.name: DumpStack_ManualTriggerBackup_NotifyRetag_001
 * @tc.desc: MANUAL_TRIGGER + dump-stack flag: the slave files are created by the manual
 *   Backup (they did not exist at open time, so AfterOpen skipped slave tagging); the
 *   backup must notify the service (Enable) to re-tag the newly created slave files.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, DumpStack_ManualTriggerBackup_NotifyRetag_001, TestSize.Level2)
{
    const std::string dbPath = RDB_TEST_PATH + "dump_stack_manual_trigger_mock.db";
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_))
        .WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));
    EXPECT_CALL(*mockRdbService, AfterOpen(_)).WillRepeatedly(Return(RDB_OK));
    // Exactly one re-tag notification: emitted after the slave backup succeeds.
    EXPECT_CALL(*mockRdbService, Enable(_)).Times(1);

    RdbStoreConfig config(dbPath);
    config.SetHaMode(HAMode::MANUAL_TRIGGER);
    config.EnableDumpStackOnFileDeletion(true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";

    // Empty path routes to the master-slave backup, creating the slave db/wal/shm.
    auto res = store->Backup(std::string(""), {});
    EXPECT_EQ(E_OK, res);

    store = nullptr;
    RdbHelper::ClearCache();
    RdbHelper::DeleteRdbStore(dbPath);
    RdbHelper::DeleteRdbStore(SqliteUtils::GetSlavePath(config));
}

/**
 * @tc.name: DumpStack_ManualTriggerBackup_NotifyRetag_002
 * @tc.desc: MANUAL_TRIGGER without the dump-stack flag: the manual backup must not notify
 *   the service to re-tag (legacy behavior, no extra IPC).
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, DumpStack_ManualTriggerBackup_NotifyRetag_002, TestSize.Level2)
{
    const std::string dbPath = RDB_TEST_PATH + "dump_stack_manual_trigger_mock_off.db";
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_))
        .WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));
    EXPECT_CALL(*mockRdbService, AfterOpen(_)).WillRepeatedly(Return(RDB_OK));
    EXPECT_CALL(*mockRdbService, Enable(_)).Times(0);

    RdbStoreConfig config(dbPath);
    config.SetHaMode(HAMode::MANUAL_TRIGGER);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";

    auto res = store->Backup(std::string(""), {});
    EXPECT_EQ(E_OK, res);

    store = nullptr;
    RdbHelper::ClearCache();
    RdbHelper::DeleteRdbStore(dbPath);
    RdbHelper::DeleteRdbStore(SqliteUtils::GetSlavePath(config));
}

/**
 * @tc.name: Attach_Test_001
 * @tc.desc: Abnormal testCase of Attach
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, Attach_Test_001, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetEncryptStatus(true);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    RdbStoreConfig config1(RdbStoreImplConditionTest::databaseName);
    config1.SetReadOnly(false);
    config1.SetDBType(DB_SQLITE);
    config1.SetHaMode(HAMode::SINGLE);
    config1.SetStorageMode(StorageMode::MODE_DISK);
    config1.SetEncryptStatus(false);
    auto res = store->Attach(config1, "test", 0);
    EXPECT_EQ(E_NOT_SUPPORT, res.first);
}

/**
 * @tc.name: ExecuteByTrxId_Test_001
 * @tc.desc: Abnormal testCase of ExecuteByTrxId
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, ExecuteByTrxId_Test_001, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetIsVector(true);
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    std::vector<ValueObject> bindArgs;
    auto res = storeImpl->ExecuteByTrxId("sql", 0, false);
    EXPECT_EQ(E_INVALID_ARGS, res.code);
}

/**
 * @tc.name: ExecuteByTrxId_Test_002
 * @tc.desc: Abnormal testCase of ExecuteByTrxId
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, ExecuteByTrxId_Test_002, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetIsVector(true);
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    std::vector<ValueObject> bindArgs;
    auto res = storeImpl->ExecuteByTrxId("sql", 1, false);
    EXPECT_EQ(E_INVALID_ARGS, res.code);
}

/**
 * @tc.name: Restore_Test_001
 * @tc.desc: Abnormal testCase of Restore
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, Restore_Test_001, TestSize.Level2)
{
    std::vector<uint8_t> newKey;
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(true);
    config.SetStorageMode(StorageMode::MODE_MEMORY);
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    auto res = storeImpl->Restore("test.db", newKey);
    EXPECT_EQ(E_NOT_SUPPORT, res);
}

/**
 * @tc.name: Restore_Test_002
 * @tc.desc: Abnormal testCase of Restore
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, Restore_Test_002, TestSize.Level2)
{
    std::vector<uint8_t> newKey;
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(false);
    config.SetStorageMode(StorageMode::MODE_MEMORY);
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    auto res = storeImpl->Restore("test.db", newKey);
    EXPECT_EQ(E_NOT_SUPPORT, res);
}

/**
 * @tc.name: Restore_Test_003
 * @tc.desc: Abnormal testCase of Restore
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, Restore_Test_003, TestSize.Level2)
{
    std::vector<uint8_t> newKey;
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetReadOnly(true);
    config.SetStorageMode(StorageMode::MODE_DISK);
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    auto res = storeImpl->Restore("test.db", newKey);
    EXPECT_EQ(E_NOT_SUPPORT, res);
}

/**
 * @tc.name: GetStatement_Test_001
 * @tc.desc: Abnormal testCase of GetStatement
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, GetStatement_Test_001, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    const std::string sql = "ATTACH DATABASE 'database.db';";
    auto res = storeImpl->GetStatement(sql, nullptr);
    EXPECT_EQ(E_DATABASE_BUSY, res.first.code);
}

/**
 * @tc.name: InterruptBackup_Test_001
 * @tc.desc: Abnormal testCase of InterruptBackup
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, InterruptBackup_Test_001, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetHaMode(HAMode::SINGLE);
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    auto res = storeImpl->InterruptBackup();
    EXPECT_EQ(E_NOT_SUPPORT, res);
}

/**
 * @tc.name: InterruptBackup_Test_003
 * @tc.desc: Abnormal testCase of InterruptBackup
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, InterruptBackup_Test_003, TestSize.Level2)
{
    int errCode = E_OK;
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetHaMode(HAMode::MANUAL_TRIGGER);
    RdbStoreImplConditionTestOpenCallback helper;
    auto store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr);
    ASSERT_EQ(errCode, E_OK);
    auto storeImpl = std::static_pointer_cast<RdbStoreImpl>(store);
    *(storeImpl->slaveStatus_) = BACKING_UP;
    auto res = storeImpl->InterruptBackup();
    EXPECT_EQ(E_OK, res);
    store = nullptr;
    RdbHelper::DeleteRdbStore(RdbStoreImplConditionTest::databaseName);
}

/**
 * @tc.name: GetBackupStatus_Test_001
 * @tc.desc: Abnormal testCase of GetBackupStatus
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, GetBackupStatus_Test_001, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetHaMode(HAMode::SINGLE);
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    auto res = storeImpl->GetBackupStatus();
    EXPECT_EQ(UNDEFINED, res);
}

/**
 * @tc.name: GetBackupStatus_Test_002
 * @tc.desc: Abnormal testCase of GetBackupStatus
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, GetBackupStatus_Test_002, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetHaMode(HAMode::MANUAL_TRIGGER);
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    *(storeImpl->slaveStatus_) = BACKING_UP;
    auto res = storeImpl->GetBackupStatus();
    EXPECT_EQ(BACKING_UP, res);
}

/**
 * @tc.name: CleanDirtyLog_Test_001
 * @tc.desc: Abnormal testCase of CleanDirtyLog
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, CleanDirtyLog_Test_001, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetStorageMode(StorageMode::MODE_MEMORY);
    config.SetDBType(DB_SQLITE);
    config.SetReadOnly(false);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    uint64_t cursor = 0;
    auto res = store->CleanDirtyLog("test", cursor);
    EXPECT_EQ(E_NOT_SUPPORT, res);
}

/**
 * @tc.name: CleanDirtyLog_Test_002
 * @tc.desc: Abnormal testCase of CleanDirtyLog
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, CleanDirtyLog_Test_002, TestSize.Level2)
{
    if (!IsUsingArkData()) {
        GTEST_SKIP() << "Current testcase is not compatible from current rdb";
    }
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_VECTOR);
    config.SetReadOnly(false);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    uint64_t cursor = 0;
    auto res = store->CleanDirtyLog("test", cursor);
    EXPECT_EQ(E_NOT_SUPPORT, res);
}

/**
 * @tc.name: CleanDirtyLog_Test_004
 * @tc.desc: Abnormal testCase of CleanDirtyLog
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, CleanDirtyLog_Test_004, TestSize.Level2)
{
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    store = nullptr;
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    config.SetReadOnly(true);
    store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    uint64_t cursor = 0;
    auto res = store->CleanDirtyLog("test", cursor);
    EXPECT_EQ(E_NOT_SUPPORT, res);
}

/**
 * @tc.name: ArchiveSyncedData_Test_001
 * @tc.desc: Abnormal testCase of ArchiveSyncedData, memory db not support
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, ArchiveSyncedData_Test_001, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetStorageMode(StorageMode::MODE_MEMORY);
    config.SetDBType(DB_SQLITE);
    config.SetReadOnly(false);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    uint64_t cursor = 0;
    auto res = store->ArchiveSyncedData("test", cursor);
    EXPECT_EQ(E_NOT_SUPPORT, res);
}

/**
 * @tc.name: ArchiveSyncedData_Test_002
 * @tc.desc: Abnormal testCase of ArchiveSyncedData, vector db not support
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, ArchiveSyncedData_Test_002, TestSize.Level2)
{
    if (!IsUsingArkData()) {
        GTEST_SKIP() << "Current testcase is not compatible from current rdb";
    }
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_VECTOR);
    config.SetReadOnly(false);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    uint64_t cursor = 0;
    auto res = store->ArchiveSyncedData("test", cursor);
    EXPECT_EQ(E_NOT_SUPPORT, res);
}

/**
 * @tc.name: ArchiveSyncedData_Test_003
 * @tc.desc: Abnormal testCase of ArchiveSyncedData, read only db not support
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, ArchiveSyncedData_Test_003, TestSize.Level2)
{
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    store = nullptr;
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    config.SetReadOnly(true);
    store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    uint64_t cursor = 0;
    auto res = store->ArchiveSyncedData("test", cursor);
    EXPECT_EQ(E_NOT_SUPPORT, res);
}

/**
 * @tc.name: DeleteSyncedData_Test_001
 * @tc.desc: Abnormal testCase of DeleteSyncedData, memory db not support
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, DeleteSyncedData_Test_001, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetStorageMode(StorageMode::MODE_MEMORY);
    config.SetDBType(DB_SQLITE);
    config.SetReadOnly(false);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::vector<std::vector<RdbStore::PRIKey>> keys;
    auto res = store->DeleteSyncedData("test", keys);
    EXPECT_EQ(E_NOT_SUPPORT, res);
}

/**
 * @tc.name: DeleteSyncedData_Test_002
 * @tc.desc: Abnormal testCase of DeleteSyncedData, vector db not support
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, DeleteSyncedData_Test_002, TestSize.Level2)
{
    if (!IsUsingArkData()) {
        GTEST_SKIP() << "Current testcase is not compatible from current rdb";
    }
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_VECTOR);
    config.SetReadOnly(false);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::vector<std::vector<RdbStore::PRIKey>> keys;
    auto res = store->DeleteSyncedData("test", keys);
    EXPECT_EQ(E_NOT_SUPPORT, res);
}

/**
 * @tc.name: DeleteSyncedData_Test_003
 * @tc.desc: Abnormal testCase of DeleteSyncedData, read only db not support
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, DeleteSyncedData_Test_003, TestSize.Level2)
{
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode;
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    store = nullptr;
    config.SetStorageMode(StorageMode::MODE_DISK);
    config.SetDBType(DB_SQLITE);
    config.SetReadOnly(true);
    store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr) << "store is null";
    std::vector<std::vector<RdbStore::PRIKey>> keys;
    auto res = store->DeleteSyncedData("test", keys);
    EXPECT_EQ(E_NOT_SUPPORT, res);
}

/**
 * @tc.name: CloudTables_Contains_Test_001
 * @tc.desc: Test CloudTables::Contains returns true when table exists.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, CloudTables_Contains_Test_001, TestSize.Level2)
{
    auto cloudTables = std::make_shared<RdbStoreImpl::CloudTables>();
    cloudTables->AddTables({ "cloud_table1", "cloud_table2" });
    EXPECT_TRUE(cloudTables->Contains("cloud_table1"));
    EXPECT_TRUE(cloudTables->Contains("cloud_table2"));
}

/**
 * @tc.name: CloudTables_Contains_Test_002
 * @tc.desc: Test CloudTables::Contains returns false when table does not exist.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, CloudTables_Contains_Test_002, TestSize.Level2)
{
    auto cloudTables = std::make_shared<RdbStoreImpl::CloudTables>();
    cloudTables->AddTables({ "cloud_table1" });
    EXPECT_FALSE(cloudTables->Contains("non_exist_table"));
    EXPECT_FALSE(cloudTables->Contains(""));
}

/**
 * @tc.name: IsCloudTableChanged_Test_001
 * @tc.desc: Test IsCloudTableChanged returns false when cloudInfo is nullptr.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, IsCloudTableChanged_Test_001, TestSize.Level2)
{
    RdbChangedData changedData;
    changedData.tableData.insert_or_assign("test_table", RdbChangeProperties());
    auto result = RdbStoreImpl::IsCloudTableChanged(changedData, nullptr);
    EXPECT_FALSE(result);
}

/**
 * @tc.name: IsCloudTableChanged_Test_002
 * @tc.desc: Test IsCloudTableChanged returns true when changed table is a cloud table.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, IsCloudTableChanged_Test_002, TestSize.Level2)
{
    auto cloudTables = std::make_shared<RdbStoreImpl::CloudTables>();
    cloudTables->AddTables({ "cloud_table" });

    RdbChangedData changedData;
    RdbChangeProperties props;
    props.isCloudSyncDataChange = true;
    changedData.tableData.insert_or_assign("cloud_table", props);

    auto result = RdbStoreImpl::IsCloudTableChanged(changedData, cloudTables);
    EXPECT_TRUE(result);
}

/**
 * @tc.name: IsCloudTableChanged_Test_003
 * @tc.desc: Test IsCloudTableChanged returns false when changed table is not a cloud table.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, IsCloudTableChanged_Test_003, TestSize.Level2)
{
    auto cloudTables = std::make_shared<RdbStoreImpl::CloudTables>();
    cloudTables->AddTables({ "cloud_table" });

    RdbChangedData changedData;
    RdbChangeProperties props;
    changedData.tableData.insert_or_assign("non_cloud_table", props);

    auto result = RdbStoreImpl::IsCloudTableChanged(changedData, cloudTables);
    EXPECT_FALSE(result);
}

/**
 * @tc.name: IsNotifyService_Cloud_Test_001
 * @tc.desc: Test IsNotifyService returns true when cloud table changed.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, IsNotifyService_Cloud_Test_001, TestSize.Level2)
{
    auto cloudTables = std::make_shared<RdbStoreImpl::CloudTables>();
    cloudTables->AddTables({ "cloud_table" });

    RdbChangedData changedData;
    RdbChangeProperties props;
    props.isCloudSyncDataChange = true;
    changedData.tableData.insert_or_assign("cloud_table", props);

    RdbNotifyConfig notifyConfig;
    notifyConfig.isFull_ = false;
    notifyConfig.delay_ = 0;

    auto result = RdbStoreImpl::IsNotifyService(changedData, notifyConfig, cloudTables);
    EXPECT_TRUE(result);
}

/**
 * @tc.name: IsNotifyService_Cloud_Test_002
 * @tc.desc: Test IsNotifyService returns false when no cloud table changed and no other changes.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, IsNotifyService_Cloud_Test_002, TestSize.Level2)
{
    auto cloudTables = std::make_shared<RdbStoreImpl::CloudTables>();
    cloudTables->AddTables({ "cloud_table" });

    RdbChangedData changedData;
    RdbChangeProperties props;
    changedData.tableData.insert_or_assign("non_cloud_table", props);

    RdbNotifyConfig notifyConfig;
    notifyConfig.isFull_ = false;
    notifyConfig.delay_ = 0;

    auto result = RdbStoreImpl::IsNotifyService(changedData, notifyConfig, cloudTables);
    EXPECT_FALSE(result);
}

/**
 * @tc.name: IsNotifyService_Cloud_Test_003
 * @tc.desc: Test IsNotifyService returns false when cloudInfo is nullptr and no other changes.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, IsNotifyService_Cloud_Test_003, TestSize.Level2)
{
    RdbChangedData changedData;
    RdbChangeProperties props;
    changedData.tableData.insert_or_assign("test_table", props);

    RdbNotifyConfig notifyConfig;
    notifyConfig.isFull_ = false;

    auto result = RdbStoreImpl::IsNotifyService(changedData, notifyConfig, nullptr);
    EXPECT_FALSE(result);
}

/**
 * @tc.name: IsNotifyService_Cloud_Test_004
 * @tc.desc: Test IsNotifyService returns true when cloud table changed regardless of delay_ value.
 *           MAX_NOTIFY_INTERVAL escape path (delay_ != 0) must also pass cloud table check.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, IsNotifyService_Cloud_Test_004, TestSize.Level2)
{
    auto cloudTables = std::make_shared<RdbStoreImpl::CloudTables>();
    cloudTables->AddTables({ "cloud_table" });

    RdbChangedData changedData;
    RdbChangeProperties props;
    props.isCloudSyncDataChange = true;
    changedData.tableData.insert_or_assign("cloud_table", props);

    RdbNotifyConfig notifyConfig;
    notifyConfig.isFull_ = false;
    notifyConfig.delay_ = 10000;

    auto result = RdbStoreImpl::IsNotifyService(changedData, notifyConfig, cloudTables);
    EXPECT_TRUE(result);
}

/**
 * @tc.name: RdbStore_Transaction_001
 * @tc.desc: Transaction writer is occupied, go open transaction again, errCode is E_DATABASE_BUSY.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RdbStore_Transaction_001, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetTransactionTime(1);
    RdbStoreImplConditionTestOpenCallback helper;
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    storeImpl->Init(0, helper);
    auto conn = storeImpl->GetPool()->AcquireConnection(false);
    int ret = storeImpl->BeginTransaction();
    EXPECT_EQ(E_DATABASE_BUSY, ret);
}

/**
 * @tc.name: RdbStore_Transaction_002
 * @tc.desc: After initiating a transaction, initiate another one.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RdbStore_Transaction_002, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetTransactionTime(1);
    RdbStoreImplConditionTestOpenCallback helper;
    auto storeImpl1 = std::make_shared<RdbStoreImpl>(config);
    storeImpl1->Init(0, helper);
    auto storeImpl2 = std::make_shared<RdbStoreImpl>(config);
    storeImpl2->Init(0, helper);
    int ret = storeImpl1->BeginTransaction();
    EXPECT_EQ(E_OK, ret);
    ret = storeImpl2->BeginTransaction();
    EXPECT_EQ(E_SQLITE_BUSY, ret);
    ret = storeImpl1->Commit();
    EXPECT_EQ(E_OK, ret);
}

/**
 * @tc.name: RdbStore_RollBack_001
 * @tc.desc: Writer occupied, transaction rollback.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RdbStore_RollBack_001, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetTransactionTime(1);
    RdbStoreImplConditionTestOpenCallback helper;
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    storeImpl->Init(0, helper);
    int ret = storeImpl->BeginTransaction();
    EXPECT_EQ(E_OK, ret);
    auto conn = storeImpl->GetPool()->AcquireConnection(false);
    ret = storeImpl->RollBack();
    EXPECT_EQ(E_DATABASE_BUSY, ret);
}

/**
 * @tc.name: RdbStore_RollBack_002
 * @tc.desc: When a transaction is RollBack, there are no transactions.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RdbStore_RollBack_002, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetTransactionTime(1);
    RdbStoreImplConditionTestOpenCallback helper;
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    storeImpl->Init(0, helper);
    BaseTransaction transaction(0);
    storeImpl->GetPool()->GetTransactionStack().push(transaction);
    auto ret = storeImpl->RollBack();
    EXPECT_EQ(E_SQLITE_ERROR, ret);
}

/**
 * @tc.name: RdbStore_RollBack_003
 * @tc.desc: Nested transactions RollBack.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RdbStore_RollBack_003, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetTransactionTime(1);
    RdbStoreImplConditionTestOpenCallback helper;
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    storeImpl->Init(0, helper);
    int ret = storeImpl->BeginTransaction();
    EXPECT_EQ(E_OK, ret);
    ret = storeImpl->BeginTransaction();
    EXPECT_EQ(E_OK, ret);
    ret = storeImpl->RollBack();
    EXPECT_EQ(E_OK, ret);
}

/**
 * @tc.name: RdbStore_Commit_001
 * @tc.desc: Writer occupied, transaction Commit.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RdbStore_Commit_001, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetTransactionTime(1);
    RdbStoreImplConditionTestOpenCallback helper;
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    storeImpl->Init(0, helper);
    int ret = storeImpl->BeginTransaction();
    EXPECT_EQ(E_OK, ret);
    auto conn = storeImpl->GetPool()->AcquireConnection(false);
    ret = storeImpl->Commit();
    EXPECT_EQ(E_DATABASE_BUSY, ret);
}

/**
 * @tc.name: RdbStore_Commit_002
 * @tc.desc: When a transaction is Commit, there are no transactions.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RdbStore_Commit_002, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetTransactionTime(1);
    RdbStoreImplConditionTestOpenCallback helper;
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    storeImpl->Init(0, helper);
    BaseTransaction transaction(0);
    storeImpl->GetPool()->GetTransactionStack().push(transaction);
    auto ret = storeImpl->Commit();
    EXPECT_EQ(E_SQLITE_ERROR, ret);
}

/**
 * @tc.name: RdbStore_Commit_003
 * @tc.desc: Nested transactions Commit.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RdbStore_Commit_003, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetTransactionTime(1);
    RdbStoreImplConditionTestOpenCallback helper;
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    storeImpl->Init(0, helper);
    int ret = storeImpl->BeginTransaction();
    EXPECT_EQ(E_OK, ret);
    ret = storeImpl->BeginTransaction();
    EXPECT_EQ(E_OK, ret);
    ret = storeImpl->Commit();
    EXPECT_EQ(E_OK, ret);
}

/**
 * @tc.name: Dump_001
 * @tc.desc: trans is empty and is a reader.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, Dump_001, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    RdbStoreImplConditionTestOpenCallback helper;
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    storeImpl->Init(0, helper);
    storeImpl->GetPool()->CloseAllConnections();
    auto errCode = storeImpl->GetPool()->Dump(false, "INSERT");
    EXPECT_EQ(errCode, E_OK);
}

/**
 * @tc.name: Dump_002
 * @tc.desc: trans is empty and is a writer.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, Dump_002, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    RdbStoreImplConditionTestOpenCallback helper;
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    storeImpl->Init(0, helper);
    storeImpl->GetPool()->CloseAllConnections();
    auto errCode = storeImpl->GetPool()->Dump(true, "INSERT");
    EXPECT_EQ(errCode, E_OK);
}

/**
 * @tc.name: Dump_003
 * @tc.desc: trans is not empty and is a reader.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, Dump_003, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetTransactionTime(1);
    RdbStoreImplConditionTestOpenCallback helper;
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    storeImpl->Init(0, helper);
    auto ret = storeImpl->CreateTransaction(0);
    EXPECT_EQ(ret.first, E_OK);
    auto errCode = storeImpl->GetPool()->Dump(false, "INSERT");
    EXPECT_EQ(errCode, E_OK);
}

/**
 * @tc.name: RdbStore_SyncEx_011
 * @tc.desc: test SyncEx when RdbService returns RDB_PERMISSION_DENIED
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RdbStore_SyncEx_011, TestSize.Level2)
{
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_))
        .WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));

    EXPECT_CALL(*mockRdbService, Sync(_, _, _, _))
        .WillOnce([](const auto&, const auto&, const auto&, const auto& async) {
            async({});
            return RdbStatus::RDB_PERMISSION_DENIED;
        });

    int errCode = E_OK;
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetBundleName("com.example.test");
    config.SetName("test_db");
    RdbStoreImplConditionTestOpenCallback helper;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr);
    EXPECT_EQ(RDB_PERMISSION_DENIED, store->SyncEx({OHOS::DistributedRdb::PUSH}, AbsRdbPredicates("test"), nullptr));

    RdbHelper::DeleteRdbStore(config);
}

/**
 * @tc.name: RdbStore_SyncEx_012
 * @tc.desc: test SyncEx when RdbService returns other error codes
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RdbStore_SyncEx_012, TestSize.Level2)
{
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_))
        .WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));

    EXPECT_CALL(*mockRdbService, Sync(_, _, _, _))
        .WillOnce([](const auto&, const auto&, const auto&, const auto& async) {
            async({});
            return E_ERROR;
        });

    int errCode = E_OK;
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetBundleName("com.example.test");
    config.SetName("test_db");
    RdbStoreImplConditionTestOpenCallback helper;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr);
    EXPECT_EQ(E_ERROR, store->SyncEx({OHOS::DistributedRdb::PUSH}, AbsRdbPredicates("test"), nullptr));

    RdbHelper::DeleteRdbStore(config);
}

/**
 * @tc.name: RdbStore_SyncEx_013
 * @tc.desc: test SyncEx callback with empty and non-empty details
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RdbStore_SyncEx_013, TestSize.Level2)
{
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_))
        .WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));

    EXPECT_CALL(*mockRdbService, Sync(_, _, _, _))
        .WillOnce([](const auto&, const auto&, const auto&, const auto& async) {
            async({});
            return E_OK;
        })
        .WillOnce([](const auto&, const auto&, const auto&, const auto& async) {
            OHOS::DistributedRdb::Details details;
            OHOS::DistributedRdb::ProgressDetail detail1;
            detail1.progress = 100;
            detail1.code = 0;
            detail1.message = "success";
            details["device1"] = std::move(detail1);

            OHOS::DistributedRdb::ProgressDetail detail2;
            detail2.progress = 0;
            detail2.code = 1;
            detail2.message = "error";
            details["device2"] = std::move(detail2);

            async(std::move(details));
            return E_OK;
        });

    int errCode = E_OK;
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetBundleName("com.example.test");
    config.SetName("test_db");
    RdbStoreImplConditionTestOpenCallback helper;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr);

    OHOS::DistributedRdb::SyncOption option;
    option.mode = OHOS::DistributedRdb::PUSH;
    AbsRdbPredicates predicates("test");

    OHOS::DistributedRdb::AsyncBriefEx callbackEmpty = [](const OHOS::DistributedRdb::BriefsEx &briefsEx) {
        ASSERT_TRUE(briefsEx.empty());
    };
    EXPECT_EQ(store->SyncEx(option, predicates, callbackEmpty), E_OK);

    OHOS::DistributedRdb::AsyncBriefEx callbackNonEmpty = [](const OHOS::DistributedRdb::BriefsEx &briefsEx) {
        EXPECT_FALSE(briefsEx.empty());
        EXPECT_EQ(briefsEx.size(), 2u);
        for (const auto &result : briefsEx) {
            EXPECT_FALSE(result.device.empty());
            EXPECT_GE(result.code, 0u);
        }
    };
    EXPECT_EQ(store->SyncEx(option, predicates, callbackNonEmpty), E_OK);

    RdbHelper::DeleteRdbStore(config);
}

/**
 * @tc.name: RdbStore_SyncEx_014
 * @tc.desc: test SyncEx when RdbService returns RDB_INVALID_ARGS
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RdbStore_SyncEx_014, TestSize.Level2)
{
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_))
        .WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));

    EXPECT_CALL(*mockRdbService, Sync(_, _, _, _))
        .WillOnce([](const auto&, const auto&, const auto&, const auto& async) {
            async({});
            return RdbStatus::RDB_INVALID_ARGS;
        });

    int errCode = E_OK;
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetBundleName("com.example.test");
    config.SetName("test_db");
    RdbStoreImplConditionTestOpenCallback helper;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr);
    EXPECT_EQ(E_INVALID_ARGS, store->SyncEx({OHOS::DistributedRdb::PUSH}, AbsRdbPredicates("test"), nullptr));

    RdbHelper::DeleteRdbStore(config);
}

/**
 * @tc.name: UpdateMatrixTest_001
 * @tc.desc: Test update matrix when conn is closed
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, UpdateMatrixTest_001, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetDBType(DB_SQLITE);
    config.SetSearchable(true);
    config.SetRegisterInfo(RegisterType::CLIENT_OBSERVER, true);
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    auto [err, conn] = storeImpl->GetConn(true);
    EXPECT_EQ(conn, nullptr);
 
    storeImpl->NotifyDataChange();
    EXPECT_EQ(storeImpl->config_.GetRegisterInfo(RegisterType::CLIENT_OBSERVER), true)
        << "CLIENT_OBSERVER should remain true when RegisterDataChangeCallback fails on closed pool";
}
 
/**
 * @tc.name: UpdateMatrixTest_002
 * @tc.desc: Test update matrix when conn is normal
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, UpdateMatrixTest_002, TestSize.Level2)
{
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbService, RegisterMatrix(_, _, _)).WillRepeatedly(Return(E_OK));
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_))
        .WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));
 
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetDBType(DB_SQLITE);
    config.SetSearchable(true);
    config.SetRegisterInfo(RegisterType::CLIENT_OBSERVER, true);
 
    RdbStoreImplConditionTestOpenCallback helper;
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    storeImpl->Init(0, helper);
    storeImpl->NotifyDataChange();
 
    EXPECT_EQ(storeImpl->config_.GetRegisterInfo(RegisterType::CLIENT_OBSERVER), true);
}

/**
 * @tc.name: RegisterMatrix_GetServiceInvalidArgs_Test
 * @tc.desc: Test RegisterMatrix when GetRdbService returns E_INVALID_ARGS.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RegisterMatrix_GetServiceInvalidArgs_Test, TestSize.Level2)
{
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_))
        .WillRepeatedly(Return(std::make_pair(E_INVALID_ARGS, nullptr)));

    OHOS::DistributedRdb::RdbSyncerParam param;
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    RdbStoreImpl::RegisterMatrix(config, param, 0);
}

/**
 * @tc.name: RegisterMatrix_PoolExpired_Test
 * @tc.desc: RegisterMatrix with an expired pool (service ready) skips connection creation
 *           instead of creating a free-floating temp connection.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RegisterMatrix_PoolExpired_Test, TestSize.Level2)
{
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_))
        .WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));
    EXPECT_CALL(*mockRdbService, RegisterMatrix(_, _, _)).WillRepeatedly(Return(E_OK));

    OHOS::DistributedRdb::RdbSyncerParam param;
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    RdbStoreImpl::RegisterMatrix(config, param, 0); // no pool passed: connection creation is skipped
}
/**
 * @tc.name: RdbStore_SyncBrief_001
 * @tc.desc: test the Sync brief overload maps per-device detail codes to
 *           0/1 brief results
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RdbStore_SyncBrief_001, TestSize.Level2)
{
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_))
        .WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));

    EXPECT_CALL(*mockRdbService, Sync(_, _, _, _))
        .WillOnce([](const RdbSyncerParam &, const RdbService::Option &,
            const PredicatesMemo &, const AsyncDetail &async) {
            OHOS::DistributedRdb::Details details;
            OHOS::DistributedRdb::ProgressDetail ok;
            ok.progress = 100;
            ok.code = 0;
            ok.message = "success";
            details["device1"] = std::move(ok);

            OHOS::DistributedRdb::ProgressDetail fail;
            fail.progress = 0;
            fail.code = 1;
            fail.message = "error";
            details["device2"] = std::move(fail);

            async(std::move(details));
            return E_OK;
        });

    int errCode = E_OK;
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetBundleName("com.example.test");
    config.SetName("test_db");
    RdbStoreImplConditionTestOpenCallback helper;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr);

    OHOS::DistributedRdb::Briefs received;
    OHOS::DistributedRdb::AsyncBrief callback = [&received](const OHOS::DistributedRdb::Briefs &briefs) {
        received = briefs;
    };
    errCode = store->Sync({OHOS::DistributedRdb::PUSH}, AbsRdbPredicates("test"), callback);
    EXPECT_EQ(errCode, E_OK);
    ASSERT_EQ(received.size(), 2u) << "both devices must be reported back";
    EXPECT_EQ(received["device1"], 0) << "a zero detail code maps to a zero brief";
    EXPECT_EQ(received["device2"], 1) << "a non-zero detail code maps to a non-zero brief";

    store = nullptr;
    RdbHelper::DeleteRdbStore(config);
}

/**
 * @tc.name: RdbStore_SyncBrief_002
 * @tc.desc: test the Sync brief overload tolerates an empty brief callback
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RdbStore_SyncBrief_002, TestSize.Level2)
{
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_))
        .WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));

    EXPECT_CALL(*mockRdbService, Sync(_, _, _, _))
        .WillOnce([](const RdbSyncerParam &, const RdbService::Option &,
            const PredicatesMemo &, const AsyncDetail &async) {
            async({});
            return E_OK;
        });

    int errCode = E_OK;
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetBundleName("com.example.test");
    config.SetName("test_db");
    RdbStoreImplConditionTestOpenCallback helper;
    std::shared_ptr<RdbStore> store = RdbHelper::GetRdbStore(config, 0, helper, errCode);
    ASSERT_NE(store, nullptr);

    OHOS::DistributedRdb::AsyncBrief emptyCallback = nullptr;
    errCode = store->Sync({OHOS::DistributedRdb::PUSH}, AbsRdbPredicates("test"), emptyCallback);
    EXPECT_EQ(errCode, E_OK);

    store = nullptr;
    RdbHelper::DeleteRdbStore(config);
}

/**
 * @tc.name: RdbStore_SyncBrief_003
 * @tc.desc: test the Sync brief overload rejects vector databases with
 *           E_NOT_SUPPORT before any service interaction
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RdbStore_SyncBrief_003, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetIsVector(true);
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    ASSERT_NE(storeImpl, nullptr);

    OHOS::DistributedRdb::AsyncBrief emptyCallback = nullptr;
    auto errCode = storeImpl->Sync({OHOS::DistributedRdb::PUSH}, AbsRdbPredicates("test"), emptyCallback);
    EXPECT_EQ(errCode, E_NOT_SUPPORT) << "a vector database must be rejected by the brief sync form";
}

/* *
 * @tc.name: SyncEx_NoSyncPermission_Test_001
 * @tc.desc: SyncEx returns E_SYNC_PERMISSION_DENIED when the service denies sync permission
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, SyncEx_NoSyncPermission_Test_001, TestSize.Level2)
{
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_))
        .WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));
    EXPECT_CALL(*mockRdbService, Sync(_, _, _, _))
        .WillRepeatedly(Return(static_cast<int32_t>(RdbStatus::RDB_NO_SYNC_PERMISSION)));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetName("RdbStore_impl_test.db");
    config.SetBundleName("com.example.distributed.rdb");
    config.SetDBType(DB_SQLITE);
    config.SetStorageMode(StorageMode::MODE_DISK);
    RdbStoreImplConditionTestOpenCallback helper;
    int errCode = E_OK;
    auto store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(store, nullptr);
    EXPECT_EQ(store->SetDistributedTables({ "test" }), E_OK);
    RdbStore::SyncOption option{ OHOS::DistributedRdb::SyncMode::TIME_FIRST, false, false };
    errCode = store->SyncEx(option, RdbPredicates("test"), nullptr);
    EXPECT_EQ(errCode, E_SYNC_PERMISSION_DENIED);
    store = nullptr;
    RdbHelper::DeleteRdbStore(RdbStoreImplConditionTest::databaseName);
}

/* *
 * @tc.name: ExecuteBatchInsertReturning_Busy_Test_001
 * @tc.desc: A returning batch insert whose statement execution reports busy returns the
 *           busy branch with the statement message.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, ExecuteBatchInsertReturning_Busy_Test_001, TestSize.Level2)
{
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _))
        .WillOnce(Return(std::make_pair(E_OK, mockStatement)));
    EXPECT_CALL(*mockStatement,
        ExecuteForRows(An<const std::vector<std::reference_wrapper<ValueObject>> &>(), An<int32_t>()))
        .WillOnce(Return(std::make_pair(E_SQLITE_BUSY, std::vector<ValuesBucket>{})));
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    ValueObject bindArg(1);
    RdbStoreImpl::BatchSqlArgs sqlArgs = { { "INSERT INTO test (id) VALUES (?)", { { std::ref(bindArg) } } } };
    ReturningConfig returningConfig;
    EXPECT_CALL(*mockStatement, GetLastErrorMsg()).WillOnce(Return("busy"));
    auto [err, result] = storeImpl->ExecuteBatchInsertReturning(
        sqlArgs, mockConnection, returningConfig, ConflictResolution::ON_CONFLICT_NONE);
    EXPECT_EQ(err.code, E_SQLITE_BUSY);
    EXPECT_EQ(err.msg, "busy");
    EXPECT_EQ(result.changed, -1);
}

/* *
 * @tc.name: InitKnowledgeSchema_Closed_Test_001
 * @tc.desc: InitKnowledgeSchema on a never-opened store returns E_ALREADY_CLOSED from the
 *           connection-acquire failure branch.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, InitKnowledgeSchema_Closed_Test_001, TestSize.Level2)
{
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    auto storeImpl = std::make_shared<RdbStoreImpl>(config);
    OHOS::DistributedRdb::RdbKnowledgeSchema schema;
    EXPECT_EQ(storeImpl->InitKnowledgeSchema(schema), E_ALREADY_CLOSED);
}
using RefRows = ValuesBuckets;

namespace {
const std::string IMPL_DB = RDB_TEST_PATH + "rdb_store_impl_cov_test.db";
const std::string IMPL_BACKUP = RDB_TEST_PATH + "rdb_store_impl_cov_test_backup.db";
const std::string POOL_DB = RDB_TEST_PATH + "rdb_impl_cov2.db";
const std::string POOL_BACKUP = RDB_TEST_PATH + "rdb_impl_cov2_backup.db";
const std::string POOL_ENCRYPT = RDB_TEST_PATH + "rdb_impl_cov2_enc.db";
const std::string POOL_TRIGGER = RDB_TEST_PATH + "rdb_impl_cov2_trigger.db";
const std::string POOL_REKEY = RDB_TEST_PATH + "rdb_impl_cov2_rekey.db";
const std::string VECTOR_DB = RDB_TEST_PATH + "rdb_impl_cov2_vector.db";
constexpr const char *CREATE_TEST_TABLE =
    "CREATE TABLE IF NOT EXISTS test (id INTEGER PRIMARY KEY, name TEXT NOT NULL)";
} // namespace

class TestTableOpenCallback : public RdbOpenCallback {
public:
    int OnCreate(RdbStore &store) override;
    int OnUpgrade(RdbStore &store, int oldVersion, int newVersion) override;
};

int TestTableOpenCallback::OnCreate(RdbStore &store)
{
    return store.ExecuteSql(CREATE_TEST_TABLE);
}

int TestTableOpenCallback::OnUpgrade(RdbStore &store, int oldVersion, int newVersion)
{
    return E_OK;
}

class SubscribeLocalObserver : public RdbStoreObserver {
public:
    void OnChange(const std::vector<std::string> &devices) override;
};

void SubscribeLocalObserver::OnChange(const std::vector<std::string> &devices)
{
}

std::shared_ptr<RdbStore> RdbStoreImplConditionTest::OpenRealStore(const std::string &path)
{
    openedPath_ = path;
    RdbHelper::DeleteRdbStore(path);
    TestTableOpenCallback callback;
    int errCode = E_ERROR;
    auto store = RdbHelper::GetRdbStore(RdbStoreConfig(path), 1, callback, errCode);
    if (store != nullptr) {
        EXPECT_EQ(errCode, E_OK);
    }
    return store;
}

/**
 * @tc.name: StateGetters_001
 * @tc.desc: RdbStoreImpl state getters on a never-opened store with readonly/memory configs.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, StateGetters_001, TestSize.Level2)
{
    RdbStoreConfig config(IMPL_DB);
    config.SetReadOnly(true);
    config.SetStorageMode(StorageMode::MODE_MEMORY);
    RdbStoreImpl store(config);
    EXPECT_FALSE(store.IsOpen());
    EXPECT_TRUE(store.IsReadOnly());
    EXPECT_TRUE(store.IsMemoryRdb());
    EXPECT_FALSE(store.IsHoldingConnection());
    EXPECT_FALSE(store.IsInTransaction());
    EXPECT_EQ(store.GetPath(), "file:rdb_store_impl_cov_test.db?mode=memory&cache=shared");
    EXPECT_FALSE(store.GetName().empty());
    EXPECT_FALSE(store.IsSlaveAvailable());
}

/**
 * @tc.name: Count_001
 * @tc.desc: Count rejects a vector store and reports the closed-pool error on a plain one.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, Count_001, TestSize.Level2)
{
    RdbStoreConfig vectorConfig(IMPL_DB);
    vectorConfig.SetDBType(DB_VECTOR);
    RdbStoreImpl vectorStore(vectorConfig);
    int64_t count = 0;
    AbsRdbPredicates predicates("test");
    EXPECT_EQ(vectorStore.Count(count, predicates), E_NOT_SUPPORT);

    RdbStoreImpl store{ RdbStoreConfig(IMPL_DB) };
    EXPECT_NE(store.Count(count, predicates), E_OK);
}

/**
 * @tc.name: GetSlaveName_001
 * @tc.desc: GetSlaveName derives the slave path of the given database path.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, GetSlaveName_001, TestSize.Level2)
{
    RdbStoreImpl store{ RdbStoreConfig(IMPL_DB) };
    EXPECT_NE(store.GetSlaveName(IMPL_DB), "");
}

/**
 * @tc.name: RequestFullDataDonation_001
 * @tc.desc: RequestFullDataDonation rejects vector, readonly and memory stores.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RequestFullDataDonation_001, TestSize.Level2)
{
    RdbStoreConfig vectorConfig(IMPL_DB);
    vectorConfig.SetDBType(DB_VECTOR);
    EXPECT_EQ(RdbStoreImpl(vectorConfig).RequestFullDataDonation({ "test" }), E_NOT_SUPPORT_NEW);

    RdbStoreConfig readonlyConfig(IMPL_DB);
    readonlyConfig.SetReadOnly(true);
    EXPECT_EQ(RdbStoreImpl(readonlyConfig).RequestFullDataDonation({ "test" }), E_NOT_SUPPORT_NEW);

    RdbStoreConfig memoryConfig(IMPL_DB);
    memoryConfig.SetStorageMode(StorageMode::MODE_MEMORY);
    EXPECT_EQ(RdbStoreImpl(memoryConfig).RequestFullDataDonation({ "test" }), E_NOT_SUPPORT_NEW);
}

/**
 * @tc.name: RequestFullDataDonation_002
 * @tc.desc: RequestFullDataDonation surfaces the service errors of GetRdbService and the donation call.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RequestFullDataDonation_002, TestSize.Level2)
{
    RdbStoreImpl store{ RdbStoreConfig(IMPL_DB) };
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_NOT_SUPPORT, nullptr)));
    EXPECT_EQ(store.RequestFullDataDonation({ "test" }), E_NOT_SUPPORT);

    auto service = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, service)));
    EXPECT_CALL(*service, RequestFullDataDonation(_, _)).WillOnce(Return(E_ERROR));
    EXPECT_EQ(store.RequestFullDataDonation({ "test" }), E_ERROR);
    EXPECT_CALL(*service, RequestFullDataDonation(_, _)).WillOnce(Return(E_OK));
    EXPECT_EQ(store.RequestFullDataDonation({ "test" }), E_OK);
}

/**
 * @tc.name: ConvertToUuids_001
 * @tc.desc: ConvertToUuids handles empty devices, service errors and mismatched uuid results.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, ConvertToUuids_001, TestSize.Level2)
{
    RdbStoreImpl store{ RdbStoreConfig(IMPL_DB) };
    auto empty = store.ConvertToUuids({});
    EXPECT_EQ(empty.first.code, E_OK);

    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_NOT_SUPPORT, nullptr)));
    EXPECT_EQ(store.ConvertToUuids({ "device" }).first.code, E_NOT_SUPPORT);

    auto service = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, service)));
    EXPECT_CALL(*service, ObtainUuid(_, _))
        .WillOnce(Return(std::make_pair(static_cast<int32_t>(RdbStatus::RDB_ERROR), std::vector<std::string>{})));
    EXPECT_NE(store.ConvertToUuids({ "device" }).first.code, E_OK);

    EXPECT_CALL(*service, ObtainUuid(_, _))
        .WillOnce(Return(std::make_pair(static_cast<int32_t>(RdbStatus::RDB_OK), std::vector<std::string>{})));
    EXPECT_EQ(store.ConvertToUuids({ "device" }).first.code, E_INVALID_ARGS);

    EXPECT_CALL(*service, ObtainUuid(_, _))
        .WillOnce(Return(std::make_pair(static_cast<int32_t>(RdbStatus::RDB_OK), std::vector<std::string>{ "uuid" })));
    auto ok = store.ConvertToUuids({ "device" });
    EXPECT_EQ(ok.first.code, E_OK);
    EXPECT_EQ(ok.second.size(), 1);
}

/**
 * @tc.name: RetainDeviceData_001
 * @tc.desc: RetainDeviceData rejects empty tables/devices and surfaces the service error.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RetainDeviceData_001, TestSize.Level2)
{
    RdbStoreImpl store{ RdbStoreConfig(IMPL_DB) };
    std::map<std::string, std::vector<std::string>> retainDevices;
    retainDevices[""] = { "device" };
    EXPECT_EQ(store.RetainDeviceDataWithDetail(retainDevices).code, E_INVALID_ARGS);

    retainDevices.clear();
    retainDevices["test"] = { "" };
    EXPECT_EQ(store.RetainDeviceDataWithDetail(retainDevices).code, E_INVALID_ARGS);

    retainDevices["test"] = { "device" };
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_NOT_SUPPORT, nullptr)));
    EXPECT_EQ(store.RetainDeviceDataWithDetail(retainDevices).code, E_NOT_SUPPORT);

    auto service = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, service)));
    EXPECT_CALL(*service, RetainDeviceData(_, _)).WillOnce(Return(std::make_pair(RdbStatus::RDB_OK, 1)));
    EXPECT_EQ(store.RetainDeviceDataWithDetail(retainDevices).code, E_OK);
}

/**
 * @tc.name: Rekey_001
 * @tc.desc: Rekey rejects readonly stores, invalid params, mismatched params and a closed pool.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, Rekey_001, TestSize.Level2)
{
    RdbStoreConfig::CryptoParam param;
    param.encryptKey_ = { 1, 2, 3 };

    RdbStoreConfig readonlyConfig(IMPL_DB);
    readonlyConfig.SetReadOnly(true);
    EXPECT_EQ(RdbStoreImpl(readonlyConfig).Rekey(param), E_NOT_SUPPORT);

    RdbStoreImpl store{ RdbStoreConfig(IMPL_DB) };
    EXPECT_EQ(store.Rekey(RdbStoreConfig::CryptoParam{}), E_NOT_SUPPORT);
    EXPECT_EQ(store.Rekey(param), E_NOT_SUPPORT);

    RdbStoreConfig encryptedConfig(IMPL_DB);
    encryptedConfig.SetEncryptStatus(true);
    encryptedConfig.SetCryptoParam(param);
    RdbStoreImpl encryptedStore(encryptedConfig);
    EXPECT_EQ(encryptedStore.Rekey(param), E_ALREADY_CLOSED);
}

/**
 * @tc.name: SyncEx_001
 * @tc.desc: SyncEx rejects disabled stores and maps the service sync status codes.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, SyncEx_001, TestSize.Level2)
{
    SyncOption option{ OHOS::DistributedRdb::SyncMode::TIME_FIRST, true, false };
    AbsRdbPredicates predicates("test");

    RdbStoreConfig vectorConfig(IMPL_DB);
    vectorConfig.SetDBType(DB_VECTOR);
    EXPECT_EQ(RdbStoreImpl(vectorConfig).SyncEx(option, predicates, nullptr), E_NOT_SUPPORT);

    RdbStoreImpl store{ RdbStoreConfig(IMPL_DB) };
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_NOT_SUPPORT, nullptr)));
    EXPECT_EQ(store.SyncEx(option, predicates, nullptr), E_NOT_SUPPORT);

    auto service = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, service)));
    EXPECT_CALL(*service, Sync(_, _, _, _)).WillOnce(Return(RdbStatus::RDB_NO_SYNC_PERMISSION));
    EXPECT_EQ(store.SyncEx(option, predicates, nullptr), E_SYNC_PERMISSION_DENIED);
    EXPECT_CALL(*service, Sync(_, _, _, _)).WillOnce(Return(RdbStatus::RDB_INVALID_ARGS));
    EXPECT_EQ(store.SyncEx(option, predicates, nullptr), E_INVALID_ARGS);
    EXPECT_CALL(*service, Sync(_, _, _, _)).WillOnce(Return(RdbStatus::RDB_OK));
    EXPECT_EQ(store.SyncEx(option, predicates, nullptr), E_OK);
}

/**
 * @tc.name: StopCloudSync_001
 * @tc.desc: StopCloudSync rejects disabled stores, service errors and reports the service result.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, StopCloudSync_001, TestSize.Level2)
{
    RdbStoreConfig vectorConfig(IMPL_DB);
    vectorConfig.SetDBType(DB_VECTOR);
    vectorConfig.SetIsVector(true);
    EXPECT_EQ(RdbStoreImpl(vectorConfig).StopCloudSync(), E_NOT_SUPPORT);

    RdbStoreImpl store{ RdbStoreConfig(IMPL_DB) };
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_NOT_SUPPORT, nullptr)));
    EXPECT_EQ(store.StopCloudSync(), E_NOT_SUPPORT);

    auto service = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, service)));
    EXPECT_CALL(*service, StopCloudSync(_)).WillOnce(Return(E_ERROR));
    EXPECT_EQ(store.StopCloudSync(), E_ERROR);
    EXPECT_CALL(*service, StopCloudSync(_)).WillOnce(Return(E_OK));
    EXPECT_EQ(store.StopCloudSync(), E_OK);
}

/**
 * @tc.name: NotifyDataChange_001
 * @tc.desc: Searchable stores update the tracker once per registration even if the previous update failed.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, NotifyDataChange_001, TestSize.Level2)
{
    RdbStoreConfig config(IMPL_DB);
    config.SetSearchable(true);
    RdbStoreImpl store(config);
    store.config_.SetRegisterInfo(RegisterType::CLIENT_OBSERVER, true);
    store.NotifyDataChange();

    InstallMockWriter(store);
    EXPECT_CALL(*mockConnection, UpdateTrackerMatrix(_, true)).WillOnce(Return(E_ERROR)).WillOnce(Return(E_OK));
    store.config_.SetRegisterInfo(RegisterType::CLIENT_OBSERVER, true);
    store.NotifyDataChange();
    EXPECT_TRUE(store.config_.GetRegisterInfo(RegisterType::CLIENT_OBSERVER));
    store.NotifyDataChange();
}

/**
 * @tc.name: CleanDeviceDirtyData_001
 * @tc.desc: CleanDeviceDirtyData rejects readonly stores, empty tables and a closed pool.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, CleanDeviceDirtyData_001, TestSize.Level2)
{
    RdbStoreConfig readonlyConfig(IMPL_DB);
    readonlyConfig.SetReadOnly(true);
    EXPECT_EQ(RdbStoreImpl(readonlyConfig).CleanDeviceDirtyDataWithDetail("test", 0).code, E_NOT_SUPPORT);

    RdbStoreImpl store{ RdbStoreConfig(IMPL_DB) };
    EXPECT_EQ(store.CleanDeviceDirtyDataWithDetail("", 0).code, E_INVALID_ARGS);
    EXPECT_EQ(store.CleanDeviceDirtyDataWithDetail("test", 0).code, E_ALREADY_CLOSED);
    EXPECT_EQ(store.CleanDirtyDataWithDetail("test", 0).code, E_ALREADY_CLOSED);

    InstallMockWriter(store);
    EXPECT_CALL(*mockConnection, CleanDirtyData("test", 1))
        .WillOnce(Return(E_OK)).WillRepeatedly(Return(E_SQLITE_BUSY));
    EXPECT_EQ(store.CleanDirtyDataWithDetail("test", 1).code, E_OK);
    EXPECT_EQ(store.CleanDirtyDataWithDetail("test", 1).code, E_ERROR);
    EXPECT_EQ(store.CleanDeviceDirtyDataWithDetail("test", 1).code, E_SQLITE_BUSY);
}

/**
 * @tc.name: ModifyLockStatus_001
 * @tc.desc: ModifyLockStatusWithDetail rejects disabled stores and a closed pool.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, ModifyLockStatus_001, TestSize.Level2)
{
    AbsRdbPredicates predicates("test");
    RdbStoreConfig vectorConfig(IMPL_DB);
    vectorConfig.SetDBType(DB_VECTOR);
    vectorConfig.SetIsVector(true);
    EXPECT_EQ(RdbStoreImpl(vectorConfig).ModifyLockStatusWithDetail(predicates, true).code, E_NOT_SUPPORT);

    RdbStoreImpl store{ RdbStoreConfig(IMPL_DB) };
    EXPECT_NE(store.ModifyLockStatusWithDetail(predicates, true).code, E_OK);
}

/**
 * @tc.name: TransactionDetail_001
 * @tc.desc: Transaction entry points on a closed pool report the statement error.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, TransactionDetail_001, TestSize.Level2)
{
    RdbStoreImpl store{ RdbStoreConfig(IMPL_DB) };
    EXPECT_NE(store.BeginTransactionWithDetail().code, E_OK);
    EXPECT_NE(store.CommitWithDetail().code, E_OK);
    EXPECT_NE(store.RollBackWithDetail().code, E_OK);
    EXPECT_NE(store.CommitWithDetail(1).code, E_OK);
    EXPECT_NE(store.RollBackWithDetail(1).code, E_OK);
}

/**
 * @tc.name: TransactionDetail_002
 * @tc.desc: Version entry points on a closed pool report the statement error.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, TransactionDetail_002, TestSize.Level2)
{
    RdbStoreImpl store{ RdbStoreConfig(IMPL_DB) };
    int version = 0;
    EXPECT_NE(store.GetVersionWithDetail(version).code, E_OK);
    EXPECT_NE(store.SetVersionWithDetail(2).code, E_OK);
}

/**
 * @tc.name: TransactionPrepareFailure_001
 * @tc.desc: Commit keeps the stack on prepare failure while rollback consumes it. Both report busy.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, TransactionPrepareFailure_001, TestSize.Level2)
{
    RdbStoreImpl store{ RdbStoreConfig(IMPL_DB) };
    InstallMockWriter(store);
    auto &stack = store.GetPool()->GetTransactionStack();
    ON_CALL(*mockConnection, GetLastErrorMsg()).WillByDefault(Return("prepare failed"));
    for (int code : { E_DATABASE_BUSY, E_SQLITE_IOERR }) {
        stack.emplace(0);
        EXPECT_CALL(*mockConnection, CreateStatement(_, _, _))
            .Times(2).WillRepeatedly(Return(std::make_pair(code, nullptr)));
        auto commit = store.CommitWithDetail();
        EXPECT_EQ(commit.code, E_DATABASE_BUSY);
        EXPECT_EQ(commit.msg, "prepare failed");
        ASSERT_EQ(stack.size(), 1u);
        auto rollback = store.RollBackWithDetail();
        EXPECT_EQ(rollback.code, E_DATABASE_BUSY);
        EXPECT_EQ(rollback.msg, "prepare failed");
        EXPECT_TRUE(stack.empty());
    }
}

/**
 * @tc.name: RollbackExecuteFailure_001
 * @tc.desc: Rollback propagates the statement error and message for contention and other failures.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RollbackExecuteFailure_001, TestSize.Level2)
{
    RdbStoreImpl store{ RdbStoreConfig(IMPL_DB) };
    InstallMockWriter(store);
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillRepeatedly(Return(std::make_pair(E_OK, mockStatement)));
    ON_CALL(*mockStatement, GetLastErrorMsg()).WillByDefault(Return("rollback failed"));
    for (int code : { E_SQLITE_BUSY, E_SQLITE_LOCKED, E_SQLITE_IOERR }) {
        store.GetPool()->GetTransactionStack().emplace(0);
        EXPECT_CALL(*mockStatement, Execute(An<const ValueObjects &>())).WillOnce(Return(code));
        auto result = store.RollBackWithDetail();
        EXPECT_EQ(result.code, code);
        EXPECT_EQ(result.msg, "rollback failed");
    }
}

/**
 * @tc.name: CreateTransactionObj_001
 * @tc.desc: CreateTransactionObj surfaces the BEGIN statement failures of the transaction impl.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, CreateTransactionObj_001, TestSize.Level2)
{
    RdbStoreImpl store{ RdbStoreConfig(IMPL_DB) };
    InSequence seq;
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_ERROR, nullptr)));
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_OK, mockStatement)));
    EXPECT_CALL(*mockStatement, Execute(An<const std::vector<ValueObject> &>())).WillOnce(Return(E_OK));
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_OK, mockStatement)));
    EXPECT_CALL(*mockStatement, Execute(An<const std::vector<ValueObject> &>())).WillOnce(Return(E_OK));
    auto noStmt = store.CreateTransactionObj(Transaction::TransactionType::DEFERRED, mockConnection);
    EXPECT_NE(noStmt.first, E_OK);
    EXPECT_EQ(noStmt.second, nullptr);

    auto created = store.CreateTransactionObj(Transaction::TransactionType::DEFERRED, mockConnection);
    EXPECT_EQ(created.first, E_OK);
    ASSERT_NE(created.second, nullptr);
}

/**
 * @tc.name: BackupWithDetail_001
 * @tc.desc: BackupWithDetail reports the closed pool on a never-opened store.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, BackupWithDetail_001, TestSize.Level2)
{
    RdbStoreImpl store{ RdbStoreConfig(IMPL_DB) };
    auto result = store.BackupWithDetail(IMPL_BACKUP, {}, true);
    EXPECT_NE(result.code, E_OK);
    RdbStoreImpl closed{ RdbStoreConfig(IMPL_DB) };
    EXPECT_EQ(closed.BackupSlaveDb(IMPL_BACKUP, true), E_ALREADY_CLOSED);
    EXPECT_EQ(closed.ExchangeSlaverToMaster(), E_ALREADY_CLOSED);
}

/**
 * @tc.name: Restore_001
 * @tc.desc: Restore and ForceRestore report the error for a missing backup file.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, Restore_001, TestSize.Level2)
{
    RdbStoreImpl store{ RdbStoreConfig(IMPL_DB) };
    const std::string missing = RDB_TEST_PATH + "impl_cov_missing_backup.db";
    EXPECT_NE(store.RestoreWithDetail(missing, {}).code, E_OK);
    EXPECT_NE(store.ForceRestore(missing, {}), E_OK);
}

/**
 * @tc.name: StartAsyncBackupIfNeed_001
 * @tc.desc: StartAsyncBackupIfNeed returns without work for a closing slave.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, StartAsyncBackupIfNeed_001, TestSize.Level2)
{
    RdbStoreImpl store{ RdbStoreConfig(IMPL_DB) };
    auto slaveStatus = std::make_shared<SlaveStatus>(SlaveStatus::DB_CLOSING);
    EXPECT_EQ(store.StartAsyncBackupIfNeed(slaveStatus), E_OK);
}

/**
 * @tc.name: IsSlave_available_001
 * @tc.desc: IsSlave_available is false for single HA mode and without a pool.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, IsSlave_available_001, TestSize.Level2)
{
    RdbStoreConfig singleConfig(IMPL_DB);
    singleConfig.SetHaMode(HAMode::SINGLE);
    EXPECT_FALSE(RdbStoreImpl(singleConfig).IsSlaveAvailable());
    EXPECT_FALSE(RdbStoreImpl(RdbStoreConfig(IMPL_DB)).IsSlaveAvailable());
}

/**
 * @tc.name: MigrationService_001
 * @tc.desc: Replica migration service control reports the service availability.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, MigrationService_001, TestSize.Level2)
{
    RdbStoreImpl store{ RdbStoreConfig(IMPL_DB) };
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_NOT_SUPPORT, nullptr)));
    EXPECT_FALSE(store.DisableServiceForReplicaMigration());
    store.EnableServiceForReplicaMigration();

    auto service = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, service)));
    EXPECT_CALL(*service, Disable(_)).WillRepeatedly(Return(E_OK));
    EXPECT_CALL(*service, Enable(_)).WillRepeatedly(Return(E_OK));
    EXPECT_TRUE(store.DisableServiceForReplicaMigration());
    store.EnableServiceForReplicaMigration();
}

namespace {
class MockKnowledgeSchemaManager : public IKnowledgeSchemaManager {
public:
    MOCK_METHOD(void, Init, (const RdbStoreConfig &, const RdbKnowledgeSchema &), (override));
    MOCK_METHOD(void, StartTask, (const std::string &, const RdbChangedData &), (override));
    MOCK_METHOD(void, StopTask, (const std::string &), (override));
    MOCK_METHOD(std::shared_ptr<RdbKnowledgeSchema>, GetRdbKnowledgeSchema, (const std::string &), (override));
};
} // namespace

/**
 * @tc.name: SetKnowledgeSchemaRetry_001
 * @tc.desc: A closed pool or a rejected schema must not mark knowledge initialization complete.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, SetKnowledgeSchemaRetry_001, TestSize.Level2)
{
    RdbStoreImpl store{ RdbStoreConfig(IMPL_DB) };
    auto helper = store.GetKnowledgeSchemaHelper();
    // The helper owns both the handle and the manager. Avoid loading the optional device plugin.
    helper->dlHandle_ = dlopen(nullptr, RTLD_NOW);
    ASSERT_NE(helper->dlHandle_, nullptr);
    auto manager = std::make_unique<NiceMock<MockKnowledgeSchemaManager>>();
    EXPECT_CALL(*manager, GetRdbKnowledgeSchema(_)).WillRepeatedly(Return(std::make_shared<RdbKnowledgeSchema>()));
    EXPECT_CALL(*manager, Init(_, _)).Times(1);
    helper->schemaManager_ = manager.release();
    store.SetKnowledgeSchema();
    EXPECT_FALSE(store.isKnowledgeSchemaReady_);

    InstallMockWriter(store);
    EXPECT_CALL(*mockConnection, SetKnowledgeSchema(_)).WillOnce(Return(E_SQLITE_BUSY)).WillOnce(Return(E_OK));
    store.SetKnowledgeSchema();
    EXPECT_FALSE(store.isKnowledgeSchemaReady_);
    store.SetKnowledgeSchema();
    EXPECT_TRUE(store.isKnowledgeSchemaReady_);
    store.SetKnowledgeSchema();
}

/**
 * @tc.name: KnowledgeSchema_001
 * @tc.desc: Schema initialization propagates connection failures and succeeds on retry.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, KnowledgeSchema_001, TestSize.Level2)
{
    RdbStoreImpl store{ RdbStoreConfig(IMPL_DB) };
    InstallMockWriter(store);
    RdbKnowledgeSchema schema;
    EXPECT_CALL(*mockConnection, SetKnowledgeSchema(_)).WillOnce(Return(E_SQLITE_BUSY)).WillOnce(Return(E_OK));
    EXPECT_EQ(store.InitKnowledgeSchema(schema), E_SQLITE_BUSY);
    EXPECT_EQ(store.InitKnowledgeSchema(schema), E_OK);
    EXPECT_EQ(store.RegisterAlgo("algo", nullptr), E_NOT_SUPPORT);
}

/**
 * @tc.name: CloudTables_001
 * @tc.desc: CloudTables add/remove/contains maintains the cloud table set.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, CloudTables_001, TestSize.Level1)
{
    RdbStoreImpl::CloudTables cloudTables;
    EXPECT_FALSE(cloudTables.Contains("test"));
    EXPECT_EQ(cloudTables.AddTables({ "test" }), E_OK);
    EXPECT_TRUE(cloudTables.Contains("test"));
    EXPECT_EQ(cloudTables.RmvTables({ "test" }), E_OK);
    EXPECT_FALSE(cloudTables.Contains("test"));
}

/**
 * @tc.name: IsKnowledgeDataChange_001
 * @tc.desc: IsKnowledgeDataChange reflects the knowledge flag of the changed tables.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, IsKnowledgeDataChange_001, TestSize.Level2)
{
    RdbStoreImpl store{ RdbStoreConfig(IMPL_DB) };
    RdbChangedData changed;
    EXPECT_FALSE(store.IsKnowledgeDataChange(changed));
    changed.tableData["test"].isKnowledgeDataChange = true;
    EXPECT_TRUE(store.IsKnowledgeDataChange(changed));
}

/**
 * @tc.name: AttachPrepareFailure_001
 * @tc.desc: Map a duplicate attach to E_ATTACHED_DATABASE_EXIST and preserve aliases on failed detach.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, AttachPrepareFailure_001, TestSize.Level2)
{
    RdbStoreImpl store{ RdbStoreConfig(IMPL_DB) };
    InstallMockWriter(store);
    RdbStoreConfig target(defaultDatabaseName);
    ON_CALL(*mockConnection, GetJournalMode()).WillByDefault(Return(static_cast<int>(JournalMode::MODE_DELETE)));
    ON_CALL(*mockConnection, GetLastErrorMsg()).WillByDefault(Return("prepare failed"));
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _))
        .WillOnce(Return(std::make_pair(E_SQLITE_ERROR, nullptr)))
        .WillOnce(Return(std::make_pair(E_SQLITE_IOERR, nullptr)));
    mockConnection.reset(); // AcquireAll requires the pool to own the only reference.
    auto attached = store.AttachWithDetail(target, "aux", 1);
    EXPECT_EQ(attached.first.code, E_ATTACHED_DATABASE_EXIST);
    EXPECT_FALSE(store.attachedInfo_.Contains("aux"));

    store.attachedInfo_.Insert("aux", defaultDatabaseName);
    auto detached = store.DetachWithDetail("aux", 1);
    EXPECT_EQ(detached.first.code, E_SQLITE_IOERR);
    EXPECT_EQ(detached.first.msg, "prepare failed");
    EXPECT_TRUE(store.attachedInfo_.Contains("aux"));
}

/**
 * @tc.name: AttachEncrypted_001
 * @tc.desc: Encrypted attach stops on cipher setup failure and passes the key when setup succeeds.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, AttachEncrypted_001, TestSize.Level2)
{
    RdbStoreImpl store{ RdbStoreConfig(IMPL_DB) };
    InstallMockWriter(store);
    RdbStoreConfig target(defaultDatabaseName);
    const std::vector<uint8_t> key = { 1, 2, 3, 4 };
    ON_CALL(*mockConnection, GetJournalMode()).WillByDefault(Return(static_cast<int>(JournalMode::MODE_DELETE)));
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _))
        .WillOnce(Return(std::make_pair(E_SQLITE_IOERR, nullptr)))
        .WillRepeatedly(Return(std::make_pair(E_OK, mockStatement)));
    EXPECT_CALL(*mockStatement, Execute(An<const ValueObjects &>())).WillRepeatedly(Return(E_OK));
    EXPECT_CALL(*mockStatement, Execute(Matcher<const ValueObjects &>(SizeIs(3)))).WillOnce(Return(E_SQLITE_BUSY));
    mockConnection.reset(); // Release the fixture reference before AcquireAll.
    EXPECT_EQ(store.AttachInner(target, "aux", defaultDatabaseName, key, 1).code, E_SQLITE_IOERR);
    EXPECT_EQ(store.AttachInner(target, "aux", defaultDatabaseName, key, 1).code, E_SQLITE_BUSY);
}

/**
 * @tc.name: ExecuteAttachStatement_001
 * @tc.desc: ExecuteAttachStatement surfaces the statement and execute failures.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, ExecuteAttachStatement_001, TestSize.Level2)
{
    RdbStoreImpl store{ RdbStoreConfig(IMPL_DB) };
    const std::string sql = "ATTACH DATABASE ? AS test";
    std::vector<ValueObject> args = { ValueObject("path") };
    EXPECT_CALL(*mockConnection, CreateStatement(sql, _, _))
        .WillOnce(Return(std::make_pair(E_SQLITE_IOERR, nullptr)))
        .WillOnce(Return(std::make_pair(E_SQLITE_IOERR, nullptr)))
        .WillOnce(Return(std::make_pair(E_OK, mockStatement)));
    ON_CALL(*mockConnection, GetLastErrorMsg()).WillByDefault(Return("prepare failed"));
    EXPECT_CALL(*mockStatement, Execute(An<const ValueObjects &>())).WillOnce(Return(E_SQLITE_BUSY));
    EXPECT_CALL(*mockStatement, GetLastErrorMsg()).WillOnce(Return("database busy"));

    auto plain = store.ExecuteAttachStatement(sql, mockConnection, args, false);
    EXPECT_EQ(plain.code, E_SQLITE_IOERR);
    EXPECT_EQ(plain.msg, "prepare failed");
    auto forced = store.ExecuteAttachStatement(sql, mockConnection, args, true);
    EXPECT_EQ(forced.code, E_ERROR);
    EXPECT_EQ(forced.msg, "prepare failed");
    auto execFail = store.ExecuteAttachStatement(sql, mockConnection, args, true);
    EXPECT_EQ(execFail.code, E_SQLITE_BUSY);
    EXPECT_EQ(execFail.msg, "database busy");
}

/**
 * @tc.name: RealStoreCrud_001
 * @tc.desc: A real store executes statements and surfaces SQL runtime failures.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RealStoreCrud_001, TestSize.Level1)
{
    auto store = OpenRealStore(IMPL_DB);
    ASSERT_NE(store, nullptr);

    ValuesBucket bucket;
    bucket.PutInt("id", 1);
    bucket.PutString("name", "alice");
    int64_t rowId = 0;
    EXPECT_EQ(store->Insert(rowId, "test", bucket), E_OK);

    auto nullName = store->Execute("INSERT INTO test (id, name) VALUES (2, NULL)");
    EXPECT_NE(nullName.first, E_OK);
    auto pragma = store->Execute("PRAGMA user_version");
    EXPECT_EQ(pragma.first, E_OK);
    EXPECT_EQ(store->ExecuteSql("INSERT INTO test (id, name) VALUES (3, 'bob')"), E_OK);
    EXPECT_NE(store->ExecuteSql("INSERT INTO missing VALUES (1)"), E_OK);
}

/**
 * @tc.name: RealStoreTransaction_001
 * @tc.desc: A real store runs begin/commit/rollback transactions and reads the schema version.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RealStoreTransaction_001, TestSize.Level1)
{
    auto store = OpenRealStore(IMPL_DB);
    ASSERT_NE(store, nullptr);
    EXPECT_EQ(store->BeginTransaction(), E_OK);
    EXPECT_EQ(store->Commit(), E_OK);
    EXPECT_EQ(store->BeginTransaction(), E_OK);
    EXPECT_EQ(store->RollBack(), E_OK);

    int version = 0;
    EXPECT_EQ(store->GetVersion(version), E_OK);
    EXPECT_EQ(store->SetVersion(version), E_OK);

    int64_t count = 0;
    AbsRdbPredicates predicates("test");
    EXPECT_EQ(store->Count(count, predicates), E_OK);
    EXPECT_EQ(count, 0);

    EXPECT_EQ(store->BeginTransaction(), E_OK);
    EXPECT_EQ(store->BeginTransaction(), E_OK);
    EXPECT_EQ(store->RollBack(), E_OK);
    EXPECT_TRUE(store->IsInTransaction());
    EXPECT_EQ(store->RollBack(), E_OK);
    EXPECT_FALSE(store->IsInTransaction());
}

/**
 * @tc.name: AsyncRestoreAlreadyRunning_001
 * @tc.desc: A concurrent restore must not start a second restore task for the same replica.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, AsyncRestoreAlreadyRunning_001, TestSize.Level2)
{
    RdbStoreConfig config(RDB_TEST_PATH + "async_restore_busy.db");
    config.SetHaMode(HAMode::MANUAL_TRIGGER);
    RdbStoreImpl store(config);
    InstallMockWriter(store);
    const auto &path = config.GetPath();
    auto replica = SqliteUtils::GetSlavePath(path);
    RdbSecurityManager::KeyFiles activeRestore(path + "-async.restore");
    ASSERT_EQ(activeRestore.Lock(false), E_OK);
    {
        // Use a sparse file to cross the async restore threshold without writing a large database.
        std::ofstream file(replica, std::ios::binary);
        file.seekp(SqliteUtils::SLAVE_ASYNC_REPAIR_CHECK_LIMIT);
        file.put(0);
        EXPECT_TRUE(file.good());
    }
    EXPECT_CALL(*mockConnection, CheckReplicaForRestore(false)).WillOnce(Return(E_OK));
    EXPECT_CALL(*mockConnection, Restore(_, _, _, _)).Times(0);
    auto err = store.RestoreInner(replica, {}, false, store.GetPool());
    EXPECT_EQ(err.code, E_OK);
    EXPECT_TRUE(SqliteUtils::IsSlaveRestoring(path));

    EXPECT_EQ(SqliteUtils::SetSlaveRestoring(path, false), E_OK);
    EXPECT_EQ(activeRestore.DestroyLock(), E_OK);
    EXPECT_EQ(remove(replica.c_str()), 0);
}

/**
 * @tc.name: RealStoreBackupRestore_001
 * @tc.desc: A real store backs up and restores its own file through the WithDetail entries.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RealStoreBackupRestore_001, TestSize.Level2)
{
    auto store = OpenRealStore(IMPL_DB);
    ASSERT_NE(store, nullptr);
    ASSERT_EQ(store->BackupWithDetail(IMPL_BACKUP, {}, true).code, E_OK);
    auto &impl = static_cast<RdbStoreImpl &>(*store);
    auto pool = impl.GetPool();
    ASSERT_NE(pool, nullptr);
    auto writer = pool->AcquireConnection(false);
    ASSERT_NE(writer, nullptr);
    auto service = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, service)));
    EXPECT_CALL(*service, Disable(_)).Times(3);
    EXPECT_CALL(*service, Enable(_)).Times(3);
    EXPECT_CALL(*service, AfterOpen(_)).Times(2);

    auto busy = store->RestoreWithDetail(IMPL_BACKUP, {});
    EXPECT_EQ(busy.code, E_ERROR);
    EXPECT_EQ(busy.msg, "Failed to change db file for restore");
    writer.reset();
    EXPECT_EQ(store->RestoreWithDetail(IMPL_BACKUP, {}).code, E_OK);
    EXPECT_EQ(store->ForceRestore(IMPL_BACKUP, {}), E_OK);
    Mock::VerifyAndClearExpectations(mockRdbManagerImpl.get());
    RdbHelper::DeleteRdbStore(IMPL_BACKUP);
}

/**
 * @tc.name: RealStoreAttach_001
 * @tc.desc: A real store rejects attaching a missing database and detaching a missing alias.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RealStoreAttach_001, TestSize.Level2)
{
    auto store = OpenRealStore(IMPL_DB);
    ASSERT_NE(store, nullptr);

    RdbStoreConfig attachConfig(RDB_TEST_PATH + "impl_cov_attach_missing.db");
    auto attached = store->Attach(attachConfig, "alias", 0);
    EXPECT_EQ(attached.first, E_INVALID_FILE_PATH);
    auto detached = store->Detach("alias", 0);
    EXPECT_EQ(detached.first, E_OK);
}

/**
 * @tc.name: PolicyOverlaysClosed_001
 * @tc.desc: Policy/log override entries of a closed store report the busy-or-closed error.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, PolicyOverlaysClosed_001, TestSize.Level2)
{
    RdbStoreImpl store{ RdbStoreConfig(POOL_DB) };
    EXPECT_EQ(store.CleanDirtyLog("test", 0), E_ALREADY_CLOSED);
    EXPECT_EQ(store.ArchiveSyncedData("test", 0), E_ALREADY_CLOSED);
    EXPECT_EQ(store.DeleteSyncedData("test", {}), E_ALREADY_CLOSED);

    RdbStoreConfig vectorConfig(VECTOR_DB);
    vectorConfig.SetDBType(DB_VECTOR);
    vectorConfig.SetIsVector(true);
    RdbStoreImpl vectorStore(vectorConfig);
    EXPECT_EQ(vectorStore.SetScreenState(SCREEN_LOCKED), E_ALREADY_CLOSED);
    EXPECT_EQ(vectorStore.SetDeviceHealthyState(DEVICE_UNROOT), E_ALREADY_CLOSED);
    EXPECT_EQ(vectorStore.AddPolicy("policy"), E_ALREADY_CLOSED);
    EXPECT_EQ(vectorStore.RemovePolicy("policy"), E_ALREADY_CLOSED);
    EXPECT_EQ(vectorStore.RegisterAlgo("algo", nullptr), E_ALREADY_CLOSED);
    EXPECT_EQ(vectorStore.InnerBackup(POOL_BACKUP, {}), E_ALREADY_CLOSED);

    InstallMockWriter(vectorStore);
    EXPECT_CALL(*mockConnection, RegisterAlgo("algo", _)).WillOnce(Return(E_OK));
    EXPECT_CALL(*mockConnection, Backup(POOL_BACKUP, _, false, _, _)).WillOnce(Return(E_SQLITE_BUSY));
    EXPECT_EQ(vectorStore.RegisterAlgo("algo", nullptr), E_OK);
    EXPECT_EQ(vectorStore.InnerBackup(POOL_BACKUP, {}), E_SQLITE_BUSY);
    EXPECT_EQ(vectorStore.SetScreenState(SCREEN_LOCKED), E_NOT_SUPPORT);
    EXPECT_EQ(vectorStore.SetDeviceHealthyState(DEVICE_UNROOT), E_NOT_SUPPORT);
    EXPECT_EQ(vectorStore.AddPolicy("policy"), E_NOT_SUPPORT);
    EXPECT_EQ(vectorStore.RemovePolicy("policy"), E_NOT_SUPPORT);
}

/**
 * @tc.name: PolicyOverlaysReal_001
 * @tc.desc: Policy/log overrides on an open store pass the closed check and reach the connection.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, PolicyOverlaysReal_001, TestSize.Level2)
{
    auto store = OpenRealStore(POOL_DB);
    ASSERT_NE(store, nullptr);
    EXPECT_NE(store->CleanDirtyLog("test", 0), E_ALREADY_CLOSED);
    EXPECT_NE(store->ArchiveSyncedData("test", 0), E_ALREADY_CLOSED);
    EXPECT_NE(store->DeleteSyncedData("test", {}), E_ALREADY_CLOSED);
}

/**
 * @tc.name: UpdateDistributedInfo_001
 * @tc.desc: UpdateDistributedInfo surfaces ConvertToUuids errors for a non-empty origin device.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, UpdateDistributedInfo_001, TestSize.Level2)
{
    RdbStoreImpl store{ RdbStoreConfig(POOL_DB) };
    AbsRdbPredicates predicates("test");
    DistributedInfo info;
    info.oriDevice = "device";
    auto noService = store.UpdateDistributedInfoWithDetail(info, predicates);
    EXPECT_NE(noService.first.code, E_OK);

    auto service = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, service)));
    EXPECT_CALL(*service, ObtainUuid(_, _))
        .WillOnce(Return(std::make_pair(static_cast<int32_t>(RdbStatus::RDB_ERROR), std::vector<std::string>{})))
        .WillOnce(Return(std::make_pair(static_cast<int32_t>(RdbStatus::RDB_OK), std::vector<std::string>{})))
        .WillOnce(Return(std::make_pair(static_cast<int32_t>(RdbStatus::RDB_OK), std::vector<std::string>{ "" })))
        .WillOnce(Return(std::make_pair(static_cast<int32_t>(RdbStatus::RDB_OK), std::vector<std::string>{ "uuid" })));
    auto serviceError = store.UpdateDistributedInfoWithDetail(info, predicates);
    EXPECT_NE(serviceError.first.code, E_OK);
    auto sizeMismatch = store.UpdateDistributedInfoWithDetail(info, predicates);
    EXPECT_EQ(sizeMismatch.first.code, E_INVALID_ARGS);
    auto emptyUuid = store.UpdateDistributedInfoWithDetail(info, predicates);
    EXPECT_EQ(emptyUuid.first.code, E_INVALID_ARGS);
    auto missingLog = store.UpdateDistributedInfoWithDetail(info, predicates);
    EXPECT_NE(missingLog.first.code, E_OK);
}

/**
 * @tc.name: UpdateDistributedInfo_002
 * @tc.desc: UpdateDistributedInfo with a matching uuid updates the log table of an open store.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, UpdateDistributedInfo_002, TestSize.Level2)
{
    auto store = OpenRealStore(POOL_DB);
    ASSERT_NE(store, nullptr);
    EXPECT_EQ(store->ExecuteSql("INSERT INTO test (id, name) VALUES (1, 'alice')"), E_OK);
    auto &impl = static_cast<RdbStoreImpl &>(*store);
    std::string logTable = impl.GetLogTableName("test");
    std::string createLog = "CREATE TABLE IF NOT EXISTS " + logTable +
                             " (hash_key BLOB, data_key INTEGER, flag INTEGER DEFAULT 0, ori_device BLOB)";
    EXPECT_EQ(store->ExecuteSql(createLog), E_OK);
    EXPECT_EQ(store->ExecuteSql("INSERT INTO " + logTable + " (hash_key, data_key) VALUES (X'0102', 1)"), E_OK);
    auto service = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, service)));
    EXPECT_CALL(*service, ObtainUuid(_, _))
        .WillRepeatedly(Return(std::make_pair(static_cast<int32_t>(RdbStatus::RDB_OK),
            std::vector<std::string>{ "uuid" })));
    AbsRdbPredicates predicates("test");
    DistributedInfo info;
    info.oriDevice = "device";
    auto result = impl.UpdateDistributedInfoWithDetail(info, predicates);
    EXPECT_EQ(result.first.code, E_OK);
}

/**
 * @tc.name: SetDistributedTablesCloud_001
 * @tc.desc: SetDistributedTables of the cloud type runs the post-set cloud sync hook.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, SetDistributedTablesCloud_001, TestSize.Level2)
{
    auto store = OpenRealStore(POOL_DB);
    ASSERT_NE(store, nullptr);
    auto service = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, service)));
    EXPECT_CALL(*service, SetDistributedTables(_, _, _, _, _)).WillRepeatedly(Return(E_OK));
    DistributedConfig distributedConfig;
    auto &impl = static_cast<RdbStoreImpl &>(*store);
    auto result = impl.SetDistributedTablesWithDetail({ "test" }, DISTRIBUTED_CLOUD, distributedConfig);
    EXPECT_EQ(result.code, E_OK);
}

/**
 * @tc.name: RekeyEx_001
 * @tc.desc: RekeyEx on an open single-mode store reaches ExecuteRekeyEx and reports its result.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RekeyEx_001, TestSize.Level2)
{
    auto store = OpenRealStore(POOL_REKEY);
    ASSERT_NE(store, nullptr);
    RdbStoreConfig::CryptoParam param;
    param.encryptKey_ = { 1, 2, 3, 4 };
    int errCode = static_cast<RdbStoreImpl &>(*store).RekeyEx(param);
    EXPECT_NE(errCode, E_NOT_SUPPORT);
    EXPECT_NE(errCode, E_INVALID_ARGS_NEW);
    EXPECT_NE(errCode, E_ALREADY_CLOSED);
}

/**
 * @tc.name: SubscribeLocalDetail_001
 * @tc.desc: SubscribeLocalDetail registers and unregisters the detail observer of an open store.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, SubscribeLocalDetail_001, TestSize.Level2)
{
    auto store = OpenRealStore(POOL_DB);
    ASSERT_NE(store, nullptr);
    auto observer = std::make_shared<SubscribeLocalObserver>();
    SubscribeOption option{ SubscribeMode::LOCAL_DETAIL, "event" };
    auto &impl = static_cast<RdbStoreImpl &>(*store);
    EXPECT_EQ(impl.SubscribeLocalDetail(option, observer), E_OK);
    EXPECT_EQ(impl.UnsubscribeLocalDetail(option, observer), E_OK);
    EXPECT_EQ(impl.SubscribeLocalDetail(option, nullptr), E_OK);

    RdbStoreImpl failingStore{ RdbStoreConfig(IMPL_DB) };
    InstallMockWriter(failingStore);
    EXPECT_CALL(*mockConnection, Subscribe(_)).WillOnce(Return(E_SQLITE_BUSY));
    EXPECT_EQ(failingStore.SubscribeLocalDetail(option, observer), E_SQLITE_BUSY);
    EXPECT_TRUE(failingStore.localDetailObservers_.empty());
}

/**
 * @tc.name: ModifyLockStatusLogTable_001
 * @tc.desc: ModifyLockStatus on a store with a hand-made log table reaches the lock statement.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, ModifyLockStatusLogTable_001, TestSize.Level2)
{
    auto store = OpenRealStore(POOL_DB);
    ASSERT_NE(store, nullptr);
    auto &impl = static_cast<RdbStoreImpl &>(*store);
    std::string logTable = impl.GetLogTableName("test");
    EXPECT_FALSE(logTable.empty());
    EXPECT_EQ(store->ExecuteSql("CREATE TABLE IF NOT EXISTS " + logTable + " (hash_key BLOB, data_key INTEGER)"), E_OK);
    EXPECT_EQ(store->ExecuteSql("INSERT INTO test (id, name) VALUES (1, 'alice')"), E_OK);
    EXPECT_EQ(
        store->ExecuteSql("INSERT INTO " + logTable + " (hash_key, data_key) VALUES (X'0102', 1)"), E_OK);
    AbsRdbPredicates predicates("test");
    auto locked = impl.ModifyLockStatusWithDetail(predicates, true);
    EXPECT_NE(locked.code, E_INVALID_ARGS);
    auto unlocked = impl.ModifyLockStatusWithDetail(predicates, false);
    EXPECT_NE(unlocked.code, E_INVALID_ARGS);

    auto pool = impl.GetPool();
    ASSERT_NE(pool, nullptr);
    ASSERT_GT(pool->maxReader_, 0);
    auto writer = pool->AcquireConnection(false);
    ASSERT_NE(writer, nullptr);
    EXPECT_EQ(impl.ModifyLockStatusWithDetail(predicates, true).code, E_DATABASE_BUSY);
}

/**
 * @tc.name: UnlockCloudContainer_001
 * @tc.desc: UnlockCloudContainer delegates to the WithDetail entry of a plain store.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, UnlockCloudContainer_001, TestSize.Level2)
{
    RdbStoreImpl store{ RdbStoreConfig(POOL_DB) };
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_NOT_SUPPORT, nullptr)));
    EXPECT_EQ(store.UnlockCloudContainer(), E_NOT_SUPPORT);
}

/**
 * @tc.name: BatchInsertWithDetail_001
 * @tc.desc: Batch insert of a missing table fails at the statement and appends the error context.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, BatchInsertWithDetail_001, TestSize.Level2)
{
    auto store = OpenRealStore(POOL_DB);
    ASSERT_NE(store, nullptr);
    ValuesBucket row;
    row.PutInt("id", 1);
    row.PutString("name", "alice");
    ValuesBuckets rows;
    rows.Put(row);
    auto missing = static_cast<RdbStoreImpl &>(*store).BatchInsertWithDetail("missing", rows);
    EXPECT_EQ(missing.first.code, E_OK);
    EXPECT_EQ(missing.second, -1);
}

/**
 * @tc.name: BatchInsertWithDetail_002
 * @tc.desc: Batch insert rows violating NOT NULL fail at execute and surface the statement error.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, BatchInsertWithDetail_002, TestSize.Level2)
{
    auto store = OpenRealStore(POOL_DB);
    ASSERT_NE(store, nullptr);
    ValuesBucket partial;
    partial.PutInt("id", 2);
    ValuesBuckets rows;
    rows.Put(partial);
    auto violated = static_cast<RdbStoreImpl &>(*store).BatchInsertWithDetail("test", rows);
    EXPECT_EQ(violated.first.code, E_OK);
    EXPECT_EQ(violated.second, -1);

    ValuesBucket good;
    good.PutInt("id", 3);
    good.PutString("name", "bob");
    ValuesBuckets goodRows;
    goodRows.Put(good);
    auto inserted = static_cast<RdbStoreImpl &>(*store).BatchInsertWithDetail("test", goodRows);
    EXPECT_EQ(inserted.first.code, E_OK);
    EXPECT_EQ(inserted.second, 1);
}

/**
 * @tc.name: BatchInsertWithDetail_003
 * @tc.desc: Batch insert against a raw exclusive lock reports the busy statement error.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, BatchInsertWithDetail_003, TestSize.Level2)
{
    auto store = OpenRealStore(POOL_DB);
    ASSERT_NE(store, nullptr);
    sqlite3 *raw = nullptr;
    ASSERT_EQ(sqlite3_open(POOL_DB.c_str(), &raw), SQLITE_OK);
    ASSERT_EQ(sqlite3_exec(raw, "BEGIN EXCLUSIVE", nullptr, nullptr, nullptr), SQLITE_OK);
    ValuesBucket row;
    row.PutInt("id", 4);
    row.PutString("name", "carol");
    ValuesBuckets rows;
    rows.Put(row);
    auto busy = static_cast<RdbStoreImpl &>(*store).BatchInsertWithDetail("test", rows);
    EXPECT_NE(busy.first.code, E_OK);

    RefRows refRows;
    ValuesBucket refRow;
    refRow.PutInt("id", 5);
    refRow.PutString("name", "dave");
    refRows.Put(refRow);
    BatchInsertConfig config;
    config.returning.columns.push_back("id");
    auto busyReturning = static_cast<RdbStoreImpl &>(*store).BatchInsertWithDetail("test", refRows, config);
    EXPECT_NE(busyReturning.first.code, E_OK);
    sqlite3_exec(raw, "ROLLBACK", nullptr, nullptr, nullptr);
    sqlite3_close(raw);
}

/**
 * @tc.name: BatchInsertReturning_001
 * @tc.desc: Returning batch insert surfaces the statement and execute failures and the success.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, BatchInsertReturning_001, TestSize.Level2)
{
    auto store = OpenRealStore(POOL_DB);
    ASSERT_NE(store, nullptr);
    auto &impl = static_cast<RdbStoreImpl &>(*store);
    RefRows rows;
    ValuesBucket row;
    row.PutInt("id", 5);
    row.PutString("name", "dave");
    rows.Put(row);
    BatchInsertConfig config;
    config.returning.columns.push_back("id");
    auto missing = impl.BatchInsertWithDetail("missing", rows, config);
    EXPECT_NE(missing.first.code, E_OK);
    EXPECT_EQ(missing.second.changed, -1);

    RefRows partialRows;
    ValuesBucket partial;
    partial.PutInt("id", 6);
    partialRows.Put(partial);
    auto violated = impl.BatchInsertWithDetail("test", partialRows, config);
    EXPECT_NE(violated.first.code, E_OK);

    auto inserted = impl.BatchInsertWithDetail("test", rows, config);
    EXPECT_EQ(inserted.first.code, E_OK);
}

/**
 * @tc.name: UpdateWithDetail_001
 * @tc.desc: UpdateWithDetail surfaces the statement failure, the execute failure and the success.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, UpdateWithDetail_001, TestSize.Level2)
{
    auto store = OpenRealStore(POOL_DB);
    ASSERT_NE(store, nullptr);
    EXPECT_EQ(store->ExecuteSql("INSERT INTO test (id, name) VALUES (1, 'alice')"), E_OK);
    EXPECT_EQ(store->ExecuteSql("INSERT INTO test (id, name) VALUES (2, 'bob')"), E_OK);
    AbsRdbPredicates predicates("test");
    predicates.EqualTo("id", 2);
    ValuesBucket row;
    row.PutInt("id", 1);
    auto violated = static_cast<RdbStoreImpl &>(*store).UpdateWithDetail(row, predicates, UpdateConfig{});
    EXPECT_NE(violated.first.code, E_OK);

    AbsRdbPredicates missingTable("missing");
    auto noTable = static_cast<RdbStoreImpl &>(*store).UpdateWithDetail(row, missingTable, UpdateConfig{});
    EXPECT_NE(noTable.first.code, E_OK);

    ValuesBucket normal;
    normal.PutString("name", "erin");
    auto updated = static_cast<RdbStoreImpl &>(*store).UpdateWithDetail(normal, predicates, UpdateConfig{});
    EXPECT_EQ(updated.first.code, E_OK);
}

/**
 * @tc.name: DeleteWithDetail_001
 * @tc.desc: DeleteWithDetail surfaces the statement failure and the success.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, DeleteWithDetail_001, TestSize.Level2)
{
    auto store = OpenRealStore(POOL_DB);
    ASSERT_NE(store, nullptr);
    EXPECT_EQ(store->ExecuteSql("INSERT INTO test (id, name) VALUES (1, 'alice')"), E_OK);
    AbsRdbPredicates predicates("test");
    predicates.EqualTo("id", 1);
    auto deleted = static_cast<RdbStoreImpl &>(*store).DeleteWithDetail(predicates, DeleteConfig{});
    EXPECT_EQ(deleted.first.code, E_OK);

    AbsRdbPredicates missingTable("missing");
    auto noTable = static_cast<RdbStoreImpl &>(*store).DeleteWithDetail(missingTable, DeleteConfig{});
    EXPECT_NE(noTable.first.code, E_OK);
}

/**
 * @tc.name: ExecuteSqlWithDetail_001
 * @tc.desc: ExecuteSql surfaces the execute failure of a NOT NULL violation and the prepare failure.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, ExecuteSqlWithDetail_001, TestSize.Level2)
{
    auto store = OpenRealStore(POOL_DB);
    ASSERT_NE(store, nullptr);
    auto &impl = static_cast<RdbStoreImpl &>(*store);
    auto violated = impl.ExecuteSqlWithDetail("INSERT INTO test (id, name) VALUES (9, NULL)", {});
    EXPECT_EQ(violated.code, E_SQLITE_CONSTRAINT);
    EXPECT_NE(violated.msg.find("NOT NULL"), std::string::npos);
    auto missing = impl.ExecuteSqlWithDetail("INSERT INTO missing VALUES (1)", {});
    EXPECT_EQ(missing.code, E_SQLITE_ERROR);
    EXPECT_NE(missing.msg.find("missing"), std::string::npos);
    EXPECT_EQ(impl.ExecuteExt("INSERT INTO missing VALUES (1)", {}).first, E_SQLITE_ERROR);
    int64_t value = 0;
    EXPECT_EQ(impl.ExecuteAndGetLong(value, "SELECT abs(-9223372036854775808)", {}), E_SQLITE_ERROR);
}

/**
 * @tc.name: ExecuteForLastInsertedRowId_001
 * @tc.desc: InsertWithDetail maps success, ignored conflicts and statement failures to row ids.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, ExecuteForLastInsertedRowId_001, TestSize.Level2)
{
    auto store = OpenRealStore(POOL_DB);
    ASSERT_NE(store, nullptr);
    auto &impl = static_cast<RdbStoreImpl &>(*store);
    ValuesBucket row;
    row.PutInt("id", 10);
    row.PutString("name", "frank");
    auto inserted = impl.InsertWithDetail("test", row, InsertConfig{});
    EXPECT_EQ(inserted.first.code, E_OK);
    EXPECT_EQ(inserted.second, 10);

    InsertConfig ignoreConfig;
    ignoreConfig.resolution = ConflictResolution::ON_CONFLICT_IGNORE;
    auto ignored = impl.InsertWithDetail("test", row, ignoreConfig);
    EXPECT_EQ(ignored.first.code, E_OK);
    EXPECT_EQ(ignored.second, -1);

    ValuesBucket partial;
    partial.PutInt("id", 11);
    auto violated = impl.InsertWithDetail("test", partial, InsertConfig{});
    EXPECT_NE(violated.first.code, E_OK);
    EXPECT_EQ(violated.second, -1);

    auto missing = impl.InsertWithDetail("missing", row, InsertConfig{});
    EXPECT_NE(missing.first.code, E_OK);
}

/**
 * @tc.name: ExecuteForChangedRowCount_001
 * @tc.desc: ExecuteForChangedRowCount returns the changed rows of the update statement.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, ExecuteForChangedRowCount_001, TestSize.Level2)
{
    auto store = OpenRealStore(POOL_DB);
    ASSERT_NE(store, nullptr);
    EXPECT_EQ(store->ExecuteSql("INSERT INTO test (id, name) VALUES (10, 'frank')"), E_OK);
    int64_t changed = 0;
    EXPECT_EQ(store->ExecuteForChangedRowCount(changed, "UPDATE test SET name = 'grace' WHERE id = 10", {}), E_OK);
    EXPECT_EQ(changed, 1);
    EXPECT_NE(store->ExecuteForChangedRowCount(changed, "UPDATE missing SET id = 1", {}), E_OK);
}

/**
 * @tc.name: InnerBackupEncrypt_001
 * @tc.desc: Backup of an encrypted open store runs the encrypt-algo and attach-backup chain.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, InnerBackupEncrypt_001, TestSize.Level2)
{
    RdbHelper::DeleteRdbStore(POOL_ENCRYPT);
    TestTableOpenCallback callback;
    int errCode = E_ERROR;
    RdbStoreConfig config(POOL_ENCRYPT);
    config.SetEncryptStatus(true);
    auto store = RdbHelper::GetRdbStore(config, 1, callback, errCode);
    ASSERT_NE(store, nullptr);
    EXPECT_EQ(errCode, E_OK);
    ValuesBucket row;
    row.PutInt("id", 1);
    row.PutString("name", "alice");
    int64_t rowId = 0;
    EXPECT_EQ(store->Insert(rowId, "test", row), E_OK);
    auto result = static_cast<RdbStoreImpl &>(*store).BackupWithDetail(POOL_BACKUP, {}, true);
    EXPECT_EQ(result.code, E_OK);
    EXPECT_EQ(store->Rekey(RdbStoreConfig::CryptoParam{}), E_OK);
    store = nullptr;
    RdbHelper::ClearCache();
    RdbHelper::DeleteRdbStore(POOL_ENCRYPT);
    RdbHelper::DeleteRdbStore(POOL_BACKUP);
}

/**
 * @tc.name: BackupSlaveDb_001
 * @tc.desc: Backing up a slave-named database on a manual-trigger store runs the slave backup path.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, BackupSlaveDb_001, TestSize.Level2)
{
    RdbHelper::DeleteRdbStore(POOL_TRIGGER);
    TestTableOpenCallback callback;
    int errCode = E_ERROR;
    RdbStoreConfig config(POOL_TRIGGER);
    config.SetHaMode(HAMode::MANUAL_TRIGGER);
    auto store = RdbHelper::GetRdbStore(config, 1, callback, errCode);
    ASSERT_NE(store, nullptr);
    EXPECT_EQ(errCode, E_OK);
    std::string slaveName = static_cast<RdbStoreImpl &>(*store).GetSlaveName(POOL_TRIGGER);
    auto result = static_cast<RdbStoreImpl &>(*store).BackupWithDetail(slaveName, {}, true);
    EXPECT_NE(result.code, E_NOT_SUPPORT);
    store = nullptr;
    RdbHelper::ClearCache();
    RdbHelper::DeleteRdbStore(POOL_TRIGGER);
}

/**
 * @tc.name: SetDefaultEncryptSqlMock_001
 * @tc.desc: SetDefaultEncryptSql surfaces the mocked Prepare and Execute failures with messages.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, SetDefaultEncryptSqlMock_001, TestSize.Level2)
{
    RdbStoreImpl store{ RdbStoreConfig(POOL_DB) };
    EXPECT_CALL(*mockStatement, Prepare(_)).WillOnce(Return(E_ERROR)).WillRepeatedly(Return(E_OK));
    EXPECT_CALL(*mockStatement, Execute(An<const std::vector<ValueObject> &>()))
        .WillOnce(Return(E_ERROR))
        .WillRepeatedly(Return(E_OK));
    RdbStoreConfig config(POOL_DB);
    auto prepareFail = store.SetDefaultEncryptSql(mockStatement, "PRAGMA cipher_default_attach_kdf_iter=1", config);
    EXPECT_EQ(prepareFail.code, E_ERROR);
    auto executeFail = store.SetDefaultEncryptSql(mockStatement, "PRAGMA cipher_default_attach_kdf_iter=1", config);
    EXPECT_EQ(executeFail.code, E_ERROR);
    auto ok = store.SetDefaultEncryptSql(mockStatement, "PRAGMA cipher_default_attach_kdf_iter=1", config);
    EXPECT_EQ(ok.code, E_OK);
}

/**
 * @tc.name: SetDefaultEncryptAlgoMock_001
 * @tc.desc: SetDefaultEncryptAlgo surfaces the statement failure and per-step execute failures.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, SetDefaultEncryptAlgoMock_001, TestSize.Level2)
{
    RdbStoreImpl store{ RdbStoreConfig(POOL_DB) };
    RdbStoreConfig config(POOL_DB);
    RdbStoreConfig::CryptoParam param;
    param.encryptKey_ = { 1, 2, 3, 4 };
    param.iterNum = 1;
    config.SetCryptoParam(param);

    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _))
        .WillOnce(Return(std::make_pair(E_ERROR, nullptr)))
        .WillRepeatedly(Return(std::make_pair(E_OK, mockStatement)));
    auto noStmt = store.SetDefaultEncryptAlgo(mockConnection, config);
    EXPECT_NE(noStmt.code, E_OK);

    EXPECT_CALL(*mockStatement, Prepare(_)).WillRepeatedly(Return(E_OK));
    EXPECT_CALL(*mockStatement, Execute(An<const std::vector<ValueObject> &>()))
        .WillOnce(Return(E_ERROR)) // 1st round: cipher step fails.
        .WillOnce(Return(E_OK))    // 2nd round: cipher step.
        .WillOnce(Return(E_OK))    // 2nd round: kdf-iter step.
        .WillOnce(Return(E_OK))    // 2nd round: hmac step.
        .WillOnce(Return(E_OK))    // 2nd round: kdf-algo step.
        .WillOnce(Return(E_OK))    // 2nd round: page-size step.
        .WillOnce(Return(E_OK))    // 3rd round: cipher step.
        .WillOnce(Return(E_OK))    // 3rd round: kdf-iter step.
        .WillOnce(Return(E_ERROR)) // 3rd round: hmac step fails.
        .WillOnce(Return(E_OK))    // 4th round: cipher step.
        .WillOnce(Return(E_OK))    // 4th round: kdf-iter step.
        .WillOnce(Return(E_OK))    // 4th round: hmac step.
        .WillOnce(Return(E_ERROR)) // 4th round: kdf-algo step fails.
        .WillRepeatedly(Return(E_OK));
    auto cipherFail = store.SetDefaultEncryptAlgo(mockConnection, config);
    EXPECT_NE(cipherFail.code, E_OK);
    auto allOk = store.SetDefaultEncryptAlgo(mockConnection, config);
    EXPECT_EQ(allOk.code, E_OK);
    auto hmacFail = store.SetDefaultEncryptAlgo(mockConnection, config);
    EXPECT_NE(hmacFail.code, E_OK);
    auto kdfAlgoFail = store.SetDefaultEncryptAlgo(mockConnection, config);
    EXPECT_NE(kdfAlgoFail.code, E_OK);
}

/**
 * @tc.name: SetDefaultEncryptAlgoMock_002
 * @tc.desc: SetDefaultEncryptAlgo skips the kdf-iter step when the iteration count is zero.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, SetDefaultEncryptAlgoMock_002, TestSize.Level2)
{
    RdbStoreImpl store{ RdbStoreConfig(POOL_DB) };
    RdbStoreConfig config(POOL_DB);
    RdbStoreConfig::CryptoParam param;
    param.encryptKey_ = { 1, 2, 3, 4 };
    param.iterNum = 0;
    config.SetCryptoParam(param);
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _))
        .WillRepeatedly(Return(std::make_pair(E_OK, mockStatement)));
    EXPECT_CALL(*mockStatement, Prepare(_)).WillRepeatedly(Return(E_OK));
    EXPECT_CALL(*mockStatement, Execute(An<const std::vector<ValueObject> &>()))
        .WillRepeatedly(Return(E_OK));
    auto ok = store.SetDefaultEncryptAlgo(mockConnection, config);
    EXPECT_EQ(ok.code, E_OK);
}

/**
 * @tc.name: BeginVectorTransaction_001
 * @tc.desc: Failed BEGIN removes the transaction id. Successful BEGIN keeps it until rollback.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, BeginVectorTransaction_001, TestSize.Level2)
{
    RdbStoreConfig config(VECTOR_DB);
    config.SetDBType(DB_VECTOR);
    config.SetIsVector(true);
    RdbStoreImpl store(config);
    InstallMockWriter(store);
    auto create = [connection = mockConnection] { return std::make_pair(E_OK, connection); };
    store.GetPool()->trans_.InitMembers(create, 1, 1, false);
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillRepeatedly(Return(std::make_pair(E_OK, mockStatement)));
    EXPECT_CALL(*mockStatement, Execute(An<const ValueObjects &>()))
        .WillOnce(Return(E_SQLITE_BUSY)).WillRepeatedly(Return(E_OK));
    auto [err, failedId] = store.BeginTransWithDetail();
    EXPECT_EQ(err.code, E_SQLITE_BUSY);
    EXPECT_FALSE(store.trxConnMap_.Contains(failedId));

    auto [success, id] = store.BeginTransWithDetail();
    ASSERT_EQ(success.code, E_OK);
    EXPECT_TRUE(store.trxConnMap_.Contains(id));
    EXPECT_EQ(store.RollBackWithDetail(id).code, E_OK);
    EXPECT_FALSE(store.trxConnMap_.Contains(id));
}

/**
 * @tc.name: ExecuteByTrxIdMock_001
 * @tc.desc: ExecuteByTrxId surfaces the statement and execute failures and the success of a transaction.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, ExecuteByTrxIdMock_001, TestSize.Level2)
{
    RdbStoreConfig vectorConfig(VECTOR_DB);
    vectorConfig.SetDBType(DB_VECTOR);
    vectorConfig.SetIsVector(true);
    RdbStoreImpl vectorStore(vectorConfig);
    const std::string sql = "INSERT INTO test (id) VALUES (1)";
    EXPECT_EQ(vectorStore.ExecuteByTrxId(sql, 0, false, {}).code, E_INVALID_ARGS);

    vectorStore.trxConnMap_.Insert(1, mockConnection);
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _))
        .WillOnce(Return(std::make_pair(E_ERROR, nullptr)))
        .WillOnce(Return(std::make_pair(E_OK, nullptr)))
        .WillRepeatedly(Return(std::make_pair(E_OK, mockStatement)));
    auto noStmt = vectorStore.ExecuteByTrxId(sql, 1, false, {});
    EXPECT_NE(noStmt.code, E_OK);
    auto nullStmt = vectorStore.ExecuteByTrxId(sql, 1, false, {});
    EXPECT_NE(nullStmt.code, E_OK);

    EXPECT_CALL(*mockStatement, Execute(An<const std::vector<ValueObject> &>()))
        .WillOnce(Return(E_ERROR))
        .WillRepeatedly(Return(E_OK));
    auto execFail = vectorStore.ExecuteByTrxId(sql, 1, false, {});
    EXPECT_EQ(execFail.code, E_ERROR);
    auto ok = vectorStore.ExecuteByTrxId(sql, 1, true, {});
    EXPECT_EQ(ok.code, E_OK);
    EXPECT_FALSE(vectorStore.trxConnMap_.Contains(1));
}

/**
 * @tc.name: TransDbBatchInsert_001
 * @tc.desc: TransDB BatchInsertWithDetail returns early for empty rows and sinks one row.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, TransDbBatchInsert_001, TestSize.Level2)
{
    auto transDb = std::make_shared<TransDB>(mockConnection, POOL_DB);
    RefRows empty;
    auto early = transDb->BatchInsertWithDetail("test", empty);
    EXPECT_EQ(early.first.code, E_OK);
    EXPECT_EQ(early.second, 0);

    RefRows rows;
    ValuesBucket row;
    row.PutInt("id", 1);
    rows.Put(row);
    EXPECT_CALL(*mockConnection, CreateStatement(_, _, _)).WillOnce(Return(std::make_pair(E_ERROR, nullptr)));
    auto noStmt = transDb->BatchInsertWithDetail("test", rows);
    EXPECT_EQ(noStmt.first.code, E_ERROR);
}


/**
 * @tc.name: ReadOnlyRejects_001
 * @tc.desc: A read-only store rejects the write entry points with E_NOT_SUPPORT.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, ReadOnlyRejects_001, TestSize.Level2)
{
    ASSERT_NE(OpenRealStore(POOL_DB), nullptr);
    RdbHelper::ClearCache();
    TestTableOpenCallback callback;
    RdbStoreConfig config(POOL_DB);
    config.SetReadOnly(true);
    int errCode = E_ERROR;
    auto store = RdbHelper::GetRdbStore(config, 1, callback, errCode);
    ASSERT_NE(store, nullptr);
    auto &impl = static_cast<RdbStoreImpl &>(*store);

    EXPECT_EQ(impl.BeginTransactionWithDetail().code, E_NOT_SUPPORT);
    EXPECT_EQ(impl.RollBackWithDetail().code, E_NOT_SUPPORT);
    EXPECT_EQ(impl.SetVersionWithDetail(2).code, E_NOT_SUPPORT);
    int64_t rowId = 0;
    EXPECT_EQ(impl.ExecuteForLastInsertedRowId(rowId, "INSERT INTO test (id) VALUES (1)", {}), E_NOT_SUPPORT);
    auto detached = impl.DetachWithDetail("alias", 0);
    EXPECT_EQ(detached.first.code, E_NOT_SUPPORT);
    EXPECT_EQ(impl.ExecuteSqlWithDetail("INSERT INTO test (id) VALUES (1)", {}).code, E_NOT_SUPPORT);
}

/**
 * @tc.name: TransactionNoSession_001
 * @tc.desc: Rollback without a begun session reports the no-transaction error and commit is lenient.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, TransactionNoSession_001, TestSize.Level2)
{
    auto store = OpenRealStore(POOL_DB);
    ASSERT_NE(store, nullptr);
    auto &impl = static_cast<RdbStoreImpl &>(*store);

    EXPECT_EQ(impl.RollBackWithDetail().code, E_NO_TRANSACTION_IN_SESSION);
    EXPECT_EQ(impl.CommitWithDetail().code, E_OK);
}

/**
 * @tc.name: TransactionCommitRollback_001
 * @tc.desc: A begun session commits the write and a second session rolls back cleanly.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, TransactionCommitRollback_001, TestSize.Level1)
{
    RdbHelper::DeleteRdbStore(POOL_DB);
    TestTableOpenCallback callback;
    RdbStoreConfig config(POOL_DB);
    config.SetJournalMode(JournalMode::MODE_DELETE);
    int errCode = E_ERROR;
    auto store = RdbHelper::GetRdbStore(config, 1, callback, errCode);
    ASSERT_NE(store, nullptr);
    auto &impl = static_cast<RdbStoreImpl &>(*store);
    EXPECT_EQ(impl.BeginTransactionWithDetail().code, E_OK);
    int64_t rowId = 0;
    EXPECT_EQ(impl.ExecuteForLastInsertedRowId(rowId, "INSERT INTO test (id, name) VALUES (1, 'a')", {}), E_OK);
    EXPECT_EQ(impl.CommitWithDetail().code, E_OK);

    EXPECT_EQ(impl.BeginTransactionWithDetail().code, E_OK);
    EXPECT_EQ(impl.ExecuteForLastInsertedRowId(rowId, "INSERT INTO test (id, name) VALUES (2, 'b')", {}), E_OK);
    EXPECT_EQ(impl.RollBackWithDetail().code, E_OK);
}

/**
 * @tc.name: ExecuteBusyFamily_001
 * @tc.desc: A raw exclusive lock makes the execute family report the busy statement error.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, ExecuteBusyFamily_001, TestSize.Level1)
{
    auto store = OpenRealStore(POOL_DB);
    ASSERT_NE(store, nullptr);
    auto &impl = static_cast<RdbStoreImpl &>(*store);

    sqlite3 *raw = nullptr;
    ASSERT_EQ(sqlite3_open(POOL_DB.c_str(), &raw), SQLITE_OK);
    ASSERT_EQ(sqlite3_exec(raw, "BEGIN EXCLUSIVE", nullptr, nullptr, nullptr), SQLITE_OK);

    int64_t rowId = 0;
    EXPECT_NE(impl.ExecuteForLastInsertedRowId(rowId, "INSERT INTO test (id, name) VALUES (2, 'b')", {}), E_OK);
    EXPECT_NE(impl.ExecuteSqlWithDetail("INSERT INTO test (id, name) VALUES (3, 'c')", {}).code, E_OK);
    EXPECT_NE(impl.ExecuteSqlWithDetail("ATTACH DATABASE ':memory:' AS busy_alias", {}).code, E_OK);
    int64_t changed = 0;
    EXPECT_NE(impl.ExecuteForChangedRowCount(changed, "INSERT INTO test (id, name) VALUES (4, 'd')", {}), E_OK);
    EXPECT_NE(impl.ExecuteExt("INSERT INTO test (id, name) VALUES (5, 'e')", {}).first, E_OK);
    EXPECT_NE(impl.SetVersionWithDetail(2).code, E_OK);
    EXPECT_NE(impl.BeginTransactionWithDetail().code, E_OK);

    sqlite3_exec(raw, "ROLLBACK", nullptr, nullptr, nullptr);
    sqlite3_close(raw);
}

/**
 * @tc.name: AttachDetachWithService_001
 * @tc.desc: Attach and detach a real database and the detach notifies the sync service.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, AttachDetachWithService_001, TestSize.Level1)
{
    const std::string attachTarget = RDB_TEST_PATH + "rdb_impl_attach_target.db";
    RdbHelper::DeleteRdbStore(attachTarget);
    TestTableOpenCallback callback;
    RdbStoreConfig targetConfig(attachTarget);
    targetConfig.SetJournalMode(JournalMode::MODE_DELETE);
    int errCode = E_ERROR;
    ASSERT_NE(RdbHelper::GetRdbStore(targetConfig, 1, callback, errCode), nullptr);
    RdbHelper::ClearCache();

    auto service = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_)).WillRepeatedly(Return(std::make_pair(E_OK, service)));
    EXPECT_CALL(*service, Enable(_)).WillRepeatedly(Return(E_OK));

    RdbHelper::DeleteRdbStore(POOL_DB);
    RdbStoreConfig config(POOL_DB);
    config.SetJournalMode(JournalMode::MODE_DELETE);
    config.EnableDumpStackOnFileDeletion(true);
    errCode = E_ERROR;
    auto store = RdbHelper::GetRdbStore(config, 1, callback, errCode);
    ASSERT_NE(store, nullptr);
    auto &impl = static_cast<RdbStoreImpl &>(*store);

    auto attached = impl.AttachWithDetail(targetConfig, "svc_alias", 3);
    EXPECT_EQ(attached.first.code, E_OK);
    auto detached = impl.DetachWithDetail("svc_alias", 3);
    EXPECT_EQ(detached.first.code, E_OK);
    RdbHelper::DeleteRdbStore(attachTarget);
}

/**
 * @tc.name: AttachJournalWAL_001
 * @tc.desc: The raw attach sql is rejected while the store runs in WAL journal mode.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, AttachJournalWAL_001, TestSize.Level2)
{
    auto store = OpenRealStore(POOL_DB);
    ASSERT_NE(store, nullptr);
    auto &impl = static_cast<RdbStoreImpl &>(*store);
    auto attach = impl.ExecuteSqlWithDetail("ATTACH DATABASE ':memory:' AS wal_alias", {});
    EXPECT_EQ(attach.code, E_NOT_SUPPORTED_ATTACH_IN_WAL_MODE);
}

/**
 * @tc.name: RegisterMatrix_AutoSyncIntervalDefault_Test
 * @tc.desc: RegisterMatrix without a configured search interval forwards 0 to the service.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RegisterMatrix_AutoSyncIntervalDefault_Test, TestSize.Level2)
{
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_))
        .WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));
    // default config: GetSearchAutoSyncInterval() == 0 must be passed through as the third argument
    EXPECT_CALL(*mockRdbService, RegisterMatrix(_, _, 0u)).Times(1).WillOnce(Return(E_OK));

    OHOS::DistributedRdb::RdbSyncerParam param;
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    EXPECT_EQ(config.GetSearchAutoSyncInterval(), 0u);
    RdbStoreImpl::RegisterMatrix(config, param, 0);
}

/**
 * @tc.name: RegisterMatrix_AutoSyncIntervalPassthrough_Test
 * @tc.desc: RegisterMatrix forwards the configured search interval to the service as the third argument.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStoreImplConditionTest, RegisterMatrix_AutoSyncIntervalPassthrough_Test, TestSize.Level2)
{
    auto mockRdbService = std::make_shared<MockRdbService>();
    EXPECT_CALL(*mockRdbManagerImpl, GetRdbService(_))
        .WillRepeatedly(Return(std::make_pair(E_OK, mockRdbService)));
    // configured interval 500 must be forwarded verbatim
    EXPECT_CALL(*mockRdbService, RegisterMatrix(_, _, 500u)).Times(1).WillOnce(Return(E_OK));

    OHOS::DistributedRdb::RdbSyncerParam param;
    RdbStoreConfig config(RdbStoreImplConditionTest::databaseName);
    config.SetSearchAutoSyncInterval(500);
    RdbStoreImpl::RegisterMatrix(config, param, 0);
}
