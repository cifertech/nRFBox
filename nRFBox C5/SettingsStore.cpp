/* ____________________________
   This software is licensed under the MIT License:
   https://github.com/cifertech/nrfbox
   ________________________________________ */

#include "SettingsStore.h"
#include "config.h"
#include <Preferences.h>

static AppSettings g_settings;
static Preferences g_prefs;
static bool g_loaded = false;

AppSettings& settings() {
  return g_settings;
}

void settingsLoad() {
  if (g_loaded) return;
  g_prefs.begin("nrfbox", true);
  g_settings.neoPixelEnabled = g_prefs.getBool("neo", true);
  g_settings.brightness = g_prefs.getUChar("bright", 100);
  g_settings.autoWifiScan = g_prefs.getBool("awifi", false);
  g_settings.autoBleScan = g_prefs.getBool("able", false);
  g_settings.highlightOpenWifi = g_prefs.getBool("openHi", true);
  g_settings.scanRowsPerPage = g_prefs.getUChar("rows", 5);
  g_prefs.end();

  if (g_settings.brightness > 255) g_settings.brightness = 100;
  if (g_settings.scanRowsPerPage < 4) g_settings.scanRowsPerPage = 4;
  if (g_settings.scanRowsPerPage > 6) g_settings.scanRowsPerPage = 6;

  neoPixelActive = g_settings.neoPixelEnabled;
  oledBrightness = g_settings.brightness;
  g_loaded = true;
}

void settingsSave() {
  g_settings.neoPixelEnabled = neoPixelActive;
  g_settings.brightness = oledBrightness;
  g_prefs.begin("nrfbox", false);
  g_prefs.putBool("neo", g_settings.neoPixelEnabled);
  g_prefs.putUChar("bright", g_settings.brightness);
  g_prefs.putBool("awifi", g_settings.autoWifiScan);
  g_prefs.putBool("able", g_settings.autoBleScan);
  g_prefs.putBool("openHi", g_settings.highlightOpenWifi);
  g_prefs.putUChar("rows", g_settings.scanRowsPerPage);
  g_prefs.end();
}

void settingsApplyRuntime() {
  neoPixelActive = g_settings.neoPixelEnabled;
  oledBrightness = g_settings.brightness;
  displaySetBrightness(oledBrightness);
}
