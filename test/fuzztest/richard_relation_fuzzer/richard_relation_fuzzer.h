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
constexpr size_t kMaxIdentifierLength = 32;
constexpr size_t kMaxTextLength = 64;
constexpr size_t kMaxBlobLength = 64;
constexpr size_t kMaxFloatVectorLength = 16;
constexpr size_t kMaxBigIntLength = 16;
constexpr uint32_t kMaxAssetCount = 6;
constexpr size_t kMaxFieldCount = 6;
constexpr size_t kMaxPluginCount = 8;
constexpr int32_t kOversizedPluginCount = 64;
constexpr size_t kSmallBufferLength = 1;
constexpr size_t kLargeBufferLength = 128;
constexpr int32_t kInvalidNegativeOne = -1;
constexpr int32_t kInvalidEnumValue = 99;
constexpr int32_t kInvalidZeroValue = 0;
constexpr int64_t kInvalidPageSize = 3;
constexpr int32_t kMaxReturningCount = 32;

enum class FuzzStage : uint8_t {
    Asset = 0,
    DataValue,
    DataValues,
    Bucket,
    VBuckets,
    Predicate,
    Crypto,
    ConfigAndReturning,
    Count,
};

enum class ValueKind : uint8_t {
    Null = 0,
    Int64,
    Real,
    Text,
    Blob,
    Asset,
    Assets,
    FloatVector,
    UnlimitedInt,
    Count,
};

enum class PredicateKind : uint8_t {
    EqualTo = 0,
    NotEqualTo,
    BeginWrap,
    EndWrap,
    OrOperate,
    AndOperate,
    IsNull,
    IsNotNull,
    Like,
    Between,
    NotBetween,
    GreaterThan,
    LessThan,
    GreaterThanOrEqualTo,
    LessThanOrEqualTo,
    OrderBy,
    Distinct,
    Limit,
    Offset,
    GroupBy,
    In,
    NotIn,
    Clear,
    Count,
};

enum class PredicateObjectKind : uint8_t {
    Int64Single = 0,
    Int64Pair,
    DoubleSingle,
    DoublePair,
    TextSingle,
    TextList,
    Count,
};

enum class AssetStatusKind : uint8_t {
    Null = 0,
    Normal,
    Insert,
    Update,
    Delete,
    Abnormal,
    Downloading,
    Count,
};

enum class OrderKind : uint8_t {
    Asc = 0,
    Desc,
    Count,
};
} // namespace OHOS

#endif // RICHARD_RELATION_FUZZER_H
