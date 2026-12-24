int32_t CloudServiceProxy::DisableCloud(const std::string &id)
{
    MessageParcel reply;
    int32_t status = IPC_SEND(TRANS_DISABLE_CLOUD, reply, id);
    if (status != SUCCESS) {
        LOG_ERROR("Status:0x%{public}x id:%{public}.6s", status, id.c_str());
    }
    return static_cast<Status>(status);
}

int32_t CloudServiceProxy::ChangeAppSwitch(
    const std::string &id, const std::string &bundleName, int32_t appSwitch, const SwitchConfig &config)
{
    MessageParcel reply;
    int32_t status = IPC_SEND(TRANS_CHANGE_APP_SWITCH, reply, id, bundleName, appSwitch, config);
    if (status != SUCCESS) {
        LOG_ERROR("Status:0x%{public}x id:%{public}.6s bundleName:%{public}s switch:%{public}d", status, id.c_str(),
            bundleName.c_str(), appSwitch);
    }
    return static_cast<Status>(status);
}

int32_t CloudServiceProxy::Clean(
    const std::string &id, const std::map<std::string, int32_t> &actions, std::map<std::string, ClearConfig> &configs)
{
    MessageParcel reply;
    int32_t status = IPC_SEND(TRANS_CLEAN, reply, id, actions, configs);
    if (status != SUCCESS) {
        LOG_ERROR("Status:0x%{public}x id:%{public}.6s size:%{public}zu", status, id.c_str(), actions.size());
    }
    return static_cast<Status>(status);
}

int32_t CloudServiceProxy::NotifyDataChange(const std::string &id, const std::string &bundleName)
{
    MessageParcel reply;
    int32_t status = IPC_SEND(TRANS_NOTIFY_DATA_CHANGE, reply, id, bundleName);
    if (status != SUCCESS) {
        LOG_ERROR("Status:0x%{public}x id:%{public}.6s bundleName:%{public}s", status, id.c_str(), bundleName.c_str());
    }
    return static_cast<Status>(status);
}

int32_t CloudServiceProxy::SetGlobalCloudStrategy(Strategy strategy, const std::vector<CommonType::Value> &values)
{
    MessageParcel reply;
    int32_t status = IPC_SEND(TRANS_SET_GLOBAL_CLOUD_STRATEGY, reply, strategy, values);
    if (status != SUCCESS) {
        LOG_ERROR("Status:0x%{public}x strategy:%{public}d values size:%{public}zu", status,
            static_cast<uint32_t>(strategy), values.size());
    }
    return static_cast<Status>(status);
}

std::pair<int32_t, std::vector<NativeRdb::ValuesBucket>> CloudServiceProxy::AllocResourceAndShare(
    const std::string &storeId, const DistributedRdb::PredicatesMemo &predicates,
    const std::vector<std::string> &columns, const std::vector<Participant> &participants)
{
    MessageParcel reply;
    int32_t status = IPC_SEND(TRANS_ALLOC_RESOURCE_AND_SHARE, reply, storeId, predicates, columns, participants);
    if (status != SUCCESS) {
        LOG_ERROR("Status:0x%{public}x storeName:%{public}.6s", status, storeId.c_str());
    }
    std::vector<NativeRdb::ValuesBucket> valueBuckets;
    ITypesUtil::Unmarshal(reply, valueBuckets);
    return { static_cast<Status>(status), valueBuckets };
}

int32_t CloudServiceProxy::NotifyDataChange(const std::string &eventId, const std::string &extraData, int32_t userId)
{
    MessageParcel reply;
    int32_t status = IPC_SEND(TRANS_NOTIFY_DATA_CHANGE_EXT, reply, eventId, extraData, userId);
    if (status != SUCCESS) {
        LOG_ERROR("Status:0x%{public}x eventId:%{public}.6s extraData:%{public}.6s", status, eventId.c_str(),
            extraData.c_str());
    }
    return static_cast<Status>(status);
}

std::pair<int32_t, std::map<std::string, StatisticInfos>> CloudServiceProxy::QueryStatistics(
    const std::string &id, const std::string &bundleName, const std::string &storeId)
{
    MessageParcel reply;
    int32_t status = IPC_SEND(TRANS_QUERY_STATISTICS, reply, id, bundleName, storeId);
    if (status != SUCCESS) {
        LOG_ERROR(
            "Status:0x%{public}x bundleName:%{public}.6s storeId:%{public}.6s", status, id.c_str(), storeId.c_str());
    }
    std::map<std::string, StatisticInfos> infos;
    ITypesUtil::Unmarshal(reply, infos);
    return { status, infos };
}

int32_t CloudServiceProxy::Share(const std::string &sharingRes, const Participants &participants, Results &results)
{
    MessageParcel reply;
    int32_t status = IPC_SEND(TRANS_SHARE, reply, sharingRes, participants);
    if (status != SUCCESS) {
        LOG_ERROR("Status:0x%{public}x sharingRes:%{public}.6s participants:%{public}zu", status, sharingRes.c_str(),
            participants.size());
    }
    ITypesUtil::Unmarshal(reply, results);
    return static_cast<Status>(status);
}

int32_t CloudServiceProxy::Unshare(const std::string &sharingRes, const Participants &participants, Results &results)
{
    MessageParcel reply;
    int32_t status = IPC_SEND(TRANS_UNSHARE, reply, sharingRes, participants);
    if (status != SUCCESS) {
        LOG_ERROR("Status:0x%{public}x sharingRes:%{public}.6s participants:%{public}zu", status, sharingRes.c_str(),
            participants.size());
    }
    ITypesUtil::Unmarshal(reply, results);
    return static_cast<Status>(status);
}

int32_t CloudServiceProxy::Exit(const std::string &sharingRes, std::pair<int32_t, std::string> &result)
{
    MessageParcel reply;
    int32_t status = IPC_SEND(TRANS_EXIT, reply, sharingRes);
    if (status != SUCCESS) {
        LOG_ERROR("Status:0x%{public}x sharingRes:%{public}.6s", status, sharingRes.c_str());
    }
    ITypesUtil::Unmarshal(reply, result);
    return static_cast<Status>(status);
}

int32_t CloudServiceProxy::ChangePrivilege(
    const std::string &sharingRes, const Participants &participants, Results &results)
{
    MessageParcel reply;
    int32_t status = IPC_SEND(TRANS_CHANGE_PRIVILEGE, reply, sharingRes, participants);
    if (status != SUCCESS) {
        LOG_ERROR("Status:0x%{public}x sharingRes:%{public}.6s participants:%{public}zu", status, sharingRes.c_str(),
            participants.size());
    }
    ITypesUtil::Unmarshal(reply, results);
    return static_cast<Status>(status);
}

int32_t CloudServiceProxy::Query(const std::string &sharingRes, QueryResults &results)
{
    MessageParcel reply;
    int32_t status = IPC_SEND(TRANS_QUERY, reply, sharingRes);
    if (status != SUCCESS) {
        LOG_ERROR("Status:0x%{public}x sharingRes:%{public}.6s", status, sharingRes.c_str());
    }
    ITypesUtil::Unmarshal(reply, results);
    return static_cast<Status>(status);
}

int32_t CloudServiceProxy::QueryByInvitation(const std::string &invitation, QueryResults &results)
{
    MessageParcel reply;
    int32_t status = IPC_SEND(TRANS_QUERY_BY_INVITATION, reply, invitation);
    if (status != SUCCESS) {
        LOG_ERROR("Status:0x%{public}x invitation:%{public}.6s", status, invitation.c_str());
    }
    ITypesUtil::Unmarshal(reply, results);
    return static_cast<Status>(status);
}

int32_t CloudServiceProxy::ConfirmInvitation(
    const std::string &invitation, int32_t confirmation, std::tuple<int32_t, std::string, std::string> &result)
{
    MessageParcel reply;
    int32_t status = IPC_SEND(TRANS_CONFIRM_INVITATION, reply, invitation, confirmation);
    if (status != SUCCESS) {
        LOG_ERROR("Status:0x%{public}x invitation:%{public}.6s", status, invitation.c_str());
    }
    ITypesUtil::Unmarshal(reply, result);
    return static_cast<Status>(status);
}

int32_t CloudServiceProxy::ChangeConfirmation(
    const std::string &sharingRes, int32_t confirmation, std::pair<int32_t, std::string> &result)
{
    MessageParcel reply;
    int32_t status = IPC_SEND(TRANS_CHANGE_CONFIRMATION, reply, sharingRes, confirmation);
    if (status != SUCCESS) {
        LOG_ERROR("Status:0x%{public}x sharingRes:%{public}.6s", status, sharingRes.c_str());
    }
    ITypesUtil::Unmarshal(reply, result);
    return static_cast<Status>(status);
}

int32_t CloudServiceProxy::SetCloudStrategy(Strategy strategy, const std::vector<CommonType::Value> &values)
{
    MessageParcel reply;
    int32_t status = IPC_SEND(TRANS_SET_CLOUD_STRATEGY, reply, strategy, values);
    if (status != SUCCESS) {
        LOG_ERROR("Status:0x%{public}x strategy:%{public}d values size:%{public}zu", status,
            static_cast<uint32_t>(strategy), values.size());
    }
    return static_cast<Status>(status);
}

std::pair<int32_t, QueryLastResults> CloudServiceProxy::QueryLastSyncInfo(
    const std::string &id, const std::string &bundleName, const std::string &storeId)
{
    MessageParcel reply;
    int32_t status = IPC_SEND(TRANS_QUERY_LAST_SYNC_INFO, reply, id, bundleName, storeId);
    if (status != SUCCESS) {
        LOG_ERROR("Status:0x%{public}x id:%{public}.6s bundleName:%{public}s storeId:%{public}.3s", status, id.c_str(),
            bundleName.c_str(), storeId.c_str());
    }
    QueryLastResults results;
    ITypesUtil::Unmarshal(reply, results);
    return { status, results };
}

std::pair<int32_t, BatchQueryLastResults> CloudServiceProxy::QueryLastSyncInfoBatch(
    const std::string &id, const std::vector<BundleInfo> &bundleInfos)
{
    MessageParcel reply;
    int32_t status = IPC_SEND(TRANS_QUERY_LAST_SYNC_INFO_BATCH, reply, id, bundleInfos);
    if (status != SUCCESS) {
        LOG_ERROR("Status:0x%{public}x id:%{public}.6s size:%{public}zu", status, id.c_str(), bundleInfos.size());
    }
    BatchQueryLastResults results;
    ITypesUtil::Unmarshal(reply, results);
    return { status, results };
}

int32_t CloudServiceProxy::DoAsync(const std::string &bundleName, const std::string &storeId, Option option)
{
    MessageParcel reply;
    int32_t status = IPC_SEND(TRANS_CLOUD_SYNC, reply, bundleName, storeId, option);
    if (status != SUCCESS) {
        LOG_ERROR(
            "Status:0x%{public}x bundleName:%{public}s storeId:%{public}.3s syncMode:%{public}d seqNum:%{public}u",
            status, bundleName.c_str(), storeId.c_str(), option.syncMode, option.seqNum);
    }
    return status;
}

int32_t CloudServiceProxy::InitNotifier(sptr<IRemoteObject> notifier)
{
    MessageParcel reply;
    int32_t status = IPC_SEND(TRANS_INIT_NOTIFIER, reply, notifier);
    if (status != SUCCESS) {
        LOG_ERROR("Status:0x%{public}x", status);
    }
    return status;
}

int32_t CloudServiceProxy::InitNotifier()
{
    notifier_ = new (std::nothrow) CloudNotifierStub([this](uint32_t seqNum, Details &&result) {
        OnSyncComplete(seqNum, std::move(result));
    },
    [this](const BatchQueryLastResults &data) {
        OnSyncInfoNotify(data);
    },
    [this](int32_t triggerMode) {
            OnCloudSyncTrigger(triggerMode);
        });
    if (notifier_ == nullptr) {
        LOG_ERROR("create notifier failed");
        return ERROR;
    }
    auto status = InitNotifier(notifier_->AsObject());
    if (status != SUCCESS) {
        notifier_ = nullptr;
        LOG_ERROR("init notifier failed.");
        return status;
    }
    return SUCCESS;
}

void CloudServiceProxy::OnSyncComplete(uint32_t seqNum, Details &&result)
{
    syncCallbacks_.ComputeIfPresent(seqNum, [&result](const auto &key, const AsyncDetail &callback) {
        auto finished = result.empty() || (result.begin()->second.progress == SYNC_FINISH);
        if (callback != nullptr) {
            callback(std::move(result));
        }
        return !finished;
    });
}

void CloudServiceProxy::OnCloudSyncTrigger(int32_t triggerMode)
{
    if (triggerMode > TriggerScene::TRIGGER_USER_CHANGE) {
        LOG_ERROR("No need to notify, triggerMode:%{public}d", triggerMode);
    }
    CloudSyncScene scene = static_cast<CloudSyncScene>(triggerMode);
    
    std::vector<std::shared_ptr<ISyncInfoObserver>> notifyObservers;
    {
        std::lock_guard<std::mutex> lock(cloudSyncTriggerObserversMutex_);
        for (const auto &obs : cloudSyncTriggerObservers_) {
            if (obs != nullptr) {
                notifyObservers.push_back(obs);
            }
        }
    }
    for (const auto &obs : notifyObservers) {
        obs->OnSyncInfoChanged(scene);
    }
}

int32_t CloudServiceProxy::DoSubscribeCloudSyncTrigger()
{
    MessageParcel reply;
    int32_t status = IPC_SEND(TRANS_SUBSCRIBE_CLOUD_SYNC_TRIGGER, reply);
    if (status != SUCCESS) {
        LOG_ERROR("SubscribeCloudSyncTrigger failed, status:0x%{public}x", status);
    }
    return status;
}

int32_t CloudServiceProxy::DoUnSubscribeCloudSyncTrigger()
{
    MessageParcel reply;
    int32_t status = IPC_SEND(TRANS_UNSUBSCRIBE_CLOUD_SYNC_TRIGGER, reply);
    if (status != SUCCESS) {
        LOG_ERROR("UnSubscribeCloudSyncTrigger failed, status:0x%{public}x", status);
    }
    return status;
}

int32_t CloudServiceProxy::SubscribeCloudSyncTrigger(std::shared_ptr<ISyncInfoObserver> observer)
{
    if (observer == nullptr) {
        LOG_ERROR("invalid args, observer is null");
        return ERROR;
    }

    if (DoSubscribeCloudSyncTrigger() != SUCCESS) {
        return ERROR;
    }
    {
        std::lock_guard<std::mutex> lock(cloudSyncTriggerObserversMutex_);
        cloudSyncTriggerObservers_.push_back(observer);
    }
    return SUCCESS;
}

int32_t CloudServiceProxy::UnSubscribeCloudSyncTrigger(std::shared_ptr<ISyncInfoObserver> observer)
{
    if (observer == nullptr) {
        LOG_ERROR("invalid args, observer is null");
        return ERROR;
    }
    if (DoUnSubscribeCloudSyncTrigger() != SUCCESS) {
        return ERROR;
    }

    {
        std::lock_guard<std::mutex> lock(cloudSyncTriggerObserversMutex_);
        for (auto obs = cloudSyncTriggerObservers_.begin(); obs != cloudSyncTriggerObservers_.end();) {
            if (obs->get() == observer.get()) {
                obs = cloudSyncTriggerObservers_.erase(obs);
            } else {
                ++obs;
            }
        }
    }
    return SUCCESS;
}

void CloudServiceProxy::OnSyncInfoNotify(const BatchQueryLastResults &data)
{
    LOG_INFO("OnSyncInfoNotify start size:%{public}zu", data.size());
    std::map<std::shared_ptr<ISyncInfoObserver>, BatchQueryLastResults> observerData;
    for (const auto &bundleItem : data) {
        subObservers_.ComputeIfPresent(
            bundleItem.first, [&observerData, &bundleItem, this](const auto &, auto &storeMap) {
                CollectObserverData(bundleItem.first, bundleItem.second, storeMap, observerData);
                return true;
            });
    }
    for (auto &obsItem : observerData) {
        if (obsItem.first != nullptr && !obsItem.second.empty()) {
            obsItem.first->OnSyncInfoChanged(obsItem.second);
        }
    }
}

void CloudServiceProxy::CollectObserverData(const std::string &bundleName,
    const std::map<std::string, CloudSyncInfo> &storeResults,
    const std::map<std::string, std::list<SubObserverParam>> &storeMap,
    std::map<std::shared_ptr<ISyncInfoObserver>, BatchQueryLastResults> &observerData)
{
    LOG_INFO("CollectObserverData: bundleName:%{public}s", bundleName.c_str());
    for (const auto &storeItem : storeResults) {
        auto subStoreInfo = storeMap.find(storeItem.first);
        if (subStoreInfo == storeMap.end()) {
            continue;
        }
        for (const auto &param : subStoreInfo->second) {
            if (param.observer != nullptr) {
                observerData[param.observer][bundleName][storeItem.first] = storeItem.second;
                LOG_INFO("CollectObserverData: bundleName:%{public}s storeId:%{public}.3s", bundleName.c_str(),
                    storeItem.first.c_str());
            }
        }
    }
    auto subStoreInfo = storeMap.find("");
    if (subStoreInfo == storeMap.end()) {
        return;
    }
    for (const auto &param : subStoreInfo->second) {
        if (param.observer != nullptr) {
            observerData[param.observer][bundleName] = storeResults;
            LOG_INFO("CollectObserverData: bundleName:%{public}s", bundleName.c_str());
        }
    }
}

int32_t CloudServiceProxy::CloudSync(const std::string &bundleName, const std::string &storeId,
    const Option &option, const AsyncDetail &async)
{
    LOG_INFO("cloud sync start, bundleName = %{public}s, seqNum = %{public}u", bundleName.c_str(), option.seqNum);
    if (bundleName.empty() || storeId.empty() || option.syncMode  < DistributedRdb::TIME_FIRST ||
        option.syncMode  > DistributedRdb::CLOUD_FIRST || async == nullptr) {
        LOG_ERROR("invalid args, bundleName = %{public}s", bundleName.c_str());
        return INVALID_ARGUMENT;
    }
    if (!syncCallbacks_.Insert(option.seqNum, async)) {
        LOG_ERROR("register progress failed, bundleName = %{public}s", bundleName.c_str());
        return ERROR;
    }
    auto status = DoAsync(bundleName, storeId, option);
    if (status != SUCCESS) {
        syncCallbacks_.Erase(option.seqNum);
    }
    return status;
}

int32_t CloudServiceProxy::CloudSync(const BundleInfo &bundleInfo, const Option &option, const AsyncDetail &async)
{
    LOG_INFO("cloud sync start, bundleName = %{public}s, seqNum = %{public}u",
        bundleInfo.bundleName.c_str(), option.seqNum);
    if (bundleInfo.bundleName.empty() || option.syncMode < DistributedRdb::TIME_FIRST ||
        option.syncMode > DistributedRdb::CLOUD_FIRST || async == nullptr) {
        LOG_ERROR("invalid args, bundleName = %{public}s", bundleInfo.bundleName.c_str());
        return INVALID_ARGUMENT_V20;
    }
    if (!syncCallbacks_.Insert(option.seqNum, async)) {
        LOG_ERROR("register progress failed, bundleName = %{public}s", bundleInfo.bundleName.c_str());
        return ERROR;
    }
    auto status = DoAsync(bundleInfo.bundleName, bundleInfo.storeId, option);
    if (status != SUCCESS) {
        syncCallbacks_.Erase(option.seqNum);
    }
    return status;
}

int32_t CloudServiceProxy::StopCloudSyncTask(const std::vector<BundleInfo> &bundleInfos)
{
    MessageParcel reply;
    int32_t status = IPC_SEND(TRANS_STOP_CLOUD_SYNC, reply, bundleInfos);
    if (status != SUCCESS) {
        LOG_ERROR("Status:0x%{public}x size:%{public}zu", status, bundleInfos.size());
    }
    return status;
}

int32_t CloudServiceProxy::Subscribe(CloudSubscribeType type, const std::vector<BundleInfo> &bundleInfos,
    std::shared_ptr<ISyncInfoObserver> observer)
{
    if (bundleInfos.empty() || observer == nullptr || type >= CloudSubscribeType::SUBSCRIBE_TYPE_MAX) {
        return INVALID_ARGUMENT_V20;
    }

    int32_t status = DoSubscribe(type, bundleInfos);
    if (status != SUCCESS) {
        return status;
    }

    for (const auto &info : bundleInfos) {
        subObservers_.Compute(info.bundleName,
            [&info, observer](const auto &key, auto &storeMap) {
                storeMap[info.storeId].push_back({ observer });
                return true;
            });
    }
    return SUCCESS;
}

int32_t CloudServiceProxy::Unsubscribe(CloudSubscribeType type, const std::vector<BundleInfo> &bundleInfos,
    std::shared_ptr<ISyncInfoObserver> observer)
{
    if (type >= CloudSubscribeType::SUBSCRIBE_TYPE_MAX) {
        return INVALID_ARGUMENT_V20;
    }
    std::vector<BundleInfo> unsubInfos;
    if (observer != nullptr) {
        auto processStore = [&observer, &unsubInfos](auto &storeMap, const auto &info) {
            auto listIter = storeMap.find(info.storeId);
            if (listIter == storeMap.end()) {
                return;
            }
            auto &observerList = listIter->second;
            observerList.remove_if([&observer](const auto &param) {
                return param.observer.get() == observer.get();
            });
            if (observerList.empty()) {
                storeMap.erase(listIter);
            }
            if (storeMap.empty()) {
                unsubInfos.push_back(info);
            }
        };
        for (const auto &info : bundleInfos) {
            subObservers_.ComputeIfPresent(info.bundleName,
                [&info, &processStore](const auto &key, auto &storeMap) {
                    processStore(storeMap, info);
                    return !storeMap.empty();
                });
        }
    }
    if (unsubInfos.empty()) {
        return SUCCESS;
    }
    MessageParcel reply;
    int32_t status = IPC_SEND(TRANS_UNSUBSCRIBE, reply, type, unsubInfos);
    if (status != SUCCESS) {
        LOG_ERROR("Unsubscribe failed: status=0x%{public}x", status);
    }
    return status;
}

int32_t CloudServiceProxy::DoSubscribe(CloudSubscribeType type, const std::vector<BundleInfo> &bundleInfos)
{
    MessageParcel reply;
    int32_t status = IPC_SEND(TRANS_SUBSCRIBE, reply, type, bundleInfos);
    if (status != SUCCESS) {
        LOG_ERROR("Subscribe failed: status=0x%{public}x", status);
    }
    return status;
}

CloudServiceProxy::SubObservers CloudServiceProxy::ExportSubObservers()
{
    return subObservers_;
}

void CloudServiceProxy::ImportSubObservers(SubObservers &observers)
{
    observers.ForEach([this](const std::string &bundleName,
                             const std::map<std::string, std::list<SubObserverParam>> &storeMap) {
        for (const auto &[storeId, observerList] : storeMap) {
            std::vector<BundleInfo> bundleInfos = { BundleInfo{bundleName, storeId} };
            DoSubscribe(CloudSubscribeType::SYNC_INFO_CHANGED, bundleInfos);
        }
        return false;
    });
    subObservers_ = observers;
}
} // namespace OHOS::CloudData

/*
 * Copyright (c) 2024 Huawei Device Co., Ltd.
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
#define LOG_TAG "RdbFaultHiViewReporter"

#include "rdb_fault_hiview_reporter.h"

#include <fcntl.h>
#include <unistd.h>

#include <chrono>
#include <iomanip>
#include <mutex>
#include <sstream>
#include <unordered_map>
#include <limits>

#include "connection.h"
#include "hisysevent_c.h"
#include "logger.h"
#include "rdb_errno.h"
#include "rdb_helper.h"
#include "rdb_platform.h"
#include "sqlite_global_config.h"
#include "sqlite_utils.h"
#include "rdb_time_utils.h"

namespace OHOS::NativeRdb {
using namespace OHOS::Rdb;
static constexpr const char *CORRUPTED_EVENT = "DATABASE_CORRUPTED";
static constexpr const char *BINLOG_FAULT_EVENT = "DISTRIBUTED_DATA_BINLOG_FAULT";
static constexpr const char *FAULT_EVENT = "DISTRIBUTED_DATA_RDB_FAULT";
static constexpr const char *DISTRIBUTED_DATAMGR = "DISTDATAMGR";
static constexpr const char *DB_CORRUPTED_POSTFIX = ".corruptedflg";
static constexpr const char *DB_BOTH_CORRUPT_POSTFIX = ".bothcorruptedflg";
static constexpr int MAX_FAULT_TIMES = 1;
static constexpr const char *RAG_FAULT_EVENT_NAME = "ARKDATA_RAG_FRAMEWORK_FAULT";
RdbFaultHiViewReporter::Collector RdbFaultHiViewReporter::collector_ = nullptr;

RdbFaultCode RdbFaultHiViewReporter::faultCounters_[] = {
    { E_DATABASE_BUSY, 0 },
    { E_CREATE_FOLDER_FAIL, 0 },
    { E_DB_NOT_EXIST, 0 },
    { E_WAL_SIZE_OVER_LIMIT, 0 },
    { E_SQLITE_FULL, 0 },
    { E_SQLITE_ERROR, 0 },
    { E_SQLITE_CORRUPT, 0 },
    { E_SQLITE_PERM, 0 },
    { E_SQLITE_BUSY, 0 },
    { E_SQLITE_LOCKED, 0 },
    { E_SQLITE_NOMEM, 0 },
    { E_SQLITE_IOERR, 0 },
    { E_SQLITE_CANTOPEN, 0 },
    { E_SQLITE_CONSTRAINT, 0 },
    { E_SQLITE_NOT_DB, 0 },
    { E_ROOT_KEY_FAULT, 0 },
    { E_ROOT_KEY_NOT_LOAD, 0 },
    { E_WORK_KEY_FAIL, 0 },
    { E_WORK_KEY_ENCRYPT_FAIL, 0 },
    { E_WORK_KEY_DECRYPT_FAIL, 0 },
    { E_SET_ENCRYPT_FAIL, 0 },
    { E_SET_NEW_ENCRYPT_FAIL, 0 },
    { E_SET_SERVICE_ENCRYPT_FAIL, 0 },
    { E_CHECK_POINT_FAIL, 0 },
    { E_SQLITE_META_RECOVERED, 0 },
    { E_DFX_IS_NOT_CREATE, 0 },
    { E_DFX_IS_DELETE, 0 },
    { E_DFX_IS_RENAME, 0 },
    { E_DFX_IS_NOT_EXIST, 0 },
    { E_DFX_SQLITE_LOG, 0 },
    { E_DFX_BATCH_INSERT_ARGS_SIZE, 0 },
    { E_DFX_GET_JOURNAL_FAIL, 0 },
    { E_DFX_SET_JOURNAL_FAIL, 0 },
    { E_DFX_DUMP_INFO, 0 },
    { E_DFX_GROUPID_INFO, 0 },
    { E_DFX_HUKS_GEN_RANDOM_FAIL, 0 },
    { E_DFX_UPGRADE_KEY_FAIL, 0 },
    { E_DFX_HMAC_KEY_FAIL, 0 },
    { E_DFX_REPLAY_TIMEOUT_FAIL, 0},
    { E_DFX_VISITOR_VERIFY_FAULT, 0 },
    { E_DFX_STRING_SIZE_EXCEED_LIMIT, 0 },
    { E_DFX_VALUELESS_BY_EXCEPTION, 0 },
    { E_DFX_TYPE_INDEX_OUT_OF_RANGE, 0 },
    { E_DFX_SILENT_PROXY_QUERY, 0 },
    { E_DFX_INTERFACE_USED, 0 },
    { E_DFX_WAIT_AFTER_OPEN_TIMEOUT, 0 }
};

RdbFaultEvent::~RdbFaultEvent() = default;

std::atomic<bool> RdbFaultHiViewReporter::memCorruptReportedFlg_ = false;

void RdbFaultHiViewReporter::ReportCorruptedOnce(const RdbCorruptedEvent &eventInfo)
{
    if (IsReportCorruptedFault(eventInfo.path)) {
        RdbCorruptedEvent eventInfoAppend = eventInfo;
        eventInfoAppend.appendix += SqliteUtils::FormatDebugInfo(eventInfoAppend.debugInfos, "");
        eventInfoAppend.appendix += SqliteUtils::FormatDfxInfo(eventInfo.dfxInfo);
        LOG_WARN("Corrupted %{public}s errCode:0x%{public}x subCase:%{public}s [%{public}s]",
            SqliteUtils::Anonymous(eventInfoAppend.storeName).c_str(), eventInfoAppend.errorCode,
            eventInfoAppend.subCaseDesc.c_str(), eventInfoAppend.appendix.c_str());
        ReportCorrupted(eventInfoAppend);
        CreateCorruptedFlag(eventInfo.path);
    }
}

void RdbFaultHiViewReporter::ReportSlaveCorruptWithMasterCheck(const RdbCorruptedEvent &slaveEvent,
    const RdbStoreConfig &masterConfig, const std::string &bothAppendix)
{
    bool masterCorrupt = IsCorruptedFlagExist(masterConfig.GetPath());
    ReportCorruptedOnce(slaveEvent);
    if (masterCorrupt && !IsBothCorruptFlagExist(masterConfig.GetPath())) {
        auto bothEvent = Create(masterConfig, E_DFX_MASTER_SLAVE_BOTH_CORRUPT, bothAppendix, false);
        bothEvent.subCaseDesc = RdbSubCase::BOTH_FAIL;
        bothEvent.appendix += SqliteUtils::FormatDebugInfo(bothEvent.debugInfos, "");
        bothEvent.appendix += SqliteUtils::FormatDfxInfo(bothEvent.dfxInfo);
        ReportCorrupted(bothEvent);
        CreateBothCorruptFlag(masterConfig.GetPath());
    }
}

void RdbFaultHiViewReporter::ReportSlaveInconsistent(const RdbStoreConfig &config, const std::string &msg,
    bool isChkInvalid)
{
    if (isChkInvalid && SqliteUtils::IsSlaveInvalid(config.GetPath())) {
        return;
    }
    auto event = CreateSlaveEvent(config, E_DFX_MASTER_SLAVE_INCONSISTENT, RdbSubCase::INCONSISTENT, msg);
    WriteEvent(BINLOG_FAULT_EVENT, event);
}

RdbCorruptedEvent RdbFaultHiViewReporter::CreateSlaveEvent(const RdbStoreConfig &config, int32_t errCode,
    const char *subCase, const std::string &msg)
{
    RdbStoreConfig slaveCfg(SqliteUtils::GetSlavePath(config));
    auto event = Create(slaveCfg, errCode, msg, false, true);
    event.subCaseDesc = subCase;
    DfxInfo dfxInfo;
    CollectDfxInfo(config, dfxInfo);
    event.appendix += SqliteUtils::FormatDebugInfo(event.debugInfos, "");
    event.appendix += SqliteUtils::FormatDfxInfo(dfxInfo);
    return event;
}

void RdbFaultHiViewReporter::CollectDfxInfo(const RdbStoreConfig &config, DfxInfo &dfxInfo)
{
    dfxInfo.procUid_ = GetAppUid();
    dfxInfo.procGid_ = GetGid();
    dfxInfo.procUmask_ = SqliteUtils::GetProcUmask();
    std::string dbPath = config.GetPath();
    dfxInfo.slaveInterrupted_ = SqliteUtils::IsSlaveInterrupted(dbPath);
    dfxInfo.slaveInvalidReason_ = SqliteUtils::ReadSlaveInvalidReason(dbPath);
}

void RdbFaultHiViewReporter::ApplyInodeSubCase(RdbCorruptedEvent &eventInfo)
{
    if (!eventInfo.subCaseDesc.empty()) {
        return;
    }
    for (auto &item : eventInfo.debugInfos) {
        if (item.second.oldInode_ != 0 && item.second.oldInode_ != item.second.inode_) {
            eventInfo.subCaseDesc = RdbSubCase::INODE_MISMATCH;
            return;
        }
    }
}

void RdbFaultHiViewReporter::ReportRestore(const RdbCorruptedEvent &eventInfo, bool repair)
{
    if (IsReportCorruptedFault(eventInfo.path) && repair) {
        return;
    }
    RdbCorruptedEvent eventInfoAppend = eventInfo;
    eventInfoAppend.appendix += SqliteUtils::FormatDebugInfo(eventInfoAppend.debugInfos, "");
    LOG_INFO("Restored %{public}s errCode:0x%{public}x [%{public}s]",
        SqliteUtils::Anonymous(eventInfo.storeName).c_str(), eventInfo.errorCode, eventInfoAppend.appendix.c_str());
    ReportCorrupted(eventInfoAppend);
    DeleteCorruptedFlag(eventInfo.path);
    DeleteBothCorruptFlag(eventInfo.path);
    memCorruptReportedFlg_ = false;
}

void RdbFaultHiViewReporter::WriteEvent(const char *eventName, const RdbCorruptedEvent &eventInfo)
{
    std::string bundleName = GetBundleName(eventInfo.bundleName);
    if (bundleName.empty()) {
        bundleName = std::to_string(GetAppUid());
    }
    std::string moduleName = eventInfo.moduleName;
    std::string storeType = eventInfo.storeType;
    std::string storeName = eventInfo.storeName;
    uint32_t checkType = eventInfo.integrityCheck;
    std::string appendInfo = eventInfo.appendix;
    std::string subCase = eventInfo.subCaseDesc;
    std::string occurTime = RdbTimeUtils::GetCurSysTimeWithMs();
    HiSysEventParam params[] = {
        { .name = "BUNDLE_NAME", .t = HISYSEVENT_STRING, .v = { .s = bundleName.data() }, .arraySize = 0 },
        { .name = "MODULE_NAME", .t = HISYSEVENT_STRING, .v = { .s = moduleName.data() }, .arraySize = 0 },
        { .name = "STORE_TYPE", .t = HISYSEVENT_STRING, .v = { .s = storeType.data() }, .arraySize = 0 },
        { .name = "STORE_NAME", .t = HISYSEVENT_STRING, .v = { .s = storeName.data() }, .arraySize = 0 },
        { .name = "SECURITY_LEVEL", .t = HISYSEVENT_UINT32, .v = { .ui32 = eventInfo.securityLevel }, .arraySize = 0 },
        { .name = "PATH_AREA", .t = HISYSEVENT_UINT32, .v = { .ui32 = eventInfo.pathArea }, .arraySize = 0 },
        { .name = "ENCRYPT_STATUS", .t = HISYSEVENT_UINT32, .v = { .ui32 = eventInfo.encryptStatus }, .arraySize = 0 },
        { .name = "INTEGRITY_CHECK", .t = HISYSEVENT_UINT32, .v = { .ui32 = checkType }, .arraySize = 0 },
        { .name = "ERROR_CODE", .t = HISYSEVENT_UINT32, .v = { .ui32 = eventInfo.errorCode }, .arraySize = 0 },
        { .name = "ERRNO", .t = HISYSEVENT_INT32, .v = { .i32 = eventInfo.systemErrorNo }, .arraySize = 0 },
        { .name = "SUB_CASE", .t = HISYSEVENT_STRING, .v = { .s = subCase.data() }, .arraySize = 0 },
        { .name = "APPENDIX", .t = HISYSEVENT_STRING, .v = { .s = appendInfo.data() }, .arraySize = 0 },
        { .name = "ERROR_TIME", .t = HISYSEVENT_STRING, .v = { .s = occurTime.data() }, .arraySize = 0 },
    };
    auto size = sizeof(params) / sizeof(params[0]);
    OH_HiSysEvent_Write(DISTRIBUTED_DATAMGR, eventName, HISYSEVENT_FAULT, params, size);
}

void RdbFaultHiViewReporter::ReportCorrupted(const RdbCorruptedEvent &eventInfo)
{
    WriteEvent(CORRUPTED_EVENT, eventInfo);
}

void RdbFaultHiViewReporter::ReportRAGFault(const std::string &errMsg, const std::string &functionName,
    const std::string &bundleName, const int faultType, const int errCode)
{
    std::string appendix = "";
    HiSysEventParam params[] = {
        { .name = "FAULT_TYPE", .t = HISYSEVENT_INT32,
            .v = { .ui32 =  faultType}, .arraySize = 0 },
        { .name = "ERROR_CODE", .t = HISYSEVENT_INT32,
            .v = { .ui32 =  errCode}, .arraySize = 0 },
        { .name = "ERROR_MESSAGE", .t = HISYSEVENT_STRING,
            .v = { .s = const_cast<char *>(errMsg.c_str()) }, .arraySize = 0 },
        { .name = "BUNDLE_NAME", .t = HISYSEVENT_STRING,
            .v = { .s = const_cast<char *>(bundleName.c_str()) }, .arraySize = 0 },
        { .name = "FUNCTION_NAME", .t = HISYSEVENT_STRING,
            .v = { .s = const_cast<char *>(functionName.c_str()) }, .arraySize = 0 },
        { .name = "APPENDIX", .t = HISYSEVENT_STRING,
            .v = { .s = const_cast<char *>(appendix.c_str()) }, .arraySize = 0 },
    };
 
    OH_HiSysEvent_Write(DISTRIBUTED_DATAMGR, RAG_FAULT_EVENT_NAME,
        HISYSEVENT_FAULT, params, sizeof(params) / sizeof(params[0]));
}

bool RdbFaultHiViewReporter::IsReportCorruptedFault(const std::string &dbPath)
{
    if (dbPath.empty() || memCorruptReportedFlg_) {
        return false;
    }

    std::string flagFilename = dbPath + DB_CORRUPTED_POSTFIX;
    if (access(flagFilename.c_str(), F_OK) == 0) {
        return false;
    }
    return true;
}

bool RdbFaultHiViewReporter::IsCorruptedFlagExist(const std::string &dbPath)
{
    if (dbPath.empty()) {
        return false;
    }
    std::string flagFilename = dbPath + DB_CORRUPTED_POSTFIX;
    return access(flagFilename.c_str(), F_OK) == 0;
}

void RdbFaultHiViewReporter::CreateCorruptedFlag(const std::string &dbPath)
{
    memCorruptReportedFlg_ = true;
    if (dbPath.empty()) {
        return;
    }
    std::string flagFilename = dbPath + DB_CORRUPTED_POSTFIX;
    int fd = creat(flagFilename.c_str(), S_IRUSR | S_IWUSR);
    if (fd == -1) {
        LOG_WARN("Creat corrupted flg fail, flgname=%{public}s, errno=%{public}d",
            SqliteUtils::Anonymous(flagFilename).c_str(), errno);
        return;
    }
    uint64_t tag = fdsan_create_owner_tag(FDSAN_OWNER_TYPE_FILE, 0xD001650);
    fdsan_exchange_owner_tag(fd, 0, tag);
    fdsan_close_with_tag(fd, tag);
}

void RdbFaultHiViewReporter::DeleteCorruptedFlag(const std::string &dbPath)
{
    if (dbPath.empty()) {
        return;
    }
    std::string flagFilename = dbPath + DB_CORRUPTED_POSTFIX;
    int result = remove(flagFilename.c_str());
    if (result != 0) {
        LOG_WARN("Remove corrupted flg fail, flgname=%{public}s, errno=%{public}d",
            SqliteUtils::Anonymous(flagFilename).c_str(), errno);
    }
}

bool RdbFaultHiViewReporter::IsBothCorruptFlagExist(const std::string &dbPath)
{
    if (dbPath.empty()) {
        return false;
    }
    std::string flagFilename = dbPath + DB_BOTH_CORRUPT_POSTFIX;
    return access(flagFilename.c_str(), F_OK) == 0;
}

void RdbFaultHiViewReporter::CreateBothCorruptFlag(const std::string &dbPath)
{
    if (dbPath.empty()) {
        return;
    }
    std::string flagFilename = dbPath + DB_BOTH_CORRUPT_POSTFIX;
    int fd = creat(flagFilename.c_str(), S_IRUSR | S_IWUSR);
    if (fd == -1) {
        LOG_WARN("Creat both corrupt flg fail, flgname=%{public}s, errno=%{public}d",
            SqliteUtils::Anonymous(flagFilename).c_str(), errno);
        return;
    }
    uint64_t tag = fdsan_create_owner_tag(FDSAN_OWNER_TYPE_FILE, 0xD001650);
    fdsan_exchange_owner_tag(fd, 0, tag);
    fdsan_close_with_tag(fd, tag);
}

void RdbFaultHiViewReporter::DeleteBothCorruptFlag(const std::string &dbPath)
{
    if (dbPath.empty()) {
        return;
    }
    std::string flagFilename = dbPath + DB_BOTH_CORRUPT_POSTFIX;
    SqliteUtils::DeleteFile(flagFilename);
}

RdbCorruptedEvent RdbFaultHiViewReporter::Create(
    const RdbStoreConfig &config, int32_t errCode, const std::string &appendix, bool needSyncParaFromSrv,
    bool skipDfxInfo)
{
    RdbCorruptedEvent eventInfo;
    eventInfo.bundleName = config.GetBundleName();
    eventInfo.moduleName = config.GetModuleName();
    eventInfo.storeType = config.GetDBType() == DB_SQLITE ? "RDB" : "VECTOR DB";
    eventInfo.storeName = SqliteUtils::Anonymous(config.GetName());
    eventInfo.securityLevel = static_cast<uint32_t>(config.GetSecurityLevel());
    eventInfo.pathArea = static_cast<uint32_t>(config.GetArea());
    eventInfo.encryptStatus = static_cast<uint32_t>(config.IsEncrypt());
    eventInfo.integrityCheck = static_cast<uint32_t>(config.GetIntegrityCheck());
    eventInfo.errorCode = static_cast<uint32_t>(errCode);
    eventInfo.systemErrorNo = errCode == E_OK ? 0 : errno;
    eventInfo.appendix = appendix;
    eventInfo.errorOccurTime = time(nullptr);
    eventInfo.debugInfos = Connection::Collect(config);
    SqliteGlobalConfig::GetDbPath(config, eventInfo.path);
    if (collector_ != nullptr && needSyncParaFromSrv) {
        std::map<std::string, DistributedRdb::RdbDebugInfo> serviceDebugInfos;
        if (collector_(config, serviceDebugInfos, eventInfo.dfxInfo) == E_OK) {
            Update(eventInfo.debugInfos, serviceDebugInfos);
        }
    }
    ApplyInodeSubCase(eventInfo);
    if (!skipDfxInfo) {
        CollectDfxInfo(config, eventInfo.dfxInfo);
    }
    return eventInfo;
}

bool RdbFaultHiViewReporter::RegCollector(Collector collector)
{
    if (collector_ != nullptr) {
        return false;
    }
    collector_ = collector;
    return true;
}

void RdbFaultHiViewReporter::Update(std::map<std::string, DebugInfo> &localInfos,
    const std::map<std::string, DebugInfo> &infos)
{
    auto &local = localInfos;
    auto lIt = local.begin();
    auto rIt = infos.begin();
    for (; lIt != local.end() && rIt != infos.end();) {
        if (lIt->first == rIt->first) {
            if (lIt->second.inode_ != rIt->second.inode_) {
                lIt->second.oldInode_ = rIt->second.inode_;
            }
            ++lIt;
            ++rIt;
            continue;
        }
        if (lIt->first < rIt->first) {
            ++lIt;
        } else {
            ++rIt;
        }
    }
}

std::string RdbFaultHiViewReporter::GetBundleName(const std::string &bundleName)
{
    if (!bundleName.empty()) {
        return bundleName;
    }
    return RdbHelper::GetSelfBundleName();
}

std::atomic<uint8_t> *RdbFaultHiViewReporter::GetFaultCounter(int32_t errCode)
{
    auto it = std::lower_bound(faultCounters_, faultCounters_ + sizeof(faultCounters_) / sizeof(RdbFaultCode), errCode,
        [](const RdbFaultCode& faultCode, int32_t code) {
            return faultCode.nativeCode < code;
        });
    if (it != faultCounters_ + sizeof(faultCounters_) / sizeof(RdbFaultCode) && it->nativeCode == errCode) {
        return &it->faultCounter;
    }
    return nullptr;
}

bool RdbFaultHiViewReporter::IsReportFault(int32_t errCode)
{
    if ((errCode == E_DFX_RETAIN_DEVICE_DATA) || (errCode == E_DFX_UPDATE_DISTRIBUTED_INFO) ||
        (errCode == E_DFX_REBUILD) || (errCode == E_DFX_DELETE_RDB_STORE)) {
        return true;
    }
    auto *counter = GetFaultCounter(errCode);
    if (counter == nullptr) {
        return false;
    }
    uint8_t old = counter->load();
    while (old < UINT8_MAX) {
        if (counter->compare_exchange_weak(old, old + 1)) {
            break;
        }
    }
    return old < MAX_FAULT_TIMES;
}
void RdbFaultHiViewReporter::ReportFault(const RdbFaultEvent &faultEvent)
{
    if (!IsReportFault(faultEvent.GetErrCode())) {
        return;
    }
    faultEvent.Report();
}

RdbFaultEvent::RdbFaultEvent(const std::string &faultType, int32_t errorCode, const std::string &bundleName,
    const std::string &custLog)
{
    faultType_ = faultType;
    errorCode_ = errorCode;
    if (bundleName.empty()) {
        bundleName_ = std::to_string(GetAppUid());
    } else {
        bundleName_ = bundleName;
    }
    custLog_ = custLog;
}

void RdbFaultEvent::Report() const
{
    std::string occurTime = RdbTimeUtils::GetCurSysTimeWithMs();
    std::string bundleName = GetBundleName();
    std::string faultType = GetFaultType();
    std::string appendInfo = GetLogInfo();
    std::string subCase = GetSubCaseDesc();
    HiSysEventParam params[] = {
        { .name = "FAULT_TIME", .t = HISYSEVENT_STRING, .v = { .s = occurTime.data() }, .arraySize = 0 },
        { .name = "FAULT_TYPE", .t = HISYSEVENT_STRING, .v = { .s = faultType.data() }, .arraySize = 0 },
        { .name = "BUNDLE_NAME", .t = HISYSEVENT_STRING, .v = { .s = bundleName.data() }, .arraySize = 0 },
        { .name = "ERROR_CODE", .t = HISYSEVENT_INT32, .v = { .ui32 = static_cast<uint32_t>(errorCode_) },
            .arraySize = 0 },
        { .name = "SUB_CASE", .t = HISYSEVENT_STRING, .v = { .s = subCase.data() }, .arraySize = 0 },
        { .name = "APPENDIX", .t = HISYSEVENT_STRING, .v = { .s = appendInfo.data() }, .arraySize = 0 },
    };
    auto size = sizeof(params) / sizeof(params[0]);
    OH_HiSysEvent_Write(DISTRIBUTED_DATAMGR, FAULT_EVENT, HISYSEVENT_FAULT, params, size);
}

RdbFaultDbFileEvent::RdbFaultDbFileEvent(const std::string &faultType, int32_t errorCode, const RdbStoreConfig &config,
    const std::string &custLog, bool printDbInfo)
    : RdbFaultEvent(faultType, errorCode, config.GetBundleName(), custLog), config_(config), printDbInfo_(printDbInfo)
{
}

void RdbFaultDbFileEvent::Report() const
{
    std::string occurTime = RdbTimeUtils::GetCurSysTimeWithMs();
    std::string bundleName = GetBundleName();
    std::string faultType = GetFaultType();
    std::string moduleName = config_.GetModuleName();
    std::string storeName = config_.GetName();
    std::string businessType = config_.GetDBType() == DB_SQLITE ? "SQLITE" : "VECTOR";
    std::string appendInfo = BuildLogInfo();
    std::string subCase = GetSubCaseDesc();

    HiSysEventParam params[] = {
        { .name = "FAULT_TIME", .t = HISYSEVENT_STRING, .v = { .s = occurTime.data() }, .arraySize = 0 },
        { .name = "FAULT_TYPE", .t = HISYSEVENT_STRING, .v = { .s = faultType.data() }, .arraySize = 0 },
        { .name = "BUNDLE_NAME", .t = HISYSEVENT_STRING, .v = { .s = bundleName.data() }, .arraySize = 0 },
        { .name = "MODULE_NAME", .t = HISYSEVENT_STRING, .v = { .s = moduleName.data() }, .arraySize = 0 },
        { .name = "STORE_NAME", .t = HISYSEVENT_STRING, .v = { .s = storeName.data() }, .arraySize = 0 },
        { .name = "BUSINESS_TYPE", .t = HISYSEVENT_STRING, .v = { .s = businessType.data() }, .arraySize = 0 },
        { .name = "ERROR_CODE", .t = HISYSEVENT_INT32, .v = { .ui32 = static_cast<uint32_t>(GetErrCode())},
            .arraySize = 0 },
        { .name = "SUB_CASE", .t = HISYSEVENT_STRING, .v = { .s = subCase.data() }, .arraySize = 0 },
        { .name = "APPENDIX", .t = HISYSEVENT_STRING, .v = { .s = appendInfo.data() }, .arraySize = 0 },
    };
    auto size = sizeof(params) / sizeof(params[0]);
    OH_HiSysEvent_Write(DISTRIBUTED_DATAMGR, FAULT_EVENT, HISYSEVENT_FAULT, params, size);
}

std::string RdbFaultDbFileEvent::BuildConfigLog() const
{
    std::string errNoStr = std::to_string(static_cast<uint32_t>(errno));
    std::string dbPath;
    SqliteGlobalConfig::GetDbPath(config_, dbPath);
    std::vector<std::pair<std::string, std::string>> logInfo;
    logInfo.emplace_back("S_L", std::to_string(static_cast<uint32_t>(config_.GetSecurityLevel())));
    logInfo.emplace_back("P_A", std::to_string(static_cast<uint32_t>(config_.GetArea())));
    logInfo.emplace_back("E_S", std::to_string(static_cast<uint32_t>(config_.IsEncrypt())));
    logInfo.emplace_back("I_C", std::to_string(static_cast<uint32_t>(config_.GetIntegrityCheck())));
    logInfo.emplace_back("ENO", errNoStr);
    logInfo.emplace_back("PATH", dbPath);
    std::stringstream oss;
    for (size_t i = 0; i < logInfo.size(); i++) {
        oss << logInfo[i].first << ":" << logInfo[i].second;
        if (i != logInfo.size() - 1) {
            oss << "," << std::endl;
        }
    }
    return oss.str();
}

std::string RdbFaultDbFileEvent::BuildLogInfo() const
{
    std::string appendInfo = GetLogInfo();
    if (GetErrCode() == E_SQLITE_NOT_DB) {
        std::string dbPath;
        SqliteGlobalConfig::GetDbPath(config_, dbPath);
        appendInfo += SqliteUtils::ReadFileHeader(dbPath);
    }
    if (printDbInfo_) {
        RdbCorruptedEvent eventInfo = RdbFaultHiViewReporter::Create(config_, GetErrCode());
        appendInfo += ("\n" + BuildConfigLog() + "\n" + SqliteUtils::FormatDfxInfo(eventInfo.dfxInfo) + "\n" +
            SqliteUtils::FormatDebugInfo(eventInfo.debugInfos, ""));
    }
    return appendInfo;
}

RdbFaultDbFileEvent::~RdbFaultDbFileEvent() = default;
} // namespace OHOS::NativeRdb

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

#define LOG_TAG "RdbAuditLogger"
#include "rdb_audit_logger.h"

#include <algorithm>
#include <sys/stat.h>

#include <cerrno>
#include <chrono>
#include <cinttypes>
#include <cstring>
#include <sstream>

#include "logger.h"
#include "rdb_audit_logger_manager.h"
#include "rdb_audit_utils.h"
#include "rdb_errno.h"
#include "rdb_db_info_manager.h"
#include "rdb_db_logger_manager.h"
#include "rdb_platform.h"
#include "rdb_time_utils.h"
#include "sqlite_utils.h"
#include "string_utils.h"
#include "task_executor.h"

namespace OHOS {
namespace NativeRdb {
using namespace OHOS::Rdb;

namespace {
constexpr const char *AUDIT_DIR_SA_ROOT = "/data/log/hiaudit/rdb";
constexpr const char *AUDIT_DIR_APP_ROOT = "/data/storage/el2/log";
constexpr const char *AUDIT_DIR_APP_SUB = "rdb";
constexpr int64_t THROTTLE_INTERVAL_MS = 60 * 1000; // 60 s
constexpr size_t THROTTLE_MAP_MAX_SIZE = 64;
constexpr int64_t FLUSH_THRESHOLD = 1000; // flush early when accumulated rows reach this
// Length of the "YYYY-" year prefix in "YYYY-MM-DD HH:MM:SS.mmm" (stripped by TsLog).
constexpr size_t YEAR_PREFIX_LEN = 5;

int64_t NowMs()
{
    auto dur = std::chrono::steady_clock::now().time_since_epoch();
    return std::chrono::duration_cast<std::chrono::milliseconds>(dur).count();
}

bool IsUnderAuditRoot(const std::string &path)
{
    return path.rfind(AUDIT_DIR_SA_ROOT, 0) == 0 ||
           path.rfind(std::string(AUDIT_DIR_APP_ROOT) + "/" + AUDIT_DIR_APP_SUB, 0) == 0;
}

bool TryMkDir(const std::string &path)
{
    if (MkDir(path, AUDIT_DIR_MODE) != 0 && errno != EEXIST) {
        LOG_ERROR("ProbeAuditDir: mkdir failed, path=%{public}s, errno=%{public}d", path.c_str(), errno);
        return false;
    }
    return true;
}

// Create the full directory path, only creating segments under known audit roots
// (skipping system directories like /data, /data/log that this component does not own).
bool MkDirP(const std::string &path)
{
    if (path.empty()) {
        return false;
    }
    struct stat st;
    if (stat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode)) {
        return true;
    }
    size_t pos = 0;
    while ((pos = path.find('/', pos + 1)) != std::string::npos) {
        std::string sub = path.substr(0, pos);
        struct stat subSt;
        if (stat(sub.c_str(), &subSt) == 0 && S_ISDIR(subSt.st_mode)) {
            continue;
        }
        if (IsUnderAuditRoot(sub) && !TryMkDir(sub)) {
            return false;
        }
    }
    return TryMkDir(path);
}

// Probe the shared audit root directory (SA root first, then app log root).
// Returns "" when neither root exists (audit disabled). Called once from the
// RdbAuditLoggerImpl constructor; the result is passed to both singleton managers.
std::string ProbeAuditDir()
{
    struct stat st;
    if (stat(AUDIT_DIR_SA_ROOT, &st) == 0 && S_ISDIR(st.st_mode)) {
        int32_t uid = static_cast<int32_t>(GetAppUid());
        std::string saDir = std::string(AUDIT_DIR_SA_ROOT) + "/" + std::to_string(uid) + "/";
        if (MkDirP(saDir)) {
            return saDir;
        }
    }
    if (stat(AUDIT_DIR_APP_ROOT, &st) == 0 && S_ISDIR(st.st_mode)) {
        std::string dir = std::string(AUDIT_DIR_APP_ROOT) + "/" + AUDIT_DIR_APP_SUB + "/";
        if (MkDirP(dir)) {
            return dir;
        }
    }
    LOG_INFO("ProbeAuditDir: no audit directory available, audit disabled");
    return "";
}

// hilog-style timestamp: "MM-DD HH:MM:SS.mmm" (strip the year prefix).
std::string TsLog()
{
    std::string ts = RdbTimeUtils::GetCurSysTimeWithMs();
    return ts.size() > YEAR_PREFIX_LEN ? ts.substr(YEAR_PREFIX_LEN) : ts;
}

// Append file info as space-separated key=value pairs (log style, not JSON).
// ACL text from getfacl contains newlines; collapse to ';' so each event
// stays on a single events.log line.
void WriteFileInfo(std::ostringstream &os, const char *label, const FileInfo &fi)
{
    std::string acl = fi.permission.acl;
    std::replace(acl.begin(), acl.end(), '\n', ';');
    os << " " << label << "_inode=" << fi.node
       << " " << label << "_size=" << fi.size
       << " " << label << "_mode=" << fi.permission.mode
       << " " << label << "_acl=" << acl
       << " " << label << "_mtime=" << fi.time.mtime;
}
} // namespace

std::unique_ptr<RdbAuditLogger> RdbAuditLogger::Create(bool auditEnabled)
{
    return auditEnabled ? std::make_unique<RdbAuditLoggerImpl>() : std::make_unique<RdbAuditLogger>();
}

RdbAuditLoggerImpl::RdbAuditLoggerImpl()
{
    if (RdbAuditLoggerManager::GetInstance().IsInitialized()) {
        enabled_ = true;
        return;
    }
    std::string auditDir = ProbeAuditDir();
    if (auditDir.empty()) {
        return;
    }
    RdbAuditLoggerManager::GetInstance().Init(auditDir);
    RdbDbLoggerManager::GetInstance().Init(auditDir);
    enabled_ = true;
}

void RdbAuditLoggerImpl::OnOpenOk(const std::string &dbPath, bool created)
{
    if (!IsActive()) {
        return;
    }
    auto executor = TaskExecutor::GetInstance().GetExecutor();
    if (executor == nullptr) {
        return;
    }
    // Collect file info synchronously to avoid TOCTOU with subsequent writes (AUD-5).
    std::string openLine = BuildOpenOkLine(dbPath);
    LastOpenDbInfo lastOpen = RdbDbInfoManager::GetInstance().BuildLastOpen(dbPath, created);
    executor->Execute([openLine = std::move(openLine), dbPath, lastOpen = std::move(lastOpen)]() {
        RdbAuditLoggerManager::GetInstance().AppendEventSync(openLine);
        RdbDbLoggerManager::GetInstance().RecordOpenSync(dbPath, lastOpen);
    });
}

void RdbAuditLoggerImpl::OnOpenFail(const std::string &dbPath, int rc, int osErrno)
{
    if (!IsActive()) {
        return;
    }
    auto executor = TaskExecutor::GetInstance().GetExecutor();
    if (executor == nullptr) {
        return;
    }
    executor->Execute([dbPath, rc, osErrno]() {
        RdbAuditLoggerManager::GetInstance().AppendEventSync(BuildOpenFailLine(dbPath, rc, osErrno));
    });
}

void RdbAuditLoggerImpl::OnIoError(
    const std::string &op, const std::string &file, int rc, int osErrno)
{
    if (!IsActive()) {
        return;
    }
    RdbDbLoggerManager::GetInstance().RecordIoError(op, file, rc, osErrno);
}

void RdbAuditLoggerImpl::OnSqlAudit(
    const std::string &dbPath, const std::string &op, const std::string &sql, int64_t rows)
{
    if (!IsActive()) {
        return;
    }
    std::string auditOp = op;
    std::string tbl;
    if (auditOp.empty()) {
        // DDL (DROP/TRUNCATE): parse op and table name from the SQL.
        auditOp = RdbAuditUtils::ParseDropTruncateOp(sql);
        if (auditOp.empty()) {
            return;
        }
        tbl = RdbAuditUtils::ParseDropTruncateTable(sql);
    } else {
        // CRUD ops: caller passes the table name via the sql parameter (AUD-9).
        tbl = sql;
    }
    bool alwaysLog = (auditOp == "DELETE" || auditOp == "DROP" || auditOp == "TRUNCATE" || auditOp == "BatchInsert");
    if (alwaysLog) {
        if (auditOp == "DELETE" && rows <= 0) {
            return;
        }
    } else if (rows <= 0) {
        return;
    }
    // Inside a transaction: buffer the event (aggregated by op+tbl); flush on
    // successful COMMIT, discard on ROLLBACK. Only non-transaction SQL is
    // written immediately / throttled.
    {
        std::lock_guard<std::mutex> lock(txnMutex_);
        if (inTransaction_) {
            txnBuffer_[{auditOp, tbl}] += rows;
            return;
        }
    }
    if (alwaysLog) {
        EmitSqlAudit(dbPath, auditOp, tbl, rows);
        return;
    }
    // Throttle stays sync (uses per-instance throttleMap_); only the write is async.
    // dbPath_ is set inside AccumulateOrFlush under mutex_ (AUD-8, destructor reads it under same lock).
    ThrottleDecision d = AccumulateOrFlush(dbPath, auditOp, tbl, rows);
    if (d.suppressed) {
        if (d.throttleStarted) {
            EmitThrottleLog(dbPath, auditOp, tbl, d.accumulated);
        }
        return;
    }
    if (d.flushRows > 0) {
        EmitSqlAudit(dbPath, auditOp, tbl, d.flushRows);
    }
}

void RdbAuditLoggerImpl::OnTransaction(
    const std::string &dbPath, const std::string &op, int rc, bool outer)
{
    if (!IsActive()) {
        return;
    }
    std::lock_guard<std::mutex> lock(txnMutex_);
    if (op == "BEGIN") {
        if (outer) {
            inTransaction_ = true;
            commitSucceeded_ = false;
            txnBuffer_.clear();
        }
        return;
    }
    if (op == "COMMIT") {
        if (outer) {
            commitSucceeded_ = (rc == E_OK);
            EmitCombinedTransaction(dbPath, "COMMIT", rc);
            txnBuffer_.clear();
            inTransaction_ = false;
        }
        return;
    }
    if (op == "ROLLBACK") {
        if (outer) {
            EmitCombinedTransaction(dbPath, "ROLLBACK", rc);
            txnBuffer_.clear();
            inTransaction_ = false;
        }
    }
}

void RdbAuditLoggerImpl::OnTransactionEvent(const std::string &dbPath, const std::string &op, int rc)
{
    if (!IsActive()) {
        return;
    }
    std::lock_guard<std::mutex> lock(txnMutex_);
    if (op == "BEGIN") {
        inTransaction_ = true;
        commitSucceeded_ = false;
        txnBuffer_.clear();
        return;
    }
    if (op == "COMMIT") {
        commitSucceeded_ = (rc == E_OK);
        EmitCombinedTransaction(dbPath, "COMMIT", rc);
        txnBuffer_.clear();
        inTransaction_ = false;
        return;
    }
    if (op == "ROLLBACK") {
        EmitCombinedTransaction(dbPath, "ROLLBACK", rc);
        txnBuffer_.clear();
        inTransaction_ = false;
    }
}

void RdbAuditLoggerImpl::EmitSqlAudit(
    const std::string &dbPath, const std::string &op, const std::string &tbl, int64_t rows)
{
    auto executor = TaskExecutor::GetInstance().GetExecutor();
    if (executor == nullptr) {
        return;
    }
    executor->Execute([dbPath, op, tbl, rows]() {
        RdbAuditLoggerManager::GetInstance().AppendEventSync(BuildSqlAuditLine(dbPath, op, tbl, rows));
    });
}

void RdbAuditLoggerImpl::EmitThrottleLog(
    const std::string &dbPath, const std::string &op, const std::string &tbl, int64_t accumulated)
{
    auto executor = TaskExecutor::GetInstance().GetExecutor();
    if (executor == nullptr) {
        return;
    }
    executor->Execute([dbPath, op, tbl, accumulated]() {
        RdbAuditLoggerManager::GetInstance().AppendEventSync(BuildThrottleLine(dbPath, op, tbl, accumulated));
    });
}

void RdbAuditLoggerImpl::EmitCombinedTransaction(
    const std::string &dbPath, const std::string &finalOp, int rc)
{
    // Must be called under txnMutex_ — reads txnBuffer_.
    std::string line = BuildCombinedTransactionLine(dbPath, finalOp, rc);
    auto executor = TaskExecutor::GetInstance().GetExecutor();
    if (executor == nullptr) {
        return;
    }
    executor->Execute([line = std::move(line)]() {
        RdbAuditLoggerManager::GetInstance().AppendEventSync(line);
    });
}

void RdbAuditLoggerImpl::OnPragma(
    const std::string &dbPath, const std::string &sql, int rc, const std::string &result)
{
    if (!IsActive()) {
        return;
    }
    RdbAuditLoggerManager::GetInstance().OnPragma(dbPath, sql, rc, result);
}

void RdbAuditLoggerImpl::OnCorrupt(
    const std::string &dbPath, int rc, int osErrno, const std::string &detail)
{
    if (!IsActive()) {
        return;
    }
    RdbDbLoggerManager::GetInstance().RecordCorrupt(dbPath, rc, osErrno, detail);
}

void RdbAuditLoggerImpl::OnDbDelete(const std::string &dbPath, const std::string &op)
{
    if (!IsActive()) {
        return;
    }
    auto executor = TaskExecutor::GetInstance().GetExecutor();
    if (executor == nullptr) {
        return;
    }
    // Collect file info synchronously before deletion takes effect (AUD-5).
    DeleteInfo del;
    del.files = RdbDbInfoManager::GetInstance().CollectDbFileInfo(dbPath);
    del.callerInfo = RdbDbInfoManager::GetInstance().CollectCaller();
    del.time = RdbTimeUtils::GetCurSysTimeWithMs();
    executor->Execute([dbPath, del = std::move(del)]() {
        RdbDbLoggerManager::GetInstance().WriteDeleteSync(dbPath, del);
    });
}

RdbAuditLoggerImpl::~RdbAuditLoggerImpl()
{
    // Transaction buffer: if still in a transaction and no successful commit
    // was recorded (commit failed or was never called), discard the buffered
    // events without writing. When a commit succeeded, the buffer was already
    // flushed by OnTransaction/OnTransactionEvent before clearing inTransaction_.
    {
        std::lock_guard<std::mutex> txnLock(txnMutex_);
        if (inTransaction_ && !commitSucceeded_) {
            txnBuffer_.clear();
            inTransaction_ = false;
        }
    }
    // Flush any accumulated throttle data that was never written (AUD-8).
    std::lock_guard<std::mutex> lock(mutex_);
    for (const auto &entry : throttleMap_) {
        if (entry.second.accumulatedRows > 0) {
            LOG_INFO("Audit throttle flush on destroy: op=%{public}s tbl=%{public}s rows=%{public}" PRId64,
                entry.second.op.c_str(), SqliteUtils::Anonymous(entry.second.tbl).c_str(),
                entry.second.accumulatedRows);
            EmitSqlAudit(dbPath_, entry.second.op, entry.second.tbl, entry.second.accumulatedRows);
        }
    }
}

RdbAuditLoggerImpl::ThrottleDecision RdbAuditLoggerImpl::AccumulateOrFlush(
    const std::string &dbPath, const std::string &op, const std::string &tbl, int64_t rows)
{
    std::lock_guard<std::mutex> lock(mutex_);
    dbPath_ = dbPath; // remember for destructor flush (AUD-8)
    std::string eventKey = "SQL_AUDIT:" + op + ":" + tbl;
    ThrottleDecision d;
    int64_t now = NowMs();
    auto it = throttleMap_.find(eventKey);
    if (it != throttleMap_.end() && (now - it->second.timestamp) < THROTTLE_INTERVAL_MS) {
        it->second.accumulatedRows += rows;
        d.accumulated = it->second.accumulatedRows;
        if (it->second.accumulatedRows >= FLUSH_THRESHOLD) {
            d.flushRows = it->second.accumulatedRows;
            LOG_INFO("Audit throttle early-flush: op=%{public}s tbl=%{public}s flushRows=%{public}" PRId64,
                op.c_str(), SqliteUtils::Anonymous(tbl).c_str(), d.flushRows);
            it->second = {now, 0, false, op, tbl};
            return d;
        }
        if (!it->second.throttleLogged) {
            it->second.throttleLogged = true;
            d.throttleStarted = true;
        }
        d.suppressed = true;
        LOG_INFO("Audit throttle accumulated: op=%{public}s tbl=%{public}s rows=%{public}" PRId64
            " accumulated=%{public}" PRId64,
            op.c_str(), SqliteUtils::Anonymous(tbl).c_str(), rows, d.accumulated);
        return d;
    }
    if (it != throttleMap_.end()) {
        // Window expired: flush accumulated rows from the previous window.
        d.flushRows = it->second.accumulatedRows;
        if (d.flushRows > 0) {
            LOG_INFO("Audit throttle window-expired flush: op=%{public}s tbl=%{public}s flushRows=%{public}" PRId64,
                op.c_str(), SqliteUtils::Anonymous(tbl).c_str(), d.flushRows);
        }
        it->second = {now, rows, false, op, tbl};
    } else {
        throttleMap_[eventKey] = {now, rows, false, op, tbl};
    }
    if (throttleMap_.size() > THROTTLE_MAP_MAX_SIZE) {
        for (auto mapIt = throttleMap_.begin(); mapIt != throttleMap_.end();) {
            if (mapIt->first != eventKey && (now - mapIt->second.timestamp) >= THROTTLE_INTERVAL_MS) {
                LOG_INFO("Audit throttle evict expired entry: op=%{public}s accumulated=%{public}" PRId64,
                    mapIt->second.op.c_str(), mapIt->second.accumulatedRows);
                mapIt = throttleMap_.erase(mapIt);
            } else {
                ++mapIt;
            }
        }
    }
    return d;
}

std::string RdbAuditLoggerImpl::BuildOpenOkLine(const std::string &dbPath)
{
    std::string ts = TsLog();
    auto caller = RdbDbInfoManager::GetInstance().CollectCaller();
    auto fileInfo = RdbDbInfoManager::GetInstance().CollectDbFileInfo(dbPath);
    auto slaveInfo = RdbDbInfoManager::GetInstance().CollectDbFileInfo(SqliteUtils::GetSlavePath(dbPath));
    std::string dbName = SqliteUtils::Anonymous(StringUtils::ExtractFileName(dbPath));
    std::ostringstream os;
    os << ts << " " << caller.pid << " " << caller.tid << " OPEN:"
       << " db=" << dbName << " proc=pid:" << caller.pid << ":tid:" << caller.tid;
    WriteFileInfo(os, "db", fileInfo.db);
    WriteFileInfo(os, "wal", fileInfo.wal);
    WriteFileInfo(os, "shm", fileInfo.shm);
    std::string dirAcl = fileInfo.parent.permission.acl;
    std::replace(dirAcl.begin(), dirAcl.end(), '\n', ';');
    os << " slave_db_inode=" << slaveInfo.db.node << " slave_wal_inode=" << slaveInfo.wal.node
       << " slave_shm_inode=" << slaveInfo.shm.node
       << " dir_mode=" << fileInfo.parent.permission.mode
       << " dir_acl=" << dirAcl;
    return os.str();
}

std::string RdbAuditLoggerImpl::BuildOpenFailLine(const std::string &dbPath, int rc, int osErrno)
{
    std::string ts = TsLog();
    auto caller = RdbDbInfoManager::GetInstance().CollectCaller();
    std::string dbName = SqliteUtils::Anonymous(StringUtils::ExtractFileName(dbPath));
    std::ostringstream os;
    os << ts << " " << caller.pid << " " << caller.tid << " OFAIL:"
       << " db=" << dbName << " proc=pid:" << caller.pid << ":tid:" << caller.tid
       << " rc=" << rc << " os_errno=" << osErrno
       << " path=" << SqliteUtils::Anonymous(dbPath);
    return os.str();
}

std::string RdbAuditLoggerImpl::BuildSqlAuditLine(
    const std::string &dbPath, const std::string &op, const std::string &tbl, int64_t rows)
{
    std::string ts = TsLog();
    auto caller = RdbDbInfoManager::GetInstance().CollectCaller();
    std::string dbName = SqliteUtils::Anonymous(StringUtils::ExtractFileName(dbPath));
    std::ostringstream os;
    os << ts << " " << caller.pid << " " << caller.tid << " SQL:"
       << " db=" << dbName << " op=" << op << " tbl=" << SqliteUtils::Anonymous(tbl)
       << " rows=" << rows << " caller=pid:" << caller.pid << ":tid:" << caller.tid;
    return os.str();
}

std::string RdbAuditLoggerImpl::BuildCombinedTransactionLine(
    const std::string &dbPath, const std::string &finalOp, int rc)
{
    // Must be called under txnMutex_ — reads txnBuffer_.
    std::string ts = TsLog();
    auto caller = RdbDbInfoManager::GetInstance().CollectCaller();
    std::string dbName = SqliteUtils::Anonymous(StringUtils::ExtractFileName(dbPath));
    std::ostringstream os;
    os << ts << " " << caller.pid << " " << caller.tid << " TRX:"
       << " db=" << dbName << " BEGIN";
    for (const auto &entry : txnBuffer_) {
        os << ">" << entry.first.first
           << "(tbl=" << SqliteUtils::Anonymous(entry.first.second)
           << ",rows=" << entry.second << ")";
    }
    os << ">" << finalOp << " rc=" << rc
       << " caller=pid:" << caller.pid << ":tid:" << caller.tid;
    return os.str();
}

std::string RdbAuditLoggerImpl::BuildThrottleLine(
    const std::string &dbPath, const std::string &op, const std::string &tbl, int64_t accumulated)
{
    std::string ts = TsLog();
    auto caller = RdbDbInfoManager::GetInstance().CollectCaller();
    std::string dbName = SqliteUtils::Anonymous(StringUtils::ExtractFileName(dbPath));
    std::ostringstream os;
    os << ts << " " << caller.pid << " " << caller.tid << " THROTTLE:"
       << " db=" << dbName << " op=" << op << " tbl=" << SqliteUtils::Anonymous(tbl)
       << " accumulated=" << accumulated << " caller=pid:" << caller.pid << ":tid:" << caller.tid;
    return os.str();
}

} // namespace NativeRdb
} // namespace OHOS

/*
 * Copyright (c) 2023 Huawei Device Co., Ltd.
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
#define LOG_TAG "RdbStoreManager"
#include "rdb_store_manager.h"

#include <cinttypes>
#include <sstream>

#include "logger.h"
#include "rdb_errno.h"
#include "rdb_fault_hiview_reporter.h"
#include "rdb_fault_injector.h"
#include "rdb_manager.h"
#include "rdb_radar_reporter.h"
#include "rdb_store_decorator.h"
#include "rdb_store_impl.h"
#include "rdb_time_utils.h"
#include "restricted_db_manager.h"
#include "security_policy.h"
#include "sqlite_global_config.h"
#include "sqlite_utils.h"
#include "string_utils.h"
#include "task_executor.h"

namespace OHOS {
namespace NativeRdb {
using namespace OHOS::Rdb;
using Reportor = RdbFaultHiViewReporter;
using RdbMgr = DistributedRdb::RdbManager;
// Inject-and-return guard for the open paths (GetRdbStore/GetRdb): on a hit
// the open fails before the database is touched, and GetRdbStore also
// reports the corruption code through its out parameter. Gated by the
// root-build switch (relational_store.gni): with RDB_FAULT_INJECTION_ENABLE
// undefined in user builds the guard expands to nothing and the open
// proceeds as if unconfigured.
#ifdef RDB_FAULT_INJECTION_ENABLE
#define RDB_MANAGER_OPEN_INJECT_GUARD(...) \
    if (ShouldInjectOpenError(path)) { \
        __VA_ARGS__; \
        return nullptr; \
    }
// One open decision on a short-lived injector (see ShouldInjectOpenError):
// the verdict and its budget naturally reset per open cycle.
#define RDB_MANAGER_OPEN_INJECT_VERDICT(path) RdbFaultInjector(path).ConsumeOpen()
#else
#define RDB_MANAGER_OPEN_INJECT_GUARD(...)
#define RDB_MANAGER_OPEN_INJECT_VERDICT(path) false
#endif
__attribute__((used))
const bool RdbStoreManager::regCollector_ = RdbFaultHiViewReporter::RegCollector(RdbStoreManager::Collector);
RdbStoreManager &RdbStoreManager::GetInstance()
{
    static RdbStoreManager manager;
    return manager;
}

RdbStoreManager::~RdbStoreManager()
{
    Clear();
}

RdbStoreManager::RdbStoreManager() : configCache_(BUCKET_MAX_SIZE), promiseInfoCache_(PROMISEINFO_CACHE_SIZE)
{
}

std::shared_ptr<RdbStoreImpl> RdbStoreManager::GetStoreFromCache(
    const std::string &path, const RdbStoreConfig &config, int &errCode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    std::shared_ptr<RdbStoreImpl> rdbStore = nullptr;
    auto it = storeCache_.find(path);
    if (it == storeCache_.end()) {
        // Fault-injection mock: the decorator is the default store object.
        rdbStore = std::make_shared<RdbStoreDecorator>(config);
        storeCache_[path] = rdbStore;
        return rdbStore;
    }

    rdbStore = it->second.Lock();
    if (rdbStore == nullptr) {
        rdbStore = std::make_shared<RdbStoreDecorator>(config);
        storeCache_[path] = rdbStore;
        return rdbStore;
    }

    const auto &cachedConfig = rdbStore->GetConfig();
    if (!(cachedConfig == config)) {
        auto log = RdbStoreConfig::FormatCfg(cachedConfig, config);
        LOG_WARN("Diff config! app[%{public}s:%{public}s] path[%{public}s] cfg[%{public}s]",
            config.GetBundleName().c_str(), config.GetModuleName().c_str(), SqliteUtils::Anonymous(path).c_str(),
            log.c_str());
        Reportor::ReportFault(RdbFaultDbFileEvent(RdbFaultType::FT_OPEN, E_CONFIG_INVALID_CHANGE, config, log));
        if (cachedConfig.HasVectorSecurityConflict(config) || cachedConfig.IsMemoryRdb() || config.IsMemoryRdb() ||
            config.GetVersion() >= ConfigVersion::INVALID_CONFIG_CHANGE_NOT_ALLOWED ||
            cachedConfig.GetVersion() >= ConfigVersion::INVALID_CONFIG_CHANGE_NOT_ALLOWED ||
            ((cachedConfig.GetReplicaPath() != config.GetReplicaPath() ||
            cachedConfig.GetBinlogFileSize() != config.GetBinlogFileSize()) &&
            config.GetHaMode() != HAMode::SINGLE)) {
            errCode = E_CONFIG_INVALID_CHANGE;
            rdbStore = nullptr;
            return rdbStore;
        }
        rdbStore = std::make_shared<RdbStoreDecorator>(config);
        storeCache_[path] = rdbStore;
    }
    return rdbStore;
}

// Fault-injection mock, open path in default error mode: return the
// corruption error directly without opening, repairing or rebuilding;
// the code flows through the existing corruption callback and fault
// reporting chain. The verdict macro runs a short-lived injector so the
// decision (and the open budget) is naturally per open cycle, and folds
// to an inline miss in user builds.
bool RdbStoreManager::ShouldInjectOpenError(const std::string &path)
{
    return RDB_MANAGER_OPEN_INJECT_VERDICT(path);
}

bool RdbStoreManager::IsSilentAccessibleDb(const RdbStoreConfig &config)
{
    if (config.IsLocalOnly()) {
        return false;
    }
    if (config.GetSilentAccessibleStatus() == SilentAccessibleStatus::SUPPORT) {
        return true;
    }
    return config.GetSilentAccessibleStatus() == SilentAccessibleStatus::UNKNOWN &&
        silentProxyManager_.IsSupportSilent(config.GetBundleName(), config.GetName()).second;
}

std::shared_ptr<RdbStore> RdbStoreManager::GetRdbStore(
    const RdbStoreConfig &config, int &errCode, int version, RdbOpenCallback &openCallback)
{
    std::string path;
    errCode = SqliteGlobalConfig::GetDbPath(config, path);
    if (errCode != E_OK) {
        return nullptr;
    }
    errCode = CheckConfig(config, path);
    if (errCode != E_OK) {
        return nullptr;
    }
    // Fault-injection mock, open path in default error mode (see
    // ShouldInjectOpenError).
    RDB_MANAGER_OPEN_INJECT_GUARD(errCode = E_SQLITE_CORRUPT)
    std::shared_ptr<RdbStoreImpl> rdbStore = nullptr;
    RdbStoreConfig modifyConfig = config;
    if (config.GetRoleType() == OWNER && IsConfigInvalidChanged(path, modifyConfig)) {
        errCode = E_CONFIG_INVALID_CHANGE;
        rdbStore = nullptr;
        return rdbStore;
    }
    rdbStore = GetStoreFromCache(path, modifyConfig, errCode);
    if (rdbStore == nullptr) {
        return rdbStore;
    }
    // Determine if ACL is needed based on searchable and silent accessible status
    // If silent accessible status is UNKNOWN, use proxy manager's result
    // If configured to SUPPORT, always need ACL
    // If configured to NOSUPPORT, never need ACL
    // If it is a distributeddata request, never need ACL
    // If it is a local-only database, never need ACL
    bool isSilentAccessible = IsSilentAccessibleDb(config);
    bool isNeedAcl = (RdbMgr::GetInstance().IsProxy()) && (config.GetRoleType() == OWNER) &&
                    (!config.IsLocalOnly()) && (config.IsSearchable() || isSilentAccessible);
    errCode = rdbStore->Init(version, openCallback, isNeedAcl, isSilentAccessible);
    if (errCode != E_OK) {
        if (modifyConfig.IsEncrypt() != config.IsEncrypt()) {
            rdbStore = nullptr;
            rdbStore = GetStoreFromCache(path, config, errCode);
            if (rdbStore == nullptr) {
                return rdbStore;
            }
            errCode = rdbStore->Init(version, openCallback, isNeedAcl, isSilentAccessible);
        }
        if (errCode != E_OK || rdbStore == nullptr) {
            rdbStore = nullptr;
            return rdbStore;
        }
    }

    if (!rdbStore->GetConfig().IsMemoryRdb()) {
        configCache_.Set(path, GetSyncParam(rdbStore->GetConfig()));
    }
    CheckDBVisitor(config.GetName());
    return rdbStore;
}

void RdbStoreManager::CheckDBVisitor(const std::string &storeName)
{
    auto task = [storeName]() {
        if (!RestrictedDBManager::GetInstance().IsTargetDB(storeName)) {
            return;
        }
        std::string caller = RdbMgr::GetInstance().GetSelfBundleName();
        bool isIllegalAccess = RestrictedDBManager::GetInstance().IsDbAccessOutOfBounds(caller);
        if (isIllegalAccess) {
            LOG_ERROR("database visitor:%{public}s.", caller.c_str());
            Reportor::ReportFault(RdbFaultEvent(RdbFaultType::VISITOR_FAULT, E_DFX_VISITOR_VERIFY_FAULT, caller,
                "database visitor is not target process"));
        }
    };

    auto poolTask = TaskExecutor::GetInstance().GetExecutor();
    if (poolTask != nullptr) {
        poolTask->Execute(task);
    } else {
        task();
    }
}

std::shared_ptr<RdbStore> RdbStoreManager::GetRdb(const RdbStoreConfig &config)
{
    std::string path;
    int errCode = SqliteGlobalConfig::GetDbPath(config, path);
    if (errCode != E_OK) {
        return nullptr;
    }
    // Open path in default error mode (see ShouldInjectOpenError).
    RDB_MANAGER_OPEN_INJECT_GUARD()
    std::lock_guard<std::mutex> lock(mutex_);
    std::shared_ptr<RdbStoreImpl> rdbStore = nullptr;
    auto it = storeCache_.find(path);
    if (it == storeCache_.end()) {
        return nullptr;
    }

    rdbStore = it->second.Lock();
    if (rdbStore == nullptr || rdbStore->GetInitStatus() != E_OK) {
        return nullptr;
    }
    return rdbStore;
}

bool RdbStoreManager::IsConfigInvalidChanged(const std::string &path, RdbStoreConfig &config)
{
    if (config.IsMemoryRdb()) {
        return false;
    }
    if (config.GetBundleName().empty()) {
        LOG_WARN("no bundleName");
        return false;
    }
    Param lastParam = GetSyncParam(config);
    if (!configCache_.Get(path, lastParam) && GetParamFromService(lastParam) != E_OK) {
        LOG_WARN("Not found config cache, path: %{public}s", SqliteUtils::Anonymous(path).c_str());
        return false;
    };
    configCache_.Set(path, lastParam);
    // The lastParam is possible that the same named db parameters of different paths when GetParamFromService
    if (lastParam.customDir_ != config.GetCustomDir() || lastParam.hapName_ != config.GetModuleName() ||
        lastParam.area_ != config.GetArea()) {
        std::stringstream ss;
        ss << "Diff db with the same name! customDir:" << SqliteUtils::Anonymous(lastParam.customDir_).c_str() << "->"
           << SqliteUtils::Anonymous(config.GetCustomDir()).c_str()
           << ", hapName:" << SqliteUtils::Anonymous(lastParam.hapName_).c_str() << "->"
           << SqliteUtils::Anonymous(config.GetModuleName()).c_str() << ", area:" << lastParam.area_ << "->"
           << config.GetArea();
        LOG_WARN("%{public}s", ss.str().c_str());
        Reportor::ReportFault(RdbFaultDbFileEvent(RdbFaultType::FT_OPEN, E_CONFIG_INVALID_CHANGE, config, ss.str()));
        return false;
    }
    if (config.GetSecurityLevel() != SecurityLevel::LAST &&
        static_cast<int32_t>(config.GetSecurityLevel()) < lastParam.level_) {
        LOG_WARN("Illegal change, storePath:%{public}s, securityLevel: %{public}d -> %{public}d",
            SqliteUtils::Anonymous(path).c_str(), lastParam.level_, static_cast<int32_t>(config.GetSecurityLevel()));
    }

    if (lastParam.isEncrypt_ != config.IsEncrypt()) {
        LOG_WARN("Reset encrypt, storePath %{public}s, input:%{public}d  original:%{public}d",
            SqliteUtils::Anonymous(path).c_str(), config.IsEncrypt(), lastParam.isEncrypt_);
        config.SetEncryptStatus(lastParam.isEncrypt_);
        config.SetAllowRebuild(false);
    }
    return false;
}

DistributedRdb::RdbSyncerParam RdbStoreManager::GetSyncParam(const RdbStoreConfig &config)
{
    DistributedRdb::RdbSyncerParam syncerParam;
    syncerParam.bundleName_ = config.GetBundleName();
    syncerParam.hapName_ = config.GetModuleName();
    syncerParam.storeName_ = config.GetName();
    syncerParam.customDir_ = config.GetCustomDir();
    syncerParam.area_ = config.GetArea();
    syncerParam.level_ = static_cast<int32_t>(config.GetSecurityLevel());
    syncerParam.isEncrypt_ = config.IsEncrypt();
    syncerParam.isAutoClean_ = config.GetAutoClean();
    syncerParam.isAutoCleanDevice_ = config.GetAutoCleanDevice();
    syncerParam.isSearchable_ = config.IsSearchable();
    syncerParam.dumpStackOnFileDeletion_ = config.IsDumpStackOnFileDeletionEnabled();
    syncerParam.roleType_ = config.GetRoleType();
    syncerParam.haMode_ = config.GetHaMode();
    syncerParam.tokenIds_ = config.GetPromiseInfo().tokenIds_;
    syncerParam.uids_ = config.GetPromiseInfo().uids_;
    syncerParam.user_ = config.GetPromiseInfo().user_;
    syncerParam.permissionNames_ = config.GetPromiseInfo().permissionNames_;
    syncerParam.subUser_ = config.GetSubUser();
    syncerParam.isLocalOnly_ = config.IsLocalOnly();
    syncerParam.replicaPath_ = config.GetReplicaPath();
    syncerParam.binlogFileSize_ = config.GetBinlogFileSize();
    return syncerParam;
}

int32_t RdbStoreManager::GetParamFromService(DistributedRdb::RdbSyncerParam &param)
{
    auto [err, service] = RdbMgr::GetInstance().GetRdbService(param);
    if (err == E_NOT_SUPPORT) {
        return E_ERROR;