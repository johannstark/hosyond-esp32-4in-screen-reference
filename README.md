# Hosyond 4" Touch Screen ESP32 Display Reference Repo

This repository contains demos and instructions for getting started with the [**Hosyond 4" 320x480 Touch Screen**](https://www.amazon.com/dp/B0FGJJ24S1?ref=ppx_yo2ov_dt_b_fed_asin_title&th=1) equipped with an ESP32E WiFi+BT module and ST7796S display driver.

## Getting Started

### Prerequisites

1. **Visual Studio Code (VSCode)**
2. **PlatformIO IDE** extension installed in VSCode.

### Flashing Any Demo in this Repository

1. In VSCode, click on `File` -> `Open Folder` and select the **`tft-basic-demo`** folder (or whichever demo you want to run).
2. PlatformIO will automatically recognize it as a project.
3. Wait for PlatformIO to initialize and download the `bodmer/TFT_eSPI` library (this happens automatically).
4. Connect your Hosyond board to your computer using a USB Type-C cable.
5. In the PlatformIO sidebar (the ant icon) or the bottom status bar, click **Build** and then **Upload**.
6. PlatformIO will compile the code and flash it to the ESP32.
7. Done!

## Hardware Details

Based on the [official documentation](https://www.lcdwiki.com/4.0inch_ESP32-32E_Display), the board uses an ESP32-WROOM-32E module. The display is a 4.0-inch ST7796S SPI display with an XPT2046 resistive touch controller.

**Pin Mapping (configured in PlatformIO):**

* **Display (ST7796S):**
  * CS: IO15
  * DC (RS): IO2
  * RST: Shared with ESP32 EN (Set to -1 in software)
  * MOSI: IO13
  * SCLK: IO14
  * MISO: IO12
  * Backlight (BL): IO27
* **Touch Screen (XPT2046):**
  * CS: IO33
  * IRQ: IO36
  * DIN/DOUT/CLK: Shared with display SPI pins

### Free Pinouts (for Expansion)

Based on the manufacturer's [resource allocation sheet](/docs/ESP32E_ResourceAllocation.xlsx), the following ESP32 pins are **free** for you to use:

* **Completely Free:**
  * **IO39 / IO35**: Input only (No PWM/Output)
  * **IO32**: General IO (Also default I2C SDA)
  * **IO25**: General IO (Also default I2C SCL)
  * **IO21**: General IO (Also external SPI CS)
* **Conditionally Free:**
  * **IO18, IO19, IO23**: Free if you don't use the onboard MicroSD card slot.
  * **IO1, IO3**: Free if you don't use Hardware Serial (RX/TX).

## Demos Included in this Repository

### Demo 1: Drawing App & Clear Button

The `tft-basic-demo` project is a fully functional drawing application. It demonstrates:

* How to initialize the ST7796S display using the **manufacturer's exact initialization sequence** (applied as a runtime override in `main.cpp` using `applyHosyondInit()`, ensuring 100% portability without hacking library files).
* How to explicitly turn on the display backlight via `IO27`.
* How to read touch coordinates using the XPT2046 controller and map them to the screen using precise calibration data.
* How to use Bresenham's line algorithm to draw smooth, continuous lines between touch points, avoiding gaps when drawing fast.
* A functional "Clear" button rendered on the screen.

### Demo 2: LVGL Basics

The `lvgl-basics-demo` project is a minimum LVGL port for this hardware. It demonstrates:

* Display flush callback (`LVGL` -> `TFT_eSPI`).
* Touch input callback (`TFT_eSPI` -> `LVGL`).
* LVGL tick and timer handling in the standard Arduino loop.
* A small interactive UI with events, including a switch, slider, and progress bar that update dynamically.

## AI Agent Skill

This repository includes a custom skill for AI Agents (like Gemini/Antigravity) to help them understand this specific hardware and immediately assist you in writing UI code or fixing bugs. The skill is located in the `agent-skill.md` file at the root of the project.

### How to Install

1. Copy the `agent-skill.md` file and the `docs/` directory.
2. Place them in your agent's custom skills folder. Ensure the `agent-skill.md` file is renamed to `SKILL.md` (e.g., `~/.gemini/config/skills/hosyond-esp32-screen/SKILL.md`) and place the `docs/` directory alongside it so the agent can reference the hardware datasheets.
3. The agent will now automatically trigger this skill when you mention the Hosyond display, ST7796S, or related keywords, providing it with context on the hardware pinouts, PlatformIO requirements, and TFT/LVGL code patterns.

For platform-specific instructions on installing skills, please reference the official documentation:

* [Claude Agent Skills](https://platform.claude.com/docs/en/agents-and-tools/agent-skills/overview)
* [Antigravity Skills](https://antigravity.google/docs/skills)
* [GitHub Copilot Custom Skills](https://docs.github.com/en/copilot/how-tos/copilot-on-github/customize-copilot/customize-cloud-agent/add-skills)

***

Made with love ♥️ in Colombia 🇨🇴
