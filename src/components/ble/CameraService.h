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
#pragma once

#include <cstdint>
#define min // workaround: nimble's min/max macros conflict with libstdc++
#define max
#include <host/ble_gap.h>
#include <host/ble_uuid.h>
#undef max
#undef min

namespace Pinetime {
  namespace Controllers {
    class NimbleController;

    /**
     * Camera remote shutter service.
     *
     * Watch -> phone: "Shutter command" characteristic (Notify). The watch sends one
     * byte when the user taps the shutter in the Camera app; Gadgetbridge parses it
     * and triggers its camera.
     *
     * Phone -> watch: "Camera status" characteristic (Write). Gadgetbridge writes one
     * byte whenever the state of its camera activity changes, which the Camera app
     * displays on screen.
     */
    class CameraService {
    public:
      explicit CameraService(NimbleController& nimble);

      void Init();

      int OnCommand(struct ble_gatt_access_ctxt* ctxt);

      /** Send a shutter command to the connected phone. */
      void SendShutterCommand(uint8_t command);

      /** Last status reported by the phone (one of the STATUS_* values, 0 = unknown). */
      uint8_t GetStatus() const;

      /**
       * Counts every status write received from the phone, even when the value is
       * unchanged (e.g. two consecutive "picture taken" reports). The Camera app
       * compares this counter instead of the status value so that repeated,
       * identical status updates are still displayed.
       */
      uint8_t GetUpdateCount() const;

      // Shutter commands (watch -> phone)
      static constexpr uint8_t SHUTTER_TAKE_PICTURE = 0x01;
      static constexpr uint8_t SHUTTER_OPEN_CAMERA = 0x02;
      static constexpr uint8_t SHUTTER_CLOSE_CAMERA = 0x03;

      // Status values (phone -> watch)
      static constexpr uint8_t STATUS_UNKNOWN = 0x00;
      static constexpr uint8_t STATUS_CAMERA_OPEN = 0x01;
      static constexpr uint8_t STATUS_PICTURE_TAKEN = 0x02;
      static constexpr uint8_t STATUS_CAMERA_CLOSED = 0x03;
      static constexpr uint8_t STATUS_ERROR = 0x04;

    private:
      struct ble_gatt_chr_def characteristicDefinition[3];
      struct ble_gatt_svc_def serviceDefinition[2];

      uint16_t shutterHandle {};

      volatile uint8_t status {STATUS_UNKNOWN};
      volatile uint8_t updateCount {0};

      NimbleController& nimble;
    };
  }
}
