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
#include "displayapp/screens/Camera.h"
#include "displayapp/DisplayApp.h"
#include "components/ble/CameraService.h"
#include "displayapp/InfiniTimeTheme.h"

using namespace Pinetime::Applications::Screens;

namespace {
  void event_handler(lv_obj_t* obj, lv_event_t event) {
    auto* screen = static_cast<Camera*>(obj->user_data);
    screen->OnObjectEvent(obj, event);
  }
}

Camera::Camera(Pinetime::Controllers::CameraService& cameraService) : cameraService {cameraService}, lastUpdate {0xFF} {
  imgIcon = lv_label_create(lv_scr_act(), nullptr);
  lv_obj_set_style_local_text_color(imgIcon, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, LV_COLOR_CYAN);
  lv_label_set_text_static(imgIcon, Symbols::eye);
  lv_obj_align(imgIcon, nullptr, LV_ALIGN_IN_TOP_MID, 0, 30);

  txtStatus = lv_label_create(lv_scr_act(), nullptr);
  lv_obj_set_width(txtStatus, LV_HOR_RES - 16);
  lv_label_set_align(txtStatus, LV_LABEL_ALIGN_CENTER);
  lv_label_set_text(txtStatus, "Waiting for status");
  lv_obj_align(txtStatus, nullptr, LV_ALIGN_CENTER, 0, -30);

  btnShutter = lv_btn_create(lv_scr_act(), nullptr);
  btnShutter->user_data = this;
  lv_obj_set_event_cb(btnShutter, event_handler);
  lv_obj_set_size(btnShutter, 150, 60);
  lv_obj_align(btnShutter, nullptr, LV_ALIGN_IN_BOTTOM_MID, 0, -15);
  lv_obj_set_style_local_bg_color(btnShutter, LV_BTN_PART_MAIN, LV_STATE_DEFAULT, Colors::bgAlt);
  lv_obj_set_style_local_radius(btnShutter, LV_BTN_PART_MAIN, LV_STATE_DEFAULT, 20);
  txtShutter = lv_label_create(btnShutter, nullptr);
  lv_label_set_text_static(txtShutter, "Take photo");

  taskRefresh = lv_task_create(RefreshTaskCallback, 500, LV_TASK_PRIO_MID, this);
}

Camera::~Camera() {
  lv_task_del(taskRefresh);
  lv_obj_clean(lv_scr_act());
}

void Camera::OnObjectEvent(lv_obj_t* obj, lv_event_t event) {
  if (obj == btnShutter && event == LV_EVENT_CLICKED) {
    cameraService.SendShutterCommand(Pinetime::Controllers::CameraService::SHUTTER_TAKE_PICTURE);
    lv_label_set_text(txtStatus, "Request sent...");
  }
}

void Camera::Refresh() {
  // React to every status write from the phone, not only to value changes:
  // two consecutive "picture taken" reports carry the same byte but must both
  // be displayed.
  const uint8_t update = cameraService.GetUpdateCount();
  if (update == lastUpdate) {
    return;
  }
  lastUpdate = update;

  const uint8_t status = cameraService.GetStatus();
  switch (status) {
    case Pinetime::Controllers::CameraService::STATUS_CAMERA_OPEN:
      lv_label_set_text(txtStatus, "Camera ready");
      break;
    case Pinetime::Controllers::CameraService::STATUS_PICTURE_TAKEN:
      lv_label_set_text(txtStatus, "Photo taken");
      break;
    case Pinetime::Controllers::CameraService::STATUS_CAMERA_CLOSED:
      lv_label_set_text(txtStatus, "Camera closed");
      break;
    case Pinetime::Controllers::CameraService::STATUS_ERROR:
      lv_label_set_text(txtStatus, "Error - check phone");
      break;
    default:
      lv_label_set_text(txtStatus, "Waiting for status");
      break;
  }
}
