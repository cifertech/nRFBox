/* ____________________________
   This software is licensed under the MIT License:
   https://github.com/cifertech/nrfbox
   ________________________________________ */

#include "config.h"
#include "setting.h"
#include "SettingsStore.h"
#include <string.h>

Adafruit_NeoPixel pixels(NEOPIXEL_COUNT, NEOPIXEL_PIN, NEO_GRB + NEO_KHZ800);

static bool s_begun = false;
static int s_lastLit = -1;
static uint32_t s_lastColor = 0xFFFFFFFFu;

static uint32_t colourValue(const char* colour) {
  if (!colour) return 0;

  if (strcmp(colour, "red") == 0) return pixels.Color(12, 0, 0);
  if (strcmp(colour, "green") == 0) return pixels.Color(0, 12, 0);
  if (strcmp(colour, "blue") == 0) return pixels.Color(0, 0, 12);
  if (strcmp(colour, "yellow") == 0) return pixels.Color(12, 10, 0);
  if (strcmp(colour, "orange") == 0) return pixels.Color(12, 4, 0);
  if (strcmp(colour, "purple") == 0) return pixels.Color(10, 0, 12);
  if (strcmp(colour, "cyan") == 0) return pixels.Color(0, 10, 12);
  if (strcmp(colour, "white") == 0) return pixels.Color(10, 10, 10);
  if (strcmp(colour, "null") == 0 || strcmp(colour, "0") == 0) return 0;
  return 0;
}

void neoPixelEnsureBegun() {
  if (s_begun) return;
  pixels.begin();
  pixels.clear();
  pixels.show();
  s_begun = true;
  s_lastLit = 0;
  s_lastColor = 0;
}

void neopixelSetup() {

  settingsLoad();
  neoPixelActive = settings().neoPixelEnabled;
  neoPixelEnsureBegun();
  if (!neoPixelActive) {
    pixels.clear();
    pixels.show();
  }
}

void neopixelLoop() {}

void neoPixelOff() {
  if (!s_begun) return;
  if (s_lastLit == 0 && s_lastColor == 0) return;
  for (int i = 0; i < NEOPIXEL_COUNT; i++) {
    pixels.setPixelColor(i, 0);
  }
  pixels.show();
  s_lastLit = 0;
  s_lastColor = 0;
}

void setNeoPixelColour(const std::string& colour) {
  if (!neoPixelActive) return;
  neoPixelEnsureBegun();

  uint32_t colorValue = colourValue(colour.c_str());
  if (s_lastLit == NEOPIXEL_COUNT && s_lastColor == colorValue) return;

  for (int i = 0; i < NEOPIXEL_COUNT; i++) {
    pixels.setPixelColor(i, colorValue);
  }
  pixels.show();
  s_lastLit = colorValue ? NEOPIXEL_COUNT : 0;
  s_lastColor = colorValue;
}

void setNeoPixelLevel(int percent, const char* colour) {
  if (!neoPixelActive) return;
  neoPixelEnsureBegun();

  if (percent < 0) percent = 0;
  if (percent > 100) percent = 100;

  uint32_t colorValue = colourValue(colour);
  int lit = (percent * NEOPIXEL_COUNT + 50) / 100;
  if (percent > 0 && lit < 1) lit = 1;
  if (percent == 0) lit = 0;

  if (lit == s_lastLit && colorValue == s_lastColor) return;

  for (int i = 0; i < NEOPIXEL_COUNT; i++) {
    pixels.setPixelColor(i, (i < lit) ? colorValue : 0);
  }
  pixels.show();
  s_lastLit = lit;
  s_lastColor = colorValue;
}

void flash(int numberOfFlashes, const std::vector<std::string>& colors, const std::string& finalColour) {
  if (numberOfFlashes <= 0 || colors.empty()) {
    return;
  }

  for (int i = 0; i < numberOfFlashes; ++i) {
    for (const auto& color : colors) {
      setNeoPixelColour(color);
      delay(500);
    }
  }
  setNeoPixelColour(finalColour);
}
