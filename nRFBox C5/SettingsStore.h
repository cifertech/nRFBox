/* ____________________________
   This software is licensed under the MIT License:
   https://github.com/cifertech/nrfbox
   ________________________________________ */

#ifndef SETTINGS_STORE_H
#define SETTINGS_STORE_H

#include <Arduino.h>

struct AppSettings {
  bool neoPixelEnabled = true;
  uint8_t brightness = 100;
  bool autoWifiScan = false;
  bool autoBleScan = false;
  bool highlightOpenWifi = true;
  uint8_t scanRowsPerPage = 5;
};

AppSettings& settings();
void settingsLoad();
void settingsSave();
void settingsApplyRuntime();

#endif
