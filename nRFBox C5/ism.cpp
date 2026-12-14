/* ____________________________
   This software is licensed under the MIT License:
   https://github.com/cifertech/nrfbox
   ________________________________________ */

#include "config.h"
#include "graphics.h"
#include "setting.h"
#include <string.h>
#include <stdio.h>

namespace Analyzer {

  #define NRF24_CONFIG  0x00
  #define NRF24_EN_AA   0x01
  #define NRF24_RF_SETUP 0x06
  #define NRF24_RPD     0x09

  #define CHANNELS 128
  int values[CHANNELS];
  int backgroundNoise[CHANNELS];
  uint8_t prevBarH[CHANNELS];
  char statusNote[28] = "";
  uint8_t statusNoteFrames = 0;
  bool chromeReady = false;
  int lastPeakCh = -1;
  int lastPeak = -1;
  int lastActive = -1;
  int lastPctDrawn = -1;
  int lastPeakCapX = -1;
  int lastPeakCapH = -1;
  bool lastLive = false;

  byte getRegister(byte r) {
    byte c;
    claimRadioSpi();
    digitalWrite(NRF_CSN_PIN_A, LOW);
    SPI.transfer(r & 0x1F);
    c = SPI.transfer(0);
    digitalWrite(NRF_CSN_PIN_A, HIGH);
    return c;
  }

  void setRegister(byte r, byte v) {
    claimRadioSpi();
    digitalWrite(NRF_CSN_PIN_A, LOW);
    SPI.transfer((r & 0x1F) | 0x20);
    SPI.transfer(v);
    digitalWrite(NRF_CSN_PIN_A, HIGH);
  }

  void powerUp(void) {
    setRegister(NRF24_CONFIG, getRegister(NRF24_CONFIG) | 0x02);
    delayMicroseconds(130);
  }

  void enable(void) { digitalWrite(NRF_CE_PIN_A, HIGH); }
  void disable(void) { digitalWrite(NRF_CE_PIN_A, LOW); }

  void setRX(void) {
    setRegister(NRF24_CONFIG, getRegister(NRF24_CONFIG) | 0x01);
    enable();
    delayMicroseconds(100);
  }

  void calibrateNoiseFloor() {
    strncpy(statusNote, "Calibrating...", sizeof(statusNote) - 1);
    statusNote[sizeof(statusNote) - 1] = '\0';
    chromeReady = false;
    memset(backgroundNoise, 0, sizeof(backgroundNoise));
    for (int pass = 0; pass < 2; pass++) {
      for (int j = 0; j < 16; j++) {
        for (int i = 0; i < CHANNELS; i++) {
          if (buttonExitPressed()) return;
          RadioA.setChannel(i);
          setRX();
          delayMicroseconds(80);
          disable();
          if (getRegister(NRF24_RPD)) backgroundNoise[i]++;
        }
      }
    }
    int maxN = 0, maxCh = 0;
    for (int i = 0; i < CHANNELS; i++) {
      backgroundNoise[i] /= 2;
      if (backgroundNoise[i] > maxN) {
        maxN = backgroundNoise[i];
        maxCh = i;
      }
    }
    char ghz[12];
    formatChannelGhz(maxCh, ghz, sizeof(ghz));
    snprintf(statusNote, sizeof(statusNote), "Floor Ch%d %sG", maxCh, ghz);
    statusNoteFrames = 12;
    chromeReady = false;
  }

  void scanSpectrum() {
    disable();
    memset(values, 0, sizeof(values));
    const int samplesPerChannel = 20;
    for (int i = 0; i < CHANNELS; i++) {
      if (buttonExitPressed()) return;
      RadioA.setChannel(i);
      for (int j = 0; j < samplesPerChannel; j++) {
        if (buttonExitPressed()) return;
        setRX();
        delayMicroseconds(80);
        disable();
        values[i] += getRegister(NRF24_RPD) ? 1 : 0;
      }
      values[i] = (values[i] * 100) / samplesPerChannel;
      int adj = values[i] - backgroundNoise[i];
      if (adj < 0) adj = 0;
      values[i] = adj;
    }
  }

  static int channelToX(int ch, int plotX, int plotW) {
    if (ch < 0) ch = 0;
    if (ch > CHANNELS - 1) ch = CHANNELS - 1;
    return plotX + (ch * (plotW - 1)) / (CHANNELS - 1);
  }

  static void padPrint(int x, int y, const char* text, int widthChars) {
    char buf[40];
    if (widthChars > (int)sizeof(buf) - 1) widthChars = (int)sizeof(buf) - 1;
    snprintf(buf, sizeof(buf), "%-*s", widthChars, text ? text : "");
    tft.setCursor(x, y);
    tft.setTextColor(UI_FG, UI_BG);
    tft.print(buf);
  }


  static void drawNativeSpectrum(int peak, int peakCh, int active, int pct,
                                 const char* ghz) {
    const int headerH = uiScaleY(UI_HEADER_H);
    const int footerY = uiScaleY(UI_FOOTER_Y);
    const int statusTop = headerH + 4;
    const int statusH = 36;
    const int graphTop = statusTop + statusH + 2;
    const int graphBottom = footerY - 4;
    const int plotX = 8;
    const int plotW = TFT_W - 16;
    const int axisH = 14;
    const int tickTop = graphBottom - axisH;
    const int plotTop = graphTop + 4;
    const int plotBottom = tickTop - 4;
    const int maxBarH = plotBottom - plotTop;
    if (maxBarH < 16) return;

    const bool live = peak > 0;
    const int barX = 150;
    const int barY = statusTop + 16;
    const int barW = 82;
    const int barH = 10;

    displayClaimTft();



    if (!chromeReady) {
      tft.fillScreen(UI_BG);
      uiResetChrome();
      uiSetHeader("Analyzer", live ? "LIVE" : "IDLE");
      uiSetFooter("LEFT = calibrate");
      displayPaintHeaderFooter();

      tft.drawRect(plotX - 2, graphTop, plotW + 4, graphBottom - graphTop, UI_LINE);
      tft.drawFastHLine(plotX, tickTop, plotW, UI_LINE);
      static const int marks[] = {0, 32, 64, 96, 127};
      tft.setTextSize(1);
      tft.setTextColor(UI_FG, UI_BG);
      for (unsigned m = 0; m < sizeof(marks) / sizeof(marks[0]); m++) {
        int ch = marks[m];
        int x = channelToX(ch, plotX, plotW);
        tft.drawFastVLine(x, tickTop - 4, 4, UI_FG);
        char label[4];
        snprintf(label, sizeof(label), "%d", ch);
        int lx = x - 6;
        if (m == 0) lx = plotX;
        if (m + 1 == sizeof(marks) / sizeof(marks[0])) lx = plotX + plotW - 18;
        tft.setCursor(lx, tickTop + 3);
        tft.print(label);
      }


      tft.drawRect(barX, barY, barW, barH, UI_LINE);

      memset(prevBarH, 0, sizeof(prevBarH));
      lastPeakCapX = -1;
      lastPeakCapH = -1;
      lastPctDrawn = -1;
      lastPeakCh = -1;
      lastPeak = -1;
      lastActive = -1;
      lastLive = live;
      chromeReady = true;
    }


    if (live != lastLive) {
      uiSetHeader("Analyzer", live ? "LIVE" : "IDLE");
      uiSetFooter("LEFT = calibrate");
      displayPaintHeaderFooter();
      lastLive = live;
    }


    const bool statusDirty =
        peakCh != lastPeakCh || active != lastActive || statusNote[0] != '\0';
    if (statusDirty) {
      tft.setTextSize(1);
      char line1[32];
      if (statusNote[0] != '\0') {
        snprintf(line1, sizeof(line1), "%s", statusNote);
      } else if (live) {
        snprintf(line1, sizeof(line1), "PK Ch%d  %sG", peakCh, ghz);
      } else {
        snprintf(line1, sizeof(line1), "Listening...");
      }
      padPrint(8, statusTop + 4, line1, 22);

      char line2[32];
      snprintf(line2, sizeof(line2), "%s  Act %d", channelBandHint(peakCh), active);
      padPrint(8, statusTop + 18, line2, 18);

      if (statusNoteFrames > 0 && --statusNoteFrames == 0) {
        statusNote[0] = '\0';
      }
      lastActive = active;
      lastPeakCh = peakCh;
    }


    if (abs(pct - lastPctDrawn) >= 2 || lastPctDrawn < 0) {
      tft.fillRect(barX + 1, barY + 1, barW - 2, barH - 2, UI_BG);
      int fill = ((barW - 2) * pct) / 100;
      if (fill > 0) tft.fillRect(barX + 1, barY + 1, fill, barH - 2, UI_ACCENT);
      lastPctDrawn = pct;
    }



    if (lastPeakCapX >= 0 && lastPeakCapH > 0) {
      int cx = lastPeakCapX - 1;
      if (cx < plotX) cx = plotX;
      if (cx + 3 > plotX + plotW) cx = plotX + plotW - 3;
      tft.fillRect(cx, plotBottom - lastPeakCapH, 3, 3, UI_BG);
      int chUnder = ((lastPeakCapX - plotX) * CHANNELS) / plotW;
      if (chUnder < 0) chUnder = 0;
      if (chUnder >= CHANNELS) chUnder = CHANNELS - 1;
      uint8_t h = prevBarH[chUnder];
      if (h > 0) {
        int x0 = plotX + (chUnder * plotW) / CHANNELS;
        int x1 = plotX + ((chUnder + 1) * plotW) / CHANNELS;
        int w = x1 - x0;
        if (w < 1) w = 1;
        tft.fillRect(x0, plotBottom - h, w, h, UI_FG);
      }
      lastPeakCapX = -1;
      lastPeakCapH = -1;
    }

    int peakX = -1;
    for (int ch = 0; ch < CHANNELS; ch++) {
      int x0 = plotX + (ch * plotW) / CHANNELS;
      int x1 = plotX + ((ch + 1) * plotW) / CHANNELS;
      int w = x1 - x0;
      if (w < 1) w = 1;

      int level = constrain(values[ch], 0, 100);
      int barH = (level * maxBarH) / 100;
      if (level > 0 && barH < 1) barH = 1;
      if (barH > maxBarH) barH = maxBarH;

      const uint8_t prev = prevBarH[ch];
      if ((uint8_t)barH != prev) {
        if (barH < (int)prev) {
          tft.fillRect(x0, plotBottom - prev, w, prev - barH, UI_BG);
        }
        if (barH > 0) {
          tft.fillRect(x0, plotBottom - barH, w, barH, UI_FG);
        }
        prevBarH[ch] = (uint8_t)barH;
      }
      if (ch == peakCh) peakX = x0 + w / 2;
    }


    if (live && peakX >= 0) {
      int peakBar = (peak * maxBarH) / 100;
      if (peakBar < 1) peakBar = 1;
      if (peakBar > maxBarH) peakBar = maxBarH;
      int cx = peakX - 1;
      if (cx < plotX) cx = plotX;
      if (cx + 3 > plotX + plotW) cx = plotX + plotW - 3;
      tft.fillRect(cx, plotBottom - peakBar, 3, 3, UI_ACCENT);
      lastPeakCapX = peakX;
      lastPeakCapH = peakBar;
    }

    lastPeak = peak;
    setNeoPixelLevel(pct, live ? "orange" : "0");
    displayMarkFlushed();
    displayReleaseToRadio();
  }

  void analyzerSetup() {
    esp_bt_controller_deinit();
    esp_wifi_stop();
    esp_wifi_deinit();

    radioSpiBegin(16000000);
    SPI.setDataMode(SPI_MODE0);
    SPI.setFrequency(16000000);
    SPI.setBitOrder(MSBFIRST);

    RadioA.begin();
    disable();
    powerUp();
    setRegister(NRF24_EN_AA, 0x00);
    setRegister(NRF24_RF_SETUP, 0x0F);

    memset(values, 0, sizeof(values));
    memset(backgroundNoise, 0, sizeof(backgroundNoise));
    memset(prevBarH, 0, sizeof(prevBarH));
    chromeReady = false;
    lastPeakCh = -1;
    lastPeak = -1;
    lastActive = -1;
    lastPctDrawn = -1;
    lastPeakCapX = -1;
    lastPeakCapH = -1;
    lastLive = false;
    statusNote[0] = '\0';
    statusNoteFrames = 0;
    uiButtonsBegin();
    setNeoPixelColour("0");
  }

  void analyzerLoop() {
    if (buttonExitPressed()) return;

    if (uiButtonEdge(BTN_PIN_LEFT, 280)) {
      calibrateNoiseFloor();
      chromeReady = false;
    }

    scanSpectrum();
    if (buttonExitPressed() || current_screen == 0) return;

    int peak = 0;
    int peakCh = 0;
    int active = 0;
    for (int i = 0; i < CHANNELS; ++i) {
      if (values[i] > 0) active++;
      if (values[i] > peak) {
        peak = values[i];
        peakCh = i;
      }
    }

    int pct = constrain(peak, 0, 100);
    char ghz[12];
    formatChannelGhz(peakCh, ghz, sizeof(ghz));
    drawNativeSpectrum(peak, peakCh, active, pct, ghz);
  }
}

namespace ProtoKill {

  enum OperationMode {WiFi_MODULE, VIDEO_TX_MODULE, RC_MODULE, BLE_MODULE, Bluetooth_MODULE, USB_WIRELESS_MODULE, ZIGBEE_MODULE, NRF24_MODULE};
  OperationMode current_Mode = WiFi_MODULE;

  enum Operation {DEACTIVE_MODE, ACTIVE_MODE};
  Operation current = DEACTIVE_MODE;

  byte channelGroup_1[] = {2, 5, 8, 11};
  byte channelGroup_2[] = {26, 29, 32, 35};
  byte channelGroup_3[] = {80, 83, 86, 89};

  const byte bluetooth_channels[] = {32, 34, 46, 48, 50, 52, 0, 1, 2, 4, 6, 8, 22, 24, 26, 28, 30, 74, 76, 78, 80};
  const byte ble_channels[] = {2, 26, 80};
  const byte WiFi_channels[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12};
  const byte usbWireless_channels[] = {40, 50, 60};
  const byte videoTransmitter_channels[] = {70, 75, 80};
  const byte rc_channels[] = {1, 3, 5, 7};
  const byte zigbee_channels[] = {11, 15, 20, 25};
  const byte nrf24_channels[] = {76, 78, 79};

  void configure_Radio(RF24 &radio, const byte *channels, size_t size) {
    configureNrf(radio);

    if (size > 0) {
      radio.startConstCarrier(RF24_PA_MAX, channels[0]);
    }
  }

  void initialize_MultiMode() {
    claimRadioSpi();
    if (RadioA.begin()) {
      configure_Radio(RadioA, channelGroup_1, sizeof(channelGroup_1));
    }
    if (RadioB.begin()) {
      configure_Radio(RadioB, channelGroup_2, sizeof(channelGroup_2));
    }
    if (RadioC.begin()) {
      configure_Radio(RadioC, channelGroup_3, sizeof(channelGroup_3));
    }
  }

  void initialize_Radios() {
    claimRadioSpi();
    if (current == ACTIVE_MODE) {
      initialize_MultiMode();
    } else {
      RadioA.powerDown();
      RadioB.powerDown();
      RadioC.powerDown();
    }
  }

  Operation lastMode = DEACTIVE_MODE;

  UiEventLog eventLog;

  static const char* modeNameOf(OperationMode m) {
    switch (m) {
      case WiFi_MODULE: return "WiFi";
      case VIDEO_TX_MODULE: return "Video";
      case RC_MODULE: return "RC";
      case BLE_MODULE: return "BLE";
      case Bluetooth_MODULE: return "BT";
      case USB_WIRELESS_MODULE: return "USB";
      case ZIGBEE_MODULE: return "Zigbee";
      case NRF24_MODULE: return "NRF24";
    }
    return "RF";
  }

  void update_OLED() {
    u8g2.clearBuffer();
    uiResetChrome();
    drawScreenHeader("Proto Kill", modeNameOf(current_Mode));
    drawToolbarCues(UI_CONTENT_TOP + 10, current == ACTIVE_MODE, modeNameOf(current_Mode));

    u8g2.setFont(u8g2_font_5x7_tf);
    char hint[28];
    snprintf(hint, sizeof(hint), "SEL toggle  L/R mode");
    u8g2.drawStr(4, UI_CONTENT_TOP + 26, hint);

    drawPanelFrame(2, UI_CONTENT_TOP + 32, UI_W - 4, 70);
    eventLog.draw(UI_CONTENT_TOP + 44, 10);

    drawScreenFooter(current == ACTIVE_MODE ? "[ON] ACTIVE" : "[OFF] idle");
    displayFlush();
  }

  void hopChannel(byte channel) {
    claimRadioSpi();
    RadioA.setChannel(channel);
    RadioB.setChannel(channel);
    RadioC.setChannel(channel);
  }

  void blackoutSetup() {
    esp_bt_controller_deinit();
    esp_wifi_stop();
    esp_wifi_deinit();
    esp_wifi_disconnect();

    uiButtonsBegin();

    current = DEACTIVE_MODE;
    lastMode = DEACTIVE_MODE;
    current_Mode = WiFi_MODULE;

    eventLog.clear();
    eventLog.push("Proto Kill ready");
    eventLog.push("SEL: [ON]/[OFF]");
    eventLog.push("L/R: MODE +/-");
    initialize_Radios();
    update_OLED();
    setNeoPixelColour("0");
  }

  void blackoutLoop() {
    if (buttonExitPressed() || current_screen == 0) {
      current = DEACTIVE_MODE;
      if (lastMode != DEACTIVE_MODE) {
        lastMode = DEACTIVE_MODE;
        initialize_Radios();
      }
      current_screen = 0;
      return;
    }

    if (uiButtonEdge(BTN_PIN_LEFT)) {
      current_Mode = static_cast<OperationMode>((current_Mode == 0) ? 7 : (current_Mode - 1));
      char msg[28];
      snprintf(msg, sizeof(msg), "MODE <- %s", modeNameOf(current_Mode));
      eventLog.push(msg);
      update_OLED();
    } else if (uiButtonEdge(BTN_PIN_RIGHT)) {
      current_Mode = static_cast<OperationMode>((current_Mode + 1) % 8);
      char msg[28];
      snprintf(msg, sizeof(msg), "MODE -> %s", modeNameOf(current_Mode));
      eventLog.push(msg);
      update_OLED();
    } else if (uiButtonEdge(BUTTON_SELECT_PIN)) {
      current = (current == DEACTIVE_MODE) ? ACTIVE_MODE : DEACTIVE_MODE;
    }

    if (current != lastMode) {
      lastMode = current;
      eventLog.push(current == ACTIVE_MODE ? "[ON] jamming" : "[OFF] stopped");
      update_OLED();
      setNeoPixelColour(current == ACTIVE_MODE ? "red" : "0");
      initialize_Radios();
    }


    if (current != ACTIVE_MODE) return;

    if (current_Mode == BLE_MODULE) {
      hopChannel(ble_channels[random(0, (int)(sizeof(ble_channels) / sizeof(ble_channels[0])))]);
    } else if (current_Mode == Bluetooth_MODULE) {
      hopChannel(bluetooth_channels[random(0, (int)(sizeof(bluetooth_channels) / sizeof(bluetooth_channels[0])))]);
    } else if (current_Mode == WiFi_MODULE) {
      hopChannel(WiFi_channels[random(0, (int)(sizeof(WiFi_channels) / sizeof(WiFi_channels[0])))]);
    } else if (current_Mode == USB_WIRELESS_MODULE) {
      hopChannel(usbWireless_channels[random(0, (int)(sizeof(usbWireless_channels) / sizeof(usbWireless_channels[0])))]);
    } else if (current_Mode == VIDEO_TX_MODULE) {
      hopChannel(videoTransmitter_channels[random(0, (int)(sizeof(videoTransmitter_channels) / sizeof(videoTransmitter_channels[0])))]);
    } else if (current_Mode == RC_MODULE) {
      hopChannel(rc_channels[random(0, (int)(sizeof(rc_channels) / sizeof(rc_channels[0])))]);
    } else if (current_Mode == ZIGBEE_MODULE) {
      hopChannel(zigbee_channels[random(0, (int)(sizeof(zigbee_channels) / sizeof(zigbee_channels[0])))]);
    } else if (current_Mode == NRF24_MODULE) {
      hopChannel(nrf24_channels[random(0, (int)(sizeof(nrf24_channels) / sizeof(nrf24_channels[0])))]);
    }
  }
}

namespace Scanner {
  #define CHANNELS 64
  int channel[CHANNELS];
  int backgroundNoise[CHANNELS];

  #define _NRF24_CONFIG   0x00
  #define _NRF24_EN_AA    0x01
  #define _NRF24_RF_CH    0x05
  #define _NRF24_RF_SETUP 0x06
  #define _NRF24_RPD      0x09

  #define EEPROM_ADDRESS_SENSOR_ARRAY 2
  static const int HIST_MAX = 224;


  uint8_t hist[HIST_MAX];
  uint8_t prevBarH[HIST_MAX];
  int histLen = 0;
  bool chromeReady = false;
  int lastPeakCh = -1;
  int lastNorm = -1;
  int lastActive = -1;
  int lastPctDrawn = -1;
  int lastPeakCapX = -1;
  int lastPeakCapH = -1;
  bool lastLive = false;
  char statusNote[28] = "";
  uint8_t statusNoteFrames = 0;

  unsigned long lastSaveTime = 0;
  const unsigned long saveInterval = 5000;

  byte getRegister(byte r) {
    byte c;
    claimRadioSpi();
    digitalWrite(NRF_CSN_PIN_A, LOW);
    SPI.transfer(r & 0x1F);
    c = SPI.transfer(0);
    digitalWrite(NRF_CSN_PIN_A, HIGH);
    return c;
  }

  void setRegister(byte r, byte v) {
    claimRadioSpi();
    digitalWrite(NRF_CSN_PIN_A, LOW);
    SPI.transfer((r & 0x1F) | 0x20);
    SPI.transfer(v);
    digitalWrite(NRF_CSN_PIN_A, HIGH);
  }

  void powerUp(void) {
    setRegister(_NRF24_CONFIG, getRegister(_NRF24_CONFIG) | 0x02);
    delayMicroseconds(130);
  }

  void enable(void) { digitalWrite(NRF_CE_PIN_A, HIGH); }
  void disable(void) { digitalWrite(NRF_CE_PIN_A, LOW); }

  void setRX(void) {
    setRegister(_NRF24_CONFIG, getRegister(_NRF24_CONFIG) | 0x01);
    enable();
    delayMicroseconds(100);
  }

  void calibrateNoiseFloor() {
    strncpy(statusNote, "Calibrating...", sizeof(statusNote) - 1);
    statusNote[sizeof(statusNote) - 1] = '\0';
    chromeReady = false;
    memset(backgroundNoise, 0, sizeof(backgroundNoise));
    for (int pass = 0; pass < 2; pass++) {
      for (int j = 0; j < 30; j++) {
        for (int i = 0; i < CHANNELS; i++) {
          if (buttonExitPressed()) return;
          RadioA.setChannel((128 * i) / CHANNELS);
          setRX();
          delayMicroseconds(80);
          disable();
          if (getRegister(_NRF24_RPD)) backgroundNoise[i]++;
        }
      }
    }
    int maxN = 0, maxCh = 0;
    for (int i = 0; i < CHANNELS; i++) {
      backgroundNoise[i] /= 2;
      if (backgroundNoise[i] > maxN) {
        maxN = backgroundNoise[i];
        maxCh = i;
      }
    }
    char ghz[12];
    formatChannelGhz((128 * maxCh) / CHANNELS, ghz, sizeof(ghz));
    snprintf(statusNote, sizeof(statusNote), "Floor Ch%d %sG", maxCh, ghz);
    statusNoteFrames = 12;
    chromeReady = false;
  }

  void scanChannels(void) {
    disable();
    memset(channel, 0, sizeof(channel));
    const int samplesPerChannel = 40;
    for (int i = 0; i < CHANNELS; i++) {
      RadioA.setChannel((128 * i) / CHANNELS);
      for (int j = 0; j < samplesPerChannel; j++) {
        if (buttonExitPressed()) return;
        setRX();
        delayMicroseconds(80);
        disable();
        channel[i] += getRegister(_NRF24_RPD);
      }
      channel[i] = (channel[i] * 100) / samplesPerChannel;
      int adj = channel[i] - backgroundNoise[i];
      if (adj < 0) adj = 0;
      channel[i] = adj;
    }
  }

  static void padPrint(int x, int y, const char* text, int widthChars) {
    char buf[40];
    if (widthChars > (int)sizeof(buf) - 1) widthChars = (int)sizeof(buf) - 1;
    snprintf(buf, sizeof(buf), "%-*s", widthChars, text ? text : "");
    tft.setCursor(x, y);
    tft.setTextColor(UI_FG, UI_BG);
    tft.print(buf);
  }

  static void pushHistory(uint8_t level01to100, int histN) {
    if (histN > HIST_MAX) histN = HIST_MAX;
    if (histN < 1) return;
    for (int i = histN - 1; i > 0; i--) {
      hist[i] = hist[i - 1];
    }
    hist[0] = level01to100;
    if (histLen < histN) histLen = histN;
  }


  static void drawNativeHistory(int peakCh, int norm, int active, int pct) {
    const int headerH = uiScaleY(UI_HEADER_H);
    const int footerY = uiScaleY(UI_FOOTER_Y);
    const int statusTop = headerH + 4;
    const int statusH = 36;
    const int graphTop = statusTop + statusH + 2;
    const int graphBottom = footerY - 4;
    const int plotX = 8;
    const int plotW = TFT_W - 16;
    const int plotTop = graphTop + 4;
    const int plotBottom = graphBottom - 4;
    const int maxBarH = plotBottom - plotTop;
    if (maxBarH < 16) return;

    const int histN = plotW > HIST_MAX ? HIST_MAX : plotW;
    const bool live = norm > 0;
    const int barX = 150;
    const int barY = statusTop + 16;
    const int barW = 82;
    const int barH = 10;

    char ghz[12];
    formatChannelGhz((128 * peakCh) / CHANNELS, ghz, sizeof(ghz));


    pushHistory((uint8_t)constrain(norm, 0, 100), histN);

    displayClaimTft();

    if (!chromeReady) {
      tft.fillScreen(UI_BG);
      uiResetChrome();
      uiSetHeader("Scanner", live ? "LIVE" : "IDLE");
      uiSetFooter("LEFT = calibrate");
      displayPaintHeaderFooter();

      tft.drawRect(plotX - 2, graphTop, plotW + 4, graphBottom - graphTop, UI_LINE);
      tft.drawRect(barX, barY, barW, barH, UI_LINE);

      memset(prevBarH, 0, sizeof(prevBarH));
      lastPeakCapX = -1;
      lastPeakCapH = -1;
      lastPctDrawn = -1;
      lastPeakCh = -1;
      lastNorm = -1;
      lastActive = -1;
      lastLive = live;
      chromeReady = true;
    }

    if (live != lastLive) {
      uiSetHeader("Scanner", live ? "LIVE" : "IDLE");
      uiSetFooter("LEFT = calibrate");
      displayPaintHeaderFooter();
      lastLive = live;
    }

    const bool statusDirty =
        peakCh != lastPeakCh || active != lastActive || statusNote[0] != '\0';
    if (statusDirty) {
      tft.setTextSize(1);
      char line1[32];
      if (statusNote[0] != '\0') {
        snprintf(line1, sizeof(line1), "%s", statusNote);
      } else if (live) {
        snprintf(line1, sizeof(line1), "PK Ch%d  %sG", peakCh, ghz);
      } else {
        snprintf(line1, sizeof(line1), "Listening...");
      }
      padPrint(8, statusTop + 4, line1, 22);

      char line2[32];
      snprintf(line2, sizeof(line2), "%s  Act %d",
               channelBandHint((128 * peakCh) / CHANNELS), active);
      padPrint(8, statusTop + 18, line2, 18);

      if (statusNoteFrames > 0 && --statusNoteFrames == 0) {
        statusNote[0] = '\0';
      }
      lastPeakCh = peakCh;
      lastActive = active;
    }

    if (abs(pct - lastPctDrawn) >= 2 || lastPctDrawn < 0) {
      tft.fillRect(barX + 1, barY + 1, barW - 2, barH - 2, UI_BG);
      int fill = ((barW - 2) * pct) / 100;
      if (fill > 0) tft.fillRect(barX + 1, barY + 1, fill, barH - 2, UI_ACCENT);
      lastPctDrawn = pct;
    }


    if (lastPeakCapX >= 0 && lastPeakCapH > 0) {
      int cx = lastPeakCapX - 2;
      if (cx < plotX) cx = plotX;
      if (cx + 3 > plotX + histN) cx = plotX + histN - 3;
      tft.fillRect(cx, plotBottom - lastPeakCapH, 3, 3, UI_BG);
      lastPeakCapX = -1;
      lastPeakCapH = -1;
    }


    for (int col = 0; col < histN; col++) {
      const int x = plotX + histN - 1 - col;
      int level = constrain((int)hist[col], 0, 100);
      int barHeight = (level * maxBarH) / 100;
      if (level > 0 && barHeight < 1) barHeight = 1;
      if (barHeight > maxBarH) barHeight = maxBarH;

      const uint8_t prev = prevBarH[col];
      if ((uint8_t)barHeight != prev) {
        if (barHeight < (int)prev) {
          tft.fillRect(x, plotBottom - prev, 1, prev - barHeight, UI_BG);
        }
        if (barHeight > 0) {
          tft.fillRect(x, plotBottom - barHeight, 1, barHeight, UI_FG);
        } else if (prev > 0) {
          tft.fillRect(x, plotBottom - prev, 1, prev, UI_BG);
        }
        prevBarH[col] = (uint8_t)barHeight;
      }
    }


    if (live) {
      int peakBar = (constrain(norm, 0, 100) * maxBarH) / 100;
      if (peakBar < 1) peakBar = 1;
      if (peakBar > maxBarH) peakBar = maxBarH;
      const int peakX = plotX + histN - 1;
      int cx = peakX - 2;
      if (cx < plotX) cx = plotX;
      if (cx + 3 > plotX + histN) cx = plotX + histN - 3;
      tft.fillRect(cx, plotBottom - peakBar, 3, 3, UI_ACCENT);
      lastPeakCapX = peakX;
      lastPeakCapH = peakBar;
    }

    lastNorm = norm;
    setNeoPixelLevel(pct, live ? "orange" : "0");
    displayMarkFlushed();
    displayReleaseToRadio();
  }

  void outputChannels(void) {
    int norm = 0;
    int peakCh = 0;
    int active = 0;
    for (int i = 0; i < CHANNELS; i++) {
      if (channel[i] > 0) active++;
      if (channel[i] > norm) {
        norm = channel[i];
        peakCh = i;
      }
    }
    drawNativeHistory(peakCh, norm, active, constrain(norm, 0, 100));
  }

  void loadPreviousGraph() {
    EEPROM.begin(128);
    for (int i = 0; i < 128 && i < HIST_MAX; i++) {

      uint8_t v = EEPROM.read(EEPROM_ADDRESS_SENSOR_ARRAY + i);
      hist[i] = (uint8_t)constrain((int)v * 100 / 64, 0, 100);
    }
    histLen = 128;
    EEPROM.end();
  }

  void saveGraphToEEPROM() {
    EEPROM.begin(128);
    for (int i = 0; i < 128 && i < HIST_MAX; i++) {
      EEPROM.write(EEPROM_ADDRESS_SENSOR_ARRAY + i,
                   (uint8_t)constrain((int)hist[i] * 64 / 100, 0, 64));
    }
    EEPROM.commit();
    EEPROM.end();
  }

  void scannerSetup() {
    esp_bt_controller_deinit();
    esp_wifi_stop();
    esp_wifi_deinit();

    memset(hist, 0, sizeof(hist));
    memset(backgroundNoise, 0, sizeof(backgroundNoise));
    memset(prevBarH, 0, sizeof(prevBarH));
    histLen = 0;
    chromeReady = false;
    lastPeakCh = -1;
    lastNorm = -1;
    lastActive = -1;
    lastPctDrawn = -1;
    lastPeakCapX = -1;
    lastPeakCapH = -1;
    lastLive = false;
    statusNote[0] = '\0';
    statusNoteFrames = 0;

    radioSpiBegin(16000000);
    SPI.setDataMode(SPI_MODE0);
    SPI.setFrequency(16000000);
    SPI.setBitOrder(MSBFIRST);

    RadioA.begin();
    disable();
    powerUp();
    setRegister(_NRF24_EN_AA, 0x0);
    setRegister(_NRF24_RF_SETUP, 0x0F);

    uiButtonsBegin();
    loadPreviousGraph();
    setNeoPixelColour("0");
  }

  void scannerLoop() {
    if (buttonExitPressed()) return;

    if (uiButtonEdge(BTN_PIN_LEFT, 280)) {
      calibrateNoiseFloor();
      chromeReady = false;
    }

    scanChannels();
    if (buttonExitPressed() || current_screen == 0) return;

    outputChannels();

    if (millis() - lastSaveTime > saveInterval) {
      saveGraphToEEPROM();
      lastSaveTime = millis();
    }
  }
}

namespace Jammer {

  const int num_channels = 64;
  int value[num_channels];
  int valuesDisplay[32];
  int channels = 1;
  const int num_reps = 50;
  bool jamming = false;
  const byte address[6] = "00001";

  const byte wlanchannels[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14};
  const byte wifi_channels[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 1, 2, 3, 4, 5, 6, 7};

  byte wifiGroup1[] = {1, 2, 3, 4};
  byte wifiGroup2[] = {5, 6, 7, 8};
  byte wifiGroup3[] = {9, 10, 11, 12};

  uint8_t dataRateIndex = 0;
  uint8_t paLevelIndex = 0;

  int menuIndex = 0;
  const char* menuItems[] = {"Channel", "PA Level", "Data Rate", "Jamming"};
  const int menuSize = 4;

  unsigned long lastBurstMs = 0;
  uint32_t burstCount = 0;

  void setRadioParameters() {
    switch (dataRateIndex) {
      case 0: RadioA.setDataRate(RF24_250KBPS); RadioB.setDataRate(RF24_250KBPS); RadioC.setDataRate(RF24_250KBPS); break;
      case 1: RadioA.setDataRate(RF24_1MBPS); RadioB.setDataRate(RF24_1MBPS); RadioC.setDataRate(RF24_1MBPS); break;
      case 2: RadioA.setDataRate(RF24_2MBPS); RadioB.setDataRate(RF24_2MBPS); RadioC.setDataRate(RF24_2MBPS); break;
    }

    switch (paLevelIndex) {
      case 0: RadioA.setPALevel(RF24_PA_MIN); RadioB.setPALevel(RF24_PA_MIN); RadioC.setPALevel(RF24_PA_MIN); break;
      case 1: RadioA.setPALevel(RF24_PA_LOW); RadioB.setPALevel(RF24_PA_LOW); RadioC.setPALevel(RF24_PA_LOW); break;
      case 2: RadioA.setPALevel(RF24_PA_HIGH); RadioB.setPALevel(RF24_PA_HIGH); RadioC.setPALevel(RF24_PA_HIGH); break;
      case 3: RadioA.setPALevel(RF24_PA_MAX); RadioB.setPALevel(RF24_PA_MAX); RadioC.setPALevel(RF24_PA_MAX); break;
    }
  }

  void radioSetChannel(int channels) {
    RadioA.setChannel(channels);
    RadioB.setChannel(channels);
    RadioC.setChannel(channels);
  }

  static const char* paLabel() {
    static const char* names[] = {"MIN", "LOW", "HIGH", "MAX"};
    return names[paLevelIndex % 4];
  }

  static const char* rateLabel() {
    static const char* names[] = {"250K", "1M", "2M"};
    return names[dataRateIndex % 3];
  }

  void changeChannelNext() {
    channels = (channels % 14) + 1;
  }

  void changeChannelPrev() {
    channels = (channels - 2 + 14) % 14 + 1;
  }

  void stopJamming() {
    jamming = false;
    setNeoPixelColour("0");
    RadioA.stopListening();
    RadioA.powerDown();
    RadioB.stopListening();
    RadioB.powerDown();
    RadioC.stopListening();
    RadioC.powerDown();
  }

  int jamSweepCh = -1;


  bool jamSelArmed = true;

  void updateDisplay();


  void applyJammingRadios() {
    if (jamming) {
      claimRadioSpi();
      RadioA.powerUp();
      RadioB.powerUp();
      RadioC.powerUp();
      setRadioParameters();
      burstCount = 0;
      jamSweepCh = -1;
      lastBurstMs = millis();
    } else {
      stopJamming();
      jamSweepCh = -1;
    }
  }

  void toggleJamming() {
    jamming = !jamming;
    setNeoPixelColour(jamming ? "red" : "0");
    applyJammingRadios();
  }


  void toggleJammingInstant() {
    jamming = !jamming;
    jamSweepCh = -1;
    setNeoPixelColour(jamming ? "red" : "0");
    lastBurstMs = millis();

    jamSelArmed = false;
    uiButtonReset(BUTTON_SELECT_PIN);
    updateDisplay();
    applyJammingRadios();
    claimRadioSpi();
  }


  bool jamSelectPressed() {
    if (!buttonRawPressed(BUTTON_SELECT_PIN)) {
      jamSelArmed = true;
      return false;
    }
    if (!jamSelArmed) return false;
    jamSelArmed = false;
    return true;
  }

  void changeDataRateNext() {
    dataRateIndex = (dataRateIndex + 1) % 3;
    setRadioParameters();
  }

  void changeDataRatePrev() {
    dataRateIndex = (dataRateIndex - 1 + 3) % 3;
    setRadioParameters();
  }

  void changePALevelNext() {
    paLevelIndex = (paLevelIndex + 1) % 4;
    setRadioParameters();
  }

  void changePALevelPrev() {
    paLevelIndex = (paLevelIndex - 1 + 4) % 4;
    setRadioParameters();
  }

  void navigateUp() {
    menuIndex = (menuIndex - 1 + menuSize) % menuSize;
  }

  void navigateDown() {
    menuIndex = (menuIndex + 1) % menuSize;
  }

  void changeOptionRight() {
    if (menuIndex == 0) {
      changeChannelNext();
    } else if (menuIndex == 1) {
      changePALevelNext();
    } else if (menuIndex == 2) {
      changeDataRateNext();
    } else if (menuIndex == 3) {
      toggleJamming();
    }
  }

  void changeOptionLeft() {
    if (menuIndex == 0) {
      changeChannelPrev();
    } else if (menuIndex == 1) {
      changePALevelPrev();
    } else if (menuIndex == 2) {
      changeDataRatePrev();
    } else if (menuIndex == 3) {
      toggleJamming();
    }
  }


  void jammer() {
    if (!jamming) {
      jamSweepCh = -1;
      return;
    }

    if (jamSelectPressed()) {
      toggleJammingInstant();
      return;
    }
    if (buttonExitPressed() || current_screen == 0) {
      stopJamming();
      jamSweepCh = -1;
      current_screen = 0;
      return;
    }

    const uint8_t noise[] = {
      0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55,
      0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55
    };
    const int rfStart = (channels * 5) + 1;
    const int rfEnd = rfStart + 22;
    if (jamSweepCh < rfStart || jamSweepCh >= rfEnd) jamSweepCh = rfStart;

    claimRadioSpi();
    radioSetChannel(jamSweepCh);
    RadioA.write(&noise, sizeof(noise));
    if (!jamming || jamSelectPressed()) {
      if (jamming) toggleJammingInstant();
      return;
    }
    RadioB.write(&noise, sizeof(noise));
    if (!jamming || jamSelectPressed()) {
      if (jamming) toggleJammingInstant();
      return;
    }
    RadioC.write(&noise, sizeof(noise));
    jamSweepCh++;
    if (jamSweepCh >= rfEnd) {
      jamSweepCh = rfStart;
      burstCount++;
    }
  }

  void updateDisplay() {
    u8g2.clearBuffer();
    uiResetChrome();
    drawScreenHeader("WLAN Jammer", jamming ? "LIVE" : "IDLE");


    char hero[28];
    if (jamming) {
      snprintf(hero, sizeof(hero), "WiFi CH %d  #%lu", channels, (unsigned long)burstCount);
    } else {
      snprintf(hero, sizeof(hero), "WiFi CH %d", channels);
    }
    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.drawStr((UI_W - u8g2.getUTF8Width(hero)) / 2, UI_CONTENT_TOP + 10, hero);

    u8g2.setFont(u8g2_font_5x7_tf);
    char meta[36];
    const int rfStart = (channels * 5) + 1;
    snprintf(meta, sizeof(meta), "2.4G  RF %d-%d  %s/%s",
             rfStart, rfStart + 21, paLabel(), rateLabel());
    u8g2.drawStr((UI_W - u8g2.getUTF8Width(meta)) / 2, UI_CONTENT_TOP + 21, meta);


    const int badgeY = UI_CONTENT_TOP + 26;
    if (jamming) {
      u8g2.drawBox(2, badgeY, UI_W - 4, 11);
      u8g2.setDrawColor(0);
      const char* live = "JAMMING";
      u8g2.drawStr((UI_W - u8g2.getUTF8Width(live)) / 2, badgeY + 8, live);
      u8g2.setDrawColor(1);
    } else {
      u8g2.drawFrame(2, badgeY, UI_W - 4, 11);
      const char* idle = "IDLE";
      u8g2.drawStr((UI_W - u8g2.getUTF8Width(idle)) / 2, badgeY + 8, idle);
    }

    u8g2.drawHLine(4, UI_CONTENT_TOP + 42, UI_W - 8);

    char channelText[8];
    snprintf(channelText, sizeof(channelText), "%d", channels);
    const char* values[] = {
      channelText,
      paLabel(),
      rateLabel(),
      jamming ? "ON" : "OFF"
    };

    for (int i = 0; i < menuSize; i++) {
      drawOptionRow(UI_CONTENT_TOP + 54 + i * 14, menuIndex == i, menuItems[i], values[i]);
    }

    const char* footer =
        (menuIndex == 0) ? "L/R channel  UP/DN move" :
        (menuIndex == 1) ? "L/R PA level  UP/DN move" :
        (menuIndex == 2) ? "L/R data rate UP/DN move" :
                           "L/R or SEL toggle";
    drawScreenFooter(footer);
    displayFlush();
  }

  void configure(RF24 &radio) {
    claimRadioSpi();
    radio.begin();
    radio.openWritingPipe(0xFFFFFFFFFF);
    radio.setAutoAck(false);
    radio.stopListening();
    radio.setRetries(0, 0);
    radio.setPALevel(RF24_PA_MAX, true);
    radio.setDataRate(RF24_2MBPS);
    radio.setCRCLength(RF24_CRC_DISABLED);
  }

  void jammerSetup() {
    esp_bt_controller_deinit();
    esp_wifi_stop();
    esp_wifi_deinit();

    uiButtonsBegin();

    menuIndex = 0;
    jamming = false;
    burstCount = 0;
    jamSweepCh = -1;
    jamSelArmed = true;
    channels = 1;
    paLevelIndex = 3;
    dataRateIndex = 2;
    setNeoPixelColour("0");

    radioSpiBegin(10000000);
    configure(RadioA);
    configure(RadioB);
    configure(RadioC);
    setRadioParameters();
    stopJamming();

    updateDisplay();
  }

  void jammerLoop() {
    if (buttonExitPressed() || current_screen == 0) {
      stopJamming();
      jamSweepCh = -1;
      current_screen = 0;
      return;
    }

    const int prevIndex = menuIndex;
    const int prevChannels = channels;
    const uint8_t prevPa = paLevelIndex;
    const uint8_t prevRate = dataRateIndex;



    if (jamming) {
      if (jamSelectPressed()) {
        toggleJammingInstant();
        return;
      }
    } else if (uiButtonEdge(BUTTON_SELECT_PIN, 100)) {
      toggleJammingInstant();
      return;
    }


    if (uiButtonEdge(BUTTON_UP_PIN)) navigateUp();
    else if (uiButtonEdge(BUTTON_DOWN_PIN)) navigateDown();
    else if (!jamming && uiButtonEdge(BTN_PIN_RIGHT)) {
      if (menuIndex == 3) {
        toggleJammingInstant();
        return;
      }
      changeOptionRight();
    } else if (!jamming && uiButtonEdge(BTN_PIN_LEFT)) {
      if (menuIndex == 3) {
        toggleJammingInstant();
        return;
      }
      changeOptionLeft();
    } else if (jamming && (uiButtonEdge(BTN_PIN_RIGHT, 70) || uiButtonEdge(BTN_PIN_LEFT, 70))) {

      toggleJammingInstant();
      return;
    }

    if (prevIndex != menuIndex || prevChannels != channels || prevPa != paLevelIndex ||
        prevRate != dataRateIndex) {
      lastBurstMs = millis();
      updateDisplay();
      claimRadioSpi();
    }

    if (jamming) {
      jammer();


      if (jamming && (millis() - lastBurstMs > 1200)) {
        lastBurstMs = millis();
        updateDisplay();
        claimRadioSpi();
      }
    }
  }
}
