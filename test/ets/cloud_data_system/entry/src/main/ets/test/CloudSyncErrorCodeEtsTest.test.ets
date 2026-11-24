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

import { describe, beforeAll, beforeEach, afterEach, afterAll, it, expect } from '@ohos/hypium';
import relationalStore from '@ohos.data.relationalStore';
import cloudData from '@ohos.data.cloudData';

export default function CloudSyncErrorCodeEtsTest() {
  describe('CloudSyncErrorCodeEtsTest', () => {
    beforeAll(() => {})
    beforeEach(() => {})
    afterEach(() => {})
    afterAll(() => {})

    /**
     * @tc.name ProgressCodeThermalControl001
     * @tc.desc 验证ProgressCode.DEVICE_TEMPERATURE_TOO_HIGH枚举值存在且为10
     * @tc.type FUNC
     */
    it('ProgressCodeThermalControl001', 0, () => {
      expect(relationalStore.ProgressCode.DEVICE_TEMPERATURE_TOO_HIGH).assertEqual(10);
    })

    /**
     * @tc.name ProgressCodeLocalStorageInsufficient001
     * @tc.desc 验证ProgressCode.NO_LOCAL_SPACE_FOR_ASSET枚举值存在且为9
     * @tc.type FUNC
     */
    it('ProgressCodeLocalStorageInsufficient001', 0, () => {
      expect(relationalStore.ProgressCode.NO_LOCAL_SPACE_FOR_ASSET).assertEqual(9);
    })

    /**
     * @tc.name ProgressCodeExistingValues001
     * @tc.desc 验证已有枚举值不受新增影响
     * @tc.type FUNC
     */
    it('ProgressCodeExistingValues001', 0, () => {
      expect(relationalStore.ProgressCode.SUCCESS).assertEqual(0);
      expect(relationalStore.ProgressCode.UNKNOWN_ERROR).assertEqual(1);
      expect(relationalStore.ProgressCode.NETWORK_ERROR).assertEqual(2);
      expect(relationalStore.ProgressCode.CLOUD_DISABLED).assertEqual(3);
      expect(relationalStore.ProgressCode.LOCKED_BY_OTHERS).assertEqual(4);
      expect(relationalStore.ProgressCode.RECORD_LIMIT_EXCEEDED).assertEqual(5);
      expect(relationalStore.ProgressCode.NO_SPACE_FOR_ASSET).assertEqual(6);
      expect(relationalStore.ProgressCode.BLOCKED_BY_NETWORK_STRATEGY).assertEqual(7);
      expect(relationalStore.ProgressCode.STOP_CLOUD_SYNC).assertEqual(8);
    })

    /**
     * @tc.name ProgressCodeThermalControlSwitch001
     * @tc.desc 验证应用层可通过ProgressCode.DEVICE_TEMPERATURE_TOO_HIGH判断温控停止
     * @tc.type FUNC
     */
    it('ProgressCodeThermalControlSwitch001', 0, () => {
      const code = relationalStore.ProgressCode.DEVICE_TEMPERATURE_TOO_HIGH;
      let result = '';
      switch (code) {
        case relationalStore.ProgressCode.DEVICE_TEMPERATURE_TOO_HIGH:
          result = 'thermal stopped';
          break;
        default:
          result = 'other';
          break;
      }
      expect(result).assertEqual('thermal stopped');
    })

    /**
     * @tc.name ProgressCodeLocalStorageSwitch001
     * @tc.desc 验证应用层可通过ProgressCode.NO_LOCAL_SPACE_FOR_ASSET判断空间不足
     * @tc.type FUNC
     */
    it('ProgressCodeLocalStorageSwitch001', 0, () => {
      const code = relationalStore.ProgressCode.NO_LOCAL_SPACE_FOR_ASSET;
      let result = '';
      switch (code) {
        case relationalStore.ProgressCode.NO_LOCAL_SPACE_FOR_ASSET:
          result = 'storage insufficient';
          break;
        default:
          result = 'other';
          break;
      }
      expect(result).assertEqual('storage insufficient');
    })

    /**
     * @tc.name SyncInfoMessageField001
     * @tc.desc 验证SyncInfo结构体包含message字段且默认为空字符串
     * @tc.type FUNC
     */
    it('SyncInfoMessageField001', 0, () => {
      const syncInfo: cloudData.SyncInfo = {
        startTime: new Date(0),
        finishTime: new Date(0),
        code: relationalStore.ProgressCode.SUCCESS,
        syncStatus: cloudData.SyncStatus.FINISHED,
        message: ''
      };
      expect(syncInfo.message).assertEqual('');
    })

    /**
     * @tc.name SyncInfoMessageField002
     * @tc.desc 验证SyncInfo.message可设置JSON字符串
     * @tc.type FUNC
     */
    it('SyncInfoMessageField002', 0, () => {
      const jsonMsg = '{"code":10007,"msg":"cloud disabled"}';
      const syncInfo: cloudData.SyncInfo = {
        startTime: new Date(0),
        finishTime: new Date(0),
        code: relationalStore.ProgressCode.CLOUD_DISABLED,
        syncStatus: cloudData.SyncStatus.FINISHED,
        message: jsonMsg
      };
      expect(syncInfo.message).assertEqual(jsonMsg);

      const parsed = JSON.parse(syncInfo.message);
      expect(parsed.code).assertEqual(10007);
      expect(parsed.msg).assertEqual('cloud disabled');
    })

    /**
     * @tc.name SyncInfoMessageField003
     * @tc.desc 验证SyncInfo.message为optional字段，不设置时不报错
     * @tc.type FUNC
     */
    it('SyncInfoMessageField003', 0, () => {
      const syncInfo: cloudData.SyncInfo = {
        startTime: new Date(0),
        finishTime: new Date(0),
        code: relationalStore.ProgressCode.SUCCESS,
        syncStatus: cloudData.SyncStatus.FINISHED
      };
      expect(syncInfo.message === undefined || syncInfo.message === '').assertTrue();
    })

    /**
     * @tc.name SyncInfoMessageThermalControl001
     * @tc.desc 验证温控场景下SyncInfo.code和message配合使用
     * @tc.type FUNC
     */
    it('SyncInfoMessageThermalControl001', 0, () => {
      const syncInfo: cloudData.SyncInfo = {
        startTime: new Date(0),
        finishTime: new Date(0),
        code: relationalStore.ProgressCode.DEVICE_TEMPERATURE_TOO_HIGH,
        syncStatus: cloudData.SyncStatus.FINISHED,
        message: '{"code":"","msg":"thermal level too high, auto sync stopped"}'
      };
      expect(syncInfo.code).assertEqual(relationalStore.ProgressCode.DEVICE_TEMPERATURE_TOO_HIGH);

      const detail = JSON.parse(syncInfo.message);
      expect(detail.code).assertEqual('');
      expect(detail.msg).assertEqual('thermal level too high, auto sync stopped');
    })

    /**
     * @tc.name SyncInfoMessageLocalStorage001
     * @tc.desc 验证空间不足场景下SyncInfo.code和message配合使用
     * @tc.type FUNC
     */
    it('SyncInfoMessageLocalStorage001', 0, () => {
      const syncInfo: cloudData.SyncInfo = {
        startTime: new Date(0),
        finishTime: new Date(0),
        code: relationalStore.ProgressCode.NO_LOCAL_SPACE_FOR_ASSET,
        syncStatus: cloudData.SyncStatus.FINISHED,
        message: '{"code":"","msg":"local storage insufficient"}'
      };
      expect(syncInfo.code).assertEqual(relationalStore.ProgressCode.NO_LOCAL_SPACE_FOR_ASSET);

      const detail = JSON.parse(syncInfo.message);
      expect(detail.code).assertEqual('');
      expect(detail.msg).assertEqual('local storage insufficient');
    })

    /**
     * @tc.name SyncInfoMessageUnknownError001
     * @tc.desc 验证不可知错误码场景下SyncInfo.code为UNKNOWN_ERROR，message含详细错误码
     * @tc.type FUNC
     */
    it('SyncInfoMessageUnknownError001', 0, () => {
      const syncInfo: cloudData.SyncInfo = {
        startTime: new Date(0),
        finishTime: new Date(0),
        code: relationalStore.ProgressCode.UNKNOWN_ERROR,
        syncStatus: cloudData.SyncStatus.FINISHED,
        message: '{"code":10003,"msg":"user not verified"}'
      };
      expect(syncInfo.code).assertEqual(relationalStore.ProgressCode.UNKNOWN_ERROR);

      const detail = JSON.parse(syncInfo.message);
      expect(detail.code).assertEqual(10003);
      expect(detail.msg).assertEqual('user not verified');
    })

    /**
     * @tc.name SyncInfoMessageEmpty001
     * @tc.desc 验证message为空字符串时应用层不报错
     * @tc.type FUNC
     */
    it('SyncInfoMessageEmpty001', 0, () => {
      const syncInfo: cloudData.SyncInfo = {
        startTime: new Date(0),
        finishTime: new Date(0),
        code: relationalStore.ProgressCode.SUCCESS,
        syncStatus: cloudData.SyncStatus.FINISHED,
        message: ''
      };
      expect(syncInfo.message).assertEqual('');
      expect(syncInfo.code).assertEqual(relationalStore.ProgressCode.SUCCESS);
    })

    /**
     * @tc.name SyncInfoMessageDetailCodeZero001
     * @tc.desc 验证message中code为空字符串（单一原因场景）
     * @tc.type FUNC
     */
    it('SyncInfoMessageDetailCodeZero001', 0, () => {
      const syncInfo: cloudData.SyncInfo = {
        startTime: new Date(0),
        finishTime: new Date(0),
        code: relationalStore.ProgressCode.DEVICE_TEMPERATURE_TOO_HIGH,
        syncStatus: cloudData.SyncStatus.FINISHED,
        message: '{"code":"","msg":"thermal level too high"}'
      };
      const detail = JSON.parse(syncInfo.message);
      expect(detail.code).assertEqual('');
      expect(detail.msg).assertEqual('thermal level too high');
    })

    /**
     * @tc.name SyncInfoMessageNonJson001
     * @tc.desc 验证message为非JSON字符串时不影响code判断
     * @tc.type FUNC
     */
    it('SyncInfoMessageNonJson001', 0, () => {
      const syncInfo: cloudData.SyncInfo = {
        startTime: new Date(0),
        finishTime: new Date(0),
        code: relationalStore.ProgressCode.CLOUD_DISABLED,
        syncStatus: cloudData.SyncStatus.FINISHED,
        message: 'cloud not enabled'
      };
      expect(syncInfo.code).assertEqual(relationalStore.ProgressCode.CLOUD_DISABLED);
      expect(syncInfo.message).assertEqual('cloud not enabled');
    })

    /**
     * @tc.name ProgressCodeAllValues001
     * @tc.desc 验证ProgressCode所有枚举值与预期一致
     * @tc.type FUNC
     */
    it('ProgressCodeAllValues001', 0, () => {
      expect(relationalStore.ProgressCode.SUCCESS).assertEqual(0);
      expect(relationalStore.ProgressCode.UNKNOWN_ERROR).assertEqual(1);
      expect(relationalStore.ProgressCode.NETWORK_ERROR).assertEqual(2);
      expect(relationalStore.ProgressCode.CLOUD_DISABLED).assertEqual(3);
      expect(relationalStore.ProgressCode.LOCKED_BY_OTHERS).assertEqual(4);
      expect(relationalStore.ProgressCode.RECORD_LIMIT_EXCEEDED).assertEqual(5);
      expect(relationalStore.ProgressCode.NO_SPACE_FOR_ASSET).assertEqual(6);
      expect(relationalStore.ProgressCode.BLOCKED_BY_NETWORK_STRATEGY).assertEqual(7);
      expect(relationalStore.ProgressCode.STOP_CLOUD_SYNC).assertEqual(8);
      expect(relationalStore.ProgressCode.DEVICE_TEMPERATURE_TOO_HIGH).assertEqual(10);
      expect(relationalStore.ProgressCode.NO_LOCAL_SPACE_FOR_ASSET).assertEqual(9);
    })
  })
}
