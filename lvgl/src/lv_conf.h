/* LVGL 9.5.0 configuration. Only values that differ from LVGL's defaults are listed; everything
 * else comes from lv_conf_internal.h. Unused widgets, themes, pixel formats and fonts are off
 * because each one is linked into the firmware through a table and costs flash. */
#ifndef LV_CONF_H
#define LV_CONF_H

#define LV_COLOR_DEPTH 16
#define LV_USE_STDLIB_MALLOC LV_STDLIB_CLIB
#define LV_USE_STDLIB_STRING LV_STDLIB_CLIB
#define LV_USE_STDLIB_SPRINTF LV_STDLIB_CLIB

/* Panics (and prints a backtrace on Serial) instead of hanging silently */
#ifndef __ASSEMBLY__
#include <stdlib.h>
#endif
#define LV_ASSERT_HANDLER abort();

/* The panel is RGB565; ARGB8888 is needed for the 40% opacity layer of disabled controls */
#define LV_DRAW_SW_SUPPORT_RGB565_SWAPPED 0
#define LV_DRAW_SW_SUPPORT_RGB565A8 0
#define LV_DRAW_SW_SUPPORT_RGB888 0
#define LV_DRAW_SW_SUPPORT_XRGB8888 0
#define LV_DRAW_SW_SUPPORT_ARGB8888_PREMULTIPLIED 0
#define LV_DRAW_SW_SUPPORT_L8 0
#define LV_DRAW_SW_SUPPORT_AL88 0
#define LV_DRAW_SW_SUPPORT_A8 0
#define LV_DRAW_SW_SUPPORT_I1 0

/* Fonts: only the generated subsets in aura/src */
#define LV_FONT_MONTSERRAT_14 0
#define LV_FONT_CUSTOM_DECLARE \
  LV_FONT_DECLARE(aura_almanac_16) \
  LV_FONT_DECLARE(aura_almanac_84) \
  LV_FONT_DECLARE(aura_almanac_bold_16) \
  LV_FONT_DECLARE(aura_gauge_13) \
  LV_FONT_DECLARE(aura_gauge_16) \
  LV_FONT_DECLARE(aura_gauge_56) \
  LV_FONT_DECLARE(aura_hills_12) \
  LV_FONT_DECLARE(aura_hills_15) \
  LV_FONT_DECLARE(aura_hills_76) \
  LV_FONT_DECLARE(aura_hills_bold_16) \
  LV_FONT_DECLARE(aura_pixel_16) \
  LV_FONT_DECLARE(aura_pixel_80) \
  LV_FONT_DECLARE(aura_sky_16) \
  LV_FONT_DECLARE(aura_sky_68) \
  LV_FONT_DECLARE(aura_sky_bold_16) \
  LV_FONT_DECLARE(aura_symbols)
#define LV_FONT_DEFAULT &aura_sky_16
#define LV_USE_FONT_COMPRESSED 1
/* The default also breaks after punctuation, which splits "Wi-Fi" and URLs across lines */
#define LV_TXT_BREAK_CHARS " "

/* The look comes from the theme in aura.ino */
#define LV_USE_THEME_DEFAULT 0
#define LV_USE_THEME_SIMPLE 0
#define LV_USE_THEME_MONO 0

#define LV_USE_ANIMIMG 0
#define LV_USE_ARC 0
#define LV_USE_ARCLABEL 0
#define LV_USE_CALENDAR 0
#define LV_USE_CANVAS 0
#define LV_USE_CHART 0
#define LV_USE_CHECKBOX 0
#define LV_USE_IMAGEBUTTON 0
#define LV_USE_LED 0
#define LV_USE_LINE 0
#define LV_USE_LIST 0
#define LV_USE_MENU 0
#define LV_USE_MSGBOX 0
#define LV_USE_ROLLER 0
#define LV_USE_SCALE 0
#define LV_USE_SPAN 0
#define LV_USE_SPINBOX 0
#define LV_USE_SPINNER 0
#define LV_USE_TABLE 0
#define LV_USE_TABVIEW 0
#define LV_USE_TILEVIEW 0
#define LV_USE_WIN 0
#define LV_LABEL_TEXT_SELECTION 0

/* lv_area_is_on(), used to skip shapes outside the strip being drawn */
#define LV_USE_PRIVATE_API 1

/* Touch is polled and the screen refreshed every 10ms instead of 33ms, so a tap shows sooner */
#define LV_DEF_REFR_PERIOD 10

#define LV_USE_GRID 0
#define LV_USE_OBSERVER 0
#define LV_BUILD_EXAMPLES 0
#define LV_BUILD_DEMOS 0

#endif /* LV_CONF_H */
