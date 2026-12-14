/* ____________________________
   This software is licensed under the MIT License:
   https://github.com/cifertech/nrfbox
   ________________________________________ */

#include "config.h"
#include "graphics.h"
#include <string.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>

DisplayU8g2 u8g2(U8G2_R0);
Adafruit_ST7789 tft(TFT_CS, TFT_DC, TFT_RST);

static uint32_t radioSpiHz = 10000000;

static const int SRC_W = 128;
static const int SRC_H = 128;
static const int DST_W = 240;
static const int DST_H = 240;

static char chromeTitle[24] = "";
static char chromeRight[16] = "";
static char chromeFooter[40] = "";
static bool chromeHasHeader = false;
static bool chromeHasFooter = false;
static bool chromeHasProgress = false;
static bool chromeHasSelection = false;
static int chromePx = 0, chromePy = 0, chromePw = 0, chromePh = 0, chromePct = 0;
static int chromeSelX = 0, chromeSelY = 0, chromeSelW = 0, chromeSelH = 0;
static uint16_t chromeProgressColor = UI_ACCENT;

static char paintedTitle[24] = "";
static char paintedRight[16] = "";
static char paintedFooter[40] = "";
static bool chromePainted = false;
static bool progressPainted = false;
static int paintedPct = -1;
static int paintedPx = 0, paintedPy = 0, paintedPw = 0, paintedPh = 0;
static unsigned long lastFlushMs = 0;

static void holdSharedSelectsHigh() {
  digitalWrite(TFT_CS, HIGH);
  digitalWrite(SD_CS_PIN, HIGH);
  digitalWrite(NRF_CSN_PIN_A, HIGH);
  digitalWrite(NRF_CSN_PIN_B, HIGH);
  digitalWrite(NRF_CSN_PIN_C, HIGH);
}

void uiResetChrome() {


  chromeHasProgress = false;
  chromeHasSelection = false;
}

bool displayFlushThrottled(uint16_t minMs) {
  unsigned long now = millis();
  if (now - lastFlushMs < minMs) {
    return false;
  }
  displayFlush();
  return true;
}

void displayClaimTft() {
  holdSharedSelectsHigh();
  SPI.setFrequency(40000000);
}

void displayReleaseToRadio() {
  SPI.setDataMode(SPI_MODE0);
  SPI.setBitOrder(MSBFIRST);
  SPI.setFrequency(radioSpiHz);
}

void displayMarkFlushed() {
  lastFlushMs = millis();
  chromePainted = true;
}

void uiSetHeader(const char* title, const char* right) {
  chromeHasHeader = true;
  strncpy(chromeTitle, title ? title : "", sizeof(chromeTitle) - 1);
  chromeTitle[sizeof(chromeTitle) - 1] = '\0';
  strncpy(chromeRight, right ? right : "", sizeof(chromeRight) - 1);
  chromeRight[sizeof(chromeRight) - 1] = '\0';
}

void uiSetFooter(const char* text) {
  chromeHasFooter = true;
  strncpy(chromeFooter, text ? text : "", sizeof(chromeFooter) - 1);
  chromeFooter[sizeof(chromeFooter) - 1] = '\0';
}

void uiSetProgress(int x, int y, int w, int h, int percent, uint16_t color) {
  chromeHasProgress = true;
  chromePx = x;
  chromePy = y;
  chromePw = w;
  chromePh = h;
  chromePct = percent;
  chromeProgressColor = color;
}

void uiSetSelection(int x, int y, int w, int h) {
  chromeHasSelection = true;
  chromeSelX = x;
  chromeSelY = y;
  chromeSelW = w;
  chromeSelH = h;
}

static void paintSelectionBrackets() {
  if (!chromeHasSelection) return;

  const int x0 = uiScaleX(chromeSelX);
  const int y0 = uiScaleY(chromeSelY);
  const int x1 = uiScaleX(chromeSelX + chromeSelW) - 1;
  const int y1 = uiScaleY(chromeSelY + chromeSelH) - 1;

  const int len = max(10, uiScaleX(8));
  const uint16_t c = UI_ACCENT;


  auto hBar = [&](int x, int y, int w) {
    tft.drawFastHLine(x, y, w, c);
    tft.drawFastHLine(x, y + 1, w, c);
  };
  auto vBar = [&](int x, int y, int h) {
    tft.drawFastVLine(x, y, h, c);
    tft.drawFastVLine(x + 1, y, h, c);
  };


  hBar(x0, y0, len);
  vBar(x0, y0, len);

  hBar(x1 - len + 1, y0, len);
  vBar(x1 - 1, y0, len);

  hBar(x0, y1 - 1, len);
  vBar(x0, y1 - len + 1, len);

  hBar(x1 - len + 1, y1 - 1, len);
  vBar(x1 - 1, y1 - len + 1, len);
}

void radioSpiBegin(uint32_t hz) {
  radioSpiHz = hz;
  SPI.begin(NRF_SPI_SCK, NRF_SPI_MISO, NRF_SPI_MOSI, NRF_CSN_PIN_A);
  SPI.setDataMode(SPI_MODE0);
  SPI.setFrequency(hz);
  SPI.setBitOrder(MSBFIRST);
  pinMode(TFT_CS, OUTPUT);
  pinMode(SD_CS_PIN, OUTPUT);
  pinMode(NRF_CSN_PIN_A, OUTPUT);
  pinMode(NRF_CSN_PIN_B, OUTPUT);
  pinMode(NRF_CSN_PIN_C, OUTPUT);
  holdSharedSelectsHigh();
}

void claimRadioSpi() {
  digitalWrite(TFT_CS, HIGH);
  digitalWrite(SD_CS_PIN, HIGH);
  digitalWrite(NRF_CSN_PIN_A, HIGH);
  digitalWrite(NRF_CSN_PIN_B, HIGH);
  digitalWrite(NRF_CSN_PIN_C, HIGH);
  SPI.setDataMode(SPI_MODE0);
  SPI.setFrequency(radioSpiHz);
  SPI.setBitOrder(MSBFIRST);
}

void displayBegin() {
  pinMode(TFT_CS, OUTPUT);
  pinMode(TFT_DC, OUTPUT);
  pinMode(SD_CS_PIN, OUTPUT);
  pinMode(NRF_CSN_PIN_A, OUTPUT);
  pinMode(NRF_CSN_PIN_B, OUTPUT);
  pinMode(NRF_CSN_PIN_C, OUTPUT);
  holdSharedSelectsHigh();

  displaySetBrightness(255);
  SPI.begin(TFT_SCK, NRF_SPI_MISO, TFT_MOSI, TFT_CS);

  u8g2.begin();
  uiResetChrome();

  tft.init(240, 240, SPI_MODE0);
  tft.setRotation(2);
  tft.fillScreen(UI_BG);
}

static const int SKULL_BW = 100;
static const int SKULL_BH = 120;
static const int SKULL_BYTE_W = (SKULL_BW + 7) / 8;
static const int SKULL_FRAMES = 10;

static const unsigned char* skullFrame(int index) {
  static const unsigned char* const frames[SKULL_FRAMES] = {
    bitmap_icon_skull_loading_1,
    bitmap_icon_skull_loading_2,
    bitmap_icon_skull_loading_3,
    bitmap_icon_skull_loading_4,
    bitmap_icon_skull_loading_5,
    bitmap_icon_skull_loading_6,
    bitmap_icon_skull_loading_7,
    bitmap_icon_skull_loading_8,
    bitmap_icon_skull_loading_9,
    bitmap_icon_skull_loading_10
  };
  if (index < 0) index = 0;
  index %= SKULL_FRAMES;
  return frames[index];
}

static void drawSkullFrame1x(int16_t x, int16_t y, const uint8_t* bitmap, uint16_t color, uint16_t bg) {
  uint16_t line[SKULL_BW];
  tft.startWrite();
  for (int16_t j = 0; j < SKULL_BH; j++) {
    for (int16_t i = 0; i < SKULL_BW; i++) {
      uint8_t b = pgm_read_byte(&bitmap[j * SKULL_BYTE_W + (i >> 3)]);
      line[i] = (b & (uint8_t)(0x80 >> (i & 7))) ? color : bg;
    }
    tft.setAddrWindow(x, y + j, SKULL_BW, 1);
    tft.writePixels(line, SKULL_BW);
  }
  tft.endWrite();
}

static void drawSkullFrame15x(int16_t x, int16_t y, const uint8_t* bitmap, uint16_t color, uint16_t bg) {
  static const int OUT_W = (SKULL_BW * 3) / 2;
  static const int OUT_H = (SKULL_BH * 3) / 2;
  uint16_t line[OUT_W];

  tft.startWrite();
  for (int16_t dy = 0; dy < OUT_H; dy++) {
    const int16_t sy = (dy * SKULL_BH) / OUT_H;
    for (int16_t dx = 0; dx < OUT_W; dx++) {
      const int16_t sx = (dx * SKULL_BW) / OUT_W;
      uint8_t b = pgm_read_byte(&bitmap[sy * SKULL_BYTE_W + (sx >> 3)]);
      line[dx] = (b & (uint8_t)(0x80 >> (sx & 7))) ? color : bg;
    }
    tft.setAddrWindow(x, y + dy, OUT_W, 1);
    tft.writePixels(line, OUT_W);
  }
  tft.endWrite();
}

void displaySkullLoading(int frameDelayMs, uint16_t color, int repeats) {

  static const int OUT_W = (SKULL_BW * 3) / 2;
  static const int OUT_H = (SKULL_BH * 3) / 2;
  static const int numFrames = SKULL_FRAMES;

  if (frameDelayMs < 20) frameDelayMs = 20;
  if (repeats < 1) repeats = 1;

  holdSharedSelectsHigh();
  SPI.setFrequency(40000000);

  tft.fillScreen(ST77XX_BLACK);
  const int16_t logoX = (DST_W - OUT_W) / 2;
  const int16_t logoY = (DST_H - OUT_H) / 2;

  for (int r = 0; r < repeats; r++) {
    for (int i = 0; i < numFrames; i++) {
      drawSkullFrame15x(logoX, logoY, skullFrame(i), color, ST77XX_BLACK);
      delay(frameDelayMs);
    }
  }

  tft.fillScreen(UI_BG);

  chromePainted = false;
  paintedTitle[0] = '\0';
  paintedRight[0] = '\0';
  paintedFooter[0] = '\0';

  SPI.setDataMode(SPI_MODE0);
  SPI.setBitOrder(MSBFIRST);
  SPI.setFrequency(radioSpiHz);
}

static bool headerTextChanged() {
  return !chromePainted ||
         strcmp(paintedTitle, chromeTitle) != 0 ||
         strcmp(paintedRight, chromeRight) != 0;
}

static bool footerTextChanged() {
  return !chromePainted || strcmp(paintedFooter, chromeFooter) != 0;
}

static constexpr int CHROME_SRC_W = 6;
static constexpr int CHROME_SRC_H = 8;
static constexpr int CHROME_CELL_W = 9;
static constexpr int CHROME_CELL_H = 12;

static int chromeTextWidth15(const char* text) {
  int n = 0;
  if (!text) return 0;
  while (text[n]) n++;
  return n * CHROME_CELL_W;
}

static bool canvas1Pixel(const GFXcanvas1& canvas, int x, int y) {

  if (x < 0 || y < 0 || x >= CHROME_SRC_W || y >= CHROME_SRC_H) return false;
  const uint8_t* buf = canvas.getBuffer();
  const int rowBytes = (CHROME_SRC_W + 7) / 8;
  const uint8_t b = buf[y * rowBytes + (x >> 3)];
  return (b & (uint8_t)(0x80 >> (x & 7))) != 0;
}

static void printChromeText15(int16_t x, int16_t y, const char* text, uint16_t fg, uint16_t bg) {
  if (!text || !text[0]) return;
  static GFXcanvas1 glyph(CHROME_SRC_W, CHROME_SRC_H);
  uint16_t line[CHROME_CELL_W];
  int16_t cx = x;

  for (const char* p = text; *p; ++p) {
    glyph.fillScreen(0);
    glyph.drawChar(0, 0, (uint8_t)*p, 1, 0, 1);

    tft.startWrite();
    for (int j = 0; j < CHROME_CELL_H; j++) {
      const int sj = (j * 2) / 3;
      for (int i = 0; i < CHROME_CELL_W; i++) {
        const int si = (i * 2) / 3;
        line[i] = canvas1Pixel(glyph, si, sj) ? fg : bg;
      }
      tft.setAddrWindow(cx, y + j, CHROME_CELL_W, 1);
      tft.writePixels(line, CHROME_CELL_W);
    }
    tft.endWrite();
    cx = (int16_t)(cx + CHROME_CELL_W);
  }
}

static void paintHeader() {
  if (!chromeHasHeader) return;
  const int headerH = uiScaleY(UI_HEADER_H);

  tft.fillRect(0, 0, DST_W, headerH, UI_ACCENT);
  tft.drawFastHLine(0, headerH, DST_W, UI_HEADER);

  const int textY = max(1, (headerH - CHROME_CELL_H) / 2);
  printChromeText15(8, textY, chromeTitle, UI_HEADER, UI_ACCENT);
  if (chromeRight[0] != '\0') {
    const int tw = chromeTextWidth15(chromeRight);
    printChromeText15(DST_W - 8 - tw, textY, chromeRight, UI_HEADER, UI_ACCENT);
  }
  strncpy(paintedTitle, chromeTitle, sizeof(paintedTitle) - 1);
  paintedTitle[sizeof(paintedTitle) - 1] = '\0';
  strncpy(paintedRight, chromeRight, sizeof(paintedRight) - 1);
  paintedRight[sizeof(paintedRight) - 1] = '\0';
}

static void paintFooter() {
  if (!chromeHasFooter) return;
  const int footerY = uiScaleY(UI_FOOTER_Y);
  const int footerH = DST_H - footerY;

  tft.fillRect(0, footerY, DST_W, footerH, UI_ACCENT);
  tft.drawFastHLine(0, footerY, DST_W, UI_HEADER);

  const int tw = chromeTextWidth15(chromeFooter);
  const int textY = footerY + max(1, (footerH - CHROME_CELL_H) / 2);
  printChromeText15((DST_W - tw) / 2, textY, chromeFooter, UI_HEADER, UI_ACCENT);
  strncpy(paintedFooter, chromeFooter, sizeof(paintedFooter) - 1);
  paintedFooter[sizeof(paintedFooter) - 1] = '\0';
}

void displayPaintHeaderFooter() {
  paintHeader();
  paintFooter();
}

static bool progressChanged() {
  return !progressPainted ||
         paintedPct != chromePct ||
         paintedPx != chromePx || paintedPy != chromePy ||
         paintedPw != chromePw || paintedPh != chromePh;
}

static void paintProgress() {
  if (!chromeHasProgress) {
    progressPainted = false;
    paintedPct = -1;
    return;
  }
  int x = uiScaleX(chromePx);
  int y = uiScaleY(chromePy);
  int w = uiScaleX(chromePw);
  int h = max(5, uiScaleY(chromePh));
  int pct = chromePct;
  if (pct < 0) pct = 0;
  if (pct > 100) pct = 100;
  tft.drawRect(x, y, w, h, UI_LINE);
  tft.fillRect(x + 1, y + 1, w - 2, h - 2, UI_BG);
  int fill = ((w - 2) * pct) / 100;
  if (fill > 0) {
    tft.fillRect(x + 1, y + 1, fill, h - 2, chromeProgressColor);
  }
  paintedPct = pct;
  paintedPx = chromePx;
  paintedPy = chromePy;
  paintedPw = chromePw;
  paintedPh = chromePh;
  progressPainted = true;
}

void displaySkullScanFrame(int frameIndex, const char* title, int percent, uint16_t color) {

  static bool chromeReady = false;
  static int lastPct = -999;
  static char lastTitle[24] = "";
  const char* t = title ? title : "Scan";

  if (frameIndex == 0 || strcmp(lastTitle, t) != 0) {
    chromeReady = false;
  }

  holdSharedSelectsHigh();
  SPI.setFrequency(40000000);

  const int headerH = uiScaleY(UI_HEADER_H);
  const int progressY = uiScaleY(100);
  const int top = headerH + 1;
  const int bot = progressY - 2;
  const int areaH = bot - top;
  const int16_t logoX = (DST_W - SKULL_BW) / 2;
  int16_t logoY = top + (areaH - SKULL_BH) / 2;
  if (logoY < top) logoY = top;

  if (!chromeReady) {
    uiResetChrome();
    uiSetHeader(t, "LIVE");
    uiSetFooter("Please wait");
    strncpy(lastTitle, t, sizeof(lastTitle) - 1);
    lastTitle[sizeof(lastTitle) - 1] = '\0';

    tft.fillScreen(UI_BG);
    paintHeader();
    paintFooter();
    chromePainted = true;
    chromeReady = true;
    lastPct = -999;
  }

  int pct = percent;
  if (pct < 0) pct = ((frameIndex % 20) * 5);
  if (pct > 100) pct = 100;
  if (pct != lastPct) {
    uiSetProgress(20, 100, 88, 6, pct, UI_ACCENT);
    progressPainted = false;
    paintProgress();
    lastPct = pct;
  }


  drawSkullFrame1x(logoX, logoY, skullFrame(frameIndex), color, UI_BG);

  SPI.setDataMode(SPI_MODE0);
  SPI.setBitOrder(MSBFIRST);
  SPI.setFrequency(radioSpiHz);
}

void displayFlush() {
  holdSharedSelectsHigh();
  SPI.setFrequency(40000000);

  const uint8_t *buf = u8g2.getBufferPtr();
  uint16_t line[DST_W];
  uint8_t srcX[DST_W];
  for (int dx = 0; dx < DST_W; dx++) {
    srcX[dx] = (uint8_t)((dx * SRC_W) / DST_W);
  }

  const int headerH = chromeHasHeader ? uiScaleY(UI_HEADER_H) : 0;
  const int footerY = chromeHasFooter ? uiScaleY(UI_FOOTER_Y) : DST_H;


  const int contentTop = chromeHasHeader ? headerH + 1 : 0;
  const int contentBot = footerY;
  const bool redrawHeader = headerTextChanged();
  const bool redrawFooter = footerTextChanged();
  const bool redrawProgress = chromeHasProgress && progressChanged();


  const int progTop = (chromeHasProgress && progressPainted && !redrawProgress)
                          ? uiScaleY(chromePy)
                          : -1;
  const int progBot = (progTop >= 0)
                          ? uiScaleY(chromePy + max(1, chromePh))
                          : -1;


  tft.startWrite();
  for (int dy = contentTop; dy < contentBot; dy++) {
    if (progTop >= 0 && dy >= progTop && dy < progBot) {
      continue;
    }
    int srcY = (dy * SRC_H) / DST_H;
    const uint8_t *row = buf + (srcY / 8) * SRC_W;
    uint8_t mask = (uint8_t)(1 << (srcY & 7));
    for (int dx = 0; dx < DST_W; dx++) {
      line[dx] = (row[srcX[dx]] & mask) ? UI_FG : UI_BG;
    }
    tft.setAddrWindow(0, dy, DST_W, 1);
    tft.writePixels(line, DST_W);
  }
  tft.endWrite();

  if (redrawHeader) {
    paintHeader();
  }
  if (redrawFooter) {
    paintFooter();
  }
  chromePainted = true;
  if (chromeHasProgress && (redrawProgress || !progressPainted)) {
    paintProgress();
  }

  paintSelectionBrackets();

  lastFlushMs = millis();
  SPI.setDataMode(SPI_MODE0);
  SPI.setBitOrder(MSBFIRST);
  SPI.setFrequency(radioSpiHz);
}

void displaySetBrightness(uint8_t brightness) {


  static bool ready = false;
  if (!ready) {
    pinMode(TFT_BL_PIN, OUTPUT);
    digitalWrite(TFT_BL_PIN, LOW);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcAttach(TFT_BL_PIN, 20000, 8);
#else
    ledcSetup(0, 20000, 8);
    ledcAttachPin(TFT_BL_PIN, 0);
#endif
    ready = true;
  }

  uint8_t duty = brightness;
#if !TFT_BL_ACTIVE_HIGH
  duty = (uint8_t)(255 - brightness);
#endif

#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(TFT_BL_PIN, duty);
#else
  ledcWrite(0, duty);
#endif
}

struct UiBtnTrack {
  uint8_t pin;
  bool seenHigh;
  bool held;
  unsigned long lowSince;
  unsigned long lastFire;
};

static constexpr int kUiBtnSlots = 8;
static UiBtnTrack s_uiBtns[kUiBtnSlots];
static int s_uiBtnCount = 0;

static UiBtnTrack* uiBtnFind(uint8_t pin, bool create) {
  for (int i = 0; i < s_uiBtnCount; i++) {
    if (s_uiBtns[i].pin == pin) return &s_uiBtns[i];
  }
  if (!create || s_uiBtnCount >= kUiBtnSlots) return nullptr;
  UiBtnTrack& b = s_uiBtns[s_uiBtnCount++];
  b.pin = pin;
  b.seenHigh = false;
  b.held = false;
  b.lowSince = 0;
  b.lastFire = 0;
  return &b;
}

void uiButtonsBegin() {
  initButtonPin(BUTTON_UP_PIN);
  initButtonPin(BUTTON_DOWN_PIN);
  initButtonPin(BTN_PIN_LEFT);
  initButtonPin(BTN_PIN_RIGHT);
  initButtonPin(BUTTON_SELECT_PIN);
  initButtonPin(BUTTON_EXIT_PIN);
  uiButtonsReset();


  UiBtnTrack* sel = uiBtnFind(BUTTON_SELECT_PIN, false);
  if (sel) sel->lastFire = millis();
}

void uiButtonReset(uint8_t pin) {
  UiBtnTrack* b = uiBtnFind(pin, true);
  if (!b) return;
  b->held = false;
  b->lowSince = 0;
  b->seenHigh = !buttonRawPressed(pin);
}

void uiButtonsReset() {
  const uint8_t pins[] = {
    BUTTON_UP_PIN, BUTTON_DOWN_PIN, BTN_PIN_LEFT,
    BTN_PIN_RIGHT, BUTTON_SELECT_PIN, BUTTON_EXIT_PIN
  };
  for (uint8_t p : pins) uiButtonReset(p);
}

bool uiButtonEdge(uint8_t pin, uint16_t debounceMs) {
  UiBtnTrack* b = uiBtnFind(pin, true);
  if (!b) return false;

  const unsigned long now = millis();
  const bool pressed = buttonRawPressed(pin);
  if (!pressed) {
    b->seenHigh = true;
    b->held = false;
    b->lowSince = 0;
    return false;
  }


  if (!b->seenHigh || b->held) return false;

  if (b->lowSince == 0) {
    b->lowSince = now;
    return false;
  }



  const unsigned long holdMs = (pin == BUTTON_SELECT_PIN) ? 45 : 15;
  if (now - b->lowSince < holdMs) return false;
  if (now - b->lastFire <= debounceMs) return false;

  b->lastFire = now;
  b->held = true;
  return true;
}
