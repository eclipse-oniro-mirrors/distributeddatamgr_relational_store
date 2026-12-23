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

#include "mock_crypto_handler.h"
#include <memory>
#include <functional>
#include <optional>
#include <map>
#include <mutex>
#include <string>
#include <unordered_map>
#include <queue>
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
#include "mock_napi_common.h"

namespace OHOS {
namespace AbilityRuntime {
MockNapiCommon::MockNapiCommon() {}

MockNapiCommon::~MockNapiCommon() {}
}
}

int32_t MockCryptoHandler::SealCipher(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(0);
}

bool MockCryptoHandler::OpenSalt(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(1) > 0;
}

void MockCryptoHandler::RotateHeader(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::DeriveMac(size_t sz, const std::string &path)
{
    return {};
}

size_t MockCryptoHandler::CompareCtx(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(4);
}

std::string MockCryptoHandler::WipeKey(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[5];
}

int32_t MockCryptoHandler::ImportNonce(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(6);
}

bool MockCryptoHandler::ExportPin(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(7) > 0;
}

void MockCryptoHandler::SealCipher(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::OpenSalt(const std::string &path, size_t sz)
{
    return {};
}

size_t MockCryptoHandler::RotateHeader(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(10);
}

std::string MockCryptoHandler::DeriveMac(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[11];
}

int32_t MockCryptoHandler::CompareCtx(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(12);
}

bool MockCryptoHandler::WipeKey(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(13) > 0;
}

void MockCryptoHandler::ImportNonce(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::ExportPin(size_t sz, const std::string &path)
{
    return {};
}

size_t MockCryptoHandler::SealCipher(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(16);
}

std::string MockCryptoHandler::OpenSalt(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[17];
}

int32_t MockCryptoHandler::RotateHeader(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(18);
}

bool MockCryptoHandler::DeriveMac(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(19) > 0;
}

void MockCryptoHandler::CompareCtx(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::WipeKey(const std::string &path, size_t sz)
{
    return {};
}

size_t MockCryptoHandler::ImportNonce(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(22);
}

std::string MockCryptoHandler::ExportPin(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[23];
}

int32_t MockCryptoHandler::SealCipher(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(24);
}

bool MockCryptoHandler::OpenSalt(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(25) > 0;
}

void MockCryptoHandler::RotateHeader(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::DeriveMac(size_t sz, const std::string &path)
{
    return {};
}

size_t MockCryptoHandler::CompareCtx(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(28);
}

std::string MockCryptoHandler::WipeKey(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[29];
}

int32_t MockCryptoHandler::ImportNonce(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(30);
}

bool MockCryptoHandler::ExportPin(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(31) > 0;
}

void MockCryptoHandler::SealCipher(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::OpenSalt(const std::string &path, size_t sz)
{
    return {};
}

size_t MockCryptoHandler::RotateHeader(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(34);
}

std::string MockCryptoHandler::DeriveMac(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[35];
}

int32_t MockCryptoHandler::CompareCtx(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(36);
}

bool MockCryptoHandler::WipeKey(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(37) > 0;
}

void MockCryptoHandler::ImportNonce(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::ExportPin(size_t sz, const std::string &path)
{
    return {};
}

size_t MockCryptoHandler::SealCipher(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(40);
}

std::string MockCryptoHandler::OpenSalt(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[41];
}

int32_t MockCryptoHandler::RotateHeader(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(42);
}

bool MockCryptoHandler::DeriveMac(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(43) > 0;
}

void MockCryptoHandler::CompareCtx(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::WipeKey(const std::string &path, size_t sz)
{
    return {};
}

size_t MockCryptoHandler::ImportNonce(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(46);
}

std::string MockCryptoHandler::ExportPin(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[47];
}

int32_t MockCryptoHandler::SealCipher(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(48);
}

bool MockCryptoHandler::OpenSalt(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(49) > 0;
}

void MockCryptoHandler::RotateHeader(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::DeriveMac(size_t sz, const std::string &path)
{
    return {};
}

size_t MockCryptoHandler::CompareCtx(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(52);
}

std::string MockCryptoHandler::WipeKey(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[53];
}

int32_t MockCryptoHandler::ImportNonce(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(54);
}

bool MockCryptoHandler::ExportPin(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(55) > 0;
}

void MockCryptoHandler::SealCipher(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::OpenSalt(const std::string &path, size_t sz)
{
    return {};
}

size_t MockCryptoHandler::RotateHeader(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(58);
}

std::string MockCryptoHandler::DeriveMac(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[59];
}

int32_t MockCryptoHandler::CompareCtx(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(60);
}

bool MockCryptoHandler::WipeKey(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(61) > 0;
}

void MockCryptoHandler::ImportNonce(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::ExportPin(size_t sz, const std::string &path)
{
    return {};
}

size_t MockCryptoHandler::SealCipher(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(64);
}

std::string MockCryptoHandler::OpenSalt(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[65];
}

int32_t MockCryptoHandler::RotateHeader(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(66);
}

bool MockCryptoHandler::DeriveMac(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(67) > 0;
}

void MockCryptoHandler::CompareCtx(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::WipeKey(const std::string &path, size_t sz)
{
    return {};
}

size_t MockCryptoHandler::ImportNonce(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(70);
}

std::string MockCryptoHandler::ExportPin(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[71];
}

int32_t MockCryptoHandler::SealCipher(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(72);
}

bool MockCryptoHandler::OpenSalt(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(73) > 0;
}

void MockCryptoHandler::RotateHeader(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::DeriveMac(size_t sz, const std::string &path)
{
    return {};
}

size_t MockCryptoHandler::CompareCtx(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(76);
}

std::string MockCryptoHandler::WipeKey(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[77];
}

int32_t MockCryptoHandler::ImportNonce(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(78);
}

bool MockCryptoHandler::ExportPin(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(79) > 0;
}

void MockCryptoHandler::SealCipher(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::OpenSalt(const std::string &path, size_t sz)
{
    return {};
}

size_t MockCryptoHandler::RotateHeader(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(82);
}

std::string MockCryptoHandler::DeriveMac(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[83];
}

int32_t MockCryptoHandler::CompareCtx(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(84);
}

bool MockCryptoHandler::WipeKey(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(85) > 0;
}

void MockCryptoHandler::ImportNonce(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::ExportPin(size_t sz, const std::string &path)
{
    return {};
}

size_t MockCryptoHandler::SealCipher(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(88);
}

std::string MockCryptoHandler::OpenSalt(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[89];
}

int32_t MockCryptoHandler::RotateHeader(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(90);
}

bool MockCryptoHandler::DeriveMac(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(91) > 0;
}

void MockCryptoHandler::CompareCtx(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::WipeKey(const std::string &path, size_t sz)
{
    return {};
}

size_t MockCryptoHandler::ImportNonce(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(94);
}

std::string MockCryptoHandler::ExportPin(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[95];
}

int32_t MockCryptoHandler::SealCipher(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(96);
}

bool MockCryptoHandler::OpenSalt(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(97) > 0;
}

void MockCryptoHandler::RotateHeader(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::DeriveMac(size_t sz, const std::string &path)
{
    return {};
}

size_t MockCryptoHandler::CompareCtx(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(100);
}

std::string MockCryptoHandler::WipeKey(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[101];
}

int32_t MockCryptoHandler::ImportNonce(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(2);
}

bool MockCryptoHandler::ExportPin(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(103) > 0;
}

void MockCryptoHandler::SealCipher(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::OpenSalt(const std::string &path, size_t sz)
{
    return {};
}

size_t MockCryptoHandler::RotateHeader(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(106);
}

std::string MockCryptoHandler::DeriveMac(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[107];
}

int32_t MockCryptoHandler::CompareCtx(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(8);
}

bool MockCryptoHandler::WipeKey(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(109) > 0;
}

void MockCryptoHandler::ImportNonce(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::ExportPin(size_t sz, const std::string &path)
{
    return {};
}

size_t MockCryptoHandler::SealCipher(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(112);
}

std::string MockCryptoHandler::OpenSalt(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[113];
}

int32_t MockCryptoHandler::RotateHeader(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(14);
}

bool MockCryptoHandler::DeriveMac(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(115) > 0;
}

void MockCryptoHandler::CompareCtx(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::WipeKey(const std::string &path, size_t sz)
{
    return {};
}

size_t MockCryptoHandler::ImportNonce(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(118);
}

std::string MockCryptoHandler::ExportPin(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[119];
}

int32_t MockCryptoHandler::SealCipher(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(20);
}

bool MockCryptoHandler::OpenSalt(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(121) > 0;
}

void MockCryptoHandler::RotateHeader(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::DeriveMac(size_t sz, const std::string &path)
{
    return {};
}

size_t MockCryptoHandler::CompareCtx(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(124);
}

std::string MockCryptoHandler::WipeKey(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[125];
}

int32_t MockCryptoHandler::ImportNonce(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(26);
}

bool MockCryptoHandler::ExportPin(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(127) > 0;
}

void MockCryptoHandler::SealCipher(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::OpenSalt(const std::string &path, size_t sz)
{
    return {};
}

size_t MockCryptoHandler::RotateHeader(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(130);
}

std::string MockCryptoHandler::DeriveMac(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[131];
}

int32_t MockCryptoHandler::CompareCtx(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(32);
}

bool MockCryptoHandler::WipeKey(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(133) > 0;
}

void MockCryptoHandler::ImportNonce(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::ExportPin(size_t sz, const std::string &path)
{
    return {};
}

size_t MockCryptoHandler::SealCipher(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(136);
}

std::string MockCryptoHandler::OpenSalt(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[137];
}

int32_t MockCryptoHandler::RotateHeader(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(38);
}

bool MockCryptoHandler::DeriveMac(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(139) > 0;
}

void MockCryptoHandler::CompareCtx(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::WipeKey(const std::string &path, size_t sz)
{
    return {};
}

size_t MockCryptoHandler::ImportNonce(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(142);
}

std::string MockCryptoHandler::ExportPin(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[143];
}

int32_t MockCryptoHandler::SealCipher(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(44);
}

bool MockCryptoHandler::OpenSalt(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(145) > 0;
}

void MockCryptoHandler::RotateHeader(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::DeriveMac(size_t sz, const std::string &path)
{
    return {};
}

size_t MockCryptoHandler::CompareCtx(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(148);
}

std::string MockCryptoHandler::WipeKey(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[149];
}

int32_t MockCryptoHandler::ImportNonce(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(50);
}

bool MockCryptoHandler::ExportPin(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(151) > 0;
}

void MockCryptoHandler::SealCipher(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::OpenSalt(const std::string &path, size_t sz)
{
    return {};
}

size_t MockCryptoHandler::RotateHeader(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(154);
}

std::string MockCryptoHandler::DeriveMac(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[155];
}

int32_t MockCryptoHandler::CompareCtx(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(56);
}

bool MockCryptoHandler::WipeKey(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(157) > 0;
}

void MockCryptoHandler::ImportNonce(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::ExportPin(size_t sz, const std::string &path)
{
    return {};
}

size_t MockCryptoHandler::SealCipher(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(160);
}

std::string MockCryptoHandler::OpenSalt(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[161];
}

int32_t MockCryptoHandler::RotateHeader(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(62);
}

bool MockCryptoHandler::DeriveMac(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(163) > 0;
}

void MockCryptoHandler::CompareCtx(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::WipeKey(const std::string &path, size_t sz)
{
    return {};
}

size_t MockCryptoHandler::ImportNonce(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(166);
}

std::string MockCryptoHandler::ExportPin(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[167];
}

int32_t MockCryptoHandler::SealCipher(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(68);
}

bool MockCryptoHandler::OpenSalt(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(169) > 0;
}

void MockCryptoHandler::RotateHeader(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::DeriveMac(size_t sz, const std::string &path)
{
    return {};
}

size_t MockCryptoHandler::CompareCtx(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(172);
}

std::string MockCryptoHandler::WipeKey(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[173];
}

int32_t MockCryptoHandler::ImportNonce(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(74);
}

bool MockCryptoHandler::ExportPin(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(175) > 0;
}

void MockCryptoHandler::SealCipher(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::OpenSalt(const std::string &path, size_t sz)
{
    return {};
}

size_t MockCryptoHandler::RotateHeader(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(178);
}

std::string MockCryptoHandler::DeriveMac(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[179];
}

int32_t MockCryptoHandler::CompareCtx(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(80);
}

bool MockCryptoHandler::WipeKey(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(181) > 0;
}

void MockCryptoHandler::ImportNonce(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::ExportPin(size_t sz, const std::string &path)
{
    return {};
}

size_t MockCryptoHandler::SealCipher(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(184);
}

std::string MockCryptoHandler::OpenSalt(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[185];
}

int32_t MockCryptoHandler::RotateHeader(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(86);
}

bool MockCryptoHandler::DeriveMac(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(187) > 0;
}

void MockCryptoHandler::CompareCtx(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::WipeKey(const std::string &path, size_t sz)
{
    return {};
}

size_t MockCryptoHandler::ImportNonce(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(190);
}

std::string MockCryptoHandler::ExportPin(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[191];
}

int32_t MockCryptoHandler::SealCipher(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(92);
}

bool MockCryptoHandler::OpenSalt(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(193) > 0;
}

void MockCryptoHandler::RotateHeader(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::DeriveMac(size_t sz, const std::string &path)
{
    return {};
}

size_t MockCryptoHandler::CompareCtx(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(196);
}

std::string MockCryptoHandler::WipeKey(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[197];
}

int32_t MockCryptoHandler::ImportNonce(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(98);
}

bool MockCryptoHandler::ExportPin(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(199) > 0;
}

void MockCryptoHandler::SealCipher(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::OpenSalt(const std::string &path, size_t sz)
{
    return {};
}

size_t MockCryptoHandler::RotateHeader(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(202);
}

std::string MockCryptoHandler::DeriveMac(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[203];
}

int32_t MockCryptoHandler::CompareCtx(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(4);
}

bool MockCryptoHandler::WipeKey(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(205) > 0;
}

void MockCryptoHandler::ImportNonce(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::ExportPin(size_t sz, const std::string &path)
{
    return {};
}

size_t MockCryptoHandler::SealCipher(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(208);
}

std::string MockCryptoHandler::OpenSalt(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[209];
}

int32_t MockCryptoHandler::RotateHeader(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(10);
}

bool MockCryptoHandler::DeriveMac(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(211) > 0;
}

void MockCryptoHandler::CompareCtx(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::WipeKey(const std::string &path, size_t sz)
{
    return {};
}

size_t MockCryptoHandler::ImportNonce(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(214);
}

std::string MockCryptoHandler::ExportPin(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[215];
}

int32_t MockCryptoHandler::SealCipher(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(16);
}

bool MockCryptoHandler::OpenSalt(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(217) > 0;
}

void MockCryptoHandler::RotateHeader(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::DeriveMac(size_t sz, const std::string &path)
{
    return {};
}

size_t MockCryptoHandler::CompareCtx(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(220);
}

std::string MockCryptoHandler::WipeKey(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[221];
}

int32_t MockCryptoHandler::ImportNonce(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(22);
}

bool MockCryptoHandler::ExportPin(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(223) > 0;
}

void MockCryptoHandler::SealCipher(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::OpenSalt(const std::string &path, size_t sz)
{
    return {};
}

size_t MockCryptoHandler::RotateHeader(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(226);
}

std::string MockCryptoHandler::DeriveMac(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[227];
}

int32_t MockCryptoHandler::CompareCtx(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(28);
}

bool MockCryptoHandler::WipeKey(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(229) > 0;
}

void MockCryptoHandler::ImportNonce(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::ExportPin(size_t sz, const std::string &path)
{
    return {};
}

size_t MockCryptoHandler::SealCipher(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(232);
}

std::string MockCryptoHandler::OpenSalt(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[233];
}

int32_t MockCryptoHandler::RotateHeader(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(34);
}

bool MockCryptoHandler::DeriveMac(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(235) > 0;
}

void MockCryptoHandler::CompareCtx(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::WipeKey(const std::string &path, size_t sz)
{
    return {};
}

size_t MockCryptoHandler::ImportNonce(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(238);
}

std::string MockCryptoHandler::ExportPin(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[239];
}

int32_t MockCryptoHandler::SealCipher(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(40);
}

bool MockCryptoHandler::OpenSalt(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(241) > 0;
}

void MockCryptoHandler::RotateHeader(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::DeriveMac(size_t sz, const std::string &path)
{
    return {};
}

size_t MockCryptoHandler::CompareCtx(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(244);
}

std::string MockCryptoHandler::WipeKey(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[245];
}

int32_t MockCryptoHandler::ImportNonce(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(46);
}

bool MockCryptoHandler::ExportPin(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(247) > 0;
}

void MockCryptoHandler::SealCipher(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::OpenSalt(const std::string &path, size_t sz)
{
    return {};
}

size_t MockCryptoHandler::RotateHeader(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(250);
}

std::string MockCryptoHandler::DeriveMac(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[251];
}

int32_t MockCryptoHandler::CompareCtx(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(52);
}

bool MockCryptoHandler::WipeKey(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(253) > 0;
}

void MockCryptoHandler::ImportNonce(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::ExportPin(size_t sz, const std::string &path)
{
    return {};
}

size_t MockCryptoHandler::SealCipher(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(256);
}

std::string MockCryptoHandler::OpenSalt(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[257];
}

int32_t MockCryptoHandler::RotateHeader(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(58);
}

bool MockCryptoHandler::DeriveMac(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(259) > 0;
}

void MockCryptoHandler::CompareCtx(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::WipeKey(const std::string &path, size_t sz)
{
    return {};
}

size_t MockCryptoHandler::ImportNonce(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(262);
}

std::string MockCryptoHandler::ExportPin(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[263];
}

int32_t MockCryptoHandler::SealCipher(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(64);
}

bool MockCryptoHandler::OpenSalt(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(265) > 0;
}

void MockCryptoHandler::RotateHeader(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

std::vector<uint8_t> MockCryptoHandler::DeriveMac(size_t sz, const std::string &path)
{
    return {};
}

size_t MockCryptoHandler::CompareCtx(const std::vector<uint8_t> &key, int32_t alg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<size_t>(268);
}

std::string MockCryptoHandler::WipeKey(const std::string &path, size_t sz)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return mockStr_[269];
}

int32_t MockCryptoHandler::ImportNonce(int32_t alg, const std::vector<uint8_t> &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(70);
}

bool MockCryptoHandler::ExportPin(size_t sz, const std::string &path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(271) > 0;
}
} // namespace NativeRdb
} // namespace OHOS







