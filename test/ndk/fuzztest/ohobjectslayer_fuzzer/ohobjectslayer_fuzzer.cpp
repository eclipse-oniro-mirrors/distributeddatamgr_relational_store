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

#include "ohobjectslayer_fuzzer.h"

#include <fuzzer/FuzzedDataProvider.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "data_asset.h"
#include "oh_data_value.h"
#include "oh_data_values.h"
#include "oh_data_values_buckets.h"
#include "oh_predicates.h"
#include "oh_rdb_crypto_param.h"
#include "oh_rdb_types.h"
#include "oh_value_object.h"
#include "relational_store.h"

namespace OHOS {
namespace {
constexpr char K_IDENTIFIER_ALPHABET[] =
    "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_"
    "'\" %;/*-+=<>!|&^~`?,.()[]{}:@#$\\";

// Boundary values injected into identifiers with low probability so that the
// escaping/compositing paths of predicate field and table names stay reachable.
constexpr const char *K_IDENTIFIER_BOUNDARIES[] = {
    "", " ", "'", "\"", "%", "_", "*", ";", "\\", "/*x*/", "--", "' OR 1=1 --",
    "tbl%", "\\x80\\xff", "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
};
constexpr size_t K_IDENTIFIER_BOUNDARY_COUNT =
    sizeof(K_IDENTIFIER_BOUNDARIES) / sizeof(K_IDENTIFIER_BOUNDARIES[0]);
constexpr size_t K_SINGLE_VALUE_COUNT = 1;
constexpr size_t K_PAIR_VALUE_COUNT = 2;

constexpr std::array<FuzzStage, static_cast<size_t>(FuzzStage::COUNT)> K_FUZZ_STAGES = {
    FuzzStage::ASSET,
    FuzzStage::DATA_VALUE,
    FuzzStage::DATA_VALUES,
    FuzzStage::BUCKET,
    FuzzStage::V_BUCKETS,
    FuzzStage::PREDICATE,
    FuzzStage::CRYPTO,
    FuzzStage::CONFIG_AND_RETURNING,
};

constexpr std::array<ValueKind, static_cast<size_t>(ValueKind::COUNT)> K_VALUE_KINDS = {
    ValueKind::NULL_VALUE,
    ValueKind::INT64,
    ValueKind::REAL,
    ValueKind::TEXT,
    ValueKind::BLOB,
    ValueKind::ASSET,
    ValueKind::ASSETS,
    ValueKind::FLOAT_VECTOR,
    ValueKind::UNLIMITED_INT,
};

constexpr std::array<PredicateKind, static_cast<size_t>(PredicateKind::COUNT)> K_PREDICATE_KINDS = {
    PredicateKind::EQUAL_TO,
    PredicateKind::NOT_EQUAL_TO,
    PredicateKind::BEGIN_WRAP,
    PredicateKind::END_WRAP,
    PredicateKind::OR_OPERATE,
    PredicateKind::AND_OPERATE,
    PredicateKind::IS_NULL,
    PredicateKind::IS_NOT_NULL,
    PredicateKind::LIKE,
    PredicateKind::BETWEEN,
    PredicateKind::NOT_BETWEEN,
    PredicateKind::GREATER_THAN,
    PredicateKind::LESS_THAN,
    PredicateKind::GREATER_THAN_OR_EQUAL_TO,
    PredicateKind::LESS_THAN_OR_EQUAL_TO,
    PredicateKind::ORDER_BY,
    PredicateKind::DISTINCT,
    PredicateKind::LIMIT,
    PredicateKind::OFFSET,
    PredicateKind::GROUP_BY,
    PredicateKind::IN,
    PredicateKind::NOT_IN,
    PredicateKind::CLEAR,
};

constexpr std::array<AssetStatusKind, static_cast<size_t>(AssetStatusKind::COUNT)> K_ASSET_STATUS_KINDS = {
    AssetStatusKind::NULL_STATUS,
    AssetStatusKind::NORMAL,
    AssetStatusKind::INSERT,
    AssetStatusKind::UPDATE,
    AssetStatusKind::DELETE,
    AssetStatusKind::ABNORMAL,
    AssetStatusKind::DOWNLOADING,
};

constexpr std::array<OrderKind, static_cast<size_t>(OrderKind::COUNT)> K_ORDER_KINDS = {
    OrderKind::ASC,
    OrderKind::DESC,
};

constexpr std::array<int, 4> K_SECURITY_LEVELS = {
    static_cast<int>(S1),
    static_cast<int>(S2),
    static_cast<int>(S3),
    static_cast<int>(S4),
};

constexpr std::array<int, 5> K_SECURITY_AREAS = {
    static_cast<int>(RDB_SECURITY_AREA_EL1),
    static_cast<int>(RDB_SECURITY_AREA_EL2),
    static_cast<int>(RDB_SECURITY_AREA_EL3),
    static_cast<int>(RDB_SECURITY_AREA_EL4),
    static_cast<int>(RDB_SECURITY_AREA_EL5),
};

constexpr std::array<int, K_PAIR_VALUE_COUNT> K_DB_TYPES = {
    static_cast<int>(RDB_SQLITE),
    static_cast<int>(RDB_CAYLEY),
};

constexpr std::array<Rdb_Tokenizer, 3> K_TOKENIZERS = {
    RDB_NONE_TOKENIZER,
    RDB_ICU_TOKENIZER,
    RDB_CUSTOM_TOKENIZER,
};

constexpr std::array<Rdb_EncryptionAlgo, 3> K_ENCRYPTION_ALGOS = {
    RDB_AES_256_GCM,
    RDB_AES_256_CBC,
    RDB_PLAIN_TEXT,
};

constexpr std::array<Rdb_HmacAlgo, 3> K_HMAC_ALGOS = {
    RDB_HMAC_SHA1,
    RDB_HMAC_SHA256,
    RDB_HMAC_SHA512,
};

constexpr std::array<Rdb_KdfAlgo, 3> K_KDF_ALGOS = {
    RDB_KDF_SHA1,
    RDB_KDF_SHA256,
    RDB_KDF_SHA512,
};

constexpr std::array<int64_t, 4> K_VALID_PAGE_SIZES = {
    1024,
    2048,
    4096,
    8192,
};

template<typename T, size_t N>
T ConsumeFromArray(FuzzedDataProvider &provider, const std::array<T, N> &values)
{
    const size_t index = provider.ConsumeIntegralInRange<size_t>(0, N - 1);
    return values[index];
}

std::string ConsumeIdentifier(FuzzedDataProvider &provider, size_t maxLength)
{
    const size_t pick = provider.ConsumeIntegralInRange<size_t>(0, K_IDENTIFIER_BOUNDARY_COUNT);
    if (pick < K_IDENTIFIER_BOUNDARY_COUNT) {
        return K_IDENTIFIER_BOUNDARIES[pick];
    }
    const size_t alphabetLength = sizeof(K_IDENTIFIER_ALPHABET) - 1;
    const size_t length = provider.ConsumeIntegralInRange<size_t>(1, maxLength);
    std::string identifier;
    identifier.reserve(length);
    for (size_t i = 0; i < length; ++i) {
        const size_t index = provider.ConsumeIntegralInRange<size_t>(0, alphabetLength - 1);
        identifier.push_back(K_IDENTIFIER_ALPHABET[index]);
    }
    return identifier;
}

std::string ConsumeText(FuzzedDataProvider &provider, size_t maxLength)
{
    return provider.ConsumeRandomLengthString(maxLength);
}

std::vector<uint8_t> ConsumeBlob(FuzzedDataProvider &provider)
{
    const size_t length = provider.ConsumeIntegralInRange<size_t>(1, K_MAX_BLOB_LENGTH);
    return provider.ConsumeBytes<uint8_t>(length);
}

std::vector<float> ConsumeFloatVector(FuzzedDataProvider &provider)
{
    const size_t length = provider.ConsumeIntegralInRange<size_t>(1, K_MAX_FLOAT_VECTOR_LENGTH);
    std::vector<float> values(length);
    for (float &value : values) {
        value = provider.ConsumeFloatingPoint<float>();
    }
    return values;
}

std::vector<uint64_t> ConsumeBigIntLimbs(FuzzedDataProvider &provider)
{
    const size_t length = provider.ConsumeIntegralInRange<size_t>(1, K_MAX_BIG_INT_LENGTH);
    std::vector<uint64_t> values(length);
    for (uint64_t &value : values) {
        value = provider.ConsumeIntegral<uint64_t>();
    }
    return values;
}

std::vector<std::string> ConsumeIdentifiers(FuzzedDataProvider &provider, size_t maxCount)
{
    const size_t count = provider.ConsumeIntegralInRange<size_t>(1, maxCount);
    std::vector<std::string> values;
    values.reserve(count);
    for (size_t i = 0; i < count; ++i) {
        values.push_back(ConsumeIdentifier(provider, K_MAX_IDENTIFIER_LENGTH));
    }
    return values;
}

std::vector<const char *> ToCStringVector(const std::vector<std::string> &values)
{
    std::vector<const char *> result;
    result.reserve(values.size());
    for (const std::string &value : values) {
        result.push_back(value.c_str());
    }
    return result;
}

int ConsumeUnlimitedIntSign(FuzzedDataProvider &provider)
{
    return provider.ConsumeBool() ? 1 : 0;
}

Data_AssetStatus ToAssetStatus(AssetStatusKind kind)
{
    switch (kind) {
        case AssetStatusKind::NULL_STATUS:
            return ASSET_NULL;
        case AssetStatusKind::NORMAL:
            return ASSET_NORMAL;
        case AssetStatusKind::INSERT:
            return ASSET_INSERT;
        case AssetStatusKind::UPDATE:
            return ASSET_UPDATE;
        case AssetStatusKind::DELETE:
            return ASSET_DELETE;
        case AssetStatusKind::ABNORMAL:
            return ASSET_ABNORMAL;
        case AssetStatusKind::DOWNLOADING:
            return ASSET_DOWNLOADING;
        default:
            return ASSET_NULL;
    }
}

OH_OrderType ToOrderType(OrderKind kind)
{
    return (kind == OrderKind::DESC) ? DESC : ASC;
}

void DestroyAsset(Data_Asset *asset)
{
    if (asset != nullptr) {
        OH_Data_Asset_DestroyOne(asset);
    }
}

void DestroyAssets(Data_Asset **assets, uint32_t count)
{
    if (assets != nullptr) {
        OH_Data_Asset_DestroyMultiple(assets, count);
    }
}

void DestroyValue(OH_Data_Value *value)
{
    if (value != nullptr) {
        OH_Value_Destroy(value);
    }
}

void DestroyValues(OH_Data_Values *values)
{
    if (values != nullptr) {
        OH_Values_Destroy(values);
    }
}

void DestroyValueObject(OH_VObject *valueObject)
{
    if (valueObject != nullptr && valueObject->destroy != nullptr) {
        valueObject->destroy(valueObject);
    }
}

void DestroyBucket(OH_VBucket *bucket)
{
    if (bucket != nullptr && bucket->destroy != nullptr) {
        bucket->destroy(bucket);
    }
}

void DestroyBuckets(OH_Data_VBuckets *buckets)
{
    if (buckets != nullptr) {
        OH_VBuckets_Destroy(buckets);
    }
}

void DestroyPredicates(OH_Predicates *predicates)
{
    if (predicates != nullptr && predicates->destroy != nullptr) {
        predicates->destroy(predicates);
    }
}

void DestroyCryptoParam(OH_Rdb_CryptoParam *param)
{
    if (param != nullptr) {
        OH_Rdb_DestroyCryptoParam(param);
    }
}

void DestroyConfig(OH_Rdb_ConfigV2 *config)
{
    if (config != nullptr) {
        OH_Rdb_DestroyConfig(config);
    }
}

void DestroyReturningContext(OH_RDB_ReturningContext *context)
{
    if (context != nullptr) {
        OH_RDB_DestroyReturningContext(context);
    }
}

void PopulateAsset(FuzzedDataProvider &provider, Data_Asset *asset)
{
    if (asset == nullptr) {
        return;
    }
    const std::string name = ConsumeIdentifier(provider, K_MAX_IDENTIFIER_LENGTH);
    const std::string uri = ConsumeIdentifier(provider, K_MAX_IDENTIFIER_LENGTH);
    const std::string path = ConsumeIdentifier(provider, K_MAX_IDENTIFIER_LENGTH);
    OH_Data_Asset_SetName(asset, name.c_str());
    OH_Data_Asset_SetUri(asset, uri.c_str());
    OH_Data_Asset_SetPath(asset, path.c_str());
    OH_Data_Asset_SetCreateTime(asset, provider.ConsumeIntegral<int64_t>());
    OH_Data_Asset_SetModifyTime(asset, provider.ConsumeIntegral<int64_t>());
    OH_Data_Asset_SetSize(asset, provider.ConsumeIntegralInRange<size_t>(1, K_LARGE_BUFFER_LENGTH));
    const AssetStatusKind statusKind = ConsumeFromArray(provider, K_ASSET_STATUS_KINDS);
    OH_Data_Asset_SetStatus(asset, ToAssetStatus(statusKind));
}

Data_Asset *CreateAsset(FuzzedDataProvider &provider)
{
    Data_Asset *asset = OH_Data_Asset_CreateOne();
    PopulateAsset(provider, asset);
    return asset;
}

Data_Asset **CreateAssets(FuzzedDataProvider &provider, uint32_t count)
{
    Data_Asset **assets = OH_Data_Asset_CreateMultiple(count);
    if (assets == nullptr) {
        return nullptr;
    }
    for (uint32_t i = 0; i < count; ++i) {
        PopulateAsset(provider, assets[i]);
    }
    return assets;
}

void PutTextOrBlobValue(FuzzedDataProvider &provider, OH_Data_Value *value, ValueKind kind)
{
    if (kind == ValueKind::TEXT) {
        const std::string text = ConsumeText(provider, K_MAX_TEXT_LENGTH);
        OH_Value_PutText(value, text.c_str());
        return;
    }
    if (kind == ValueKind::BLOB) {
        const std::vector<uint8_t> blob = ConsumeBlob(provider);
        OH_Value_PutBlob(value, blob.data(), blob.size());
    }
}

void PutAssetValue(FuzzedDataProvider &provider, OH_Data_Value *value, ValueKind kind)
{
    if (kind == ValueKind::ASSET) {
        Data_Asset *asset = CreateAsset(provider);
        OH_Value_PutAsset(value, asset);
        DestroyAsset(asset);
        return;
    }
    if (kind == ValueKind::ASSETS) {
        const uint32_t count = provider.ConsumeIntegralInRange<uint32_t>(1, K_MAX_ASSET_COUNT);
        Data_Asset **assets = CreateAssets(provider, count);
        OH_Value_PutAssets(value, assets, count);
        DestroyAssets(assets, count);
    }
}

void PutVectorValue(FuzzedDataProvider &provider, OH_Data_Value *value, ValueKind kind)
{
    if (kind == ValueKind::FLOAT_VECTOR) {
        const std::vector<float> floatVector = ConsumeFloatVector(provider);
        OH_Value_PutFloatVector(value, floatVector.data(), floatVector.size());
        return;
    }
    if (kind == ValueKind::UNLIMITED_INT) {
        const std::vector<uint64_t> limbs = ConsumeBigIntLimbs(provider);
        OH_Value_PutUnlimitedInt(value, ConsumeUnlimitedIntSign(provider), limbs.data(), limbs.size());
    }
}

OH_Data_Value *CreateValue(FuzzedDataProvider &provider, ValueKind kind)
{
    OH_Data_Value *value = OH_Value_Create();
    if (value == nullptr) {
        return nullptr;
    }
    switch (kind) {
        case ValueKind::NULL_VALUE:
            OH_Value_PutNull(value);
            break;
        case ValueKind::INT64:
            OH_Value_PutInt(value, provider.ConsumeIntegral<int64_t>());
            break;
        case ValueKind::REAL:
            OH_Value_PutReal(value, provider.ConsumeFloatingPoint<double>());
            break;
        default:
            PutTextOrBlobValue(provider, value, kind);
            PutAssetValue(provider, value, kind);
            PutVectorValue(provider, value, kind);
            break;
    }
    return value;
}

void AppendTextOrBlobValue(FuzzedDataProvider &provider, OH_Data_Values *values, ValueKind kind)
{
    if (kind == ValueKind::TEXT) {
        const std::string text = ConsumeText(provider, K_MAX_TEXT_LENGTH);
        OH_Values_PutText(values, text.c_str());
        return;
    }
    if (kind == ValueKind::BLOB) {
        const std::vector<uint8_t> blob = ConsumeBlob(provider);
        OH_Values_PutBlob(values, blob.data(), blob.size());
    }
}

void AppendAssetValue(FuzzedDataProvider &provider, OH_Data_Values *values, ValueKind kind)
{
    if (kind == ValueKind::ASSET) {
        Data_Asset *asset = CreateAsset(provider);
        OH_Values_PutAsset(values, asset);
        DestroyAsset(asset);
        return;
    }
    if (kind == ValueKind::ASSETS) {
        const uint32_t count = provider.ConsumeIntegralInRange<uint32_t>(1, K_MAX_ASSET_COUNT);
        Data_Asset **assets = CreateAssets(provider, count);
        OH_Values_PutAssets(values, assets, count);
        DestroyAssets(assets, count);
    }
}

void AppendVectorValue(FuzzedDataProvider &provider, OH_Data_Values *values, ValueKind kind)
{
    if (kind == ValueKind::FLOAT_VECTOR) {
        const std::vector<float> floatVector = ConsumeFloatVector(provider);
        OH_Values_PutFloatVector(values, floatVector.data(), floatVector.size());
        return;
    }
    if (kind == ValueKind::UNLIMITED_INT) {
        const std::vector<uint64_t> limbs = ConsumeBigIntLimbs(provider);
        OH_Values_PutUnlimitedInt(values, ConsumeUnlimitedIntSign(provider), limbs.data(), limbs.size());
    }
}

void AppendValue(FuzzedDataProvider &provider, OH_Data_Values *values, ValueKind kind)
{
    if (values == nullptr) {
        return;
    }
    switch (kind) {
        case ValueKind::NULL_VALUE:
            OH_Values_PutNull(values);
            break;
        case ValueKind::INT64:
            OH_Values_PutInt(values, provider.ConsumeIntegral<int64_t>());
            break;
        case ValueKind::REAL:
            OH_Values_PutReal(values, provider.ConsumeFloatingPoint<double>());
            break;
        default:
            AppendTextOrBlobValue(provider, values, kind);
            AppendAssetValue(provider, values, kind);
            AppendVectorValue(provider, values, kind);
            break;
    }
}

OH_VObject *CreateValueObject(FuzzedDataProvider &provider, PredicateObjectKind kind)
{
    OH_VObject *valueObject = OH_Rdb_CreateValueObject();
    if (valueObject == nullptr) {
        return nullptr;
    }
    switch (kind) {
        case PredicateObjectKind::INT64_SINGLE: {
            std::array<int64_t, K_SINGLE_VALUE_COUNT> values = { provider.ConsumeIntegral<int64_t>() };
            valueObject->putInt64(valueObject, values.data(), values.size());
            break;
        }
        case PredicateObjectKind::INT64_PAIR: {
            std::array<int64_t, K_PAIR_VALUE_COUNT> values = {
                provider.ConsumeIntegral<int64_t>(),
                provider.ConsumeIntegral<int64_t>(),
            };
            valueObject->putInt64(valueObject, values.data(), values.size());
            break;
        }
        case PredicateObjectKind::DOUBLE_SINGLE: {
            std::array<double, K_SINGLE_VALUE_COUNT> values = { provider.ConsumeFloatingPoint<double>() };
            valueObject->putDouble(valueObject, values.data(), values.size());
            break;
        }
        case PredicateObjectKind::DOUBLE_PAIR: {
            std::array<double, K_PAIR_VALUE_COUNT> values = {
                provider.ConsumeFloatingPoint<double>(),
                provider.ConsumeFloatingPoint<double>(),
            };
            valueObject->putDouble(valueObject, values.data(), values.size());
            break;
        }
        case PredicateObjectKind::TEXT_SINGLE: {
            const std::string text = ConsumeText(provider, K_MAX_TEXT_LENGTH);
            valueObject->putText(valueObject, text.c_str());
            break;
        }
        case PredicateObjectKind::TEXT_LIST: {
            const std::vector<std::string> texts = ConsumeIdentifiers(provider, K_MAX_FIELD_COUNT);
            std::vector<const char *> cTexts = ToCStringVector(texts);
            valueObject->putTexts(valueObject, cTexts.data(), cTexts.size());
            break;
        }
        default:
            break;
    }
    return valueObject;
}

OH_VBucket *CreateBucket(FuzzedDataProvider &provider)
{
    OH_VBucket *bucket = OH_Rdb_CreateValuesBucket();
    if (bucket == nullptr) {
        return nullptr;
    }
    const std::string intField = ConsumeIdentifier(provider, K_MAX_IDENTIFIER_LENGTH);
    const std::string textField = ConsumeIdentifier(provider, K_MAX_IDENTIFIER_LENGTH);
    const std::string blobField = ConsumeIdentifier(provider, K_MAX_IDENTIFIER_LENGTH);
    bucket->putInt64(bucket, intField.c_str(), provider.ConsumeIntegral<int64_t>());
    const std::string textValue = ConsumeText(provider, K_MAX_TEXT_LENGTH);
    bucket->putText(bucket, textField.c_str(), textValue.c_str());
    const std::vector<uint8_t> blob = ConsumeBlob(provider);
    bucket->putBlob(bucket, blobField.c_str(), blob.data(), blob.size());
    return bucket;
}

OH_Predicates *CreatePredicates(FuzzedDataProvider &provider)
{
    const std::string table = ConsumeIdentifier(provider, K_MAX_IDENTIFIER_LENGTH);
    return OH_Rdb_CreatePredicates(table.c_str());
}

OH_Rdb_CryptoParam *CreateCryptoParam(FuzzedDataProvider &provider)
{
    OH_Rdb_CryptoParam *param = OH_Rdb_CreateCryptoParam();
    if (param == nullptr) {
        return nullptr;
    }
    const std::vector<uint8_t> key = ConsumeBlob(provider);
    OH_Crypto_SetEncryptionKey(param, key.data(), static_cast<int32_t>(key.size()));
    OH_Crypto_SetIteration(param, provider.ConsumeIntegralInRange<int64_t>(0, K_LARGE_BUFFER_LENGTH));
    OH_Crypto_SetEncryptionAlgo(param, static_cast<int32_t>(ConsumeFromArray(provider, K_ENCRYPTION_ALGOS)));
    OH_Crypto_SetHmacAlgo(param, static_cast<int32_t>(ConsumeFromArray(provider, K_HMAC_ALGOS)));
    OH_Crypto_SetKdfAlgo(param, static_cast<int32_t>(ConsumeFromArray(provider, K_KDF_ALGOS)));
    OH_Crypto_SetCryptoPageSize(param, ConsumeFromArray(provider, K_VALID_PAGE_SIZES));
    return param;
}

OH_Rdb_ConfigV2 *CreateConfig(FuzzedDataProvider &provider)
{
    OH_Rdb_ConfigV2 *config = OH_Rdb_CreateConfig();
    if (config == nullptr) {
        return nullptr;
    }
    const std::string databaseDir = ConsumeIdentifier(provider, K_MAX_IDENTIFIER_LENGTH);
    const std::string storeName = ConsumeIdentifier(provider, K_MAX_IDENTIFIER_LENGTH);
    const std::string bundleName = ConsumeIdentifier(provider, K_MAX_IDENTIFIER_LENGTH);
    const std::string moduleName = ConsumeIdentifier(provider, K_MAX_IDENTIFIER_LENGTH);
    OH_Rdb_SetDatabaseDir(config, databaseDir.c_str());
    OH_Rdb_SetStoreName(config, storeName.c_str());
    OH_Rdb_SetBundleName(config, bundleName.c_str());
    OH_Rdb_SetModuleName(config, moduleName.c_str());
    return config;
}

void ExerciseValueGetters(OH_Data_Value *value)
{
    OH_ColumnType type = TYPE_NULL;
    bool isNull = false;
    int64_t intValue = 0;
    double realValue = 0;
    const char *textValue = nullptr;
    const uint8_t *blobValue = nullptr;
    size_t blobLength = 0;
    Data_Asset *asset = OH_Data_Asset_CreateOne();
    const uint32_t assetCount = K_MAX_ASSET_COUNT;
    Data_Asset **assets = OH_Data_Asset_CreateMultiple(assetCount);
    std::vector<float> floatVector(K_MAX_FLOAT_VECTOR_LENGTH);
    size_t floatLength = 0;
    size_t assetLength = 0;
    int sign = 0;
    std::vector<uint64_t> limbs(K_MAX_BIG_INT_LENGTH);
    size_t limbLength = 0;

    OH_Value_GetType(value, &type);
    OH_Value_IsNull(value, &isNull);
    OH_Value_GetInt(value, &intValue);
    OH_Value_GetReal(value, &realValue);
    OH_Value_GetText(value, &textValue);
    OH_Value_GetBlob(value, &blobValue, &blobLength);
    OH_Value_GetAsset(value, asset);
    OH_Value_GetAssetsCount(value, &assetLength);
    OH_Value_GetAssets(value, assets, assetCount, &assetLength);
    OH_Value_GetFloatVectorCount(value, &floatLength);
    OH_Value_GetFloatVector(value, floatVector.data(), floatVector.size(), &floatLength);
    OH_Value_GetUnlimitedIntBand(value, &limbLength);
    OH_Value_GetUnlimitedInt(value, &sign, limbs.data(), limbs.size(), &limbLength);

    DestroyAssets(assets, assetCount);
    DestroyAsset(asset);
}

void ExerciseValuesGetters(OH_Data_Values *values, int index)
{
    OH_ColumnType type = TYPE_NULL;
    OH_Data_Value *innerValue = nullptr;
    bool isNull = false;
    int64_t intValue = 0;
    double realValue = 0;
    const char *textValue = nullptr;
    const uint8_t *blobValue = nullptr;
    size_t blobLength = 0;
    Data_Asset *asset = OH_Data_Asset_CreateOne();
    const uint32_t assetCount = K_MAX_ASSET_COUNT;
    Data_Asset **assets = OH_Data_Asset_CreateMultiple(assetCount);
    std::vector<float> floatVector(K_MAX_FLOAT_VECTOR_LENGTH);
    size_t floatLength = 0;
    size_t assetLength = 0;
    int sign = 0;
    std::vector<uint64_t> limbs(K_MAX_BIG_INT_LENGTH);
    size_t limbLength = 0;

    OH_Values_GetType(values, index, &type);
    OH_Values_Get(values, index, &innerValue);
    OH_Values_IsNull(values, index, &isNull);
    OH_Values_GetInt(values, index, &intValue);
    OH_Values_GetReal(values, index, &realValue);
    OH_Values_GetText(values, index, &textValue);
    OH_Values_GetBlob(values, index, &blobValue, &blobLength);
    OH_Values_GetAsset(values, index, asset);
    OH_Values_GetAssetsCount(values, index, &assetLength);
    OH_Values_GetAssets(values, index, assets, assetCount, &assetLength);
    OH_Values_GetFloatVectorCount(values, index, &floatLength);
    OH_Values_GetFloatVector(values, index, floatVector.data(), floatVector.size(), &floatLength);
    OH_Values_GetUnlimitedIntBand(values, index, &limbLength);
    OH_Values_GetUnlimitedInt(values, index, &sign, limbs.data(), limbs.size(), &limbLength);

    DestroyAssets(assets, assetCount);
    DestroyAsset(asset);
}

void AssetScenario(FuzzedDataProvider &provider)
{
    Data_Asset *asset = CreateAsset(provider);
    if (asset != nullptr) {
        std::vector<char> largeBuffer(K_LARGE_BUFFER_LENGTH);
        std::vector<char> smallBuffer(K_SMALL_BUFFER_LENGTH);
        size_t largeLength = largeBuffer.size();
        size_t smallLength = smallBuffer.size();
        int64_t createTime = 0;
        int64_t modifyTime = 0;
        size_t sizeValue = 0;
        Data_AssetStatus status = ASSET_NULL;

        OH_Data_Asset_GetName(asset, largeBuffer.data(), &largeLength);
        largeLength = largeBuffer.size();
        OH_Data_Asset_GetUri(asset, largeBuffer.data(), &largeLength);
        largeLength = largeBuffer.size();
        OH_Data_Asset_GetPath(asset, largeBuffer.data(), &largeLength);
        OH_Data_Asset_GetCreateTime(asset, &createTime);
        OH_Data_Asset_GetModifyTime(asset, &modifyTime);
        OH_Data_Asset_GetSize(asset, &sizeValue);
        OH_Data_Asset_GetStatus(asset, &status);

        OH_Data_Asset_GetName(asset, smallBuffer.data(), &smallLength);
        smallLength = smallBuffer.size();
        OH_Data_Asset_GetUri(asset, smallBuffer.data(), &smallLength);
        smallLength = smallBuffer.size();
        OH_Data_Asset_GetPath(asset, smallBuffer.data(), &smallLength);
    }

    OH_Data_Asset_SetName(nullptr, nullptr);
    OH_Data_Asset_SetUri(nullptr, nullptr);
    OH_Data_Asset_SetPath(nullptr, nullptr);
    OH_Data_Asset_SetCreateTime(nullptr, 0);
    OH_Data_Asset_SetModifyTime(nullptr, 0);
    OH_Data_Asset_SetSize(nullptr, 0);
    OH_Data_Asset_SetStatus(nullptr, ASSET_NULL);
    OH_Data_Asset_GetName(nullptr, nullptr, nullptr);
    OH_Data_Asset_GetUri(nullptr, nullptr, nullptr);
    OH_Data_Asset_GetPath(nullptr, nullptr, nullptr);
    OH_Data_Asset_GetCreateTime(nullptr, nullptr);
    OH_Data_Asset_GetModifyTime(nullptr, nullptr);
    OH_Data_Asset_GetSize(nullptr, nullptr);
    OH_Data_Asset_GetStatus(nullptr, nullptr);
    DestroyAsset(asset);
    OH_Data_Asset_DestroyOne(nullptr);
}

void ExerciseNullValueApis()
{
    OH_Value_Destroy(nullptr);
    OH_Value_PutNull(nullptr);
    OH_Value_PutInt(nullptr, 0);
    OH_Value_PutReal(nullptr, 0.0);
    OH_Value_PutText(nullptr, nullptr);
    OH_Value_PutBlob(nullptr, nullptr, 0);
    OH_Value_PutAsset(nullptr, nullptr);
    OH_Value_PutAssets(nullptr, nullptr, 0);
    OH_Value_PutFloatVector(nullptr, nullptr, 0);
    OH_Value_PutUnlimitedInt(nullptr, 0, nullptr, 0);
    OH_Value_GetType(nullptr, nullptr);
    OH_Value_IsNull(nullptr, nullptr);
    OH_Value_GetInt(nullptr, nullptr);
    OH_Value_GetReal(nullptr, nullptr);
    OH_Value_GetText(nullptr, nullptr);
    OH_Value_GetBlob(nullptr, nullptr, nullptr);
    OH_Value_GetAsset(nullptr, nullptr);
    OH_Value_GetAssetsCount(nullptr, nullptr);
    OH_Value_GetAssets(nullptr, nullptr, 0, nullptr);
    OH_Value_GetFloatVectorCount(nullptr, nullptr);
    OH_Value_GetFloatVector(nullptr, nullptr, 0, nullptr);
    OH_Value_GetUnlimitedIntBand(nullptr, nullptr);
    OH_Value_GetUnlimitedInt(nullptr, nullptr, nullptr, 0, nullptr);
}

void DataValueScenario(FuzzedDataProvider &provider)
{
    for (const ValueKind kind : K_VALUE_KINDS) {
        OH_Data_Value *value = CreateValue(provider, kind);
        ExerciseValueGetters(value);
        DestroyValue(value);
    }
    ExerciseNullValueApis();
}

size_t PutCopiedValue(FuzzedDataProvider &provider, OH_Data_Values *values)
{
    const ValueKind copiedKind = ConsumeFromArray(provider, K_VALUE_KINDS);
    OH_Data_Value *copiedValue = CreateValue(provider, copiedKind);
    if (copiedValue == nullptr) {
        return 0;
    }
    OH_Values_Put(values, copiedValue);
    DestroyValue(copiedValue);
    return K_SINGLE_VALUE_COUNT;
}

size_t AppendAllKinds(FuzzedDataProvider &provider, OH_Data_Values *values)
{
    size_t insertedCount = 0;
    for (const ValueKind kind : K_VALUE_KINDS) {
        AppendValue(provider, values, kind);
        ++insertedCount;
    }
    return insertedCount;
}

void ExerciseStoredValues(OH_Data_Values *values, size_t insertedCount)
{
    size_t count = 0;
    OH_Values_Count(values, &count);
    for (size_t i = 0; i < insertedCount; ++i) {
        ExerciseValuesGetters(values, static_cast<int>(i));
    }
    OH_Values_GetType(values, static_cast<int>(count), nullptr);
}

void ExerciseNullValuesApis()
{
    OH_Values_Count(nullptr, nullptr);
    OH_Values_Put(nullptr, nullptr);
    OH_Values_PutNull(nullptr);
    OH_Values_PutInt(nullptr, 0);
    OH_Values_PutReal(nullptr, 0.0);
    OH_Values_PutText(nullptr, nullptr);
    OH_Values_PutBlob(nullptr, nullptr, 0);
    OH_Values_PutAsset(nullptr, nullptr);
    OH_Values_PutAssets(nullptr, nullptr, 0);
    OH_Values_PutFloatVector(nullptr, nullptr, 0);
    OH_Values_PutUnlimitedInt(nullptr, 0, nullptr, 0);
    OH_Values_GetType(nullptr, 0, nullptr);
    OH_Values_Get(nullptr, 0, nullptr);
    OH_Values_IsNull(nullptr, 0, nullptr);
    OH_Values_GetInt(nullptr, 0, nullptr);
    OH_Values_GetReal(nullptr, 0, nullptr);
    OH_Values_GetText(nullptr, 0, nullptr);
    OH_Values_GetBlob(nullptr, 0, nullptr, nullptr);
    OH_Values_GetAsset(nullptr, 0, nullptr);
    OH_Values_GetAssetsCount(nullptr, 0, nullptr);
    OH_Values_GetAssets(nullptr, 0, nullptr, 0, nullptr);
    OH_Values_GetFloatVectorCount(nullptr, 0, nullptr);
    OH_Values_GetFloatVector(nullptr, 0, nullptr, 0, nullptr);
    OH_Values_GetUnlimitedIntBand(nullptr, 0, nullptr);
    OH_Values_GetUnlimitedInt(nullptr, 0, nullptr, nullptr, 0, nullptr);
    OH_Values_Destroy(nullptr);
}

void DataValuesScenario(FuzzedDataProvider &provider)
{
    OH_Data_Values *values = OH_Values_Create();
    if (values == nullptr) {
        return;
    }
    size_t insertedCount = PutCopiedValue(provider, values);
    insertedCount += AppendAllKinds(provider, values);
    ExerciseStoredValues(values, insertedCount);
    ExerciseNullValuesApis();
    DestroyValues(values);
}

void BucketScenario(FuzzedDataProvider &provider)
{
    OH_VBucket *bucket = OH_Rdb_CreateValuesBucket();
    if (bucket != nullptr) {
        const std::string textField = ConsumeIdentifier(provider, K_MAX_IDENTIFIER_LENGTH);
        const std::string intField = ConsumeIdentifier(provider, K_MAX_IDENTIFIER_LENGTH);
        const std::string realField = ConsumeIdentifier(provider, K_MAX_IDENTIFIER_LENGTH);
        const std::string blobField = ConsumeIdentifier(provider, K_MAX_IDENTIFIER_LENGTH);
        const std::string nullField = ConsumeIdentifier(provider, K_MAX_IDENTIFIER_LENGTH);
        const std::string assetField = ConsumeIdentifier(provider, K_MAX_IDENTIFIER_LENGTH);
        const std::string assetsField = ConsumeIdentifier(provider, K_MAX_IDENTIFIER_LENGTH);
        const std::string floatField = ConsumeIdentifier(provider, K_MAX_IDENTIFIER_LENGTH);
        const std::string bigIntField = ConsumeIdentifier(provider, K_MAX_IDENTIFIER_LENGTH);

        const std::string textValue = ConsumeText(provider, K_MAX_TEXT_LENGTH);
        const std::vector<uint8_t> blob = ConsumeBlob(provider);
        const std::vector<float> floatVector = ConsumeFloatVector(provider);
        const std::vector<uint64_t> bigInt = ConsumeBigIntLimbs(provider);

        bucket->putText(bucket, textField.c_str(), textValue.c_str());
        bucket->putInt64(bucket, intField.c_str(), provider.ConsumeIntegral<int64_t>());
        bucket->putReal(bucket, realField.c_str(), provider.ConsumeFloatingPoint<double>());
        bucket->putBlob(bucket, blobField.c_str(), blob.data(), blob.size());
        bucket->putNull(bucket, nullField.c_str());

        Data_Asset *asset = CreateAsset(provider);
        OH_VBucket_PutAsset(bucket, assetField.c_str(), asset);
        DestroyAsset(asset);

        const uint32_t assetCount = provider.ConsumeIntegralInRange<uint32_t>(1, K_MAX_ASSET_COUNT);
        Data_Asset **assets = CreateAssets(provider, assetCount);
        OH_VBucket_PutAssets(bucket, assetsField.c_str(), assets, assetCount);
        DestroyAssets(assets, assetCount);

        OH_VBucket_PutFloatVector(bucket, floatField.c_str(), floatVector.data(), floatVector.size());
        OH_VBucket_PutUnlimitedInt(
            bucket, bigIntField.c_str(), ConsumeUnlimitedIntSign(provider), bigInt.data(), bigInt.size());
        bucket->putText(bucket, nullptr, textValue.c_str());
        bucket->putNull(bucket, nullptr);
        bucket->clear(bucket);
    }

    OH_VBucket_PutAsset(nullptr, nullptr, nullptr);
    OH_VBucket_PutAssets(nullptr, nullptr, nullptr, 0);
    OH_VBucket_PutFloatVector(nullptr, nullptr, nullptr, 0);
    OH_VBucket_PutUnlimitedInt(nullptr, nullptr, 0, nullptr, 0);
    DestroyBucket(bucket);
}

void VBucketsScenario(FuzzedDataProvider &provider)
{
    OH_Data_VBuckets *buckets = OH_VBuckets_Create();
    OH_Data_VBuckets *otherBuckets = OH_VBuckets_Create();
    OH_VBucket *row = CreateBucket(provider);
    OH_VBucket *otherRow = CreateBucket(provider);
    if (buckets != nullptr && otherBuckets != nullptr) {
        OH_VBuckets_PutRow(buckets, row);
        OH_VBuckets_PutRow(otherBuckets, otherRow);
        OH_VBuckets_PutRows(buckets, otherBuckets);
        size_t rowCount = 0;
        OH_VBuckets_RowCount(buckets, &rowCount);
    }

    OH_VBuckets_PutRow(nullptr, nullptr);
    OH_VBuckets_PutRows(nullptr, nullptr);
    OH_VBuckets_RowCount(nullptr, nullptr);

    DestroyBuckets(otherBuckets);
    DestroyBuckets(buckets);
    DestroyBucket(otherRow);
    DestroyBucket(row);
    OH_VBuckets_Destroy(nullptr);
}

bool ApplyComparisonPredicate(
    FuzzedDataProvider &provider, OH_Predicates *predicates, PredicateKind kind, const std::string &field)
{
    OH_VObject *valueObject = nullptr;
    switch (kind) {
        case PredicateKind::EQUAL_TO:
            valueObject = CreateValueObject(provider, PredicateObjectKind::TEXT_SINGLE);
            predicates->equalTo(predicates, field.c_str(), valueObject);
            predicates->equalTo(predicates, nullptr, valueObject);
            break;
        case PredicateKind::NOT_EQUAL_TO:
            valueObject = CreateValueObject(provider, PredicateObjectKind::INT64_SINGLE);
            predicates->notEqualTo(predicates, field.c_str(), valueObject);
            break;
        case PredicateKind::LIKE:
            valueObject = CreateValueObject(provider, PredicateObjectKind::TEXT_SINGLE);
            predicates->like(predicates, field.c_str(), valueObject);
            break;
        case PredicateKind::GREATER_THAN:
            valueObject = CreateValueObject(provider, PredicateObjectKind::INT64_SINGLE);
            predicates->greaterThan(predicates, field.c_str(), valueObject);
            break;
        case PredicateKind::LESS_THAN:
            valueObject = CreateValueObject(provider, PredicateObjectKind::DOUBLE_SINGLE);
            predicates->lessThan(predicates, field.c_str(), valueObject);
            break;
        case PredicateKind::GREATER_THAN_OR_EQUAL_TO:
            valueObject = CreateValueObject(provider, PredicateObjectKind::TEXT_SINGLE);
            predicates->greaterThanOrEqualTo(predicates, field.c_str(), valueObject);
            break;
        case PredicateKind::LESS_THAN_OR_EQUAL_TO:
            valueObject = CreateValueObject(provider, PredicateObjectKind::INT64_SINGLE);
            predicates->lessThanOrEqualTo(predicates, field.c_str(), valueObject);
            break;
        default:
            return false;
    }
    DestroyValueObject(valueObject);
    return true;
}

bool ApplyLogicalPredicate(OH_Predicates *predicates, PredicateKind kind, const std::string &field)
{
    switch (kind) {
        case PredicateKind::BEGIN_WRAP:
            predicates->beginWrap(predicates);
            return true;
        case PredicateKind::END_WRAP:
            predicates->endWrap(predicates);
            return true;
        case PredicateKind::OR_OPERATE:
            predicates->orOperate(predicates);
            return true;
        case PredicateKind::AND_OPERATE:
            predicates->andOperate(predicates);
            return true;
        case PredicateKind::IS_NULL:
            predicates->isNull(predicates, field.c_str());
            return true;
        case PredicateKind::IS_NOT_NULL:
            predicates->isNotNull(predicates, field.c_str());
            return true;
        case PredicateKind::DISTINCT:
            predicates->distinct(predicates);
            return true;
        case PredicateKind::CLEAR:
            predicates->clear(predicates);
            return true;
        default:
            return false;
    }
}

bool ApplyRangePredicate(
    FuzzedDataProvider &provider, OH_Predicates *predicates, PredicateKind kind, const std::string &field)
{
    if (kind == PredicateKind::BETWEEN) {
        OH_VObject *invalidObject = CreateValueObject(provider, PredicateObjectKind::INT64_SINGLE);
        predicates->between(predicates, field.c_str(), invalidObject);
        DestroyValueObject(invalidObject);
        OH_VObject *valueObject = CreateValueObject(provider, PredicateObjectKind::INT64_PAIR);
        predicates->between(predicates, field.c_str(), valueObject);
        DestroyValueObject(valueObject);
        return true;
    }
    if (kind == PredicateKind::NOT_BETWEEN) {
        OH_VObject *invalidObject = CreateValueObject(provider, PredicateObjectKind::DOUBLE_SINGLE);
        predicates->notBetween(predicates, field.c_str(), invalidObject);
        DestroyValueObject(invalidObject);
        OH_VObject *valueObject = CreateValueObject(provider, PredicateObjectKind::DOUBLE_PAIR);
        predicates->notBetween(predicates, field.c_str(), valueObject);
        DestroyValueObject(valueObject);
        return true;
    }
    if (kind == PredicateKind::IN || kind == PredicateKind::NOT_IN) {
        OH_VObject *valueObject = CreateValueObject(provider, PredicateObjectKind::TEXT_LIST);
        if (kind == PredicateKind::IN) {
            predicates->in(predicates, field.c_str(), valueObject);
        } else {
            predicates->notIn(predicates, field.c_str(), valueObject);
        }
        DestroyValueObject(valueObject);
        return true;
    }
    return false;
}

bool ApplyOrderingPredicate(
    FuzzedDataProvider &provider, OH_Predicates *predicates, PredicateKind kind, const std::string &field)
{
    switch (kind) {
        case PredicateKind::ORDER_BY: {
            const OrderKind orderKind = ConsumeFromArray(provider, K_ORDER_KINDS);
            predicates->orderBy(predicates, field.c_str(), ToOrderType(orderKind));
            return true;
        }
        case PredicateKind::LIMIT:
            predicates->limit(predicates, provider.ConsumeIntegral<unsigned int>());
            return true;
        case PredicateKind::OFFSET:
            predicates->offset(predicates, provider.ConsumeIntegral<unsigned int>());
            return true;
        case PredicateKind::GROUP_BY: {
            const std::vector<std::string> fields = ConsumeIdentifiers(provider, K_MAX_FIELD_COUNT);
            const std::vector<const char *> cFields = ToCStringVector(fields);
            predicates->groupBy(predicates, cFields.data(), static_cast<int>(cFields.size()));
            return true;
        }
        default:
            return false;
    }
}

void ApplyPredicateKind(FuzzedDataProvider &provider, OH_Predicates *predicates, PredicateKind kind)
{
    const std::string field = ConsumeIdentifier(provider, K_MAX_IDENTIFIER_LENGTH);
    if (ApplyComparisonPredicate(provider, predicates, kind, field)) {
        return;
    }
    if (ApplyLogicalPredicate(predicates, kind, field)) {
        return;
    }
    if (ApplyRangePredicate(provider, predicates, kind, field)) {
        return;
    }
    (void)ApplyOrderingPredicate(provider, predicates, kind, field);
}

void ExercisePredicateExtendedApis(FuzzedDataProvider &provider, OH_Predicates *predicates)
{
    const std::vector<std::string> groupFields = ConsumeIdentifiers(provider, K_MAX_FIELD_COUNT);
    const std::vector<const char *> cGroupFields = ToCStringVector(groupFields);
    predicates->groupBy(predicates, cGroupFields.data(), static_cast<int>(cGroupFields.size()));

    const std::string condition = ConsumeIdentifier(provider, K_MAX_IDENTIFIER_LENGTH);
    OH_Data_Values *havingValues = OH_Values_Create();
    if (havingValues != nullptr) {
        OH_Values_PutInt(havingValues, provider.ConsumeIntegral<int64_t>());
        const std::string text = ConsumeText(provider, K_MAX_TEXT_LENGTH);
        OH_Values_PutText(havingValues, text.c_str());
    }
    OH_Predicates_Having(predicates, condition.c_str(), havingValues);
    OH_Predicates_Having(predicates, condition.c_str(), nullptr);
    OH_Predicates_Having(predicates, nullptr, havingValues);

    const std::string pattern = ConsumeText(provider, K_MAX_TEXT_LENGTH);
    const std::string field = ConsumeIdentifier(provider, K_MAX_IDENTIFIER_LENGTH);
    OH_Predicates_NotLike(predicates, field.c_str(), pattern.c_str());
    OH_Predicates_Glob(predicates, field.c_str(), pattern.c_str());
    OH_Predicates_NotGlob(predicates, field.c_str(), pattern.c_str());

    OH_Predicates_Having(nullptr, nullptr, nullptr);
    OH_Predicates_NotLike(nullptr, nullptr, nullptr);
    OH_Predicates_Glob(nullptr, nullptr, nullptr);
    OH_Predicates_NotGlob(nullptr, nullptr, nullptr);
    DestroyValues(havingValues);
}

void PredicateScenario(FuzzedDataProvider &provider)
{
    OH_Predicates *predicates = CreatePredicates(provider);
    if (predicates == nullptr) {
        return;
    }
    for (const PredicateKind kind : K_PREDICATE_KINDS) {
        ApplyPredicateKind(provider, predicates, kind);
    }
    ExercisePredicateExtendedApis(provider, predicates);
    DestroyPredicates(predicates);
}

void CryptoScenario(FuzzedDataProvider &provider)
{
    OH_Rdb_CryptoParam *param = OH_Rdb_CreateCryptoParam();
    if (param != nullptr) {
        const std::vector<uint8_t> key = ConsumeBlob(provider);
        const int64_t validPageSize = ConsumeFromArray(provider, K_VALID_PAGE_SIZES);
        OH_Crypto_SetEncryptionKey(param, key.data(), static_cast<int32_t>(key.size()));
        OH_Crypto_SetEncryptionKey(param, nullptr, 0);
        OH_Crypto_SetEncryptionKey(param, key.data(), K_INVALID_NEGATIVE_ONE);
        OH_Crypto_SetIteration(param, provider.ConsumeIntegralInRange<int64_t>(0, K_LARGE_BUFFER_LENGTH));
        OH_Crypto_SetIteration(param, K_INVALID_NEGATIVE_ONE);
        OH_Crypto_SetEncryptionAlgo(param, static_cast<int32_t>(ConsumeFromArray(provider, K_ENCRYPTION_ALGOS)));
        OH_Crypto_SetEncryptionAlgo(param, K_INVALID_ENUM_VALUE);
        OH_Crypto_SetHmacAlgo(param, static_cast<int32_t>(ConsumeFromArray(provider, K_HMAC_ALGOS)));
        OH_Crypto_SetHmacAlgo(param, K_INVALID_ENUM_VALUE);
        OH_Crypto_SetKdfAlgo(param, static_cast<int32_t>(ConsumeFromArray(provider, K_KDF_ALGOS)));
        OH_Crypto_SetKdfAlgo(param, K_INVALID_ENUM_VALUE);
        OH_Crypto_SetCryptoPageSize(param, validPageSize);
        OH_Crypto_SetCryptoPageSize(param, K_INVALID_PAGE_SIZE);
    }

    OH_Rdb_DestroyCryptoParam(nullptr);
    OH_Crypto_SetEncryptionKey(nullptr, nullptr, 0);
    OH_Crypto_SetIteration(nullptr, 0);
    OH_Crypto_SetEncryptionAlgo(nullptr, 0);
    OH_Crypto_SetHmacAlgo(nullptr, 0);
    OH_Crypto_SetKdfAlgo(nullptr, 0);
    OH_Crypto_SetCryptoPageSize(nullptr, 0);
    DestroyCryptoParam(param);
}

void ConfigureNameFields(FuzzedDataProvider &provider, OH_Rdb_ConfigV2 *config)
{
    const std::string databaseDir = ConsumeIdentifier(provider, K_MAX_IDENTIFIER_LENGTH);
    const std::string storeName = ConsumeIdentifier(provider, K_MAX_IDENTIFIER_LENGTH);
    const std::string bundleName = ConsumeIdentifier(provider, K_MAX_IDENTIFIER_LENGTH);
    const std::string moduleName = ConsumeIdentifier(provider, K_MAX_IDENTIFIER_LENGTH);
    OH_Rdb_SetDatabaseDir(config, databaseDir.c_str());
    OH_Rdb_SetStoreName(config, storeName.c_str());
    OH_Rdb_SetBundleName(config, bundleName.c_str());
    OH_Rdb_SetModuleName(config, moduleName.c_str());
    OH_Rdb_SetDatabaseDir(config, nullptr);
    OH_Rdb_SetStoreName(config, nullptr);
    OH_Rdb_SetBundleName(config, nullptr);
    OH_Rdb_SetModuleName(config, nullptr);
}

void ConfigureSecurityAndDbOptions(FuzzedDataProvider &provider, OH_Rdb_ConfigV2 *config)
{
    const std::string customDir = ConsumeIdentifier(provider, K_MAX_IDENTIFIER_LENGTH);
    OH_Rdb_SetEncrypted(config, provider.ConsumeBool());
    OH_Rdb_SetSecurityLevel(config, ConsumeFromArray(provider, K_SECURITY_LEVELS));
    OH_Rdb_SetSecurityLevel(config, K_INVALID_ZERO_VALUE);
    OH_Rdb_SetArea(config, ConsumeFromArray(provider, K_SECURITY_AREAS));
    OH_Rdb_SetArea(config, K_INVALID_ZERO_VALUE);
    OH_Rdb_SetSemanticIndex(config, provider.ConsumeBool());
    OH_Rdb_SetDbType(config, static_cast<int>(RDB_SQLITE));
    OH_Rdb_SetDbType(config, static_cast<int>(DBTYPE_BUTT));
    OH_Rdb_SetDbType(config, ConsumeFromArray(provider, K_DB_TYPES));
    OH_Rdb_SetCustomDir(config, customDir.c_str());
    OH_Rdb_SetCustomDir(config, nullptr);
    OH_Rdb_SetReadOnly(config, provider.ConsumeBool());
}

void ConfigurePluginsAndTokenizer(FuzzedDataProvider &provider, OH_Rdb_ConfigV2 *config, OH_Rdb_CryptoParam *param)
{
    const std::vector<std::string> plugins = ConsumeIdentifiers(provider, K_MAX_PLUGIN_COUNT);
    std::vector<const char *> pluginPtrs = ToCStringVector(plugins);
    OH_Rdb_SetPlugins(config, pluginPtrs.data(), static_cast<int32_t>(pluginPtrs.size()));
    OH_Rdb_SetPlugins(config, pluginPtrs.data(), K_OVERSIZED_PLUGIN_COUNT);
    OH_Rdb_SetPlugins(config, nullptr, static_cast<int32_t>(pluginPtrs.size()));
    OH_Rdb_SetCryptoParam(config, param);
    OH_Rdb_SetCryptoParam(config, nullptr);

    bool isSupported = false;
    OH_Rdb_IsTokenizerSupported(ConsumeFromArray(provider, K_TOKENIZERS), &isSupported);
    OH_Rdb_IsTokenizerSupported(static_cast<Rdb_Tokenizer>(K_INVALID_ZERO_VALUE), &isSupported);
    OH_Rdb_SetTokenizer(config, ConsumeFromArray(provider, K_TOKENIZERS));
    OH_Rdb_SetTokenizer(config, static_cast<Rdb_Tokenizer>(K_INVALID_ZERO_VALUE));
    OH_Rdb_SetPersistent(config, provider.ConsumeBool());

    int typeCount = 0;
    const int *supportedTypes = OH_Rdb_GetSupportedDbType(&typeCount);
    (void)supportedTypes;
}

void ExerciseNullConfigApis()
{
    OH_Rdb_DestroyConfig(nullptr);
    OH_Rdb_SetDatabaseDir(nullptr, nullptr);
    OH_Rdb_SetStoreName(nullptr, nullptr);
    OH_Rdb_SetBundleName(nullptr, nullptr);
    OH_Rdb_SetModuleName(nullptr, nullptr);
    OH_Rdb_SetEncrypted(nullptr, false);
    OH_Rdb_SetSecurityLevel(nullptr, 0);
    OH_Rdb_SetArea(nullptr, 0);
    OH_Rdb_SetSemanticIndex(nullptr, false);
    OH_Rdb_SetDbType(nullptr, 0);
    OH_Rdb_SetCustomDir(nullptr, nullptr);
    OH_Rdb_SetReadOnly(nullptr, false);
    OH_Rdb_SetPlugins(nullptr, nullptr, 0);
    OH_Rdb_SetCryptoParam(nullptr, nullptr);
    OH_Rdb_IsTokenizerSupported(static_cast<Rdb_Tokenizer>(K_INVALID_ZERO_VALUE), nullptr);
    OH_Rdb_SetTokenizer(nullptr, static_cast<Rdb_Tokenizer>(K_INVALID_ZERO_VALUE));
    OH_Rdb_SetPersistent(nullptr, false);
    OH_Rdb_GetSupportedDbType(nullptr);
}

void ExerciseReturningContext(FuzzedDataProvider &provider)
{
    OH_RDB_ReturningContext *context = OH_RDB_CreateReturningContext();
    if (context != nullptr) {
        const std::vector<std::string> fields = ConsumeIdentifiers(provider, K_MAX_FIELD_COUNT);
        const std::vector<const char *> fieldPtrs = ToCStringVector(fields);
        OH_RDB_SetReturningFields(context, fieldPtrs.data(), static_cast<int32_t>(fieldPtrs.size()));
        OH_RDB_SetReturningFields(context, nullptr, 0);
        OH_RDB_SetMaxReturningCount(context, provider.ConsumeIntegralInRange<int32_t>(1, K_MAX_RETURNING_COUNT));
        OH_RDB_SetMaxReturningCount(context, K_INVALID_NEGATIVE_ONE);
        OH_RDB_GetReturningValues(context);
        OH_RDB_GetChangedCount(context);
    }

    OH_RDB_SetReturningFields(nullptr, nullptr, 0);
    OH_RDB_SetMaxReturningCount(nullptr, 0);
    OH_RDB_GetReturningValues(nullptr);
    OH_RDB_GetChangedCount(nullptr);
    DestroyReturningContext(context);
}

void ConfigAndReturningScenario(FuzzedDataProvider &provider)
{
    OH_Rdb_ConfigV2 *config = CreateConfig(provider);
    OH_Rdb_CryptoParam *param = CreateCryptoParam(provider);
    if (config != nullptr) {
        ConfigureNameFields(provider, config);
        ConfigureSecurityAndDbOptions(provider, config);
        ConfigurePluginsAndTokenizer(provider, config, param);
    }
    ExerciseNullConfigApis();
    ExerciseReturningContext(provider);
    DestroyCryptoParam(param);
    DestroyConfig(config);
}

} // namespace

void RunSelectedStage(FuzzedDataProvider &provider)
{
    // A single input (max_len = 1000 in project.xml) cannot cover all 8 stages:
    // running them serially exhausts the input and leaves the trailing stages with
    // degenerate parameters. So pick one stage per iteration from the leading byte,
    // giving every stage the full parameter space.
    const size_t index = provider.ConsumeIntegralInRange<size_t>(0, K_FUZZ_STAGES.size() - 1);
    switch (K_FUZZ_STAGES[index]) {
        case FuzzStage::ASSET:
            AssetScenario(provider);
            break;
        case FuzzStage::DATA_VALUE:
            DataValueScenario(provider);
            break;
        case FuzzStage::DATA_VALUES:
            DataValuesScenario(provider);
            break;
        case FuzzStage::BUCKET:
            BucketScenario(provider);
            break;
        case FuzzStage::V_BUCKETS:
            VBucketsScenario(provider);
            break;
        case FuzzStage::PREDICATE:
            PredicateScenario(provider);
            break;
        case FuzzStage::CRYPTO:
            CryptoScenario(provider);
            break;
        case FuzzStage::CONFIG_AND_RETURNING:
            ConfigAndReturningScenario(provider);
            break;
        default:
            break;
    }
}

} // namespace OHOS

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    FuzzedDataProvider provider(data, size);
    OHOS::RunSelectedStage(provider);
    return 0;
}
