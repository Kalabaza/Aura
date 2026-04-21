# Product

<!-- impeccable:product-schema 1 -->

## Platform

web

## Users
Makers who build and flash Aura themselves (3D-printed case, ESP32 Cheap Yellow Display) and keep it on a desk or shelf. The main job is an at-a-glance weather check from a distance; touch is occasional, for settings (units, language, location, brightness, night mode). Contributors are a secondary audience: they use the browser simulator to iterate on the UI without hardware.

## Product Purpose
Aura is an ESP32 weather widget for the 240×320 resistive-touch ESP32-2432S028R (CYD). It shows current conditions, a 7-day daily forecast and a 7-hour hourly forecast from Open-Meteo (no API key), with WiFiManager captive-portal setup, NTP clock, multi-language UI, and night/screen-off behavior. The `aura-sim/` simulator runs the same firmware and shows it in a browser for hardware-free development. Success: the weather reads instantly at a glance, and the simulator matches the device.

## Positioning
A small, open-source (GPL-3.0), self-built weather display with no API key, no cloud account, and a browser simulator that tracks the firmware, so the UI can be designed without owning the hardware.

## Operating Context
Runs on a desk or shelf, viewed from arm's length or farther, often in a dim room (night mode 8PM–6AM, optional screen-off timeout, touch wakes temporarily). Users configure via the "Aura" WiFi captive portal. Developers work in VS Code/PlatformIO; the simulator compiles `aura/aura.ino` itself.

## Capabilities and Constraints
- Pixel parity: the simulator runs the same sketch and LVGL 9.5.0 as the device.
- Five visual styles, picked in Settings (`Style`).
- Fonts are generated subsets, one family per style; a new character needs `fonts/generate.sh`.
- Weather art is drawn in code, with no bitmaps; ~320KB RAM and the 3MB app partition limit new assets.
- Touch-only input on a small resistive screen: no keyboard/mouse (except in the simulator), small targets, 500ms ignore period after wake.
- Strings live in `aura/translations.h`.
- Platform value `web` was chosen as the closest fit: the shipped device UI is LVGL on ESP32, and the web simulator is the only runnable design surface.

## Brand Commitments
Name: Aura. Captive-portal SSID: "Aura". Case design published on MakerWorld (https://makerworld.com/en/models/1382304-aura-smart-weather-forecast-display). No other brand identity is recorded.

## Evidence on Hand
UI implementation in `aura/aura.ino` and visual regression tests in `aura-sim/tests/`. No user research, testimonials, or usage data exist; do not invent any.

## Product Principles
1. Glanceable first: current temperature and conditions must be readable from across a desk; settings are secondary.
2. Device truth: a design that cannot be built in LVGL on the CYD within its memory and glyph limits is not a design.
3. Simulator parity: the simulator runs the firmware itself; there is no second UI.
4. Calm in the dark: night and screen-off behavior should never be harsh in a dim room.
5. Self-contained: no accounts, API keys, or cloud dependencies beyond public Open-Meteo and NTP.

## Accessibility & Inclusion
Multi-language UI (Spanish and others) must work with the available glyph set. Contrast and text size must stay legible on a small low-gamut LCD at distance. No formal standard is required.
