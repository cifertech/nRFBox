/* ____________________________
   This software is licensed under the MIT License:
   https://github.com/cifertech/nrfbox
   ________________________________________ */

#include "config.h"
#include "graphics.h"
#include "setting.h"
#include "SettingsStore.h"

extern uint8_t oledBrightness;

const int NUM_ITEMS = 14;
const int MAX_ITEM_LENGTH = 20;

const unsigned char* bitmap_icons[NUM_ITEMS] = {
  bitmap_icon_scanner, bitmap_icon_analyzer, bitmap_icon_jammer, bitmap_icon_kill,
  bitmap_icon_ble_jammer, bitmap_icon_spoofer, bitmap_icon_apple, bitmap_icon_ble,
  bitmap_icon_wifi, bitmap_icon_graph, bitmap_icon_eye2, bitmap_icon_wifi_jammer,
  bitmap_icon_about, bitmap_icon_setting
};

char menu_items[NUM_ITEMS][MAX_ITEM_LENGTH] = {
  "Scanner", "Analyzer", "WLAN Jammer", "Proto Kill", "BLE Jammer",
  "BLE Spoofer", "Sour Apple", "BLE Scan", "WiFi Scan",
  "Packet Mon", "Deauth Det", "Deauther", "About", "Setting"
};

void (*menu_functions[NUM_ITEMS])() = {
  Scanner::scannerSetup, Analyzer::analyzerSetup, Jammer::jammerSetup,
  ProtoKill::blackoutSetup, BleJammer::blejammerSetup, Spoofer::spooferSetup,
  SourApple::sourappleSetup, BleScan::blescanSetup, WifiScan::wifiscanSetup,
  PacketMonitor::ptmSetup, DeauthDetect::deauthdetectSetup, Deauther::deautherSetup,
  utils, Setting::settingSetup
};

void (*menu_loop_functions[NUM_ITEMS])() = {
  Scanner::scannerLoop, Analyzer::analyzerLoop, Jammer::jammerLoop,
  ProtoKill::blackoutLoop, BleJammer::blejammerLoop, Spoofer::spooferLoop,
  SourApple::sourappleLoop, BleScan::blescanLoop, WifiScan::wifiscanLoop,
  PacketMonitor::ptmLoop, DeauthDetect::deauthdetectLoop, Deauther::deautherLoop,
  nullptr, Setting::settingLoop
};

int item_selected = 0;
int current_screen = 0;
unsigned long last_button_time = 0;
const unsigned long DEBOUNCE_DELAY = 150;

void drawMenu() {
  u8g2.clearBuffer();
  if (current_screen != 0) return;

  uiResetChrome();

  const int screen_w = 128;
  const int header_h = UI_HEADER_H;
  const int footer_y = UI_FOOTER_Y;
  const int icons_per_row = 4;
  const int rows = (NUM_ITEMS + icons_per_row - 1) / icons_per_row;
  const int icon_sz = 16;
  const int bracket_pad = 5;

  const int area_top = header_h + 2 + bracket_pad;
  const int area_bottom = footer_y - 2 - bracket_pad;
  const int area_h = area_bottom - area_top;
  const int col_w = screen_w / icons_per_row;
  const int row_h = area_h / rows;

  char versionStr[16];
  for (size_t i = 0; i < sizeof(txt_v); i++) {
    versionStr[i] = (char)txt_v[i];
  }
  versionStr[sizeof(txt_v)] = '\0';
  char titleBuf[20];
  size_t titleLen = sizeof(txt_n);
  if (titleLen >= sizeof(titleBuf)) titleLen = sizeof(titleBuf) - 1;
  for (size_t i = 0; i < titleLen; i++) {
    titleBuf[i] = (char)txt_n[i];
  }
  titleBuf[titleLen] = '\0';
  uiSetHeader(titleBuf, versionStr);

  u8g2.setDrawColor(0);
  u8g2.drawBox(0, 0, screen_w, header_h + 1);
  u8g2.drawBox(0, footer_y - 1, screen_w, UI_FOOTER_H + 1);
  u8g2.setDrawColor(1);

  for (int i = 0; i < NUM_ITEMS; i++) {
    int col = i % icons_per_row;
    int row = i / icons_per_row;
    int x = col * col_w + (col_w - icon_sz) / 2;
    int y = area_top + row * row_h + (row_h - icon_sz) / 2;

    u8g2.drawXBMP(x, y, icon_sz, icon_sz, bitmap_icons[i]);
    if (i == item_selected) {

      uiSetSelection(x - bracket_pad, y - bracket_pad,
                     icon_sz + bracket_pad * 2, icon_sz + bracket_pad * 2);
    }
  }

  uiSetFooter(menu_items[item_selected]);

  displayFlush();
  setRadiosNeutralState();
}

void setup() {
  Serial.begin(115200);
  radioSpiBegin(10000000);
  neopixelSetup();
  initAllRadios();
  EEPROM.begin(512);
  settingsLoad();
  settingsApplyRuntime();
  displayBegin();
  displaySetBrightness(oledBrightness);

  displaySkullLoading(100, UI_ACCENT, 2);
  conf();
  uiButtonsBegin();
  drawMenu();
}

void loop() {
  if (current_screen == 0) {
    const int icons_per_row = 4;

    if (uiButtonEdge(BTN_PIN_LEFT, DEBOUNCE_DELAY)) {
      item_selected = max(0, item_selected - 1);
      drawMenu();
    }
    if (uiButtonEdge(BTN_PIN_RIGHT, DEBOUNCE_DELAY)) {
      item_selected = min(NUM_ITEMS - 1, item_selected + 1);
      drawMenu();
    }
    if (uiButtonEdge(BUTTON_UP_PIN, DEBOUNCE_DELAY)) {
      item_selected = max(0, item_selected - icons_per_row);
      drawMenu();
    }
    if (uiButtonEdge(BUTTON_DOWN_PIN, DEBOUNCE_DELAY)) {
      item_selected = min(NUM_ITEMS - 1, item_selected + icons_per_row);
      drawMenu();
    }
    if (uiButtonEdge(BUTTON_SELECT_PIN, DEBOUNCE_DELAY)) {
      current_screen = 1;

      uiButtonsBegin();
      menu_functions[item_selected]();

      while (current_screen == 1) {
        if (menu_loop_functions[item_selected]) {
          menu_loop_functions[item_selected]();
        }
        if (uiButtonEdge(BUTTON_EXIT_PIN, DEBOUNCE_DELAY) || current_screen == 0) {
          current_screen = 0;
          break;
        }
      }

      if (menu_loop_functions[item_selected] == PacketMonitor::ptmLoop) {
        PacketMonitor::ptmTeardown();
      } else if (menu_loop_functions[item_selected] == DeauthDetect::deauthdetectLoop) {
        DeauthDetect::deauthdetectTeardown();
      } else if (menu_loop_functions[item_selected] == Jammer::jammerLoop) {
        setRadiosNeutralState();
      } else if (menu_loop_functions[item_selected] == ProtoKill::blackoutLoop) {
        setRadiosNeutralState();
      } else if (menu_loop_functions[item_selected] == BleJammer::blejammerLoop) {
        setRadiosNeutralState();
      }
      uiButtonsBegin();
      neoPixelOff();
      drawMenu();
    }
  }
}
