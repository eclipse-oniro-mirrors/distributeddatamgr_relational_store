/*
 * Copyright (c) 2021 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
#include "kvstore_client_death_observer.h"
#include "log_print.h"

namespace OHOS {
namespace DistributedKv {
KvStoreClientDeathObserver::KvStoreClientDeathObserver()
{
    ZLOGI("This client death observer");
}

KvStoreClientDeathObserver::~KvStoreClientDeathObserver()
{
    ZLOGI("Destructor this client death observer");
}
}  // namespace DistributedKv
}  // namespace OHOS
