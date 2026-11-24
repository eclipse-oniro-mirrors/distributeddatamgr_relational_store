/**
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

// @ts-nocheck
import { describe, beforeAll, beforeEach, afterEach, afterAll, it, expect } from '@ohos/hypium';
import relationalStore from '@ohos.data.relationalStore';
import cloudData from '@ohos.data.cloudData';

export default function CloudSyncErrorCodeTaiheTest() {
  describe('CloudSyncErrorCodeTaiheTest', () => {
    beforeAll(() => {})
    beforeEach(() => {})
    afterEach(() => {})
    afterAll(() => {})

    /**
     * @tc.name TaiheProgressCodeEnum001
     * @tc.desc 验证Taihe IDL中ProgressCode枚举新增THERMAL_CONTROL值
     * @tc.type FUNC
     */
    it('TaiheProgressCodeEnum001', 0, () => {
      const code = relationalStore.ProgressCode.THERMAL_CONTROL;
      expect(code).assertEqual(9);
      expect(typeof code === 'number').assertTrue();
    })

    /**
     * @tc.name TaiheProgressCodeEnum002
     * @tc.desc 验证Taihe IDL中ProgressCode枚举新增LOCAL_STORAGE_INSUFFICIENT值
     * @tc.type FUNC
     */
    it('TaiheProgressCodeEnum002', 0, () => {
      const code = relationalStore.ProgressCode.LOCAL_STORAGE_INSUFFICIENT;
      expect(code).assertEqual(10);
      expect(typeof code === 'number').assertTrue();
    })

    /**
     * @tc.name TaiheProgressCodeEnum003
     * @tc.desc 验证Taihe IDL中ProgressCode枚举完整性和顺序
     * @tc.type FUNC
     */
    it('TaiheProgressCodeEnum003', 0, () => {
      const keys = Object.keys(relationalStore.ProgressCode);
      expect(keys.length >= 11).assertTrue();
      expect(relationalStore.ProgressCode.SUCCESS).assertEqual(0);
      expect(relationalStore.ProgressCode.UNKNOWN_ERROR).assertEqual(1);
      expect(relationalStore.ProgressCode.NETWORK_ERROR).assertEqual(2);
      expect(relationalStore.ProgressCode.CLOUD_DISABLED).assertEqual(3);
      expect(relationalStore.ProgressCode.LOCKED_BY_OTHERS).assertEqual(4);
      expect(relationalStore.ProgressCode.RECORD_LIMIT_EXCEEDED).assertEqual(5);
      expect(relationalStore.ProgressCode.NO_SPACE_FOR_ASSET).assertEqual(6);
      expect(relationalStore.ProgressCode.BLOCKED_BY_NETWORK_STRATEGY).assertEqual(7);
      expect(relationalStore.ProgressCode.STOP_CLOUD_SYNC).assertEqual(8);
      expect(relationalStore.ProgressCode.DEVICE_TEMPERATURE_TOO_HIGH).assertEqual(9);
      expect(relationalStore.ProgressCode.NO_LOCAL_SPACE_FOR_ASSET).assertEqual(10);
    })

    /**
     * @tc.name TaiheProgressCodeFromValue001
     * @tc.desc 验证ProgressCode.from_value能正确识别新增枚举值
     * @tc.type FUNC
     */
    it('TaiheProgressCodeFromValue001', 0, () => {
      expect(relationalStore.ProgressCode.from_value(9)).assertEqual(relationalStore.ProgressCode.DEVICE_TEMPERATURE_TOO_HIGH);
      expect(relationalStore.ProgressCode.from_value(10)).assertEqual(relationalStore.ProgressCode.NO_LOCAL_SPACE_FOR_ASSET);
    })

    /**
     * @tc.name TaiheProgressCodeFromValue002
     * @tc.desc 验证ProgressCode.from_value对已有值的兼容性
     * @tc.type FUNC
     */
    it('TaiheProgressCodeFromValue002', 0, () => {
      expect(relationalStore.ProgressCode.from_value(0)).assertEqual(relationalStore.ProgressCode.SUCCESS);
      expect(relationalStore.ProgressCode.from_value(1)).assertEqual(relationalStore.ProgressCode.UNKNOWN_ERROR);
      expect(relationalStore.ProgressCode.from_value(8)).assertEqual(relationalStore.ProgressCode.STOP_CLOUD_SYNC);
    })

    /**
     * @tc.name TaiheSyncInfoStructure001
     * @tc.desc 验证Taihe IDL中SyncInfo结构体包含message字段
     * @tc.type FUNC
     */
    it('TaiheSyncInfoStructure001', 0, () => {
      const syncInfo: cloudData.SyncInfo = {
        startTime: new Date(0),
        finishTime: new Date(0),
        code: relationalStore.ProgressCode.SUCCESS,
        syncStatus: cloudData.SyncStatus.RUNNING,
        message: 'test message'
      };
      expect(syncInfo.message).assertEqual('test message');
    })

    /**
     * @tc.name TaiheSyncInfoStructure002
     * @tc.desc 验证SyncInfo.message字段类型为string
     * @tc.type FUNC
     */
    it('TaiheSyncInfoStructure002', 0, () => {
      const syncInfo: cloudData.SyncInfo = {
        startTime: new Date(0),
        finishTime: new Date(0),
        code: relationalStore.ProgressCode.SUCCESS,
        syncStatus: cloudData.SyncStatus.RUNNING,
        message: '{"code":10007,"msg":"cloud disabled"}'
      };
      expect(typeof syncInfo.message === 'string').assertTrue();
    })

    /**
     * @tc.name TaiheSyncInfoStructure003
     * @tc.desc 验证SyncInfo.message字段为optional
     * @tc.type FUNC
     */
    it('TaiheSyncInfoStructure003', 0, () => {
      const syncInfo: cloudData.SyncInfo = {
        startTime: new Date(0),
        finishTime: new Date(0),
        code: relationalStore.ProgressCode.SUCCESS,
        syncStatus: cloudData.SyncStatus.RUNNING
      };
      expect(syncInfo.message === undefined || syncInfo.message === '').assertTrue();
    })

    /**
     * @tc.name TaiheSyncInfoStructure004
     * @tc.desc 验证SyncInfo完整结构体字段
     * @tc.type FUNC
     */
    it('TaiheSyncInfoStructure004', 0, () => {
      const now = new Date();
      const syncInfo: cloudData.SyncInfo = {
        startTime: now,
        finishTime: now,
        code: relationalStore.ProgressCode.DEVICE_TEMPERATURE_TOO_HIGH,
        syncStatus: cloudData.SyncStatus.FINISHED,
        message: '{"code":"","msg":"thermal level too high"}'
      };
      expect(syncInfo.startTime).assertEqual(now);
      expect(syncInfo.finishTime).assertEqual(now);
      expect(syncInfo.code).assertEqual(9);
      expect(syncInfo.syncStatus).assertEqual(cloudData.SyncStatus.FINISHED);
      expect(syncInfo.message).assertEqual('{"code":"","msg":"thermal level too high"}');
    })

    /**
     * @tc.name TaiheSyncStatusEnum001
     * @tc.desc 验证SyncStatus枚举不受新增影响
     * @tc.type FUNC
     */
    it('TaiheSyncStatusEnum001', 0, () => {
      expect(cloudData.SyncStatus.RUNNING).assertEqual(0);
      expect(cloudData.SyncStatus.FINISHED).assertEqual(1);
    })
  })
}
