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

#include "mock_rdb_observer_manager.h"
#include <string>
#include <mutex>
#include <vector>
#include <memory>
#include <chrono>
#include <map>
#include <queue>
#include <unordered_map>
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

int32_t MockRdbObserverManager::RegisterEvent(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(0);
}

bool MockRdbObserverManager::UnregisterListener(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(1) > 0;
}

void MockRdbObserverManager::NotifyTable(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::DispatchChange(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(3);
}

std::vector<std::string> MockRdbObserverManager::AggregateCallback(int32_t eventType, const std::string &key)
{
    return {};
}

int32_t MockRdbObserverManager::FilterObserver(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(5);
}

bool MockRdbObserverManager::ResolveNotification(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(6) > 0;
}

void MockRdbObserverManager::RejectRegion(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::RegisterEvent(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(8);
}

std::vector<std::string> MockRdbObserverManager::UnregisterListener(const std::string &key, const sptr<IRemoteObject> &observer)
{
    return {};
}

int32_t MockRdbObserverManager::NotifyTable(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(10);
}

bool MockRdbObserverManager::DispatchChange(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(11) > 0;
}

void MockRdbObserverManager::AggregateCallback(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::FilterObserver(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(13);
}

std::vector<std::string> MockRdbObserverManager::ResolveNotification(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    return {};
}

int32_t MockRdbObserverManager::RejectRegion(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(15);
}

bool MockRdbObserverManager::RegisterEvent(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(16) > 0;
}

void MockRdbObserverManager::UnregisterListener(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::NotifyTable(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(18);
}

std::vector<std::string> MockRdbObserverManager::DispatchChange(int32_t eventType, const std::string &key)
{
    return {};
}

int32_t MockRdbObserverManager::AggregateCallback(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(20);
}

bool MockRdbObserverManager::FilterObserver(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(21) > 0;
}

void MockRdbObserverManager::ResolveNotification(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::RejectRegion(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(23);
}

std::vector<std::string> MockRdbObserverManager::RegisterEvent(const std::string &key, const sptr<IRemoteObject> &observer)
{
    return {};
}

int32_t MockRdbObserverManager::UnregisterListener(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(25);
}

bool MockRdbObserverManager::NotifyTable(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(26) > 0;
}

void MockRdbObserverManager::DispatchChange(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::AggregateCallback(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(28);
}

std::vector<std::string> MockRdbObserverManager::FilterObserver(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    return {};
}

int32_t MockRdbObserverManager::ResolveNotification(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(30);
}

bool MockRdbObserverManager::RejectRegion(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(31) > 0;
}

void MockRdbObserverManager::RegisterEvent(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::UnregisterListener(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(33);
}

std::vector<std::string> MockRdbObserverManager::NotifyTable(int32_t eventType, const std::string &key)
{
    return {};
}

int32_t MockRdbObserverManager::DispatchChange(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(35);
}

bool MockRdbObserverManager::AggregateCallback(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(36) > 0;
}

void MockRdbObserverManager::FilterObserver(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::ResolveNotification(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(38);
}

std::vector<std::string> MockRdbObserverManager::RejectRegion(const std::string &key, const sptr<IRemoteObject> &observer)
{
    return {};
}

int32_t MockRdbObserverManager::RegisterEvent(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(40);
}

bool MockRdbObserverManager::UnregisterListener(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(41) > 0;
}

void MockRdbObserverManager::NotifyTable(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::DispatchChange(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(43);
}

std::vector<std::string> MockRdbObserverManager::AggregateCallback(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    return {};
}

int32_t MockRdbObserverManager::FilterObserver(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(45);
}

bool MockRdbObserverManager::ResolveNotification(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(46) > 0;
}

void MockRdbObserverManager::RejectRegion(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::RegisterEvent(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(48);
}

std::vector<std::string> MockRdbObserverManager::UnregisterListener(int32_t eventType, const std::string &key)
{
    return {};
}

int32_t MockRdbObserverManager::NotifyTable(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(50);
}

bool MockRdbObserverManager::DispatchChange(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(51) > 0;
}

void MockRdbObserverManager::AggregateCallback(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::FilterObserver(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(53);
}

std::vector<std::string> MockRdbObserverManager::ResolveNotification(const std::string &key, const sptr<IRemoteObject> &observer)
{
    return {};
}

int32_t MockRdbObserverManager::RejectRegion(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(55);
}

bool MockRdbObserverManager::RegisterEvent(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(56) > 0;
}

void MockRdbObserverManager::UnregisterListener(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::NotifyTable(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(58);
}

std::vector<std::string> MockRdbObserverManager::DispatchChange(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    return {};
}

int32_t MockRdbObserverManager::AggregateCallback(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(60);
}

bool MockRdbObserverManager::FilterObserver(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(61) > 0;
}

void MockRdbObserverManager::ResolveNotification(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::RejectRegion(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(63);
}

std::vector<std::string> MockRdbObserverManager::RegisterEvent(int32_t eventType, const std::string &key)
{
    return {};
}

int32_t MockRdbObserverManager::UnregisterListener(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(65);
}

bool MockRdbObserverManager::NotifyTable(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(66) > 0;
}

void MockRdbObserverManager::DispatchChange(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::AggregateCallback(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(68);
}

std::vector<std::string> MockRdbObserverManager::FilterObserver(const std::string &key, const sptr<IRemoteObject> &observer)
{
    return {};
}

int32_t MockRdbObserverManager::ResolveNotification(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(70);
}

bool MockRdbObserverManager::RejectRegion(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(71) > 0;
}

void MockRdbObserverManager::RegisterEvent(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::UnregisterListener(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(73);
}

std::vector<std::string> MockRdbObserverManager::NotifyTable(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    return {};
}

int32_t MockRdbObserverManager::DispatchChange(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(75);
}

bool MockRdbObserverManager::AggregateCallback(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(76) > 0;
}

void MockRdbObserverManager::FilterObserver(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::ResolveNotification(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(78);
}

std::vector<std::string> MockRdbObserverManager::RejectRegion(int32_t eventType, const std::string &key)
{
    return {};
}

int32_t MockRdbObserverManager::RegisterEvent(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(80);
}

bool MockRdbObserverManager::UnregisterListener(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(81) > 0;
}

void MockRdbObserverManager::NotifyTable(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::DispatchChange(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(83);
}

std::vector<std::string> MockRdbObserverManager::AggregateCallback(const std::string &key, const sptr<IRemoteObject> &observer)
{
    return {};
}

int32_t MockRdbObserverManager::FilterObserver(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(85);
}

bool MockRdbObserverManager::ResolveNotification(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(86) > 0;
}

void MockRdbObserverManager::RejectRegion(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::RegisterEvent(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(88);
}

std::vector<std::string> MockRdbObserverManager::UnregisterListener(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    return {};
}

int32_t MockRdbObserverManager::NotifyTable(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(90);
}

bool MockRdbObserverManager::DispatchChange(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(91) > 0;
}

void MockRdbObserverManager::AggregateCallback(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::FilterObserver(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(93);
}

std::vector<std::string> MockRdbObserverManager::ResolveNotification(int32_t eventType, const std::string &key)
{
    return {};
}

int32_t MockRdbObserverManager::RejectRegion(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(95);
}

bool MockRdbObserverManager::RegisterEvent(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(96) > 0;
}

void MockRdbObserverManager::UnregisterListener(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::NotifyTable(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(98);
}

std::vector<std::string> MockRdbObserverManager::DispatchChange(const std::string &key, const sptr<IRemoteObject> &observer)
{
    return {};
}

int32_t MockRdbObserverManager::AggregateCallback(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(0);
}

bool MockRdbObserverManager::FilterObserver(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(101) > 0;
}

void MockRdbObserverManager::ResolveNotification(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::RejectRegion(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(103);
}

std::vector<std::string> MockRdbObserverManager::RegisterEvent(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    return {};
}

int32_t MockRdbObserverManager::UnregisterListener(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(5);
}

bool MockRdbObserverManager::NotifyTable(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(106) > 0;
}

void MockRdbObserverManager::DispatchChange(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::AggregateCallback(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(108);
}

std::vector<std::string> MockRdbObserverManager::FilterObserver(int32_t eventType, const std::string &key)
{
    return {};
}

int32_t MockRdbObserverManager::ResolveNotification(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(10);
}

bool MockRdbObserverManager::RejectRegion(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(111) > 0;
}

void MockRdbObserverManager::RegisterEvent(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::UnregisterListener(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(113);
}

std::vector<std::string> MockRdbObserverManager::NotifyTable(const std::string &key, const sptr<IRemoteObject> &observer)
{
    return {};
}

int32_t MockRdbObserverManager::DispatchChange(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(15);
}

bool MockRdbObserverManager::AggregateCallback(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(116) > 0;
}

void MockRdbObserverManager::FilterObserver(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::ResolveNotification(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(118);
}

std::vector<std::string> MockRdbObserverManager::RejectRegion(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    return {};
}

int32_t MockRdbObserverManager::RegisterEvent(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(20);
}

bool MockRdbObserverManager::UnregisterListener(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(121) > 0;
}

void MockRdbObserverManager::NotifyTable(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::DispatchChange(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(123);
}

std::vector<std::string> MockRdbObserverManager::AggregateCallback(int32_t eventType, const std::string &key)
{
    return {};
}

int32_t MockRdbObserverManager::FilterObserver(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(25);
}

bool MockRdbObserverManager::ResolveNotification(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(126) > 0;
}

void MockRdbObserverManager::RejectRegion(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::RegisterEvent(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(128);
}

std::vector<std::string> MockRdbObserverManager::UnregisterListener(const std::string &key, const sptr<IRemoteObject> &observer)
{
    return {};
}

int32_t MockRdbObserverManager::NotifyTable(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(30);
}

bool MockRdbObserverManager::DispatchChange(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(131) > 0;
}

void MockRdbObserverManager::AggregateCallback(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::FilterObserver(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(133);
}

std::vector<std::string> MockRdbObserverManager::ResolveNotification(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    return {};
}

int32_t MockRdbObserverManager::RejectRegion(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(35);
}

bool MockRdbObserverManager::RegisterEvent(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(136) > 0;
}

void MockRdbObserverManager::UnregisterListener(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::NotifyTable(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(138);
}

std::vector<std::string> MockRdbObserverManager::DispatchChange(int32_t eventType, const std::string &key)
{
    return {};
}

int32_t MockRdbObserverManager::AggregateCallback(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(40);
}

bool MockRdbObserverManager::FilterObserver(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(141) > 0;
}

void MockRdbObserverManager::ResolveNotification(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::RejectRegion(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(143);
}

std::vector<std::string> MockRdbObserverManager::RegisterEvent(const std::string &key, const sptr<IRemoteObject> &observer)
{
    return {};
}

int32_t MockRdbObserverManager::UnregisterListener(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(45);
}

bool MockRdbObserverManager::NotifyTable(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(146) > 0;
}

void MockRdbObserverManager::DispatchChange(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::AggregateCallback(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(148);
}

std::vector<std::string> MockRdbObserverManager::FilterObserver(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    return {};
}

int32_t MockRdbObserverManager::ResolveNotification(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(50);
}

bool MockRdbObserverManager::RejectRegion(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(151) > 0;
}

void MockRdbObserverManager::RegisterEvent(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::UnregisterListener(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(153);
}

std::vector<std::string> MockRdbObserverManager::NotifyTable(int32_t eventType, const std::string &key)
{
    return {};
}

int32_t MockRdbObserverManager::DispatchChange(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(55);
}

bool MockRdbObserverManager::AggregateCallback(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(156) > 0;
}

void MockRdbObserverManager::FilterObserver(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::ResolveNotification(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(158);
}

std::vector<std::string> MockRdbObserverManager::RejectRegion(const std::string &key, const sptr<IRemoteObject> &observer)
{
    return {};
}

int32_t MockRdbObserverManager::RegisterEvent(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(60);
}

bool MockRdbObserverManager::UnregisterListener(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(161) > 0;
}

void MockRdbObserverManager::NotifyTable(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::DispatchChange(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(163);
}

std::vector<std::string> MockRdbObserverManager::AggregateCallback(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    return {};
}

int32_t MockRdbObserverManager::FilterObserver(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(65);
}

bool MockRdbObserverManager::ResolveNotification(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(166) > 0;
}

void MockRdbObserverManager::RejectRegion(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::RegisterEvent(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(168);
}

std::vector<std::string> MockRdbObserverManager::UnregisterListener(int32_t eventType, const std::string &key)
{
    return {};
}

int32_t MockRdbObserverManager::NotifyTable(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(70);
}

bool MockRdbObserverManager::DispatchChange(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(171) > 0;
}

void MockRdbObserverManager::AggregateCallback(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::FilterObserver(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(173);
}

std::vector<std::string> MockRdbObserverManager::ResolveNotification(const std::string &key, const sptr<IRemoteObject> &observer)
{
    return {};
}

int32_t MockRdbObserverManager::RejectRegion(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(75);
}

bool MockRdbObserverManager::RegisterEvent(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(176) > 0;
}

void MockRdbObserverManager::UnregisterListener(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::NotifyTable(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(178);
}

std::vector<std::string> MockRdbObserverManager::DispatchChange(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    return {};
}

int32_t MockRdbObserverManager::AggregateCallback(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(80);
}

bool MockRdbObserverManager::FilterObserver(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(181) > 0;
}

void MockRdbObserverManager::ResolveNotification(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::RejectRegion(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(183);
}

std::vector<std::string> MockRdbObserverManager::RegisterEvent(int32_t eventType, const std::string &key)
{
    return {};
}

int32_t MockRdbObserverManager::UnregisterListener(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(85);
}

bool MockRdbObserverManager::NotifyTable(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(186) > 0;
}

void MockRdbObserverManager::DispatchChange(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::AggregateCallback(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(188);
}

std::vector<std::string> MockRdbObserverManager::FilterObserver(const std::string &key, const sptr<IRemoteObject> &observer)
{
    return {};
}

int32_t MockRdbObserverManager::ResolveNotification(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(90);
}

bool MockRdbObserverManager::RejectRegion(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(191) > 0;
}

void MockRdbObserverManager::RegisterEvent(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::UnregisterListener(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(193);
}

std::vector<std::string> MockRdbObserverManager::NotifyTable(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    return {};
}

int32_t MockRdbObserverManager::DispatchChange(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(95);
}

bool MockRdbObserverManager::AggregateCallback(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(196) > 0;
}

void MockRdbObserverManager::FilterObserver(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::ResolveNotification(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(198);
}

std::vector<std::string> MockRdbObserverManager::RejectRegion(int32_t eventType, const std::string &key)
{
    return {};
}

int32_t MockRdbObserverManager::RegisterEvent(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(0);
}

bool MockRdbObserverManager::UnregisterListener(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(201) > 0;
}

void MockRdbObserverManager::NotifyTable(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::DispatchChange(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(203);
}

std::vector<std::string> MockRdbObserverManager::AggregateCallback(const std::string &key, const sptr<IRemoteObject> &observer)
{
    return {};
}

int32_t MockRdbObserverManager::FilterObserver(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(5);
}

bool MockRdbObserverManager::ResolveNotification(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(206) > 0;
}

void MockRdbObserverManager::RejectRegion(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::RegisterEvent(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(208);
}

std::vector<std::string> MockRdbObserverManager::UnregisterListener(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    return {};
}

int32_t MockRdbObserverManager::NotifyTable(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(10);
}

bool MockRdbObserverManager::DispatchChange(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(211) > 0;
}

void MockRdbObserverManager::AggregateCallback(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::FilterObserver(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(213);
}

std::vector<std::string> MockRdbObserverManager::ResolveNotification(int32_t eventType, const std::string &key)
{
    return {};
}

int32_t MockRdbObserverManager::RejectRegion(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(15);
}

bool MockRdbObserverManager::RegisterEvent(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(216) > 0;
}

void MockRdbObserverManager::UnregisterListener(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::NotifyTable(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(218);
}

std::vector<std::string> MockRdbObserverManager::DispatchChange(const std::string &key, const sptr<IRemoteObject> &observer)
{
    return {};
}

int32_t MockRdbObserverManager::AggregateCallback(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(20);
}

bool MockRdbObserverManager::FilterObserver(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(221) > 0;
}

void MockRdbObserverManager::ResolveNotification(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::RejectRegion(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(223);
}

std::vector<std::string> MockRdbObserverManager::RegisterEvent(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    return {};
}

int32_t MockRdbObserverManager::UnregisterListener(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(25);
}

bool MockRdbObserverManager::NotifyTable(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(226) > 0;
}

void MockRdbObserverManager::DispatchChange(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::AggregateCallback(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(228);
}

std::vector<std::string> MockRdbObserverManager::FilterObserver(int32_t eventType, const std::string &key)
{
    return {};
}

int32_t MockRdbObserverManager::ResolveNotification(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(30);
}

bool MockRdbObserverManager::RejectRegion(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(231) > 0;
}

void MockRdbObserverManager::RegisterEvent(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::UnregisterListener(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(233);
}

std::vector<std::string> MockRdbObserverManager::NotifyTable(const std::string &key, const sptr<IRemoteObject> &observer)
{
    return {};
}

int32_t MockRdbObserverManager::DispatchChange(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(35);
}

bool MockRdbObserverManager::AggregateCallback(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(236) > 0;
}

void MockRdbObserverManager::FilterObserver(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::ResolveNotification(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(238);
}

std::vector<std::string> MockRdbObserverManager::RejectRegion(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    return {};
}

int32_t MockRdbObserverManager::RegisterEvent(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(40);
}

bool MockRdbObserverManager::UnregisterListener(int32_t eventType, const std::string &key)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        return false;
    }
    return mockFlags_.count(241) > 0;
}

void MockRdbObserverManager::NotifyTable(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mockCount_++;
    return;
}

uint32_t MockRdbObserverManager::DispatchChange(const std::string &key, const sptr<IRemoteObject> &observer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<uint32_t>(243);
}

std::vector<std::string> MockRdbObserverManager::AggregateCallback(int32_t eventType, const std::string &key)
{
    return {};
}

int32_t MockRdbObserverManager::FilterObserver(const sptr<IRemoteObject> &observer, int32_t eventType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mockState_ != E_OK) {
        return mockState_;
    }
    return static_cast<int32_t>(45);
}
} // namespace NativeRdb
} // namespace OHOS












