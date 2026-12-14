/* ____________________________
   This software is licensed under the MIT License:
   https://github.com/cifertech/nrfbox
   ________________________________________ */

#include "config.h"
#include "graphics.h"
#include "setting.h"
#include "SettingsStore.h"
#include <string.h>
#include <stdio.h>

bool neoPixelActive = true;
uint8_t oledBrightness = 100;

RF24 RadioA(NRF_CE_PIN_A, NRF_CSN_PIN_A);
RF24 RadioB(NRF_CE_PIN_B, NRF_CSN_PIN_B);
RF24 RadioC(NRF_CE_PIN_C, NRF_CSN_PIN_C);

void setRadiosNeutralState() {
  RadioA.stopListening();
  RadioA.setAutoAck(false);
  RadioA.setRetries(0, 0);
  RadioA.powerDown();
  digitalWrite(NRF_CE_PIN_A, LOW);

  RadioB.stopListening();
  RadioB.setAutoAck(false);
  RadioB.setRetries(0, 0);
  RadioB.powerDown();
  digitalWrite(NRF_CE_PIN_B, LOW);

  RadioC.stopListening();
  RadioC.setAutoAck(false);
  RadioC.setRetries(0, 0);
  RadioC.powerDown();
  digitalWrite(NRF_CE_PIN_C, LOW);
}

void configureNrf(RF24 &radio) {
  claimRadioSpi();
  radio.begin();
  radio.setAutoAck(false);
  radio.stopListening();
  radio.setRetries(0, 0);
  radio.setPALevel(RF24_PA_MAX, true);
  radio.setDataRate(RF24_2MBPS);
  radio.setCRCLength(RF24_CRC_DISABLED);
}

void setupRadioA() {
  configureNrf(RadioA);
}

void setupRadioB() {
  configureNrf(RadioB);
}

void setupRadioC() {
  configureNrf(RadioC);
}

void initAllRadios() {
  setupRadioA();
  setupRadioB();
  setupRadioC();
}

void Str(uint8_t x, uint8_t y, const uint8_t* asciiArray, size_t len) {
  char buf[64];
  for (size_t i = 0; i < len && i < sizeof(buf) - 1; i++) {
    buf[i] = (char)asciiArray[i];
  }
  buf[len] = '\0';

  u8g2.drawStr(x, y, buf);
}

void drawScreenHeader(const char* title, const char* right) {
  uiSetHeader(title, right);

  u8g2.setDrawColor(0);
  u8g2.drawBox(0, 0, UI_W, UI_HEADER_H + 1);
  u8g2.setDrawColor(1);
}

void drawListScrollbar(int first, int total, int visible) {
  if (total <= visible) return;
  int top = UI_CONTENT_TOP + 2;
  int track = UI_CONTENT_BOTTOM - UI_CONTENT_TOP - 4;
  int thumb = visible * track / total;
  if (thumb < 8) thumb = 8;
  int maxFirst = total - visible;
  int y = top;
  if (maxFirst > 0) y = top + first * (track - thumb) / maxFirst;
  u8g2.drawVLine(125, top, track);
  u8g2.drawBox(124, y, 3, thumb);
}

void drawScreenFooter(const char* text) {
  uiSetFooter(text);

  u8g2.setDrawColor(0);
  u8g2.drawBox(0, UI_FOOTER_Y - 1, UI_W, 128 - UI_FOOTER_Y + 1);
  u8g2.setDrawColor(1);
}

void drawPanelFrame(int x, int y, int w, int h) {
  u8g2.drawFrame(x, y, w, h);
}

void drawContentPanel() {

}

void drawListRow(int y, bool selected, const char* left, const char* right) {
  u8g2.setFont(u8g2_font_5x7_tf);
  if (selected) {
    u8g2.drawBox(2, y - 8, 120, 11);
    u8g2.setDrawColor(0);
  }
  u8g2.drawStr(6, y, left);
  if (right != nullptr && right[0] != '\0') {
    int rightWidth = u8g2.getUTF8Width(right);
    u8g2.drawStr(120 - rightWidth, y, right);
  }
  u8g2.setDrawColor(1);
}

void drawDetailLine(int y, const char* label, const char* value) {
  u8g2.setFont(u8g2_font_5x7_tf);
  u8g2.drawStr(6, y, label);

  const int valueX = 44;
  const int valueMaxW = UI_W - valueX - 4;
  char buf[36];
  strncpy(buf, value ? value : "", sizeof(buf) - 1);
  buf[sizeof(buf) - 1] = '\0';


  while (buf[0] != '\0' && u8g2.getUTF8Width(buf) > valueMaxW) {
    size_t n = strlen(buf);
    if (n <= 2) {
      buf[0] = '\0';
      break;
    }
    buf[n - 1] = '\0';
    if (n >= 3) {
      buf[n - 2] = '.';
      buf[n - 3] = '.';
    }
  }

  int valueWidth = u8g2.getUTF8Width(buf);
  if (valueWidth <= valueMaxW) {
    u8g2.drawStr(UI_W - valueWidth - 4, y, buf);
  } else {
    u8g2.drawStr(valueX, y, buf);
  }
}

void drawDetailBlock(int y, const char* label, const char* value) {
  u8g2.setFont(u8g2_font_5x7_tf);
  u8g2.drawStr(6, y, label ? label : "");

  char buf[36];
  strncpy(buf, value ? value : "", sizeof(buf) - 1);
  buf[sizeof(buf) - 1] = '\0';

  const int maxW = UI_W - 12;
  u8g2.setFont(u8g2_font_5x7_tf);
  while (buf[0] != '\0' && u8g2.getUTF8Width(buf) > maxW) {
    size_t n = strlen(buf);
    if (n <= 2) {
      buf[0] = '\0';
      break;
    }
    buf[n - 1] = '\0';
    if (n >= 3) {
      buf[n - 2] = '.';
      buf[n - 3] = '.';
    }
  }
  u8g2.drawStr(6, y + 10, buf);
}

void drawProgressBar(int x, int y, int w, int h, int percent) {
  if (percent < 0) percent = 0;
  if (percent > 100) percent = 100;
  uiSetProgress(x, y, w, h, percent, UI_ACCENT);
}

void drawStatusBox(int y, int h, const char* title) {
  (void)h;
  u8g2.setFont(u8g2_font_5x7_tf);
  u8g2.drawStr(6, y + 8, title);
}

void drawOptionRow(int y, bool selected, const char* label, const char* value) {
  u8g2.setFont(u8g2_font_6x10_tf);
  if (selected) {
    u8g2.drawBox(2, y - 10, UI_W - 4, 13);
    u8g2.setDrawColor(0);
  }
  u8g2.drawStr(8, y, label);
  int valueWidth = u8g2.getUTF8Width(value);
  u8g2.drawStr(UI_W - valueWidth - 6, y, value);
  u8g2.setDrawColor(1);
}

void UiEventLog::clear() {
  count = 0;
  for (int i = 0; i < UI_LOG_LINES; i++) lines[i][0] = '\0';
}

void UiEventLog::push(const char* text) {
  if (count >= UI_LOG_LINES) {
    for (int i = 0; i < UI_LOG_LINES - 1; i++) {
      strncpy(lines[i], lines[i + 1], sizeof(lines[i]) - 1);
      lines[i][sizeof(lines[i]) - 1] = '\0';
    }
    count = UI_LOG_LINES - 1;
  }
  strncpy(lines[count], text ? text : "", sizeof(lines[count]) - 1);
  lines[count][sizeof(lines[count]) - 1] = '\0';
  count++;
}

void UiEventLog::draw(int y, int lineH) const {
  u8g2.setFont(u8g2_font_5x7_tf);
  for (uint8_t i = 0; i < count; i++) {
    u8g2.drawStr(4, y + (int)i * lineH, lines[i]);
  }
}

void drawPageBanner(int y, const char* label, int page1Based, int totalPages) {
  u8g2.setFont(u8g2_font_5x7_tf);
  u8g2.drawStr(4, y, label);
  char pageBuf[16];
  if (totalPages < 1) totalPages = 1;
  snprintf(pageBuf, sizeof(pageBuf), "%d/%d", page1Based, totalPages);
  int w = u8g2.getUTF8Width(pageBuf);
  u8g2.drawStr(UI_W - w - 4, y, pageBuf);
}

void drawToolbarCues(int y, bool active, const char* modeLabel) {
  u8g2.setFont(u8g2_font_5x7_tf);
  u8g2.drawBox(2, y - 8, UI_W - 4, 11);
  u8g2.setDrawColor(0);
  char left[20];
  snprintf(left, sizeof(left), "[%s]", active ? "ON" : "OFF");
  u8g2.drawStr(6, y, left);
  if (modeLabel && modeLabel[0]) {
    char mid[28];
    snprintf(mid, sizeof(mid), "MODE %s", modeLabel);
    int w = u8g2.getUTF8Width(mid);
    u8g2.drawStr((UI_W - w) / 2, y, mid);
  }
  u8g2.drawStr(96, y, "< >");
  u8g2.setDrawColor(1);
}

const char* wifiChannelBand(int channel) {
  if (channel >= 1 && channel <= 14) return "2.4G";
  if (channel > 14) return "5G";
  return "?";
}

void drawWifiListRow(int y, bool selected, const char* ssid, int rssi, int ch, bool isOpen) {
  u8g2.setFont(u8g2_font_5x7_tf);
  if (selected) {
    u8g2.drawBox(2, y - 8, 120, 11);
    u8g2.setDrawColor(0);
  } else if (isOpen && settings().highlightOpenWifi) {

    u8g2.drawFrame(2, y - 8, 120, 11);
  }
  char name[11];
  strncpy(name, ssid ? ssid : "", sizeof(name) - 1);
  name[sizeof(name) - 1] = '\0';
  u8g2.drawStr(6, y, name);


  char right[22];
  snprintf(right, sizeof(right), "%d %s Ch%d", rssi, wifiChannelBand(ch), ch);
  int rw = u8g2.getUTF8Width(right);
  if (rw > 78) {
    snprintf(right, sizeof(right), "%d %s", rssi, wifiChannelBand(ch));
    rw = u8g2.getUTF8Width(right);
  }
  u8g2.drawStr(122 - rw, y, right);
  u8g2.setDrawColor(1);
}

void drawScanAnimation(const char* title, int phase, int percent) {

  int pct = percent;
  if (pct < 0) pct = ((phase % 20) * 5);
  if (pct > 100) pct = 100;
  displaySkullScanFrame(phase, title ? title : "Scan", pct, UI_ACCENT);
  setNeoPixelLevel(pct, "blue");
}

void drawBleListRow(int y, bool selected, const char* name, int rssi) {
  char rssiBuf[8];
  snprintf(rssiBuf, sizeof(rssiBuf), "%d", rssi);
  drawListRow(y, selected, name, rssiBuf);
}

void drawRssiHistory(int x, int y, int w, int h, const int8_t* hist, int len, int head, int count) {
  if (w < 4 || h < 4 || len <= 0) return;
  drawPanelFrame(x, y, w, h);
  if (count <= 0) return;
  int plotW = w - 2;
  int plotH = h - 2;
  int samples = count < len ? count : len;
  for (int i = 0; i < samples && i < plotW; i++) {
    int idx = head - 1 - (samples - 1 - i);
    while (idx < 0) idx += len;
    idx %= len;
    int rssi = hist[idx];
    if (rssi < -100) rssi = -100;
    if (rssi > -30) rssi = -30;
    int barH = ((rssi + 100) * plotH) / 70;
    if (barH < 1) barH = 1;
    if (barH > plotH) barH = plotH;
    u8g2.drawVLine(x + 1 + i, y + h - 1 - barH, barH);
  }
}

void formatChannelGhz(int rfCh, char* out, size_t outLen) {

  int mhz = 2400 + rfCh;
  snprintf(out, outLen, "%d.%03d", mhz / 1000, mhz % 1000);
}

const char* channelBandHint(int rfCh) {
  if (rfCh == 2 || rfCh == 26 || rfCh == 80) return "BLE ADV";
  if (rfCh >= 12 && rfCh <= 72 && ((rfCh - 12) % 5) == 0) return "WiFi";
  if (rfCh >= 1 && rfCh <= 83) return "2.4G ISM";
  return "RF";
}

int scanRowsPerPage() {
  return 5;
}

int scanListRowPitch() {

  const int listTop = UI_CONTENT_TOP + 22;
  const int listBot = UI_FOOTER_Y - 4;
  const int n = scanRowsPerPage();
  int pitch = (listBot - listTop) / n;
  if (pitch < 11) pitch = 11;
  if (pitch > 18) pitch = 18;
  return pitch;
}

void CenteredStr(uint8_t screenWidth, uint8_t y, const uint8_t* asciiArray, size_t len, const uint8_t* font) {
  char buf[64];
  for (size_t i = 0; i < len && i < sizeof(buf) - 1; i++) {
    buf[i] = (char)asciiArray[i];
  }
  buf[len] = '\0';

  u8g2.setFont((const uint8_t*)font);
  int16_t w = u8g2.getUTF8Width(buf);
  u8g2.setCursor((screenWidth - w) / 2, y);
  u8g2.print(buf);
}

static void asciiToBuf(char* out, size_t outLen, const uint8_t* ascii, size_t len) {
  if (!out || outLen == 0) return;
  size_t n = len < outLen - 1 ? len : outLen - 1;
  for (size_t i = 0; i < n; i++) out[i] = (char)ascii[i];
  out[n] = '\0';
}

void utils() {
  uiButtonsBegin();

  char product[16];
  char byline[24];
  char version[12];
  char mail[28];
  char github[24];
  char insta[28];
  asciiToBuf(product, sizeof(product), txt_n, sizeof(txt_n));
  asciiToBuf(byline, sizeof(byline), txt_c, sizeof(txt_c));
  asciiToBuf(version, sizeof(version), txt_v, sizeof(txt_v));
  asciiToBuf(mail, sizeof(mail), Line_A, sizeof(Line_A));
  asciiToBuf(github, sizeof(github), Line_B, sizeof(Line_B));
  asciiToBuf(insta, sizeof(insta), Line_C, sizeof(Line_C));


  const char* ghHandle = strrchr(github, '/');
  ghHandle = ghHandle ? ghHandle + 1 : github;
  const char* igHandle = strrchr(insta, '/');
  igHandle = igHandle ? igHandle + 1 : insta;

  u8g2.clearBuffer();
  uiResetChrome();
  drawScreenHeader("About", version);


  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr((UI_W - u8g2.getUTF8Width(product)) / 2, UI_CONTENT_TOP + 12, product);

  u8g2.setFont(u8g2_font_5x7_tf);
  u8g2.drawStr((UI_W - u8g2.getUTF8Width(byline)) / 2, UI_CONTENT_TOP + 24, byline);


  const int badgeY = UI_CONTENT_TOP + 30;
  u8g2.drawFrame(2, badgeY, UI_W - 4, 12);
  const char* badge = "ESP32-C5  -  3x nRF24";
  u8g2.drawStr((UI_W - u8g2.getUTF8Width(badge)) / 2, badgeY + 9, badge);

  u8g2.drawHLine(4, UI_CONTENT_TOP + 48, UI_W - 8);


  drawDetailLine(UI_CONTENT_TOP + 60, "Email", mail);
  drawDetailLine(UI_CONTENT_TOP + 72, "Github", ghHandle);
  drawDetailLine(UI_CONTENT_TOP + 84, "Instagram", igHandle);
  drawDetailLine(UI_CONTENT_TOP + 96, "Build", version);

  drawScreenFooter("EXIT back to menu");
  displayFlush();
}

void conf() {
  u8g2.setBitmapMode(1);
  u8g2.clearBuffer();
  CenteredStr(UI_W, 48, txt_n, sizeof(txt_n), u8g2_font_ncenB14_tr);
  CenteredStr(UI_W, 70, txt_c, sizeof(txt_c), u8g2_font_ncenB08_tr);
  CenteredStr(UI_W, 90, txt_v, sizeof(txt_v), u8g2_font_6x10_tf);
  displayFlush();
  delay(3000);
  u8g2.clearBuffer();
  u8g2.drawXBMP(0, (128 - 64) / 2, 128, 64, cred);
  displayFlush();
  delay(250);
}

namespace Setting {

int currentOption = 0;
constexpr int totalOptions = 4;
bool uiDirty = true;

void showFirmwareStatus(const char* message) {
  u8g2.clearBuffer();
  uiResetChrome();
  drawScreenHeader("Firmware", "SD");

  u8g2.setFont(u8g2_font_6x10_tf);
  const char* hero = "OTA Update";
  u8g2.drawStr((UI_W - u8g2.getUTF8Width(hero)) / 2, UI_CONTENT_TOP + 16, hero);

  const int badgeY = UI_CONTENT_TOP + 28;
  u8g2.drawBox(2, badgeY, UI_W - 4, 14);
  u8g2.setDrawColor(0);
  u8g2.setFont(u8g2_font_5x7_tf);
  char line[28];
  strncpy(line, message ? message : "", sizeof(line) - 1);
  line[sizeof(line) - 1] = '\0';
  while (line[0] && u8g2.getUTF8Width(line) > UI_W - 12) {
    size_t n = strlen(line);
    if (n <= 2) break;
    line[n - 1] = '\0';
  }
  u8g2.drawStr((UI_W - u8g2.getUTF8Width(line)) / 2, badgeY + 10, line);
  u8g2.setDrawColor(1);

  u8g2.setFont(u8g2_font_5x7_tf);
  u8g2.drawStr(4, UI_CONTENT_TOP + 58, "Source");
  u8g2.drawStr(4, UI_CONTENT_TOP + 70, FIRMWARE_FILE);
  u8g2.drawStr(4, UI_CONTENT_TOP + 86, "Keep power connected");

  drawScreenFooter("Please wait");
  displayFlush();
}

void updateFirmware() {
  claimRadioSpi();
  digitalWrite(NRF_CSN_PIN_A, HIGH);
  digitalWrite(NRF_CSN_PIN_B, HIGH);
  digitalWrite(NRF_CSN_PIN_C, HIGH);
  showFirmwareStatus("Updating...");

  if (!SD.begin(SD_CS_PIN)) {
    showFirmwareStatus("SD init failed");
    delay(2000);
    return;
  }

  if (!SD.exists(FIRMWARE_FILE)) {
    showFirmwareStatus("File not found");
    delay(2000);
    return;
  }

  File firmware = SD.open(FIRMWARE_FILE);
  if (!firmware) {
    showFirmwareStatus("Open failed");
    delay(2000);
    return;
  }

  showFirmwareStatus("Writing flash...");

  if (!Update.begin(firmware.size())) {
    showFirmwareStatus("Update init fail");
    firmware.close();
    delay(2000);
    return;
  }

  Update.writeStream(firmware);
  if (Update.end(true)) {
    showFirmwareStatus("Success! Reboot");
    delay(1000);
    ESP.restart();
  } else {
    showFirmwareStatus("Update failed");
    delay(2000);
  }

  firmware.close();
}

void adjustBrightness(int delta) {
  int brightnessPercent = (int)map(oledBrightness, 0, 255, 0, 100);
  brightnessPercent += delta;
  if (brightnessPercent > 100) brightnessPercent = 0;
  if (brightnessPercent < 0) brightnessPercent = 100;
  oledBrightness = (uint8_t)map(brightnessPercent, 0, 100, 0, 255);
  displaySetBrightness(oledBrightness);
  settings().brightness = oledBrightness;
  settingsSave();
}

void changeOption(int dir) {

  if (currentOption == 0) {
    neoPixelActive = !neoPixelActive;
    settings().neoPixelEnabled = neoPixelActive;
    settingsSave();
    if (neoPixelActive) {
      neoPixelEnsureBegun();
      setNeoPixelColour("orange");
    } else {
      neoPixelOff();
    }
  } else if (currentOption == 1) {
    adjustBrightness(dir > 0 ? 10 : -10);
  } else if (currentOption == 2) {
    settings().highlightOpenWifi = !settings().highlightOpenWifi;
    settingsSave();
  } else if (currentOption == 3) {
    if (dir > 0) updateFirmware();
  }
  uiDirty = true;
}

void handleButtons() {
  if (uiButtonEdge(BUTTON_UP_PIN)) {
    currentOption = (currentOption - 1 + totalOptions) % totalOptions;
    uiDirty = true;
  }
  if (uiButtonEdge(BUTTON_DOWN_PIN)) {
    currentOption = (currentOption + 1) % totalOptions;
    uiDirty = true;
  }
  if (uiButtonEdge(BTN_PIN_RIGHT)) changeOption(+1);
  if (uiButtonEdge(BTN_PIN_LEFT)) changeOption(-1);
  if (uiButtonEdge(BUTTON_SELECT_PIN)) changeOption(+1);
}

void displayMenu() {
  u8g2.clearBuffer();
  uiResetChrome();
  drawScreenHeader("Settings", "CFG");

  uint8_t brightnessPercent = map(oledBrightness, 0, 255, 0, 100);
  char brightnessText[8];
  snprintf(brightnessText, sizeof(brightnessText), "%u%%", brightnessPercent);


  u8g2.setFont(u8g2_font_5x7_tf);
  const char* meta = "Device preferences";
  u8g2.drawStr((UI_W - u8g2.getUTF8Width(meta)) / 2, UI_CONTENT_TOP + 10, meta);
  u8g2.drawHLine(4, UI_CONTENT_TOP + 16, UI_W - 8);

  const char* labels[] = {"NeoPixel", "Bright", "Open WiFi", "Firmware"};
  const char* values[] = {
    neoPixelActive ? "ON" : "OFF",
    brightnessText,
    settings().highlightOpenWifi ? "Mark" : "Off",
    "SD OTA"
  };

  for (int i = 0; i < totalOptions; i++) {
    drawOptionRow(UI_CONTENT_TOP + 32 + i * 16, currentOption == i, labels[i], values[i]);
  }


  if (currentOption == 1) {
    const int barY = UI_CONTENT_TOP + 32 + totalOptions * 16 + 2;
    u8g2.drawFrame(8, barY, UI_W - 16, 5);
    int fill = (int)((UI_W - 18) * brightnessPercent / 100);
    if (fill > 0) u8g2.drawBox(9, barY + 1, fill, 3);
  }

  const char* footer =
      (currentOption == 0) ? "L/R toggle NeoPixel" :
      (currentOption == 1) ? "L/R brightness ±10%" :
      (currentOption == 2) ? "L/R open-WiFi mark" :
                             "SEL/R update FW";
  drawScreenFooter(footer);
  displayFlush();
}

void settingSetup() {
  settingsLoad();
  settingsApplyRuntime();
  currentOption = 0;
  uiDirty = true;
  uiButtonsBegin();
  displayMenu();
}

void settingLoop() {
  handleButtons();
  if (uiDirty) {
    uiDirty = false;
    displayMenu();
  }
}
}
