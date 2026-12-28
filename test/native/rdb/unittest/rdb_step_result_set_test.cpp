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

#include <gtest/gtest.h>

#include <climits>
#include <string>

#include "cache_result_set.h"
#include "sqlite_connection.h"
#include "step_result_set.h"
#include "common.h"
#include "rdb_errno.h"
#include "rdb_helper.h"
#include "rdb_open_callback.h"
#include "sqlite_sql_builder.h"

using namespace testing::ext;
using namespace OHOS::NativeRdb;
namespace OHOS {
namespace NativeRdb {
struct ResultSetData {
    std::string strValue;
    int iValue;
    double dValue;
    std::vector<uint8_t> blobValue;
};

class RdbStepResultSetTest : public testing::Test {
public:
    static void SetUpTestCase(void);
    static void TearDownTestCase(void);
    void SetUp();
    void TearDown();
    void GenerateDefaultTable();
    void GenerateDefaultEmptyTable();
    void CheckColumnType(std::shared_ptr<ResultSet> resultSet, int columnIndex, ColumnType type);
    void CheckResultSetAttribute(
        std::shared_ptr<ResultSet> resultSet, int pos, bool isStart, bool isAtFirstRow, bool isEnded);
    void CheckResultSetData(int columnIndex, std::shared_ptr<ResultSet> resultSet, ResultSetData &rowData);

    static const std::string DATABASE_NAME;
    static std::shared_ptr<RdbStore> store;
    static ResultSetData g_resultSetData[3];
};

const std::string RdbStepResultSetTest::DATABASE_NAME = RDB_TEST_PATH + "stepResultSet_test.db";
std::shared_ptr<RdbStore> RdbStepResultSetTest::store = nullptr;
ResultSetData RdbStepResultSetTest::g_resultSetData[3] = { { "2", -5, 2.5, std::vector<uint8_t>{} },
    { "hello", 10, 1.0, std::vector<uint8_t>{ 66 } }, { "hello world", 3, 1.8, std::vector<uint8_t>{} } };

class RdbStepResultSetOpenCallback : public RdbOpenCallback {
public:
    int OnCreate(RdbStore &store) override;
    int OnUpgrade(RdbStore &store, int oldVersion, int newVersion) override;
    static const std::string CREATE_TABLE_TEST;
};

int RdbStepResultSetOpenCallback::OnCreate(RdbStore &store)
{
    return E_OK;
}

int RdbStepResultSetOpenCallback::OnUpgrade(RdbStore &store, int oldVersion, int newVersion)
{
    return E_OK;
}

void RdbStepResultSetTest::SetUpTestCase(void)
{
    int errCode = E_OK;
    RdbHelper::DeleteRdbStore(DATABASE_NAME);
    RdbStoreConfig config(RdbStepResultSetTest::DATABASE_NAME);
    RdbStepResultSetOpenCallback helper;
    RdbStepResultSetTest::store = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    EXPECT_NE(RdbStepResultSetTest::store, nullptr);
    EXPECT_EQ(errCode, E_OK);
}

void RdbStepResultSetTest::TearDownTestCase(void)
{
    RdbHelper::DeleteRdbStore(RdbStepResultSetTest::DATABASE_NAME);
}

void RdbStepResultSetTest::SetUp(void)
{
    store->ExecuteSql("DELETE FROM test");
}

void RdbStepResultSetTest::TearDown(void)
{
    RdbHelper::ClearCache();
}

void RdbStepResultSetTest::GenerateDefaultTable()
{
    std::string createTableSql =
        "CREATE TABLE test (id INTEGER PRIMARY KEY AUTOINCREMENT, data1 TEXT, data2 INTEGER, data3 FLOAT, data4 BLOB, "
        "data5 ASSET, data6 ASSETS, data7 floatvector(128), data8 UNLIMITED INT);";
    store->ExecuteSql(createTableSql);

    std::string insertSql = "INSERT INTO test (data1, data2, data3, data4, data5, data6, data7, data8) VALUES "
                            "(?, ?, ?, ?, ?, ?, ?, ?);";
    /* insert first entry data */
    AssetValue asset{
        .version = 0,
        .name = "123",
        .uri = "my test path",
        .createTime = "12",
        .modifyTime = "12",
    };
    vector<AssetValue> assets;
    assets.push_back(asset);
    std::vector<ValueObject> args;
    args.push_back("hello");
    args.push_back(10); // set int value 10
    args.push_back(1.0);
    args.push_back(std::vector<uint8_t>(1, 66)); // set uint8_t value 66
    args.push_back(asset);
    args.push_back(assets);
    args.push_back(std::vector<float>(1, 0.5)); // set float value 0.5
    args.push_back(BigInteger(0));
    store->ExecuteSql(insertSql, args);

    /* insert second entry data */
    args.clear();
    args.push_back("2");
    args.push_back(-5);  // set int value -5
    args.push_back(2.5); // set float value 2.5
    args.push_back(ValueObject());
    args.push_back(asset);
    args.push_back(assets);
    args.push_back(std::vector<float>(1, 0.5)); // set float value 0.5
    args.push_back(BigInteger(0));
    store->ExecuteSql(insertSql, args);

    /* insert third entry data */
    args.clear();
    args.push_back("hello world");
    args.push_back(3);   // set int value 3
    args.push_back(1.8); // set float value 1.8
    args.push_back(ValueObject());
    args.push_back(asset);
    args.push_back(assets);
    args.push_back(std::vector<float>(1, 0.5)); // set float value 0.5
    args.push_back(BigInteger(0));
    store->ExecuteSql(insertSql, args);
}

void RdbStepResultSetTest::GenerateDefaultEmptyTable()
{
    std::string createTableSql = std::string("CREATE TABLE test (id INTEGER PRIMARY KEY AUTOINCREMENT, data1 TEXT, ") +
                                 std::string("data2 INTEGER, data3 FLOAT, data4 BLOB);");
    store->ExecuteSql(createTableSql);
}

void RdbStepResultSetTest::CheckColumnType(std::shared_ptr<ResultSet> resultSet, int columnIndex, ColumnType type)
{
    ColumnType columnType;
    int iRet = resultSet->GetColumnType(columnIndex, columnType);
    EXPECT_EQ(E_OK, iRet);
    EXPECT_EQ(columnType, type);
}

void RdbStepResultSetTest::CheckResultSetAttribute(
    std::shared_ptr<ResultSet> resultSet, int pos, bool isStart, bool isAtFirstRow, bool isEnded)
{
    int position = -1;
    int iRet = resultSet->GetRowIndex(position);
    EXPECT_EQ(E_OK, iRet);
    EXPECT_EQ(pos, position);

    bool bResultSet = !isStart;
    iRet = resultSet->IsStarted(bResultSet);
    EXPECT_EQ(E_OK, iRet);
    EXPECT_EQ(isStart, bResultSet);

    bResultSet = !isAtFirstRow;
    iRet = resultSet->IsAtFirstRow(bResultSet);
    EXPECT_EQ(E_OK, iRet);
    EXPECT_EQ(isAtFirstRow, bResultSet);

    bResultSet = !isEnded;
    iRet = resultSet->IsEnded(bResultSet);
    EXPECT_EQ(E_OK, iRet);
    EXPECT_EQ(isEnded, bResultSet);
}

void RdbStepResultSetTest::CheckResultSetData(
    int columnIndex, std::shared_ptr<ResultSet> resultSet, ResultSetData &resultSetData)
{
    std::string strValue;
    int iValue;
    double dValue;
    std::vector<uint8_t> blobValue;

    int iRet = resultSet->GetString(columnIndex, strValue);
    EXPECT_EQ(E_OK, iRet);
    EXPECT_EQ(resultSetData.strValue, strValue);

    iRet = resultSet->GetInt(++columnIndex, iValue);
    EXPECT_EQ(E_OK, iRet);
    EXPECT_EQ(resultSetData.iValue, iValue);

    iRet = resultSet->GetDouble(++columnIndex, dValue);
    EXPECT_EQ(E_OK, iRet);
    EXPECT_EQ(resultSetData.dValue, dValue);

    iRet = resultSet->GetBlob(++columnIndex, blobValue);
    EXPECT_EQ(E_OK, iRet);
    EXPECT_EQ(resultSetData.blobValue.size(), blobValue.size());
    for (int i = 0; i < blobValue.size(); i++) {
        EXPECT_EQ(resultSetData.blobValue[i], blobValue[i]);
    }
}

/* *
 * @tc.name: testSqlStep017
 * @tc.desc: Abnormal testcase for build query string
 * @tc.type: FUNC
 */
HWTEST_F(RdbStepResultSetTest, testSqlStep017, TestSize.Level1)
{
    std::vector<std::string> columns = { "data1", "data2" };

    std::string outSql;
    int errCode = SqliteSqlBuilder::BuildQueryString(false, "", "", columns, "", "", "", "", 0, 0, outSql);
    EXPECT_EQ(E_EMPTY_TABLE_NAME, errCode);
}

/* *
 * @tc.name: testSqlStep018
 * @tc.desc: Abnormal testcase for build query string
 * @tc.type: FUNC
 */
HWTEST_F(RdbStepResultSetTest, testSqlStep018, TestSize.Level1)
{
    AbsRdbPredicates predicates("test");
    std::vector<std::string> columns;
    std::string logTable = "naturalbase_rdb_aux_test_log";
    std::string sqlstr;
    std::pair<bool, bool> queryStatus = { false, false };

    // logtable is empty && tableName is not empty
    queryStatus = { false, true };
    sqlstr = SqliteSqlBuilder::BuildCursorQueryString(predicates, columns, "", queryStatus);
    EXPECT_EQ("", sqlstr);

    // logtable is empty && tableName is empty
    AbsRdbPredicates emptyPredicates("");
    std::string tableName = emptyPredicates.GetTableName();
    EXPECT_EQ("", tableName);
    sqlstr = SqliteSqlBuilder::BuildCursorQueryString(emptyPredicates, columns, "", queryStatus);
    EXPECT_EQ("", sqlstr);

    // logtable is not empty && tableName is empty
    sqlstr = SqliteSqlBuilder::BuildCursorQueryString(emptyPredicates, columns, logTable, queryStatus);
    EXPECT_EQ("", sqlstr);

    // Distinct is false, clumns is empty
    sqlstr = SqliteSqlBuilder::BuildCursorQueryString(predicates, columns, logTable, queryStatus);
    std::string value = "SELECT test.*, naturalbase_rdb_aux_test_log.cursor, CASE "
                        "WHEN naturalbase_rdb_aux_test_log.flag & 0x8 = 0x8 "
                        "THEN true ELSE false END AS deleted_flag, CASE "
                        "WHEN naturalbase_rdb_aux_test_log.flag & 0x808 = 0x808 THEN 3 WHEN "
                        "naturalbase_rdb_aux_test_log.flag & 0x800 = 0x800 THEN 1 WHEN "
                        "naturalbase_rdb_aux_test_log.flag & 0x8 = 0x8 THEN 2 ELSE 0 END AS data_status "
                        "FROM test INNER JOIN naturalbase_rdb_aux_test_log "
                        "ON test.ROWID = naturalbase_rdb_aux_test_log.data_key";
    EXPECT_EQ(value, sqlstr);

    // Distinct is true, clumns is not empty
    predicates.Distinct();
    columns.push_back("name");
    sqlstr = SqliteSqlBuilder::BuildCursorQueryString(predicates, columns, logTable, queryStatus);
    value = "SELECT DISTINCT test.name, naturalbase_rdb_aux_test_log.cursor, CASE "
            "WHEN naturalbase_rdb_aux_test_log.flag & 0x8 = 0x8 "
            "THEN true ELSE false END AS deleted_flag, CASE "
            "WHEN naturalbase_rdb_aux_test_log.flag & 0x808 = 0x808 THEN 3 WHEN "
            "naturalbase_rdb_aux_test_log.flag & 0x800 = 0x800 THEN 1 WHEN "
            "naturalbase_rdb_aux_test_log.flag & 0x8 = 0x8 THEN 2 ELSE 0 END AS data_status "
            "FROM test INNER JOIN naturalbase_rdb_aux_test_log "
            "ON test.ROWID = naturalbase_rdb_aux_test_log.data_key";
    EXPECT_EQ(value, sqlstr);
}

/* *
 * @tc.name: testSqlStep019
 * @tc.desc: Abnormal testcase for build query string
 * @tc.type: FUNC
 */
HWTEST_F(RdbStepResultSetTest, testSqlStep019, TestSize.Level1)
{
    AbsRdbPredicates predicates("test");
    std::vector<std::string> columns;
    std::string logTable = "naturalbase_rdb_aux_test_log";
    std::string sqlstr;
    std::pair<bool, bool> queryStatus = { true, false };

    //Distinct is false, columns has spacial field
    queryStatus = { true, false };
    columns.push_back("name");
    columns.push_back("#_sharing_resource_field");
    sqlstr = SqliteSqlBuilder::BuildCursorQueryString(predicates, columns, logTable, queryStatus);
    std::string value = "SELECT test.name, naturalbase_rdb_aux_test_log.sharing_resource AS sharing_resource_field"
                        " FROM test INNER JOIN naturalbase_rdb_aux_test_log "
                        "ON test.ROWID = naturalbase_rdb_aux_test_log.data_key";
    EXPECT_EQ(value, sqlstr);

    //Distinct is true, columns has spacial field
    predicates.Distinct();
    sqlstr = SqliteSqlBuilder::BuildCursorQueryString(predicates, columns, logTable, queryStatus);
    value = "SELECT DISTINCT test.name, naturalbase_rdb_aux_test_log.sharing_resource AS sharing_resource_field"
            " FROM test INNER JOIN naturalbase_rdb_aux_test_log "
            "ON test.ROWID = naturalbase_rdb_aux_test_log.data_key";
    EXPECT_EQ(value, sqlstr);

    //Distinct is true, columns and predicates have spacial fields
    queryStatus = { true, true };
    sqlstr = SqliteSqlBuilder::BuildCursorQueryString(predicates, columns, logTable, queryStatus);
    value = "SELECT DISTINCT test.name, naturalbase_rdb_aux_test_log.sharing_resource AS sharing_resource_field, "
            "naturalbase_rdb_aux_test_log.cursor, CASE "
            "WHEN naturalbase_rdb_aux_test_log.flag & 0x8 = 0x8 "
            "THEN true ELSE false END AS deleted_flag, CASE "
            "WHEN naturalbase_rdb_aux_test_log.flag & 0x808 = 0x808 THEN 3 WHEN "
            "naturalbase_rdb_aux_test_log.flag & 0x800 = 0x800 THEN 1 WHEN "
            "naturalbase_rdb_aux_test_log.flag & 0x8 = 0x8 THEN 2 ELSE 0 END AS data_status "
            "FROM test INNER JOIN naturalbase_rdb_aux_test_log "
            "ON test.ROWID = naturalbase_rdb_aux_test_log.data_key";
    EXPECT_EQ(value, sqlstr);
}

/**
 * @tc.name: RS_ErrMsg_001
 * @tc.desc: Verify StepResultSet GetLastErrorMsg returns non-empty message after GoToNextRow past the last row.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStepResultSetTest, RS_ErrMsg_001, TestSize.Level1)
{
    store->ExecuteSql("DROP TABLE IF EXISTS test");
    store->ExecuteSql("CREATE TABLE test (id INTEGER PRIMARY KEY, data1 TEXT)");
    auto resultSet = store->QueryByStep("SELECT * FROM test");
    ASSERT_NE(resultSet, nullptr);
    // Empty table — GoToNextRow returns E_ROW_OUT_RANGE and sets lastErrMsg_
    int ret = resultSet->GoToNextRow();
    EXPECT_NE(ret, E_OK);
    std::string errMsg = resultSet->GetLastErrorMsg();
    EXPECT_FALSE(errMsg.empty());
    resultSet->Close();
    store->ExecuteSql("DROP TABLE IF EXISTS test");
}

/**
 * @tc.name: RS_ErrMsg_002
 * @tc.desc: Verify StepResultSet GetLastErrorMsg delegates to conn_ when no error has been set.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStepResultSetTest, RS_ErrMsg_002, TestSize.Level1)
{
    store->ExecuteSql("DROP TABLE IF EXISTS test");
    store->ExecuteSql("CREATE TABLE test (id INTEGER PRIMARY KEY, data1 TEXT)");
    store->ExecuteSql("INSERT INTO test(data1) VALUES('hello')");
    auto resultSet = store->QueryByStep("SELECT * FROM test");
    ASSERT_NE(resultSet, nullptr);
    // No error occurred — GetLastErrorMsg delegates to conn_->GetLastErrorMsg()
    std::string errMsg = resultSet->GetLastErrorMsg();
    EXPECT_FALSE(errMsg.empty());
    EXPECT_NE(errMsg.find("not an error"), std::string::npos);
    resultSet->Close();
    store->ExecuteSql("DROP TABLE IF EXISTS test");
}

/**
 * @tc.name: RS_ErrMsg_003
 * @tc.desc: Verify StepResultSet GetLastErrorMsg returns empty string after Close when no error was set.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStepResultSetTest, RS_ErrMsg_003, TestSize.Level1)
{
    store->ExecuteSql("DROP TABLE IF EXISTS test");
    store->ExecuteSql("CREATE TABLE test (id INTEGER PRIMARY KEY, data1 TEXT)");
    auto resultSet = store->QueryByStep("SELECT * FROM test");
    ASSERT_NE(resultSet, nullptr);
    // Close the result set — conn_ becomes nullptr, lastErrMsg_ is empty
    resultSet->Close();
    std::string errMsg = resultSet->GetLastErrorMsg();
    EXPECT_TRUE(errMsg.empty());
    store->ExecuteSql("DROP TABLE IF EXISTS test");
}

/**
 * @tc.name: RS_ErrMsg_004
 * @tc.desc: Verify GoToNextRow reports E_STEP_RESULT_QUERY_EXCEEDED and the exact
 *           retry-exhaustion message when another connection holds an exclusive lock
 *           longer than the retry budget of StepWithRetry.
 * @tc.type: FUNC
 */
HWTEST_F(RdbStepResultSetTest, RS_ErrMsg_004, TestSize.Level1)
{
    const std::string dbPath = RDB_TEST_PATH + "rs_errmsg_004.db";
    RdbHelper::DeleteRdbStore(dbPath);
    RdbStoreConfig config(dbPath);
    config.SetJournalMode(JournalMode::MODE_DELETE);
    int errCode = E_OK;
    RdbStepResultSetOpenCallback helper;
    auto lockStore = RdbHelper::GetRdbStore(config, 1, helper, errCode);
    ASSERT_NE(lockStore, nullptr);
    ASSERT_EQ(errCode, E_OK);
    ASSERT_EQ(lockStore->ExecuteSql("CREATE TABLE test(id INTEGER PRIMARY KEY, data1 TEXT)"), E_OK);
    ASSERT_EQ(lockStore->ExecuteSql("INSERT INTO test(data1) VALUES('hello')"), E_OK);

    auto resultSet = lockStore->QueryByStep("SELECT * FROM test");
    ASSERT_NE(resultSet, nullptr);
    auto stepRs = std::static_pointer_cast<StepResultSet>(resultSet);
    ASSERT_NE(stepRs->conn_, nullptr);
    ASSERT_EQ(std::static_pointer_cast<SqliteConnection>(stepRs->conn_)->SetBusyTimeout(1), E_OK);

    sqlite3 *blocker = nullptr;
    ASSERT_EQ(sqlite3_open(dbPath.c_str(), &blocker), SQLITE_OK);
    ASSERT_NE(blocker, nullptr);
    ASSERT_EQ(sqlite3_exec(blocker, "BEGIN EXCLUSIVE", nullptr, nullptr, nullptr), SQLITE_OK);

    int ret = resultSet->GoToNextRow();
    EXPECT_EQ(ret, E_STEP_RESULT_QUERY_EXCEEDED) << "retry exhaustion must report the dedicated error code";
    EXPECT_EQ(resultSet->GetLastErrorMsg(), "Step query exceeded max retry times for busy or locked table");

    sqlite3_exec(blocker, "ROLLBACK", nullptr, nullptr, nullptr);
    ASSERT_EQ(sqlite3_close(blocker), SQLITE_OK);
    resultSet->Close();
    lockStore = nullptr;
    RdbHelper::ClearCache();
    RdbHelper::DeleteRdbStore(dbPath);
}

class StepCursorRangeTest : public testing::TestWithParam<bool> {
protected:
    void SetUp() override
    {
        config_.SetStorageMode(StorageMode::MODE_MEMORY);
        RdbStepResultSetOpenCallback callback;
        int err = E_OK;
        store_ = RdbHelper::GetRdbStore(config_, 1, callback, err);
        ASSERT_EQ(err, E_OK) << "Failed to open in-memory store";
        ASSERT_NE(store_, nullptr) << "Missing in-memory store";
    }

    void TearDown() override
    {
        store_.reset();
        EXPECT_EQ(RdbHelper::DeleteRdbStore(config_), E_OK) << "Failed to clear in-memory store";
    }

    RdbStoreConfig config_{ RDB_TEST_PATH + "step_cursor_range.db" };
    std::shared_ptr<RdbStore> store_;
};

INSTANTIATE_TEST_CASE_P(PreCount, StepCursorRangeTest, testing::Bool());

/**
 * @tc.name: Step_GetRow_EmptyReturnsOutOfRange_001
 * @tc.desc: An empty result must retain its row range error with or without a precomputed count.
 * @tc.type: FUNC
 */
HWTEST_P(StepCursorRangeTest, Step_GetRow_EmptyReturnsOutOfRange_001, TestSize.Level3)
{
    // 1. Select no rows without creating a table.
    auto result = store_->QueryByStep("SELECT 1 WHERE 0", RdbStore::Values{}, GetParam());
    ASSERT_NE(result, nullptr) << "Empty query must return a result set";
    ASSERT_EQ(result->GoToFirstRow(), E_ROW_OUT_RANGE) << "Empty result has no first row";

    // 2. Read after the failed move.
    RowEntity row;
    int err = result->GetRow(row);

    // 3. The failed read must not produce data or lose the known count.
    EXPECT_EQ(err, E_ROW_OUT_RANGE) << "GetRow on empty result";
    EXPECT_TRUE(row.Get().empty()) << "Empty result produced a row";
    EXPECT_NE(result->GetLastErrorMsg().find("row count is 0"), std::string::npos) << "Missing empty row count";
}

/**
 * @tc.name: Step_GetRow_PastEndClearsPreviousRow_001
 * @tc.desc: Reads before positioning and after the last row must fail without exposing stale data.
 * @tc.type: FUNC
 */
HWTEST_P(StepCursorRangeTest, Step_GetRow_PastEndClearsPreviousRow_001, TestSize.Level3)
{
    // 1. A failed read before positioning must not advance the cursor.
    auto result = store_->QueryByStep("SELECT 1 AS id", RdbStore::Values{}, GetParam());
    ASSERT_NE(result, nullptr) << "Single-row query failed";
    RowEntity row;
    EXPECT_EQ(result->GetRow(row), E_ROW_OUT_RANGE) << "Read before first row";
    ASSERT_EQ(result->GoToFirstRow(), E_OK) << "Cannot position on the only row";
    ASSERT_EQ(result->GetRow(row), E_OK) << "Cannot read the only row";
    ASSERT_EQ(static_cast<int>(row.Get("id")), 1) << "Missing original row";

    // 2. Reuse the populated row after reaching the end.
    ASSERT_EQ(result->GoToNextRow(), E_ROW_OUT_RANGE) << "Expected exactly one row";
    EXPECT_EQ(result->GetRow(row), E_ROW_OUT_RANGE) << "Read past last row";

    // 3. Check both the output and the cursor.
    EXPECT_TRUE(row.Get().empty()) << "Previous row leaked past the end";
    int position = -1;
    ASSERT_EQ(result->GetRowIndex(position), E_OK) << "Cannot read cursor position";
    EXPECT_EQ(position, 1) << "GetRow changed the end position";
}

} // namespace NativeRdb
} // namespace OHOS
