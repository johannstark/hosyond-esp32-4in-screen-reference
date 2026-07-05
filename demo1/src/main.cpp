#include <Arduino.h>
#include <SPI.h>
#include <TFT_eSPI.h>
#include "ST7796_Init.h"

TFT_eSPI tft = TFT_eSPI();

// Button dimensions (Screen is 480x320 in landscape)
const int btnX = 390;
const int btnY = 260;
const int btnW = 90;
const int btnH = 60;

// Track last touch position for continuous drawing
int lastX = -1;
int lastY = -1;

void drawClearButton() {
  tft.fillRect(btnX, btnY, btnW, btnH, TFT_DARKGREY);
  tft.drawRect(btnX, btnY, btnW, btnH, TFT_WHITE);
  tft.setTextColor(TFT_WHITE, TFT_DARKGREY);
  tft.setTextSize(2);
  tft.setTextDatum(MC_DATUM); // Middle center
  tft.drawString("Clear", btnX + btnW / 2, btnY + btnH / 2);
}

// Function to draw a continuous thick line to prevent gaps when drawing fast
void drawThickLine(int x0, int y0, int x1, int y1, int r, uint16_t color) {
  int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
  int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
  int err = dx + dy, e2;
  
  while (1) {
    tft.fillCircle(x0, y0, r, color);
    if (x0 == x1 && y0 == y1) break;
    e2 = 2 * err;
    if (e2 >= dy) { err += dy; x0 += sx; }
    if (e2 <= dx) { err += dx; y0 += sy; }
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println("Starting Hosyond 4.0'' ESP32 Display Demo");

  // Turn on the backlight manually
  pinMode(27, OUTPUT);
  digitalWrite(27, HIGH);

  // Initialize the TFT
  tft.init();
  applyHosyondInit(tft); // Apply custom manufacturer gamma and contrast settings
  tft.setRotation(1); // Set to landscape mode (480x320)

  // Fill screen with black
  tft.fillScreen(TFT_BLACK);
  
  // Set text properties
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(2);
  tft.setTextDatum(TL_DATUM); // Top left
  
  // Print "Hello World"
  tft.setCursor(20, 20);
  tft.println("Hello World!");
  tft.println();
  tft.println("Hosyond 4.0'' ESP32 Display");
  tft.println("Touch the screen to draw.");

  // Calibration data perfectly maps touch coordinates to screen
  uint16_t calData[5] = { 252, 3653, 243, 3485, 7 };
  tft.setTouch(calData);

  // Draw the initial clear button
  drawClearButton();
}

void loop() {
  uint16_t x = 0, y = 0;
  
  // Check if the screen is touched
  bool pressed = tft.getTouch(&x, &y);
  
  if (pressed) {
    // Check if touch is inside the Clear button
    if (x >= btnX && x <= btnX + btnW && y >= btnY && y <= btnY + btnH) {
      tft.fillScreen(TFT_BLACK);
      drawClearButton();
      lastX = -1;
      lastY = -1;
      delay(200); // Debounce to prevent multiple clears from a single press
      return;
    }

    // Draw smooth lines to prevent gaps
    if (lastX != -1 && lastY != -1) {
      drawThickLine(lastX, lastY, x, y, 4, TFT_RED);
    } else {
      tft.fillCircle(x, y, 4, TFT_RED);
    }
    
    lastX = x;
    lastY = y;
  } else {
    // Reset last position when finger is lifted
    lastX = -1;
    lastY = -1;
  }
}
