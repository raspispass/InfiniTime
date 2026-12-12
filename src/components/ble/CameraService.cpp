/*  Copyright (C) 2026

    This file is part of InfiniTime.

    InfiniTime is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published
    by the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    InfiniTime is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <https://www.gnu.org/licenses/>.
*/
#include "components/ble/CameraService.h"
#include "components/ble/NimbleController.h"
#include <FreeRTOS.h>

namespace {
  // 0006yyxx-78fc-48fe-8e23-433b3a1942d0
  constexpr ble_uuid128_t CharUuid(uint8_t x, uint8_t y) {
    return ble_uuid128_t {.u = {.type = BLE_UUID_TYPE_128},
                          .value = {0xd0, 0x42, 0x19, 0x3a, 0x3b, 0x43, 0x23, 0x8e, 0xfe, 0x48, 0xfc, 0x78, x, y, 0x06, 0x00}};
  }

  // 00060000-78fc-48fe-8e23-433b3a1942d0
  constexpr ble_uuid128_t BaseUuid() {
    return CharUuid(0x00, 0x00);
  }

  constexpr ble_uuid128_t camUuid {BaseUuid()};

  constexpr ble_uuid128_t camShutterCharUuid {CharUuid(0x01, 0x00)};
  constexpr ble_uuid128_t camStatusCharUuid {CharUuid(0x02, 0x00)};

  int CameraCallback(uint16_t /*conn_handle*/, uint16_t /*attr_handle*/, struct ble_gatt_access_ctxt* ctxt, void* arg) {
    return static_cast<Pinetime::Controllers::CameraService*>(arg)->OnCommand(ctxt);
  }
}

Pinetime::Controllers::CameraService::CameraService(Pinetime::Controllers::NimbleController& nimble) : nimble(nimble) {
  characteristicDefinition[0] = {.uuid = &camShutterCharUuid.u,
                                 .access_cb = CameraCallback,
                                 .arg = this,
                                 .flags = BLE_GATT_CHR_F_NOTIFY,
                                 .val_handle = &shutterHandle};
  characteristicDefinition[1] = {.uuid = &camStatusCharUuid.u, .access_cb = CameraCallback, .arg = this, .flags = BLE_GATT_CHR_F_WRITE};
  characteristicDefinition[2] = {0};

  serviceDefinition[0] = {.type = BLE_GATT_SVC_TYPE_PRIMARY, .uuid = &camUuid.u, .characteristics = characteristicDefinition};
  serviceDefinition[1] = {0};
}

void Pinetime::Controllers::CameraService::Init() {
  uint8_t res = 0;
  res = ble_gatts_count_cfg(serviceDefinition);
  ASSERT(res == 0);

  res = ble_gatts_add_svcs(serviceDefinition);
  ASSERT(res == 0);
}

int Pinetime::Controllers::CameraService::OnCommand(struct ble_gatt_access_ctxt* ctxt) {
  if (ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR) {
    if (ble_uuid_cmp(ctxt->chr->uuid, &camStatusCharUuid.u) == 0) {
      if (OS_MBUF_PKTLEN(ctxt->om) >= 1) {
        uint8_t value = 0;
        os_mbuf_copydata(ctxt->om, 0, 1, &value);
        switch (value) {
          case STATUS_CAMERA_OPEN:
          case STATUS_PICTURE_TAKEN:
          case STATUS_CAMERA_CLOSED:
          case STATUS_ERROR:
            status = value;
            break;
          default:
            status = STATUS_UNKNOWN;
            break;
        }
        // Count every write, even when the value is unchanged, so that the
        // Camera app notices repeated identical status reports (e.g. a second
        // "picture taken" right after the first one).
        updateCount = static_cast<uint8_t>(updateCount + 1);
      }
    }
  }
  return 0;
}

uint8_t Pinetime::Controllers::CameraService::GetStatus() const {
  return status;
}

uint8_t Pinetime::Controllers::CameraService::GetUpdateCount() const {
  return updateCount;
}

void Pinetime::Controllers::CameraService::SendShutterCommand(uint8_t command) {
  auto* om = ble_hs_mbuf_from_flat(&command, 1);

  uint16_t connectionHandle = nimble.connHandle();

  if (connectionHandle == 0 || connectionHandle == BLE_HS_CONN_HANDLE_NONE) {
    return;
  }

  ble_gattc_notify_custom(connectionHandle, shutterHandle, om);
}
