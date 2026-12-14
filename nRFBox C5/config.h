/* ____________________________
   This software is licensed under the MIT License:
   https://github.com/cifertech/nrfbox
   ________________________________________ */

#ifndef CONFIG_H
#define CONFIG_H

// ESP32-C5 + ST7789 240x240. One SPI bus, separate chip selects.
// GPIO13/GPIO14 are native USB. GPIO15 is a menu button (needs non-PSRAM N4/N16).
// TFT reset follows EN.
//
// Backlight: SI2302 N-MOSFET low-side switch, gate on GPIO28.
//   LED+ → panel BL anode / resistor → BL cathode → SI2302 drain
//   SI2302 source → GND, gate ← GPIO28 (gate resistor + pulldown recommended)
//   Gate HIGH = MOSFET ON = brighter. PWM duty 0..255 from Settings.

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define FIRMWARE_FILE "/firmware.bin"

#define NRF_SPI_SCK         6
#define NRF_SPI_MOSI        8
#define NRF_SPI_MISO        9

#define TFT_SCK             NRF_SPI_SCK
#define TFT_MOSI            NRF_SPI_MOSI
#define TFT_CS              10
#define TFT_DC              11
#define TFT_RST             -1
#define TFT_BL_PIN          28      // SI2302 gate (PWM)
#define TFT_BL_ACTIVE_HIGH  1       // 1 = higher duty → brighter (N-MOSFET low-side)

// Button roles: Up, Down, Left, Right, Select, Exit.
#define BUTTON_UP_PIN       15
#define BUTTON_DOWN_PIN     12
#define BTN_PIN_LEFT        5
#define BTN_PIN_RIGHT       0
#define BUTTON_SELECT_PIN   7
#define BUTTON_EXIT_PIN     1

// NRF24L01 #1, #2, #3.
#define NRF_CE_PIN_A        2
#define NRF_CSN_PIN_A       3
#define NRF_CE_PIN_B        27
#define NRF_CSN_PIN_B       25
#define NRF_CE_PIN_C        26
#define NRF_CSN_PIN_C       4

#define NEOPIXEL_PIN        24
#define NEOPIXEL_COUNT      5
#define SD_CS_PIN           23

// Common dependencies
#include "display.h"
#include "setting.h"
#include <Arduino.h>
#include <U8g2lib.h>
#include <SPI.h>
#include <Adafruit_NeoPixel.h>
#include <EEPROM.h>
#include <Preferences.h>
#include <vector>
#include <string>
#include <SD.h>
#include <Update.h>

// Defined in neopixel.cpp so the sketch has a single instance.

// BLE-specific dependencies
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>

// nRF24-specific dependencies
#include <nRF24L01.h>
#include <RF24.h>

// WiFi-specific dependencies
#include <WiFi.h>
#include <esp_wifi.h>
#include <esp_wifi_types.h>
#include <esp_system.h>
#include <esp_event.h>
#include <nvs_flash.h>
#include <string>

// ESP-specific configurations
#include <esp_bt.h>
#include <esp_wifi.h>

// External declarations
extern Adafruit_NeoPixel pixels;
extern int current_screen;

// GPIO1 leaves the current tool and returns to the home menu (edge-triggered).
inline bool buttonExitPressed() {
  if (!uiButtonEdge(BUTTON_EXIT_PIN, 220)) return false;
  current_screen = 0;
  return true;
}

// BLE-related namespaces
namespace BleJammer {
  void blejammerSetup();
  void blejammerLoop();
}

namespace BleScan {
  void blescanSetup();
  void blescanLoop();
}

namespace SourApple {
  void sourappleSetup();
  void sourappleLoop();
}

namespace Spoofer {
  void spooferSetup();
  void spooferLoop();
}

// nRF24-related namespaces
namespace Analyzer {
  void analyzerSetup();
  void analyzerLoop();
}

namespace ProtoKill {
  void blackoutSetup();
  void blackoutLoop();
}

namespace Scanner {
  void scannerSetup();
  void scannerLoop();
}

namespace Jammer {
  void jammerSetup();
  void jammerLoop();
}

// WiFi-related namespaces
namespace WifiScan {
  void wifiscanSetup();
  void wifiscanLoop();
}

// Shared WiFi scan cache for Deauther and other tools.
namespace WifiScanCache {
  bool valid();
  int count();
  bool loadApList(wifi_ap_record_t** ap_list, int* network_count);
  void storeFromArduinoScan();
  void invalidate();
}

namespace Deauther {
  void deautherSetup();
  void deautherLoop();
}

namespace PacketMonitor {
  void ptmSetup();
  void ptmLoop();
  void ptmTeardown();  // idempotent; safe on any exit path
}

namespace DeauthDetect {
  void deauthdetectSetup();
  void deauthdetectLoop();
  void deauthdetectTeardown();  // idempotent; safe on any exit path
}

#endif // CONFIG_H
