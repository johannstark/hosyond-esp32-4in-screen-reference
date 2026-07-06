#include <Arduino.h>
#include <SPI.h>
#include <TFT_eSPI.h>
#include <lvgl.h>

#include "ST7796_Init.h"

/**
 * @file main.cpp
 * @brief LVGL basic integration demo for the Hosyond 4.0-inch ESP32 display.
 *
 * This file demonstrates a complete minimum LVGL port on this hardware:
 * - Display flush callback (LVGL -> TFT_eSPI)
 * - Touch input callback (TFT_eSPI -> LVGL)
 * - LVGL tick and timer handling in the Arduino loop
 * - A small interactive UI with events (switch + slider + bar)
 */

namespace {

// The panel is used in landscape orientation for this demo.
constexpr uint16_t kScreenWidth = 480;
constexpr uint16_t kScreenHeight = 320;
constexpr uint8_t kBacklightPin = 27;

// Number of lines in the partial render buffer.
// Larger values can be faster, but require more RAM.
constexpr uint16_t kDrawBufferLines = 20;

// UI defaults used by the demo controls.
constexpr int kDefaultBrightness = 40;
constexpr int kConnectedBrightness = 100;
constexpr uint32_t kMainLoopDelayMs = 5;

TFT_eSPI tft = TFT_eSPI();

// A 20-line draw buffer balances RAM usage and rendering speed.
static lv_color_t g_draw_buffer[kScreenWidth * kDrawBufferLines];
static lv_disp_draw_buf_t g_draw_buf;

// Pointers to widgets we update from event callbacks.
lv_obj_t* g_status_label = nullptr;
lv_obj_t* g_brightness_label = nullptr;
lv_obj_t* g_progress_bar = nullptr;

// Last timestamp used to advance LVGL's internal tick counter.
uint32_t g_last_tick_ms = 0;

/**
 * @brief Copies one rendered LVGL area to the physical TFT.
 *
 * LVGL renders into an internal draw buffer and then invokes this callback with
 * a rectangular area that needs to be updated on-screen.
 *
 * @param disp LVGL display driver instance associated with the flush request.
 * @param area Rectangle to update (inclusive coordinates).
 * @param color_p Pointer to the first pixel in LVGL's rendered color buffer.
 */
void DisplayFlush(lv_disp_drv_t* disp, const lv_area_t* area, lv_color_t* color_p) {
  const uint16_t w = static_cast<uint16_t>(area->x2 - area->x1 + 1);
  const uint16_t h = static_cast<uint16_t>(area->y2 - area->y1 + 1);

  // Send exactly the invalidated rectangle to the TFT.
  tft.startWrite();
  tft.setAddrWindow(area->x1, area->y1, w, h);
  tft.pushColors(reinterpret_cast<uint16_t*>(color_p), static_cast<uint32_t>(w) * h, false);
  tft.endWrite();

  // Tell LVGL the flush operation for this area is complete.
  lv_disp_flush_ready(disp);
}

/**
 * @brief Reads touch state and reports it to LVGL as pointer input.
 *
 * This callback is polled by LVGL. When pressed, coordinates are clamped to
 * display bounds and reported as a pointer press event.
 *
 * @param indev_driver LVGL input driver instance (unused by this implementation).
 * @param data Output structure where current input state is written.
 */
void TouchRead(lv_indev_drv_t* indev_driver, lv_indev_data_t* data) {
  (void)indev_driver;

  uint16_t x = 0;
  uint16_t y = 0;
  const bool pressed = tft.getTouch(&x, &y);

  if (pressed) {
    // Clamp coordinates to visible bounds as a defensive guard.
    if (x >= kScreenWidth) {
      x = kScreenWidth - 1;
    }
    if (y >= kScreenHeight) {
      y = kScreenHeight - 1;
    }

    data->state = LV_INDEV_STATE_PR;
    data->point.x = static_cast<lv_coord_t>(x);
    data->point.y = static_cast<lv_coord_t>(y);
  } else {
    data->state = LV_INDEV_STATE_REL;
  }
}

/**
 * @brief Handles switch value changes.
 *
 * Updates the status label and sets the progress bar to a preset value that
 * represents connected or standby state.
 *
 * @param e LVGL event payload.
 */
void OnToggle(lv_event_t* e) {
  lv_obj_t* sw = lv_event_get_target(e);
  const bool on = lv_obj_has_state(sw, LV_STATE_CHECKED);

  lv_label_set_text(g_status_label, on ? "Status: Connected" : "Status: Standby");
  lv_bar_set_value(g_progress_bar, on ? kConnectedBrightness : kDefaultBrightness, LV_ANIM_ON);
}

/**
 * @brief Handles slider value changes.
 *
 * Mirrors the slider value into the brightness label and progress bar.
 *
 * @param e LVGL event payload.
 */
void OnSliderChanged(lv_event_t* e) {
  lv_obj_t* slider = lv_event_get_target(e);
  const int value = lv_slider_get_value(slider);

  // Static buffer avoids stack churn in a frequently called callback.
  static char text[32];
  snprintf(text, sizeof(text), "Brightness: %d%%", value);
  lv_label_set_text(g_brightness_label, text);
  lv_bar_set_value(g_progress_bar, value, LV_ANIM_ON);
}

/**
 * @brief Builds the demo widget tree on the active LVGL screen.
 *
 * Layout includes a header, status text, a content card, and interactive
 * controls that demonstrate event-driven updates.
 */
void BuildUi() {
  lv_obj_t* screen = lv_scr_act();
  lv_obj_set_style_bg_color(screen, lv_color_hex(0xF5F7FA), 0);

  // Header text that confirms LVGL is running on this board.
  lv_obj_t* title = lv_label_create(screen);
  lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
  lv_obj_set_style_text_color(title, lv_color_hex(0x1F2937), 0);
  lv_label_set_text(title, "Hosyond 4.0\" + LVGL Basics");
  lv_obj_align(title, LV_ALIGN_TOP_LEFT, 16, 12);

  // Status line updated by switch events.
  g_status_label = lv_label_create(screen);
  lv_obj_set_style_text_font(g_status_label, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(g_status_label, lv_color_hex(0x0F766E), 0);
  lv_label_set_text(g_status_label, "Status: Standby");
  lv_obj_align(g_status_label, LV_ALIGN_TOP_LEFT, 16, 44);

  // Main content card for interactive widgets.
  lv_obj_t* card = lv_obj_create(screen);
  lv_obj_set_size(card, 448, 220);
  lv_obj_align(card, LV_ALIGN_BOTTOM_MID, 0, -12);
  lv_obj_set_style_radius(card, 14, 0);
  lv_obj_set_style_bg_color(card, lv_color_hex(0xFFFFFF), 0);
  lv_obj_set_style_border_width(card, 1, 0);
  lv_obj_set_style_border_color(card, lv_color_hex(0xD1D5DB), 0);
  lv_obj_set_style_pad_all(card, 14, 0);
  lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);

  // Card title.
  lv_obj_t* cardTitle = lv_label_create(card);
  lv_label_set_text(cardTitle, "Interactive Controls");
  lv_obj_set_style_text_font(cardTitle, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(cardTitle, lv_color_hex(0x111827), 0);
  lv_obj_align(cardTitle, LV_ALIGN_TOP_LEFT, 0, 0);

  // Switch toggles the demo's connection state.
  lv_obj_t* sw = lv_switch_create(card);
  lv_obj_align(sw, LV_ALIGN_TOP_RIGHT, -6, -2);
  lv_obj_add_event_cb(sw, OnToggle, LV_EVENT_VALUE_CHANGED, nullptr);

  // Text that reflects the slider value.
  g_brightness_label = lv_label_create(card);
  lv_label_set_text(g_brightness_label, "Brightness: 40%");
  lv_obj_set_style_text_color(g_brightness_label, lv_color_hex(0x374151), 0);
  lv_obj_align(g_brightness_label, LV_ALIGN_TOP_LEFT, 0, 34);

  // Slider emits LV_EVENT_VALUE_CHANGED while touched and dragged.
  lv_obj_t* slider = lv_slider_create(card);
  lv_obj_set_width(slider, 360);
  lv_slider_set_range(slider, 0, 100);
  lv_slider_set_value(slider, kDefaultBrightness, LV_ANIM_OFF);
  lv_obj_align(slider, LV_ALIGN_TOP_LEFT, 0, 58);
  lv_obj_add_event_cb(slider, OnSliderChanged, LV_EVENT_VALUE_CHANGED, nullptr);

  // Progress bar mirrors the slider value (or switch preset) to show live updates.
  g_progress_bar = lv_bar_create(card);
  lv_obj_set_size(g_progress_bar, 360, 16);
  lv_bar_set_range(g_progress_bar, 0, 100);
  lv_bar_set_value(g_progress_bar, kDefaultBrightness, LV_ANIM_OFF);
  lv_obj_set_style_radius(g_progress_bar, 8, 0);
  lv_obj_align(g_progress_bar, LV_ALIGN_TOP_LEFT, 0, 102);

  // Helper text for first-time users.
  lv_obj_t* help = lv_label_create(card);
  lv_label_set_text(help, "Touch slider and switch to trigger LVGL events.");
  lv_obj_set_style_text_color(help, lv_color_hex(0x4B5563), 0);
  lv_obj_align(help, LV_ALIGN_BOTTOM_LEFT, 0, 0);
}

/**
 * @brief Initializes TFT panel and touch controller settings.
 *
 * Sequence:
 * 1) Enable backlight
 * 2) Initialize TFT driver and panel-specific command sequence
 * 3) Apply touch calibration for the selected rotation
 */
void InitDisplayAndTouch() {
  // 1) Enable panel backlight.
  pinMode(kBacklightPin, OUTPUT);
  digitalWrite(kBacklightPin, HIGH);

  // 2) Initialize TFT_eSPI and apply vendor-specific panel tuning.
  tft.init();
  applyHosyondInit(tft);
  tft.setRotation(1);  // 480x320 landscape

  // 3) Load touch calibration values measured for this screen + rotation.
  uint16_t calData[5] = {252, 3653, 243, 3485, 7};
  tft.setTouch(calData);
}

/**
 * @brief Initializes LVGL and registers display/input drivers.
 *
 * Registers:
 * - Draw buffer used for partial rendering
 * - Display driver (resolution + flush callback)
 * - Input driver (touch read callback)
 */
void InitLvgl() {
  // 1) Initialize LVGL internals.
  lv_init();

  // 2) Register the partial draw buffer used during rendering.
  lv_disp_draw_buf_init(&g_draw_buf, g_draw_buffer, nullptr, kScreenWidth * kDrawBufferLines);

  // 3) Register display driver callbacks and resolution.
  static lv_disp_drv_t display_driver;
  lv_disp_drv_init(&display_driver);
  display_driver.hor_res = kScreenWidth;
  display_driver.ver_res = kScreenHeight;
  display_driver.flush_cb = DisplayFlush;
  display_driver.draw_buf = &g_draw_buf;
  lv_disp_drv_register(&display_driver);

  // 4) Register touch input callback as LVGL pointer input.
  static lv_indev_drv_t input_driver;
  lv_indev_drv_init(&input_driver);
  input_driver.type = LV_INDEV_TYPE_POINTER;
  input_driver.read_cb = TouchRead;
  lv_indev_drv_register(&input_driver);
}

}  // namespace

void setup() {
  // Arduino entry point for one-time initialization.
  Serial.begin(115200);
  Serial.println("Starting demo2: LVGL basics for Hosyond 4.0\" display");

  // Bring up hardware, then LVGL, then create widgets.
  InitDisplayAndTouch();
  InitLvgl();
  BuildUi();

  // Capture initial timestamp for LVGL tick calculation.
  g_last_tick_ms = millis();
}

void loop() {
  // Arduino main loop: keep LVGL time and task processing running continuously.
  // Advance LVGL time based on real elapsed milliseconds.
  const uint32_t now = millis();
  const uint32_t elapsed = now - g_last_tick_ms;
  g_last_tick_ms = now;

  // Let LVGL process timers, animations, input, and redraw requests.
  lv_tick_inc(elapsed);
  lv_timer_handler();

  // Short delay yields CPU time while still keeping UI responsive.
  delay(kMainLoopDelayMs);
}
