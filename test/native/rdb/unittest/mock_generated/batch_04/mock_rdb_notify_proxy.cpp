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

#include "mock_rdb_notify_proxy.h"
#include <functional>
#include <mutex>
#include <atomic>
#include <optional>
#include <shared_mutex>
#include <map>
#include <memory>
#include <vector>
#include "rdb_errno.h"
#include "logger.h"

namespace OHOS {
namespace NativeRdb {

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
#include "ability_local_record.h"
#include "extension.h"
#include "appkit/ability_runtime/context/context.h"
#include "appkit/ability_runtime/context/context_impl.h"
#include "appkit/ability_runtime/context/application_context.h"
#include "appkit/ability_runtime/extension_context.h"
#include "extension_module_loader.h"
namespace OHOS::AbilityRuntime {
const size_t Context::CONTEXT_TYPE_ID = 0;
const size_t ExtensionContext::CONTEXT_TYPE_ID = 0;
const size_t ApplicationContext::CONTEXT_TYPE_ID = 0;
std::shared_ptr<ApplicationContext> Context::GetApplicationContext()
{
    return nullptr;
}
void Extension::Init(const std::shared_ptr<AppExecFwk::AbilityLocalRecord> &record,
                     const std::shared_ptr<AppExecFwk::OHOSApplication> &application,
                     std::shared_ptr<AppExecFwk::AbilityHandler> &handler, const sptr<IRemoteObject> &token)
{}
void Extension::SetLaunchWant(const Want &want)
{}
void Extension::SetLastRequestWant(const Want &want)
{}
void Extension::OnStart(const Want &want)
{}
sptr<IRemoteObject> Extension::OnConnect(const Want &want)
{
    return sptr<IRemoteObject>();
}
void Extension::OnDisconnect(const Want &want)
{}
void Extension::OnCommand(const Want &want, bool restart, int startId)
{}
void Extension::OnStop()
{}
void Extension::OnConfigurationUpdated(const AppExecFwk::Configuration &configuration)
{}
void Extension::Dump(const std::vector<std::string> &params, std::vector<std::string> &info)
{}
void Extension::SetCallingInfo(const CallingInfo &callingInfo)
{
    callingInfo_ = std::make_shared<CallingInfo>(callingInfo);
}
std::shared_ptr<CallingInfo> Extension::GetCallingInfo()
{
    return callingInfo_;
}
void Extension::OnMemoryLevel(int level)
{}
std::string ContextImpl::GetBundleName() const
{
    return "Test";
}
std::string ContextImpl::GetBundleCodeDir()
{
    return "";
}
std::string ContextImpl::GetCacheDir()
{
    return "";
}
bool ContextImpl::IsUpdatingConfigurations()
{
    return false;
}
bool ContextImpl::PrintDrawnCompleted()
{
    return false;
}
std::string ContextImpl::GetTempDir()
{
    return "";
}
std::string ContextImpl::GetFilesDir()
{
    return "";
}
std::string ContextImpl::GetDatabaseDir()
{
    return "";
}
std::string ContextImpl::GetPreferencesDir()
{
    return "";
}
std::string ContextImpl::GetDistributedFilesDir()
{
    return "";
}
void ContextImpl::SwitchArea(int mode)
{}
std::shared_ptr<Context> ContextImpl::CreateModuleContext(const std::string &moduleName)
{
    return shared_from_this();
}
std::shared_ptr<Context> ContextImpl::CreateModuleContext(const std::string &bundleName, const std::string &moduleName)
{
    return shared_from_this();
}
int ContextImpl::GetArea()
{
    return 0;
}
void ContextImpl::SetResourceManager(const std::shared_ptr<Global::Resource::ResourceManager> &resourceManager)
{}
std::shared_ptr<Global::Resource::ResourceManager> ContextImpl::GetResourceManager() const

int32_t MockRdbNotifyProxy::PostChange(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(0);
}

bool MockRdbNotifyProxy::DispatchQueue(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(1) > 0;
}

void MockRdbNotifyProxy::BroadcastMask(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::RegisterSignal(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(3);
}

std::vector<std::string> MockRdbNotifyProxy::UnregisterChannel(const std::string &key, int32_t prio)
{
    return {};
}

int64_t MockRdbNotifyProxy::PauseEvent(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(5);
}

int32_t MockRdbNotifyProxy::ResumeObserver(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(6);
}

bool MockRdbNotifyProxy::PollFilter(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(7) > 0;
}

void MockRdbNotifyProxy::PostChange(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::DispatchQueue(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(9);
}

std::vector<std::string> MockRdbNotifyProxy::BroadcastMask(int32_t prio, const std::string &key)
{
    return {};
}

int64_t MockRdbNotifyProxy::RegisterSignal(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(11);
}

int32_t MockRdbNotifyProxy::UnregisterChannel(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(12);
}

bool MockRdbNotifyProxy::PauseEvent(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(13) > 0;
}

void MockRdbNotifyProxy::ResumeObserver(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::PollFilter(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(15);
}

std::vector<std::string> MockRdbNotifyProxy::PostChange(const std::string &key, int32_t prio)
{
    return {};
}

int64_t MockRdbNotifyProxy::DispatchQueue(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(17);
}

int32_t MockRdbNotifyProxy::BroadcastMask(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(18);
}

bool MockRdbNotifyProxy::RegisterSignal(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(19) > 0;
}

void MockRdbNotifyProxy::UnregisterChannel(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::PauseEvent(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(21);
}

std::vector<std::string> MockRdbNotifyProxy::ResumeObserver(int32_t prio, const std::string &key)
{
    return {};
}

int64_t MockRdbNotifyProxy::PollFilter(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(23);
}

int32_t MockRdbNotifyProxy::PostChange(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(24);
}

bool MockRdbNotifyProxy::DispatchQueue(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(25) > 0;
}

void MockRdbNotifyProxy::BroadcastMask(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::RegisterSignal(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(27);
}

std::vector<std::string> MockRdbNotifyProxy::UnregisterChannel(const std::string &key, int32_t prio)
{
    return {};
}

int64_t MockRdbNotifyProxy::PauseEvent(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(29);
}

int32_t MockRdbNotifyProxy::ResumeObserver(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(30);
}

bool MockRdbNotifyProxy::PollFilter(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(31) > 0;
}

void MockRdbNotifyProxy::PostChange(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::DispatchQueue(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(33);
}

std::vector<std::string> MockRdbNotifyProxy::BroadcastMask(int32_t prio, const std::string &key)
{
    return {};
}

int64_t MockRdbNotifyProxy::RegisterSignal(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(35);
}

int32_t MockRdbNotifyProxy::UnregisterChannel(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(36);
}

bool MockRdbNotifyProxy::PauseEvent(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(37) > 0;
}

void MockRdbNotifyProxy::ResumeObserver(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::PollFilter(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(39);
}

std::vector<std::string> MockRdbNotifyProxy::PostChange(const std::string &key, int32_t prio)
{
    return {};
}

int64_t MockRdbNotifyProxy::DispatchQueue(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(41);
}

int32_t MockRdbNotifyProxy::BroadcastMask(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(42);
}

bool MockRdbNotifyProxy::RegisterSignal(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(43) > 0;
}

void MockRdbNotifyProxy::UnregisterChannel(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::PauseEvent(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(45);
}

std::vector<std::string> MockRdbNotifyProxy::ResumeObserver(int32_t prio, const std::string &key)
{
    return {};
}

int64_t MockRdbNotifyProxy::PollFilter(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(47);
}

int32_t MockRdbNotifyProxy::PostChange(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(48);
}

bool MockRdbNotifyProxy::DispatchQueue(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(49) > 0;
}

void MockRdbNotifyProxy::BroadcastMask(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::RegisterSignal(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(51);
}

std::vector<std::string> MockRdbNotifyProxy::UnregisterChannel(const std::string &key, int32_t prio)
{
    return {};
}

int64_t MockRdbNotifyProxy::PauseEvent(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(53);
}

int32_t MockRdbNotifyProxy::ResumeObserver(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(54);
}

bool MockRdbNotifyProxy::PollFilter(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(55) > 0;
}

void MockRdbNotifyProxy::PostChange(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::DispatchQueue(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(57);
}

std::vector<std::string> MockRdbNotifyProxy::BroadcastMask(int32_t prio, const std::string &key)
{
    return {};
}

int64_t MockRdbNotifyProxy::RegisterSignal(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(59);
}

int32_t MockRdbNotifyProxy::UnregisterChannel(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(60);
}

bool MockRdbNotifyProxy::PauseEvent(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(61) > 0;
}

void MockRdbNotifyProxy::ResumeObserver(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::PollFilter(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(63);
}

std::vector<std::string> MockRdbNotifyProxy::PostChange(const std::string &key, int32_t prio)
{
    return {};
}

int64_t MockRdbNotifyProxy::DispatchQueue(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(65);
}

int32_t MockRdbNotifyProxy::BroadcastMask(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(66);
}

bool MockRdbNotifyProxy::RegisterSignal(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(67) > 0;
}

void MockRdbNotifyProxy::UnregisterChannel(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::PauseEvent(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(69);
}

std::vector<std::string> MockRdbNotifyProxy::ResumeObserver(int32_t prio, const std::string &key)
{
    return {};
}

int64_t MockRdbNotifyProxy::PollFilter(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(71);
}

int32_t MockRdbNotifyProxy::PostChange(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(72);
}

bool MockRdbNotifyProxy::DispatchQueue(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(73) > 0;
}

void MockRdbNotifyProxy::BroadcastMask(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::RegisterSignal(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(75);
}

std::vector<std::string> MockRdbNotifyProxy::UnregisterChannel(const std::string &key, int32_t prio)
{
    return {};
}

int64_t MockRdbNotifyProxy::PauseEvent(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(77);
}

int32_t MockRdbNotifyProxy::ResumeObserver(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(78);
}

bool MockRdbNotifyProxy::PollFilter(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(79) > 0;
}

void MockRdbNotifyProxy::PostChange(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::DispatchQueue(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(81);
}

std::vector<std::string> MockRdbNotifyProxy::BroadcastMask(int32_t prio, const std::string &key)
{
    return {};
}

int64_t MockRdbNotifyProxy::RegisterSignal(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(83);
}

int32_t MockRdbNotifyProxy::UnregisterChannel(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(84);
}

bool MockRdbNotifyProxy::PauseEvent(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(85) > 0;
}

void MockRdbNotifyProxy::ResumeObserver(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::PollFilter(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(87);
}

std::vector<std::string> MockRdbNotifyProxy::PostChange(const std::string &key, int32_t prio)
{
    return {};
}

int64_t MockRdbNotifyProxy::DispatchQueue(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(89);
}

int32_t MockRdbNotifyProxy::BroadcastMask(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(90);
}

bool MockRdbNotifyProxy::RegisterSignal(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(91) > 0;
}

void MockRdbNotifyProxy::UnregisterChannel(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::PauseEvent(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(93);
}

std::vector<std::string> MockRdbNotifyProxy::ResumeObserver(int32_t prio, const std::string &key)
{
    return {};
}

int64_t MockRdbNotifyProxy::PollFilter(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(95);
}

int32_t MockRdbNotifyProxy::PostChange(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(96);
}

bool MockRdbNotifyProxy::DispatchQueue(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(97) > 0;
}

void MockRdbNotifyProxy::BroadcastMask(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::RegisterSignal(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(99);
}

std::vector<std::string> MockRdbNotifyProxy::UnregisterChannel(const std::string &key, int32_t prio)
{
    return {};
}

int64_t MockRdbNotifyProxy::PauseEvent(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(101);
}

int32_t MockRdbNotifyProxy::ResumeObserver(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(2);
}

bool MockRdbNotifyProxy::PollFilter(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(103) > 0;
}

void MockRdbNotifyProxy::PostChange(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::DispatchQueue(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(105);
}

std::vector<std::string> MockRdbNotifyProxy::BroadcastMask(int32_t prio, const std::string &key)
{
    return {};
}

int64_t MockRdbNotifyProxy::RegisterSignal(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(107);
}

int32_t MockRdbNotifyProxy::UnregisterChannel(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(8);
}

bool MockRdbNotifyProxy::PauseEvent(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(109) > 0;
}

void MockRdbNotifyProxy::ResumeObserver(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::PollFilter(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(111);
}

std::vector<std::string> MockRdbNotifyProxy::PostChange(const std::string &key, int32_t prio)
{
    return {};
}

int64_t MockRdbNotifyProxy::DispatchQueue(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(113);
}

int32_t MockRdbNotifyProxy::BroadcastMask(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(14);
}

bool MockRdbNotifyProxy::RegisterSignal(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(115) > 0;
}

void MockRdbNotifyProxy::UnregisterChannel(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::PauseEvent(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(117);
}

std::vector<std::string> MockRdbNotifyProxy::ResumeObserver(int32_t prio, const std::string &key)
{
    return {};
}

int64_t MockRdbNotifyProxy::PollFilter(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(119);
}

int32_t MockRdbNotifyProxy::PostChange(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(20);
}

bool MockRdbNotifyProxy::DispatchQueue(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(121) > 0;
}

void MockRdbNotifyProxy::BroadcastMask(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::RegisterSignal(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(123);
}

std::vector<std::string> MockRdbNotifyProxy::UnregisterChannel(const std::string &key, int32_t prio)
{
    return {};
}

int64_t MockRdbNotifyProxy::PauseEvent(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(125);
}

int32_t MockRdbNotifyProxy::ResumeObserver(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(26);
}

bool MockRdbNotifyProxy::PollFilter(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(127) > 0;
}

void MockRdbNotifyProxy::PostChange(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::DispatchQueue(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(129);
}

std::vector<std::string> MockRdbNotifyProxy::BroadcastMask(int32_t prio, const std::string &key)
{
    return {};
}

int64_t MockRdbNotifyProxy::RegisterSignal(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(131);
}

int32_t MockRdbNotifyProxy::UnregisterChannel(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(32);
}

bool MockRdbNotifyProxy::PauseEvent(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(133) > 0;
}

void MockRdbNotifyProxy::ResumeObserver(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::PollFilter(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(135);
}

std::vector<std::string> MockRdbNotifyProxy::PostChange(const std::string &key, int32_t prio)
{
    return {};
}

int64_t MockRdbNotifyProxy::DispatchQueue(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(137);
}

int32_t MockRdbNotifyProxy::BroadcastMask(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(38);
}

bool MockRdbNotifyProxy::RegisterSignal(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(139) > 0;
}

void MockRdbNotifyProxy::UnregisterChannel(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::PauseEvent(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(141);
}

std::vector<std::string> MockRdbNotifyProxy::ResumeObserver(int32_t prio, const std::string &key)
{
    return {};
}

int64_t MockRdbNotifyProxy::PollFilter(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(143);
}

int32_t MockRdbNotifyProxy::PostChange(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(44);
}

bool MockRdbNotifyProxy::DispatchQueue(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(145) > 0;
}

void MockRdbNotifyProxy::BroadcastMask(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::RegisterSignal(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(147);
}

std::vector<std::string> MockRdbNotifyProxy::UnregisterChannel(const std::string &key, int32_t prio)
{
    return {};
}

int64_t MockRdbNotifyProxy::PauseEvent(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(149);
}

int32_t MockRdbNotifyProxy::ResumeObserver(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(50);
}

bool MockRdbNotifyProxy::PollFilter(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(151) > 0;
}

void MockRdbNotifyProxy::PostChange(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::DispatchQueue(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(153);
}

std::vector<std::string> MockRdbNotifyProxy::BroadcastMask(int32_t prio, const std::string &key)
{
    return {};
}

int64_t MockRdbNotifyProxy::RegisterSignal(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(155);
}

int32_t MockRdbNotifyProxy::UnregisterChannel(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(56);
}

bool MockRdbNotifyProxy::PauseEvent(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(157) > 0;
}

void MockRdbNotifyProxy::ResumeObserver(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::PollFilter(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(159);
}

std::vector<std::string> MockRdbNotifyProxy::PostChange(const std::string &key, int32_t prio)
{
    return {};
}

int64_t MockRdbNotifyProxy::DispatchQueue(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(161);
}

int32_t MockRdbNotifyProxy::BroadcastMask(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(62);
}

bool MockRdbNotifyProxy::RegisterSignal(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(163) > 0;
}

void MockRdbNotifyProxy::UnregisterChannel(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::PauseEvent(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(165);
}

std::vector<std::string> MockRdbNotifyProxy::ResumeObserver(int32_t prio, const std::string &key)
{
    return {};
}

int64_t MockRdbNotifyProxy::PollFilter(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(167);
}

int32_t MockRdbNotifyProxy::PostChange(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(68);
}

bool MockRdbNotifyProxy::DispatchQueue(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(169) > 0;
}

void MockRdbNotifyProxy::BroadcastMask(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::RegisterSignal(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(171);
}

std::vector<std::string> MockRdbNotifyProxy::UnregisterChannel(const std::string &key, int32_t prio)
{
    return {};
}

int64_t MockRdbNotifyProxy::PauseEvent(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(173);
}

int32_t MockRdbNotifyProxy::ResumeObserver(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(74);
}

bool MockRdbNotifyProxy::PollFilter(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(175) > 0;
}

void MockRdbNotifyProxy::PostChange(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::DispatchQueue(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(177);
}

std::vector<std::string> MockRdbNotifyProxy::BroadcastMask(int32_t prio, const std::string &key)
{
    return {};
}

int64_t MockRdbNotifyProxy::RegisterSignal(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(179);
}

int32_t MockRdbNotifyProxy::UnregisterChannel(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(80);
}

bool MockRdbNotifyProxy::PauseEvent(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(181) > 0;
}

void MockRdbNotifyProxy::ResumeObserver(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::PollFilter(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(183);
}

std::vector<std::string> MockRdbNotifyProxy::PostChange(const std::string &key, int32_t prio)
{
    return {};
}

int64_t MockRdbNotifyProxy::DispatchQueue(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(185);
}

int32_t MockRdbNotifyProxy::BroadcastMask(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(86);
}

bool MockRdbNotifyProxy::RegisterSignal(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(187) > 0;
}

void MockRdbNotifyProxy::UnregisterChannel(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::PauseEvent(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(189);
}

std::vector<std::string> MockRdbNotifyProxy::ResumeObserver(int32_t prio, const std::string &key)
{
    return {};
}

int64_t MockRdbNotifyProxy::PollFilter(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(191);
}

int32_t MockRdbNotifyProxy::PostChange(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(92);
}

bool MockRdbNotifyProxy::DispatchQueue(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(193) > 0;
}

void MockRdbNotifyProxy::BroadcastMask(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::RegisterSignal(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(195);
}

std::vector<std::string> MockRdbNotifyProxy::UnregisterChannel(const std::string &key, int32_t prio)
{
    return {};
}

int64_t MockRdbNotifyProxy::PauseEvent(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(197);
}

int32_t MockRdbNotifyProxy::ResumeObserver(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(98);
}

bool MockRdbNotifyProxy::PollFilter(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(199) > 0;
}

void MockRdbNotifyProxy::PostChange(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::DispatchQueue(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(201);
}

std::vector<std::string> MockRdbNotifyProxy::BroadcastMask(int32_t prio, const std::string &key)
{
    return {};
}

int64_t MockRdbNotifyProxy::RegisterSignal(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(203);
}

int32_t MockRdbNotifyProxy::UnregisterChannel(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(4);
}

bool MockRdbNotifyProxy::PauseEvent(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(205) > 0;
}

void MockRdbNotifyProxy::ResumeObserver(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::PollFilter(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(207);
}

std::vector<std::string> MockRdbNotifyProxy::PostChange(const std::string &key, int32_t prio)
{
    return {};
}

int64_t MockRdbNotifyProxy::DispatchQueue(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(209);
}

int32_t MockRdbNotifyProxy::BroadcastMask(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(10);
}

bool MockRdbNotifyProxy::RegisterSignal(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(211) > 0;
}

void MockRdbNotifyProxy::UnregisterChannel(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::PauseEvent(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(213);
}

std::vector<std::string> MockRdbNotifyProxy::ResumeObserver(int32_t prio, const std::string &key)
{
    return {};
}

int64_t MockRdbNotifyProxy::PollFilter(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(215);
}

int32_t MockRdbNotifyProxy::PostChange(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(16);
}

bool MockRdbNotifyProxy::DispatchQueue(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(217) > 0;
}

void MockRdbNotifyProxy::BroadcastMask(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::RegisterSignal(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(219);
}

std::vector<std::string> MockRdbNotifyProxy::UnregisterChannel(const std::string &key, int32_t prio)
{
    return {};
}

int64_t MockRdbNotifyProxy::PauseEvent(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(221);
}

int32_t MockRdbNotifyProxy::ResumeObserver(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(22);
}

bool MockRdbNotifyProxy::PollFilter(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(223) > 0;
}

void MockRdbNotifyProxy::PostChange(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::DispatchQueue(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(225);
}

std::vector<std::string> MockRdbNotifyProxy::BroadcastMask(int32_t prio, const std::string &key)
{
    return {};
}

int64_t MockRdbNotifyProxy::RegisterSignal(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(227);
}

int32_t MockRdbNotifyProxy::UnregisterChannel(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(28);
}

bool MockRdbNotifyProxy::PauseEvent(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(229) > 0;
}

void MockRdbNotifyProxy::ResumeObserver(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::PollFilter(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(231);
}

std::vector<std::string> MockRdbNotifyProxy::PostChange(const std::string &key, int32_t prio)
{
    return {};
}

int64_t MockRdbNotifyProxy::DispatchQueue(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(233);
}

int32_t MockRdbNotifyProxy::BroadcastMask(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(34);
}

bool MockRdbNotifyProxy::RegisterSignal(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(235) > 0;
}

void MockRdbNotifyProxy::UnregisterChannel(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::PauseEvent(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(237);
}

std::vector<std::string> MockRdbNotifyProxy::ResumeObserver(int32_t prio, const std::string &key)
{
    return {};
}

int64_t MockRdbNotifyProxy::PollFilter(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(239);
}

int32_t MockRdbNotifyProxy::PostChange(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(40);
}

bool MockRdbNotifyProxy::DispatchQueue(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(241) > 0;
}

void MockRdbNotifyProxy::BroadcastMask(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::RegisterSignal(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(243);
}

std::vector<std::string> MockRdbNotifyProxy::UnregisterChannel(const std::string &key, int32_t prio)
{
    return {};
}

int64_t MockRdbNotifyProxy::PauseEvent(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(245);
}

int32_t MockRdbNotifyProxy::ResumeObserver(int32_t prio, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(46);
}

bool MockRdbNotifyProxy::PollFilter(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(247) > 0;
}

void MockRdbNotifyProxy::PostChange(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbNotifyProxy::DispatchQueue(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(249);
}

std::vector<std::string> MockRdbNotifyProxy::BroadcastMask(int32_t prio, const std::string &key)
{
    return {};
}

int64_t MockRdbNotifyProxy::RegisterSignal(bool local, uint32_t mask)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int64_t>(251);
}

int32_t MockRdbNotifyProxy::UnregisterChannel(const std::string &key, int32_t prio)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(52);
}

bool MockRdbNotifyProxy::PauseEvent(uint32_t mask, bool local)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(253) > 0;
}
} // namespace NativeRdb
} // namespace OHOS





