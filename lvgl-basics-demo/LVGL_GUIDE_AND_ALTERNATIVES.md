# LVGL on Hosyond 4.0" ESP32 Screen

This guide explains how the LVGL graphics library works, how it integrates with this board, and what alternatives exist if LVGL is not the best fit for your project.

## What LVGL Is

LVGL (Light and Versatile Graphics Library) is an embedded GUI framework for MCUs. It gives you:

- A widget system (buttons, labels, sliders, charts, lists, etc.)
- Layout and styling primitives
- Event-driven interaction
- Animation support
- Input device abstraction (touch, encoder, keypad)
- Display abstraction (any panel driver through callbacks)

In short: LVGL is to embedded UIs what a UI toolkit is to desktop/mobile apps.

## How LVGL Works Internally

LVGL is not a display driver. It is a rendering engine plus widget framework.

The architecture is usually:

1. Application/UI code creates objects (label, button, slider, etc.).
2. LVGL computes layout and invalidated regions that must be redrawn.
3. LVGL renders pixel data into a draw buffer.
4. Your display flush callback sends that buffer to the physical display.
5. LVGL calls flush-ready when transfer is complete.
6. Your input callback feeds touch/button state back to LVGL.

### Core Data Flow

- Output path: LVGL -> draw buffer -> flush callback -> TFT driver -> screen
- Input path: touch controller -> input callback -> LVGL indev -> widget events

### Timing Model

LVGL needs two timing calls from your loop:

- `lv_tick_inc(ms)` to advance internal time
- `lv_timer_handler()` to process animation, invalidation, events, and rendering

If these are not called regularly, animations stutter and touch feels laggy.

## How This Demo Integrates LVGL

In this repository's new demo folder (`demo2-lvgl-basics`), integration follows the standard LVGL porting pattern.

### 1. Hardware Display and Touch Bring-up

- TFT driver: `TFT_eSPI`
- Panel init: custom ST7796 sequence (`applyHosyondInit`) to match vendor settings
- Rotation: landscape (`480x320`)
- Touch: XPT2046 through `tft.getTouch()` with calibration values

### 2. LVGL Draw Buffer

A line buffer is allocated in RAM:

- Width: full screen width (`480`)
- Height: a small number of lines (`20`)

This keeps memory usage reasonable while allowing partial updates.

### 3. Display Flush Callback

The callback receives an area and pixel buffer from LVGL and sends it to TFT_eSPI:

1. Set address window (`x1,y1,w,h`)
2. Push the RGB565 data
3. Signal done with `lv_disp_flush_ready()`

### 4. Touch Input Callback

The callback polls touch state and returns:

- `LV_INDEV_STATE_PR` + coordinates when pressed
- `LV_INDEV_STATE_REL` when released

LVGL then routes these events to focused/target widgets.

### 5. UI Layer

Objects are created in `buildUi()`:

- Title and status labels
- A card-like container
- Switch for state changes
- Slider for value changes
- Progress bar synced with slider/switch values

Widget interactions are event callbacks (`LV_EVENT_VALUE_CHANGED`).

## Why This Pattern Is Good for End Users

- Board-specific low-level quirks stay in one place (driver + init helper).
- Application logic is mostly portable LVGL code.
- New screens can be built by composing widgets and events.
- Easier to scale than manual pixel drawing.

## Performance and Memory Notes for ESP32

### Memory

Main memory cost comes from:

- LVGL heap (`LV_MEM_SIZE`)
- Draw buffers
- Widget tree and styles

Practical tips:

- Start with modest draw buffers (for example, 10-40 lines).
- Keep fonts limited to sizes actually used.
- Disable LVGL features/widgets you do not need in `lv_conf.h`.

### CPU

Performance depends on:

- SPI frequency
- Frequency of `lv_timer_handler()`
- Number of animated objects
- Size/frequency of invalidated areas

Practical tips:

- Update only what changes.
- Avoid heavy full-screen redraw effects on every frame.
- Use simple styles for highest frame rate.

## Common Pitfalls

1. Wrong orientation or mirrored touch:
   - Fix `setRotation`, calibration, and coordinate mapping.
2. Nothing drawn on screen:
   - Verify flush callback and `lv_disp_flush_ready` are called.
3. Touch not working in widgets:
   - Verify indev callback reports correct pressed/released state.
4. Visual glitches:
   - Check color format (RGB565) and `LV_COLOR_DEPTH`.
5. Random crashes/resets:
   - Reduce buffer size or increase available memory headroom.

## Alternatives to LVGL

There is no single best library. Choice depends on UI complexity, flash/RAM budget, and development speed needs.

### 1. TFT_eSPI Only (Manual Drawing)

You already use this in `demo1`.

Pros:

- Minimal overhead
- Fast for simple UIs
- Direct low-level control

Cons:

- No widget framework
- You must handle redraw logic, state, focus, hit-testing manually
- Hard to scale as UI grows

Best for:

- Simple dashboards, gauges, or custom render loops

### 2. Arduino GFX Library

Pros:

- Broad display driver support
- API similar to Adafruit_GFX style workflows

Cons:

- Still mostly primitive drawing unless combined with another GUI layer
- Less complete UI framework than LVGL

Best for:

- Projects needing compatibility with many display controllers

### 3. Adafruit GFX Ecosystem

Pros:

- Very common and easy to learn
- Large number of examples

Cons:

- Limited widget system compared to LVGL
- May require custom glue for this specific board and touch stack

Best for:

- Beginner-friendly, low-to-medium complexity interfaces

### 4. SquareLine Studio + LVGL (Toolchain Option)

Not a different rendering engine, but a design workflow on top of LVGL.

Pros:

- Visual editor for LVGL screens
- Faster for UI iteration and handoff

Cons:

- Generated code still requires good embedded integration
- Can produce bulky output if not curated

Best for:

- Teams that want visual prototyping plus LVGL runtime

## Quick Decision Guide

- Choose LVGL when:
  - You need multiple screens, widgets, themes, events, and future growth.
- Choose raw TFT_eSPI when:
  - UI is tiny, static, and highly performance-constrained.
- Choose Arduino/Adafruit GFX style when:
  - You want simpler primitives and broad ecosystem familiarity.

## Suggested Learning Path for End Users

1. Run this demo and verify touch events.
2. Add one new widget (for example, button or arc).
3. Create a second screen and navigate between screens.
4. Move board-specific init into a reusable port module.
5. Add your project-specific logic behind event callbacks.

## Files in This Demo

- `platformio.ini`: board, libraries, TFT defines, LVGL include flag
- `include/lv_conf.h`: LVGL feature and memory config
- `include/ST7796_Init.h`: vendor-specific panel init sequence
- `src/main.cpp`: LVGL port callbacks, UI creation, loop timing

---

If you continue building on this repository, keep one clean hardware abstraction layer and one UI layer. That separation is what makes LVGL-based projects maintainable on ESP32.
