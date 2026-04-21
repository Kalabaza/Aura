# Agent Guidelines for Aura

Aura is an ESP32 weather widget for the Cheap Yellow Display (ESP32-2432S028R, 240x320, resistive
touch). The firmware is one sketch, `aura/aura.ino`. The simulator (`aura-sim/`) compiles **that same
sketch and the same LVGL** for your computer and shows its pixels in a browser, so there is no second
UI to keep in sync: change `aura.ino` and both change.

## Commands

```bash
# Firmware (PlatformIO; pio lives in ~/.platformio/penv/bin if it is not on PATH)
pio run                        # build
pio run --target upload        # flash
pio run --target monitor       # serial output, 115200 baud

# Simulator (needs PlatformIO, a C++ compiler and Node 20+)
cd aura-sim
npm install                    # first time only; one small dev dependency
npm start                      # http://localhost:5173, rebuilds and restarts on every save
npm test                       # every screen against tests/references, exact pixels
npm run test:update            # accept the current screens as the new references
```

- `npm test` runs the last build: run `npm run build` first if `npm start` is not running.
- The simulator is built by `aura-sim/build.mjs` (compiler flags live there, not in `[env:sim]`).
- PlatformIO does not track `lvgl/src/lv_conf.h`. After changing it run `pio run -t clean`.
- Arduino IDE also works: board "ESP32 Dev Module", partition scheme "Huge App (3MB No OTA/1MB
  SPIFFS)", with `TFT_eSPI/User_Setup.h` and `lvgl/src/lv_conf.h` copied over the libraries' own.

## Layout

```
aura/aura.ino            the whole application, in sections: state, weather looks, styles, theme,
                         drawing, icons, the five main screens, widgets, main screen, splash,
                         location, settings, clock/touch, weather, setup
aura/translations.h      UI strings, one block per language
aura/src/aura_*.c        generated fonts; regenerate with fonts/generate.sh
fonts/                   the five typefaces (OFL) and the generator script
lvgl/src/lv_conf.h       LVGL options that differ from the defaults
TFT_eSPI/User_Setup.h    display pins and driver
platformio.ini           esp32dev (device) and sim (simulator) environments
aura-sim/host/           stand-ins for the Arduino headers, and main.cpp: the protocol to the page
aura-sim/device.mjs      starts the compiled firmware, mock Open-Meteo answers
aura-sim/server.mjs      build, watch, and bridge between firmware and page
aura-sim/index.html      the page: screen, touch, and controls for style, weather, clock, signal, Wi-Fi
aura-sim/tests/          visual-test.mjs and its references
```

## Rules

### UI
- Read DESIGN.md first. There are no bitmaps: `shape_icon()` and `pixel_icon()` draw weather.
- New weather look: add it to `enum Look`, `sky_for()`, both icon functions and `draw_pixel()`.
- New style: append to `enum StyleId`, `STYLES[]` and `style_names` in every language, write its
  `draw_*()`, and add its fonts to `fonts/generate.sh` and `lv_conf.h`.
- Widget styling lives in `theme_apply_cb()` as shared styles. Do not style widgets one by one.
- The main screen is one object drawn by its style, not made of widgets.
- Redraw only what changed: invalidate the smallest area. An idle screen
  repaints the clock once a minute and nothing else.
- An LVGL draw task costs far more than a few pixels. For a shape made of many small pieces write to
  the strip, as `draw_hill()` does.
- Touch targets are at least 36px high; use `lv_obj_set_ext_click_area()` where the drawing is smaller.
- After a UI change run the tests, look at `tests/output/*.png`, then update the references.

### Strings and fonts
- Add a string to `LocalizedStrings` and to every language in `STRINGS`, in the same position.
- A new character needs `fonts/generate.sh`; the simulator shows the same missing-glyph box as the device.
- Check all seven languages in all five styles: German and Swedish are the longest.

### Memory and flash
- RAM is about 320KB in total. Parse HTTP bodies from the stream with a filter (`fetch_json()`).
- Turning on an LVGL widget, theme, pixel format or built-in font costs flash even if barely used.
- Use plain HTTP for Open-Meteo: an `https://` URL links the TLS stack.
- Do not write preferences on every slider step; flash wears out.
- Never block in `tick_cb()`. `getLocalTime()` needs an explicit timeout of 0.

### Code style
- C++ formatted with `.clang-format` (Google base, Allman braces, 2 spaces, 100 columns).
- `lowercase_snake_case` functions and variables, `UPPER_SNAKE_CASE` constants, `PascalCase` types.
- File-scope symbols are `static`. Declare functions before use, and types above the first function:
  the simulator compiles the sketch as plain C++, and Arduino inserts prototypes at the top.
- When the sketch uses a new Arduino or library call, add it to `aura-sim/host/`.
- Log errors with `Serial.println()`; the simulator page shows them.

## Behavior worth knowing
- Weather refreshes every 10 minutes, or after 1 minute when a fetch failed. Units, language and
  daily/hourly redraw from the cached forecast without a fetch.
- Night mode is 8pm to 6am. Settings close after 30s without a touch.
- With no saved Wi-Fi the setup portal (SSID "Aura") stays up; with saved Wi-Fi it closes after 180s
  and the device keeps reconnecting in the background.
- Preference keys in NVS are read by devices already in use: do not rename them.

## What the simulator cannot tell you
Colors on the real panel, touch calibration, SPI speed, heap pressure, the captive portal and real
Wi-Fi. Check those on hardware before a release.

## Versions
Pinned in `platformio.ini`: LVGL 9.5.0, TFT_eSPI 2.5.43, ArduinoJson 7.4.3, WiFiManager 2.0.17,
XPT2046_Touchscreen 1.4. Do not float them; LVGL minor releases change widget internals.

License: GPL 3.0. The fonts are under the SIL Open Font License (`fonts/OFL-*.txt`).
