/* ____________________________
   This software is licensed under the MIT License:
   https://github.com/cifertech/nrfbox
   ________________________________________ */

#ifndef DISPLAY_H
#define DISPLAY_H

#include <Arduino.h>
#include <U8g2lib.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>

class U8G2_SH1107_128X128_F_NULL : public U8G2 {
 public:
  U8G2_SH1107_128X128_F_NULL(const u8g2_cb_t *rotation) : U8G2() {
    u8g2_Setup_sh1107_128x128_f(&u8g2, rotation, u8x8_byte_empty, u8x8_dummy_cb);
  }
};

using DisplayU8g2 = U8G2_SH1107_128X128_F_NULL;

extern DisplayU8g2 u8g2;
extern Adafruit_ST7789 tft;

static const uint16_t UI_BG     = 0x0841;
static const uint16_t UI_FG     = 0xEF7D;
static const uint16_t UI_HEADER = 0x2140;
static const uint16_t UI_FOOTER = 0x2140;
static const uint16_t UI_ACCENT = 0xB721;
static const uint16_t UI_OK     = 0xB721;
static const uint16_t UI_WARN   = 0xFBE4;
static const uint16_t UI_LINE   = 0x4A69;
static const uint16_t UI_TEXT   = 0xFFFF;

void displayBegin();
void displayFlush();

bool displayFlushThrottled(uint16_t minMs = 120);
void displaySetBrightness(uint8_t brightness);

static const int TFT_W = 240;
static const int TFT_H = 240;
void displayClaimTft();
void displayReleaseToRadio();
void displayPaintHeaderFooter();
void displayMarkFlushed();

void displaySkullLoading(int frameDelayMs = 100, uint16_t color = UI_ACCENT,
                         int repeats = 2);

void displaySkullScanFrame(int frameIndex, const char* title, int percent = -1,
                           uint16_t color = UI_ACCENT);

void uiResetChrome();
void uiSetHeader(const char* title, const char* right = nullptr);
void uiSetFooter(const char* text);
void uiSetProgress(int x, int y, int w, int h, int percent, uint16_t color = UI_ACCENT);

void uiSetSelection(int x, int y, int w, int h);

inline int uiScaleX(int x) { return (x * 240) / 128; }
inline int uiScaleY(int y) { return (y * 240) / 128; }

void radioSpiBegin(uint32_t hz);
void claimRadioSpi();

inline void initButtonPin(uint8_t pin) {


  pinMode(pin, INPUT_PULLUP);
}

inline bool buttonRawPressed(uint8_t pin) {
  return digitalRead(pin) == LOW;
}

void uiButtonsBegin();
void uiButtonsReset();
bool uiButtonEdge(uint8_t pin, uint16_t debounceMs = 180);
void uiButtonReset(uint8_t pin);

#endif
