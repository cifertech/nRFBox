/* ____________________________
   This software is licensed under the MIT License:
   https://github.com/cifertech/nrfbox
   ________________________________________ */

#ifndef setting_H
#define setting_H

#ifndef CONFIG_H
#error "Include config.h before setting.h"
#endif

#include <BLEDevice.h>
#include <U8g2lib.h>
#include <Adafruit_NeoPixel.h>
#include <EEPROM.h>
#include <RF24.h>
#include <vector>
#include <string>
#include <SD.h>
#include <Update.h>
#include <SPI.h>

void neopixelSetup();
void neopixelLoop();

void neoPixelEnsureBegun();
void neoPixelOff();
void setNeoPixelColour(const std::string& colour);

void setNeoPixelLevel(int percent, const char* colour);
void flash(int numberOfFlashes, const std::vector<std::string>& colors, const std::string& finalColour);

extern Adafruit_NeoPixel pixels;

extern bool neoPixelActive;
extern uint8_t oledBrightness;

extern RF24 RadioA;
extern RF24 RadioB;
extern RF24 RadioC;

void configureNrf(RF24 &radio);

void setRadiosNeutralState();

void setupRadioA();
void setupRadioB();
void setupRadioC();

void initAllRadios();

constexpr int UI_W = 128;
constexpr int UI_HEADER_H = 12;
constexpr int UI_FOOTER_H = 10;
constexpr int UI_FOOTER_Y = 118;
constexpr int UI_CONTENT_TOP = 14;
constexpr int UI_CONTENT_BOTTOM = 116;

void Str(uint8_t x, uint8_t y, const uint8_t* asciiArray, size_t len);
void CenteredStr(uint8_t screenWidth, uint8_t y, const uint8_t* asciiArray, size_t len, const uint8_t* font);
void drawScreenHeader(const char* title, const char* right = nullptr);
void drawScreenFooter(const char* text);
void drawOptionRow(int y, bool selected, const char* label, const char* value);
void drawListScrollbar(int first, int total, int visible);
void drawPanelFrame(int x, int y, int w, int h);
void drawContentPanel();
void drawListRow(int y, bool selected, const char* left, const char* right);
void drawDetailLine(int y, const char* label, const char* value);

void drawDetailBlock(int y, const char* label, const char* value);
void drawProgressBar(int x, int y, int w, int h, int percent);
void drawStatusBox(int y, int h, const char* title);

constexpr int UI_LOG_LINES = 5;
struct UiEventLog {
  char lines[UI_LOG_LINES][28];
  uint8_t count = 0;
  void clear();
  void push(const char* text);
  void draw(int y, int lineH = 9) const;
};

void drawPageBanner(int y, const char* label, int page1Based, int totalPages);
void drawToolbarCues(int y, bool active, const char* modeLabel);
void drawWifiListRow(int y, bool selected, const char* ssid, int rssi, int ch, bool isOpen);
void drawBleListRow(int y, bool selected, const char* name, int rssi);
void drawRssiHistory(int x, int y, int w, int h, const int8_t* hist, int len, int head, int count);
void formatChannelGhz(int rfCh, char* out, size_t outLen);
const char* channelBandHint(int rfCh);

const char* wifiChannelBand(int channel);

void drawScanAnimation(const char* title, int phase, int percent = -1);
int scanRowsPerPage();

int scanListRowPitch();

void utils();
void conf();

namespace Setting {
  void settingSetup();
  void settingLoop();
}

#endif
