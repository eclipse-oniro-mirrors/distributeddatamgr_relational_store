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

#ifndef RICHARD_RELATION_FUZZER_H
#define RICHARD_RELATION_FUZZER_H

#include <cstddef>
#include <cstdint>

#define FUZZ_PROJECT_NAME "richard_relation_fuzzer"

namespace OHOS {
constexpr size_t K_MAX_IDENTIFIER_LENGTH = 32;
constexpr size_t K_MAX_TEXT_LENGTH = 64;
constexpr size_t K_MAX_BLOB_LENGTH = 64;
constexpr size_t K_MAX_FLOAT_VECTOR_LENGTH = 16;
constexpr size_t K_MAX_BIG_INT_LENGTH = 16;
constexpr uint32_t K_MAX_ASSET_COUNT = 6;
constexpr size_t K_MAX_FIELD_COUNT = 6;
constexpr size_t K_MAX_PLUGIN_COUNT = 8;
constexpr int32_t K_OVERSIZED_PLUGIN_COUNT = 64;
constexpr size_t K_SMALL_BUFFER_LENGTH = 1;
constexpr size_t K_LARGE_BUFFER_LENGTH = 128;
constexpr int32_t K_INVALID_NEGATIVE_ONE = -1;
constexpr int32_t K_INVALID_ENUM_VALUE = 99;
constexpr int32_t K_INVALID_ZERO_VALUE = 0;
constexpr int64_t K_INVALID_PAGE_SIZE = 3;
constexpr int32_t K_MAX_RETURNING_COUNT = 32;

enum class FuzzStage : uint8_t {
    ASSET = 0,
    DATA_VALUE,
    DATA_VALUES,
    BUCKET,
    V_BUCKETS,
    PREDICATE,
    CRYPTO,
    CONFIG_AND_RETURNING,
    COUNT,
};

enum class ValueKind : uint8_t {
    NULL_VALUE = 0,
    INT64,
    REAL,
    TEXT,
    BLOB,
    ASSET,
    ASSETS,
    FLOAT_VECTOR,
    UNLIMITED_INT,
    COUNT,
};

enum class PredicateKind : uint8_t {
    EQUAL_TO = 0,
    NOT_EQUAL_TO,
    BEGIN_WRAP,
    END_WRAP,
    OR_OPERATE,
    AND_OPERATE,
    IS_NULL,
    IS_NOT_NULL,
    LIKE,
    BETWEEN,
    NOT_BETWEEN,
    GREATER_THAN,
    LESS_THAN,
    GREATER_THAN_OR_EQUAL_TO,
    LESS_THAN_OR_EQUAL_TO,
    ORDER_BY,
    DISTINCT,
    LIMIT,
    OFFSET,
    GROUP_BY,
    IN,
    NOT_IN,
    CLEAR,
    COUNT,
};

enum class PredicateObjectKind : uint8_t {
    INT64_SINGLE = 0,
    INT64_PAIR,
    DOUBLE_SINGLE,
    DOUBLE_PAIR,
    TEXT_SINGLE,
    TEXT_LIST,
    COUNT,
};

enum class AssetStatusKind : uint8_t {
    NULL_STATUS = 0,
    NORMAL,
    INSERT,
    UPDATE,
    DELETE,
    ABNORMAL,
    DOWNLOADING,
    COUNT,
};

enum class OrderKind : uint8_t {
    ASC = 0,
    DESC,
    COUNT,
};
} // namespace OHOS

#endif // RICHARD_RELATION_FUZZER_H
