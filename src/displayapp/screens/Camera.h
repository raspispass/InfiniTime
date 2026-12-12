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

#include <FreeRTOS.h>
#include <lvgl/src/lv_core/lv_obj.h>
#include "displayapp/screens/Screen.h"
#include "displayapp/apps/Apps.h"
#include "displayapp/Controllers.h"
#include "Symbols.h"

namespace Pinetime {
  namespace Controllers {
    class CameraService;
  }

  namespace Applications {
    namespace Screens {
      /**
       * Camera remote shutter app: one tap sends a "take picture" command to the
       * phone (via Gadgetbridge), the status line shows what the phone's camera
       * is doing.
       */
      class Camera : public Screen {
      public:
        explicit Camera(Pinetime::Controllers::CameraService& cameraService);
        ~Camera() override;

        void Refresh() override;

        void OnObjectEvent(lv_obj_t* obj, lv_event_t event);

      private:
        lv_obj_t* btnShutter;
        lv_obj_t* txtShutter;
        lv_obj_t* imgIcon;
        lv_obj_t* txtStatus;

        Pinetime::Controllers::CameraService& cameraService;

        /**
         * Number of the last status write seen from the phone (from
         * CameraService::GetUpdateCount()). Comparing the counter instead of the
         * status value makes the label update even when the phone sends the same
         * status twice (e.g. two "picture taken" reports in a row).
         */
        uint8_t lastUpdate;

        lv_task_t* taskRefresh;
      };
    }

    template <>
    struct AppTraits<Apps::Camera> {
      static constexpr Apps app = Apps::Camera;
      static constexpr const char* icon = Screens::Symbols::eye;

      static Screens::Screen* Create(AppControllers& controllers) {
        return new Screens::Camera(*controllers.cameraService);
      };

      static bool IsAvailable(Pinetime::Controllers::FS& /*filesystem*/) {
        return true;
      };
    };
  }
}
