#include <Arduino.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <TFT_eSPI.h>
#include <WiFiManager.h>
#include <XPT2046_Touchscreen.h>
#include <esp_system.h>
#include <lvgl.h>
#include <time.h>

#include "translations.h"

// The simulator (aura-sim/host) compiles this file as plain C++, so declare functions before use.

#define XPT2046_IRQ 36   // T_IRQ
#define XPT2046_MOSI 32  // T_DIN
#define XPT2046_MISO 39  // T_OUT
#define XPT2046_CLK 25   // T_CLK
#define XPT2046_CS 33    // T_CS
#define LCD_BACKLIGHT_PIN 21
#define SCREEN_WIDTH 240
#define SCREEN_HEIGHT 320
#define DRAW_BUF_SIZE (SCREEN_WIDTH * SCREEN_HEIGHT / 10 * (LV_COLOR_DEPTH / 8))

#define LATITUDE_DEFAULT "51.5074"
#define LONGITUDE_DEFAULT "-0.1278"
#define LOCATION_DEFAULT "London"
#define DEFAULT_CAPTIVE_SSID "Aura"
#define WEATHER_UPDATE_INTERVAL 600000UL  // 10 minutes
#define WEATHER_RETRY_INTERVAL 60000UL    // after a failed fetch
#define WEATHER_STALE_MS 1800000UL        // show the data's age after 30 minutes
#define SETTINGS_TIMEOUT_MS 30000UL
#define HINT_MS 6000
#define WAKE_IGNORE_MS 500

// Night mode starts at 8pm and ends at 6am
#define NIGHT_MODE_START_HOUR 20
#define NIGHT_MODE_END_HOUR 6

static const uint16_t SCREEN_TIMEOUTS[] = {0, 5, 10, 15, 30, 60};  // seconds, 0 is never
static const int NUM_TIMEOUTS = sizeof(SCREEN_TIMEOUTS) / sizeof(SCREEN_TIMEOUTS[0]);

// ---------------------------------------------------------------- state

static SPIClass touchscreenSPI(VSPI);
static XPT2046_Touchscreen touchscreen(XPT2046_CS, XPT2046_IRQ);
static TFT_eSPI tft;
static uint32_t draw_bufs[2][DRAW_BUF_SIZE / 4];  // one is drawn while the other is sent

static Preferences prefs;
static bool use_fahrenheit = false;
static bool use_24_hour = false;
static bool use_night_mode = false;
static bool use_screen_off = false;
static uint32_t day_brightness = 255;
static uint32_t night_brightness = 64;
static uint32_t screen_off_timeout = SCREEN_TIMEOUTS[NUM_TIMEOUTS / 2];
static Language current_language = LANG_EN;
static uint32_t style_id = 0;
static char latitude[16];
static char longitude[16];
static String location;

static bool night_mode_active = false;
static bool screen_off_active = false;
static uint32_t last_interaction_ms = 0;
static uint32_t woke_ms = 0;  // when a touch last woke the screen

// The last good forecast in Celsius. Units, language and card changes redraw it without a fetch.
struct ForecastRow
{
  uint8_t when;  // weekday (daily) or hour (hourly)
  uint8_t code;  // WMO weather code
  bool is_day;
  float left;  // low (daily) or precipitation probability (hourly)
  float temp;  // high (daily) or temperature (hourly)
};
struct Weather
{
  bool valid;
  float temp;
  float feels_like;
  uint8_t code;
  bool is_day;
  ForecastRow daily[7];
  ForecastRow hourly[7];
};
static Weather weather;
static uint32_t last_weather_ok_ms = 0;
static uint32_t last_fetch_ms = 0;
static bool weather_failed = false;

enum SettingsPage
{
  PAGE_HOME,
  PAGE_SCREEN,  // from here on in the order of settings_pages in translations.h
  PAGE_NIGHT,
  PAGE_WEATHER,
  PAGE_LOOK,
  PAGE_WIFI,
  PAGE_COUNT
};

// Binding between a slider and the preference it edits
struct Brightness
{
  uint32_t* value;
  const char* key;
};

// Weather as the drawings see it
enum Look
{
  LOOK_CLEAR,
  LOOK_PARTLY,
  LOOK_CLOUDY,
  LOOK_FOG,
  LOOK_RAIN,
  LOOK_SLEET,
  LOOK_SNOW,
  LOOK_STORM
};

struct Sky
{
  Look look;
  uint8_t level;  // 1 light, 2 normal, 3 heavy
  bool disc;      // sun or moon showing
  bool is_day;
};

// Scenes are lit four ways
enum Mood
{
  MOOD_FAIR,
  MOOD_GREY,
  MOOD_STORM,
  MOOD_NIGHT
};

// Text built for one draw call
struct Text
{
  char s[40];
};

// Small icon, two numbers: the forecast as lines of text
struct Rows
{
  int name_x, icon_x, left_x, temp_x, icon_size;
  int baseline, pitch;  // first text line, distance between lines
  const lv_font_t* strong;
  lv_color_t ink, left, temp;
};

static JsonDocument geo_doc;
static bool show_hourly = false;
static bool hint_shows = false;
static char clock_text[32];
static char detail_text[40];   // "Feels like", or the age of the data once it is stale
static int8_t wifi_level = 0;  // 0-4 bars, -1 offline

// Main screen; null while a splash owns the screen
static lv_obj_t* main_view;
static lv_obj_t* lbl_note;  // hints and problems, over the forecast

// Splash
static lv_obj_t* loading_icon;

// The open settings page. The location and reset panels are children of it and die with it.
static lv_obj_t* settings_panel;
static lv_obj_t* keyboard;
static lv_obj_t* location_input;
static lv_obj_t* results_dropdown;
static lv_obj_t* btn_save_location;

static const LocalizedStrings& tr() { return STRINGS[current_language]; }

static void apply_backlight();
static void create_ui();
static void create_settings(SettingsPage page);
static void fetch_and_update_weather();
static void render_weather();
static void tick_cb(lv_timer_t* timer);
static void touchscreen_read(lv_indev_t* indev, lv_indev_data_t* data);
static void update_texts();

// ---------------------------------------------------------------- weather looks

// WMO weather interpretation codes, https://open-meteo.com/en/docs
static Sky sky_for(int code, bool is_day)
{
  switch (code)
  {
    case 0:
      return {LOOK_CLEAR, 0, true, is_day};
    case 1:  // mainly clear
      return {LOOK_PARTLY, 1, true, is_day};
    case 2:  // partly cloudy
      return {LOOK_PARTLY, 2, true, is_day};
    case 3:  // overcast
      return {LOOK_CLOUDY, 3, false, is_day};
    case 45:
    case 48:
      return {LOOK_FOG, 2, false, is_day};
    case 51:  // drizzle
    case 53:
    case 55:
      return {LOOK_RAIN, 1, false, is_day};
    case 56:  // freezing drizzle and rain
    case 57:
    case 66:
    case 67:
      return {LOOK_SLEET, 2, false, is_day};
    case 61:  // slight rain and showers: the sun or moon still shows
    case 80:
    case 81:
      return {LOOK_RAIN, 2, true, is_day};
    case 63:
      return {LOOK_RAIN, 2, false, is_day};
    case 65:
    case 82:
      return {LOOK_RAIN, 3, false, is_day};
    case 77:  // snow grains
      return {LOOK_SNOW, 1, false, is_day};
    case 71:
    case 73:
    case 75:
    case 85:
      return {LOOK_SNOW, 2, false, is_day};
    case 86:
      return {LOOK_SNOW, 3, false, is_day};
    case 95:
      return {LOOK_STORM, 2, false, is_day};
    case 96:  // with hail
    case 99:
      return {LOOK_STORM, 3, false, is_day};
    default:
      return {LOOK_PARTLY, 2, true, is_day};
  }
}

static Sky current_sky = {LOOK_PARTLY, 2, true, true};

static bool is_dark() { return night_mode_active || !current_sky.is_day; }

static Mood mood()
{
  if (is_dark())
    return MOOD_NIGHT;
  if (current_sky.look == LOOK_STORM)
    return MOOD_STORM;
  return current_sky.look <= LOOK_PARTLY ? MOOD_FAIR : MOOD_GREY;
}

// ---------------------------------------------------------------- styles

// Order matches style_names in translations.h; saved in flash, so only append.
enum StyleId
{
  STYLE_SKY,
  STYLE_ALMANAC,
  STYLE_GAUGE,
  STYLE_PIXEL,
  STYLE_HILLS,
  STYLE_COUNT
};

struct Colors
{
  uint32_t bg, ink, dim, control, accent, on_accent, border;
};

struct Style
{
  void (*draw)(lv_layer_t* layer);  // the main screen
  void (*icon)(lv_layer_t* layer, int x, int y, int size, const Sky& sky);
  const lv_font_t* font;
  uint8_t radius;
  uint8_t toggle_radius;
  uint8_t border;
  uint8_t split;     // above: tap for settings. Below: the forecast, its marker first
  uint8_t status_h;  // height of the area with the clock and the Wi-Fi bars
  Colors day;
  Colors dark;
};

static void draw_sky(lv_layer_t* layer);
static void draw_almanac(lv_layer_t* layer);
static void draw_gauge(lv_layer_t* layer);
static void draw_pixel(lv_layer_t* layer);
static void draw_hills(lv_layer_t* layer);
static void shape_icon(lv_layer_t* layer, int x, int y, int size, const Sky& sky);
static void pixel_icon(lv_layer_t* layer, int x, int y, int size, const Sky& sky);

static const Style STYLES[STYLE_COUNT] = {
    {draw_sky,
     shape_icon,
     &aura_sky_16,
     10,
     12,
     0,
     136,
     26,
     {0xeaf1f8, 0x17324f, 0x56708a, 0xd3e0ec, 0x1f67b5, 0xffffff, 0},
     {0x111a3c, 0xffffff, 0xa9b6d6, 0x29355f, 0x8fc1f5, 0x0b1233, 0}},
    {draw_almanac,
     shape_icon,
     &aura_almanac_16,
     0,
     0,
     1,
     137,
     28,
     {0xf6f6f3, 0x101010, 0x5c5b57, 0xf6f6f3, 0x101010, 0xf6f6f3, 0x101010},
     {0x101010, 0xd8d6cf, 0xa09e97, 0x101010, 0xd8d6cf, 0x101010, 0xd8d6cf}},
    {draw_gauge,
     shape_icon,
     &aura_gauge_16,
     4,
     4,
     0,
     190,
     38,
     {0x21262b, 0xf2f5f4, 0xa3afaf, 0x424950, 0xff6a45, 0x1d1410, 0},
     {0x0c0f11, 0xc9cfcf, 0x8a9494, 0x20272a, 0xd95a3b, 0x140e0b, 0}},
    {draw_pixel,
     pixel_icon,
     &aura_pixel_16,
     0,
     0,
     2,
     148,
     26,
     {0x2b2447, 0xffffff, 0xc9bfe6, 0x4a3f73, 0xffd541, 0x2b2447, 0x120d24},
     {0x1a1530, 0xffffff, 0xa79dc4, 0x342b55, 0xd9b437, 0x1a1530, 0x0a0716}},
    {draw_hills,
     shape_icon,
     &aura_hills_15,
     16,
     12,
     0,
     136,
     28,
     {0x0f4650, 0xeafaf6, 0xa8d3cd, 0x1f6a70, 0xffd166, 0x0f3a44, 0},
     {0x130f30, 0xf0e8ff, 0xb3a6d6, 0x2f2659, 0xffd98a, 0x130f30, 0}},
};

static struct
{
  lv_color_t bg, ink, dim, control, accent, on_accent, border;
} pal;
static const uint32_t DANGER = 0xc62828;

static lv_style_t st_ground, st_raised, st_accent, st_muted, st_knob, st_knob_on, st_toggle,
    st_focus, st_pad, st_keys, st_placeholder, st_off;

static void apply_palette()
{
  // Restyling repaints the whole screen, so do it only for a new combination
  static int applied = -1;
  const int wanted = style_id * 2 + is_dark();
  if (wanted == applied)
    return;
  applied = wanted;

  const Style& s = STYLES[style_id];
  const Colors& c = is_dark() ? s.dark : s.day;
  pal.bg = lv_color_hex(c.bg);
  pal.ink = lv_color_hex(c.ink);
  pal.dim = lv_color_hex(c.dim);
  pal.control = lv_color_hex(c.control);
  pal.accent = lv_color_hex(c.accent);
  pal.on_accent = lv_color_hex(c.on_accent);
  pal.border = lv_color_hex(c.border);
  const lv_color_t off = lv_color_mix(pal.ink, pal.bg, 110);

  lv_style_set_bg_color(&st_ground, pal.bg);
  lv_style_set_text_color(&st_ground, pal.ink);
  lv_style_set_text_font(&st_ground, s.font);
  lv_style_set_bg_color(&st_raised, pal.control);
  lv_style_set_text_color(&st_raised, pal.ink);
  lv_style_set_radius(&st_raised, s.radius);
  lv_style_set_border_width(&st_raised, s.border);
  lv_style_set_border_color(&st_raised, pal.border);
  lv_style_set_bg_color(&st_accent, pal.accent);
  lv_style_set_radius(&st_accent, s.radius);
  lv_style_set_text_color(&st_accent, pal.on_accent);
  lv_style_set_bg_color(&st_muted, off);
  lv_style_set_text_color(&st_off, off);
  lv_style_set_bg_color(&st_knob, pal.dim);
  lv_style_set_bg_color(&st_knob_on, pal.on_accent);
  lv_style_set_radius(&st_toggle, s.toggle_radius);
  lv_style_set_border_color(&st_focus, pal.accent);
  lv_style_set_text_color(&st_placeholder, pal.dim);
  lv_obj_report_style_change(NULL);
}

// ---------------------------------------------------------------- theme

// The widget look: flat, with each style's colors, corners and border. Styles are shared, so a
// palette change recolors every widget at once and no widget carries its own copies.
static void theme_apply_cb(lv_theme_t* theme, lv_obj_t* obj)
{
  (void)theme;
  const lv_style_selector_t checked_part = LV_PART_INDICATOR | LV_STATE_CHECKED;
  if (lv_obj_get_parent(obj) == NULL)
  {
    lv_obj_add_style(obj, &st_ground, 0);
  }
  else if (lv_obj_check_type(obj, &lv_button_class))
  {
    lv_obj_add_style(obj, &st_raised, 0);
    lv_obj_add_style(obj, &st_accent, LV_STATE_CHECKED);
    lv_obj_add_style(obj, &st_accent, LV_STATE_PRESSED);
    lv_obj_add_style(obj, &st_raised, LV_STATE_DISABLED);
    lv_obj_add_style(obj, &st_off, LV_STATE_DISABLED);
  }
  else if (lv_obj_check_type(obj, &lv_switch_class))
  {
    lv_obj_add_style(obj, &st_raised, 0);
    lv_obj_add_style(obj, &st_accent, checked_part);
    lv_obj_add_style(obj, &st_knob, LV_PART_KNOB);
    lv_obj_add_style(obj, &st_knob_on, LV_PART_KNOB | LV_STATE_CHECKED);
    for (lv_part_t part : {LV_PART_MAIN, LV_PART_INDICATOR, LV_PART_KNOB})
      lv_obj_add_style(obj, &st_toggle, part);
  }
  else if (lv_obj_check_type(obj, &lv_slider_class))
  {
    lv_obj_add_style(obj, &st_raised, 0);
    lv_obj_add_style(obj, &st_accent, LV_PART_INDICATOR);
    lv_obj_add_style(obj, &st_muted, LV_PART_INDICATOR | LV_STATE_DISABLED);
    lv_obj_add_style(obj, &st_accent, LV_PART_KNOB);
    lv_obj_add_style(obj, &st_muted, LV_PART_KNOB | LV_STATE_DISABLED);
    for (lv_part_t part : {LV_PART_MAIN, LV_PART_INDICATOR, LV_PART_KNOB})
      lv_obj_add_style(obj, &st_toggle, part);
  }
  else if (lv_obj_check_type(obj, &lv_dropdown_class))
  {
    lv_obj_add_style(obj, &st_raised, 0);
    lv_obj_add_style(obj, &st_pad, 0);
    lv_obj_add_style(obj, &st_off, LV_STATE_DISABLED);
  }
  else if (lv_obj_check_type(obj, &lv_dropdownlist_class))
  {
    lv_obj_add_style(obj, &st_raised, 0);
    lv_obj_add_style(obj, &st_pad, 0);
    lv_obj_add_style(obj, &st_accent, LV_PART_SELECTED | LV_STATE_CHECKED);
    lv_obj_add_style(obj, &st_accent, LV_PART_SELECTED | LV_STATE_PRESSED);
  }
  else if (lv_obj_check_type(obj, &lv_textarea_class))
  {
    lv_obj_add_style(obj, &st_raised, 0);
    lv_obj_add_style(obj, &st_pad, 0);
    lv_obj_set_style_border_width(obj, 2, 0);  // always there, so focus does not move the text
    lv_obj_set_style_pad_ver(obj, 7, 0);
    lv_obj_add_style(obj, &st_focus, LV_STATE_FOCUSED);
    lv_obj_add_style(obj, &st_placeholder, LV_PART_TEXTAREA_PLACEHOLDER);
    lv_obj_add_style(obj, &st_focus, LV_PART_CURSOR | LV_STATE_FOCUSED);
    lv_obj_set_style_border_width(obj, 2, LV_PART_CURSOR);
    lv_obj_set_style_border_side(obj, LV_BORDER_SIDE_LEFT, LV_PART_CURSOR);
    lv_obj_set_style_border_opa(obj, LV_OPA_TRANSP, LV_PART_CURSOR);
    lv_obj_set_style_anim_duration(obj, 400, LV_PART_CURSOR);
    if (!STYLES[style_id].border)
      lv_obj_set_style_border_opa(obj, LV_OPA_TRANSP, 0);
  }
  else if (lv_obj_check_type(obj, &lv_keyboard_class))
  {
    lv_obj_add_style(obj, &st_ground, 0);
    lv_obj_add_style(obj, &st_keys, 0);
    lv_obj_add_style(obj, &st_raised, LV_PART_ITEMS);
    lv_obj_add_style(obj, &st_accent, LV_PART_ITEMS | LV_STATE_CHECKED);
    lv_obj_add_style(obj, &st_accent, LV_PART_ITEMS | LV_STATE_PRESSED);
  }
}

static void init_theme(lv_display_t* disp)
{
  lv_style_t* const styles[] = {&st_ground, &st_raised,  &st_accent,      &st_muted,
                                &st_knob,   &st_knob_on, &st_toggle,      &st_focus,
                                &st_pad,    &st_keys,    &st_placeholder, &st_off};
  for (lv_style_t* s : styles) lv_style_init(s);
  lv_style_t* const filled[] = {&st_ground, &st_raised, &st_accent,
                                &st_muted,  &st_knob,   &st_knob_on};
  for (lv_style_t* s : filled) lv_style_set_bg_opa(s, LV_OPA_COVER);

  lv_style_set_pad_all(&st_knob, -3);
  lv_style_set_border_opa(&st_focus, LV_OPA_COVER);
  lv_style_set_pad_hor(&st_pad, 10);
  lv_style_set_pad_ver(&st_pad, 9);
  lv_style_set_pad_all(&st_keys, 3);
  lv_style_set_pad_gap(&st_keys, 3);
  apply_palette();

  lv_theme_t* theme = lv_theme_create();
  lv_theme_set_apply_cb(theme, theme_apply_cb);
  lv_display_set_theme(disp, theme);
}

// ---------------------------------------------------------------- drawing

static lv_color_t hex(uint32_t c) { return lv_color_hex(c); }

// LVGL queues a task for every shape, even one outside the strip it is drawing, and there are ten
// strips to a screen. Skipping those is most of the cost of drawing a small area.
static bool on_strip(const lv_layer_t* layer, const lv_area_t& area)
{
  return lv_area_is_on(&area, &layer->_clip_area);
}

// A box, or a vertical blend when the two colors differ
static void draw_box(lv_layer_t* layer, int x, int y, int w, int h, lv_color_t top,
                     lv_color_t bottom, int radius = 0)
{
  const lv_area_t a = {x, y, x + w - 1, y + h - 1};
  if (!on_strip(layer, a))
    return;
  lv_draw_rect_dsc_t dsc;
  lv_draw_rect_dsc_init(&dsc);
  dsc.bg_color = top;
  dsc.radius = radius;
  if (!lv_color_eq(top, bottom))
  {
    dsc.bg_grad.dir = LV_GRAD_DIR_VER;
    dsc.bg_grad.stops_count = 2;
    dsc.bg_grad.stops[0] = {top, LV_OPA_COVER, 0};
    dsc.bg_grad.stops[1] = {bottom, LV_OPA_COVER, 255};
  }
  lv_draw_rect(layer, &dsc, &a);
}

static void draw_box(lv_layer_t* layer, int x, int y, int w, int h, lv_color_t color,
                     int radius = 0)
{
  draw_box(layer, x, y, w, h, color, color, radius);
}

static void draw_line(lv_layer_t* layer, float x1, float y1, float x2, float y2, int width,
                      lv_color_t color)
{
  lv_draw_line_dsc_t dsc;
  lv_draw_line_dsc_init(&dsc);
  dsc.color = color;
  dsc.width = width;
  dsc.round_start = dsc.round_end = width > 2;
  dsc.p1.x = lroundf(x1);
  dsc.p1.y = lroundf(y1);
  dsc.p2.x = lroundf(x2);
  dsc.p2.y = lroundf(y2);
  lv_draw_line(layer, &dsc);
}

// Degrees run clockwise from 3 o'clock
static void draw_arc(lv_layer_t* layer, int cx, int cy, int r, int from, int to, int width,
                     lv_color_t color)
{
  lv_draw_arc_dsc_t dsc;
  lv_draw_arc_dsc_init(&dsc);
  dsc.color = color;
  dsc.width = width;
  dsc.center.x = cx;
  dsc.center.y = cy;
  dsc.radius = r;
  dsc.start_angle = from;
  dsc.end_angle = to;
  lv_draw_arc(layer, &dsc);
}

static void draw_triangle(lv_layer_t* layer, float x1, float y1, float x2, float y2, float x3,
                          float y3, lv_color_t color)
{
  lv_draw_triangle_dsc_t dsc;
  lv_draw_triangle_dsc_init(&dsc);
  dsc.color = color;
  dsc.p[0].x = lroundf(x1);
  dsc.p[0].y = lroundf(y1);
  dsc.p[1].x = lroundf(x2);
  dsc.p[1].y = lroundf(y2);
  dsc.p[2].x = lroundf(x3);
  dsc.p[2].y = lroundf(y3);
  lv_draw_triangle(layer, &dsc);
}

static int text_width(const lv_font_t* font, const char* text)
{
  lv_point_t size;
  lv_text_get_size(&size, text, font, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
  return size.x;
}

// One line of text on a baseline. x is its left edge, center or right edge, depending on align.
static void draw_text(lv_layer_t* layer, const lv_font_t* font, lv_color_t color, int x,
                      int baseline, const char* text, lv_text_align_t align = LV_TEXT_ALIGN_LEFT)
{
  const int top = baseline - (font->line_height - font->base_line);
  const int bottom = top + font->line_height - 1;
  if (bottom < layer->_clip_area.y1 || top > layer->_clip_area.y2)
    return;
  const int w = text_width(font, text);
  if (align == LV_TEXT_ALIGN_CENTER)
    x -= w / 2;
  else if (align == LV_TEXT_ALIGN_RIGHT)
    x -= w;
  lv_draw_label_dsc_t dsc;
  lv_draw_label_dsc_init(&dsc);
  dsc.text = text;
  dsc.text_local = 1;
  dsc.font = font;
  dsc.color = color;
  dsc.flag = LV_TEXT_FLAG_EXPAND;
  const lv_area_t a = {x, top, x + w, bottom};
  lv_draw_label(layer, &dsc, &a);
}

// Shortens names that do not fit: the region goes first, then letters
static void draw_text_fit(lv_layer_t* layer, const lv_font_t* font, lv_color_t color, int x,
                          int baseline, const char* text, int max_w)
{
  char buf[64];
  strlcpy(buf, text, sizeof(buf));
  if (text_width(font, buf) > max_w)
    if (char* comma = strchr(buf, ','))
      *comma = 0;
  size_t len = strlen(buf);
  while (text_width(font, buf) > max_w && len > 0)
  {
    while (len > 0 && (buf[--len] & 0xc0) == 0x80)
    {
    }  // whole UTF-8 characters
    strlcpy(buf + len, "...", sizeof(buf) - len);
  }
  draw_text(layer, font, color, x, baseline, buf);
}

// Offline is a different shape (flat bars, struck through), not a different color.
static void draw_wifi(lv_layer_t* layer, int x, int bottom, lv_color_t ink, lv_color_t back)
{
  const lv_color_t off = lv_color_mix(ink, back, 80);
  for (int i = 0; i < 4; i++)
  {
    const int h = wifi_level < 0 ? 4 : 4 + i * 3;
    draw_box(layer, x + i * 5, bottom - h, 3, h, wifi_level < 0 || i < wifi_level ? ink : off);
  }
  if (wifi_level < 0)
    draw_line(layer, x - 1, bottom, x + 18, bottom - 13, 2, ink);
}

// ---------------------------------------------------------------- weather icons

// What is behind an icon at a height on the screen; it cuts the crescent out of the moon
static lv_color_t (*backdrop)(int y);
static lv_color_t backdrop_plain(int) { return pal.bg; }

struct Inks
{
  uint32_t sun, moon, cloud_top, cloud_bottom, cloud_back, rain, bolt, snow, fog;
};
static const Inks INKS_COLOR = {0xffc233, 0xffe9b0, 0xffffff, 0xcfdeec, 0xb4c5d8,
                                0x8fd6ff, 0xffd54a, 0xffffff, 0xe3ecf5};
static const Inks INKS_GAUGE = {0xf2f5f4, 0xf2f5f4, 0xa3afaf, 0xa3afaf, 0x74807f,
                                0x69c3d6, 0xff6a45, 0xf2f5f4, 0xa3afaf};

// Icons are drawn on a 32 x 32 grid and scaled to any size. The almanac draws outlines, the other
// styles fill the same shapes.
struct Icon
{
  lv_layer_t* layer;
  int x, y;
  float k;
  bool outline;
  int pen;
  const Inks& inks;

  int at(float v) const { return lroundf(v * k); }

  void disc(float cx, float cy, float r, lv_color_t top, lv_color_t bottom, int inset = 0) const
  {
    const int l = x + at(cx - r) + inset, t = y + at(cy - r) + inset;
    const int d = at(2 * r) - 2 * inset;
    draw_box(layer, l, t, d, d, top, bottom, LV_RADIUS_CIRCLE);
  }
  void hole(float cx, float cy, float r, int inset = 0) const
  {
    const int t = y + at(cy - r) + inset;
    disc(cx, cy, r, backdrop(t), backdrop(t + at(2 * r) - 2 * inset - 1), inset);
  }
  void line(float x1, float y1, float x2, float y2, lv_color_t color, float width) const
  {
    draw_line(layer, x + x1 * k, y + y1 * k, x + x2 * k, y + y2 * k,
              outline ? pen : LV_MAX(2, at(width)), color);
  }
  void sun(float cx, float cy, float r) const
  {
    if (!outline)
    {
      disc(cx, cy, r, hex(inks.sun), hex(inks.sun));
      return;
    }
    r *= 0.65f;
    disc(cx, cy, r, pal.ink, pal.ink);
    hole(cx, cy, r, pen);
    for (int i = 0; i < 8; i++)
    {
      const float c = cosf(i * (float)M_PI / 4), s = sinf(i * (float)M_PI / 4);
      line(cx + c * r * 1.4f, cy + s * r * 1.4f, cx + c * r * 1.8f, cy + s * r * 1.8f, pal.ink, 0);
    }
  }
  void moon(float cx, float cy, float r) const
  {
    const float hx = cx + r * 0.5f, hy = cy - r * 0.4f, hr = r * 0.85f;
    if (outline)
    {
      // The circles cross at 19 and 264 degrees of the moon, 58 and 225 of the bite
      draw_arc(layer, x + at(cx), y + at(cy), at(r), 18, 265, pen, pal.ink);
      draw_arc(layer, x + at(hx), y + at(hy), at(hr) + pen, 58, 225, pen, pal.ink);
      return;
    }
    disc(cx, cy, r, hex(inks.moon), hex(inks.moon));
    hole(hx, hy, hr);
  }
  void puffs(float dx, float dy, float s, lv_color_t top, lv_color_t bottom, int inset) const
  {
    // Every part takes its share of one blend from the top of the cloud to its foot
    const float parts[3][3] = {{9, 19, 6}, {16.2f, 14.6f, 8}, {23, 18.2f, 6.8f}};
    const auto shade = [&](float py)
    { return lv_color_mix(bottom, top, LV_CLAMP(0, (int)((py - 6.6f) * 255 / 18.4f), 255)); };
    for (const float* p : parts)
      disc(dx + p[0] * s, dy + p[1] * s, p[2] * s, shade(p[1] - p[2]), shade(p[1] + p[2]), inset);
    const int l = x + at(dx + 9 * s), t = y + at(dy + 17 * s);
    draw_box(layer, l, t, x + at(dx + 23 * s) - l, y + at(dy + 25 * s) - inset - t, shade(17),
             shade(25));
  }
  void cloud(float dx, float dy, float s, bool back = false) const
  {
    if (outline)
    {
      puffs(dx, dy, s, pal.ink, pal.ink, 0);
      puffs(dx, dy, s, pal.bg, pal.bg, pen);
    }
    else if (back)
      puffs(dx, dy, s, hex(inks.cloud_back), hex(inks.cloud_back), 0);
    else
      puffs(dx, dy, s, hex(inks.cloud_top), hex(inks.cloud_bottom), 0);
  }
};

static void shape_icon(lv_layer_t* layer, int x, int y, int size, const Sky& sky)
{
  // Rays, round line ends and drops reach a little past the grid
  const int spill = 2 + size / 8;
  if (!on_strip(layer, {x - spill, y - spill, x + size + spill, y + size + spill}))
    return;
  const bool outline = style_id == STYLE_ALMANAC;
  const Inks& inks = style_id == STYLE_GAUGE ? INKS_GAUGE : INKS_COLOR;
  const Icon icon = {layer, x, y, size / 32.0f, outline, size > 60 ? 3 : size > 40 ? 2 : 1, inks};
  const lv_color_t rain = outline ? pal.ink : hex(inks.rain);
  const lv_color_t snow = outline ? pal.ink : hex(inks.snow);

  if (sky.look == LOOK_CLEAR)
  {
    if (sky.is_day)
      icon.sun(16, 16, outline ? 14 : 11);
    else
      icon.moon(15, 17, 11);
    return;
  }
  if (sky.look == LOOK_FOG)
  {
    static const uint8_t BANDS[4][2] = {{6, 26}, {3, 22}, {9, 29}, {5, 24}};
    for (int i = 0; i < 4; i++)
      icon.line(BANDS[i][0], 8 + i * 6, BANDS[i][1], 8 + i * 6, outline ? pal.ink : hex(inks.fog),
                2.6f);
    return;
  }

  // Whatever falls needs room under the cloud
  const bool falls = sky.look > LOOK_FOG;
  const float dy = falls ? -4.5f : 3;
  if (sky.disc)
  {
    const float r = sky.level == 1 ? 10 : 8;
    const float cx = 21, cy = falls ? 9 : 11;
    if (sky.is_day)
      icon.sun(cx, cy, r);
    else
      icon.moon(cx, cy, r);
  }
  if (sky.look == LOOK_CLOUDY)
    icon.cloud(8, -1, 0.8f, true);
  if (sky.look == LOOK_PARTLY && sky.level == 1)
    icon.cloud(-1, 11, 0.68f);
  else
    icon.cloud(-1, dy, 0.95f, sky.look == LOOK_STORM);

  switch (sky.look)
  {
    case LOOK_RAIN:
    {
      const int n = sky.level == 3 ? 4 : sky.level == 2 ? 3 : 2;
      const float len = sky.level == 1 ? 0.6f : 1;
      for (int i = 0; i < n; i++)
      {
        const float px = 16 + (i - (n - 1) / 2.0f) * (n == 4 ? 5 : 6);
        icon.line(px + 1, 23.5f, px + 1 - 2.4f * len, 23.5f + 5.5f * len, rain, 2.4f);
      }
      break;
    }
    case LOOK_SLEET:
      icon.line(10, 23.5f, 8, 29, rain, 2.4f);
      icon.disc(16, 26, 2, snow, snow);
      icon.line(23, 23.5f, 21, 29, rain, 2.4f);
      break;
    case LOOK_SNOW:
      for (int i = 0; i < sky.level + 1 + (sky.level == 3); i++)
        icon.disc(9 + (i % 3) * 7 + (i > 2 ? 3 : 0), (i > 2 ? 30 : 25) + (i == 1 ? 3 : 0), 2, snow,
                  snow);
      break;
    case LOOK_STORM:
    {
      const lv_color_t bolt = outline ? hex(is_dark() ? 0xff7a6b : 0xc0152f) : hex(inks.bolt);
      const float k = icon.k;
      draw_triangle(layer, x + 19 * k, y + 14 * k, x + 10.5f * k, y + 24.5f * k, x + 17.5f * k,
                    y + 24.5f * k, bolt);
      draw_triangle(layer, x + 12.5f * k, y + 31.5f * k, x + 21 * k, y + 21 * k, x + 14 * k,
                    y + 21 * k, bolt);
      if (sky.level == 3)  // hail
      {
        icon.disc(6, 26, 2, snow, snow);
        icon.disc(25, 26, 2, snow, snow);
      }
      break;
    }
    default:
      break;
  }
}

// Sprites are 10 cells wide. y sun, m moon, w cloud, g its shade, b rain.
static const char SPR_SUN[] =
    "....yy...."
    ".y......y."
    "...yyyy..."
    "..yyyyyy.."
    "y.yyyyyy.y"
    "y.yyyyyy.y"
    "..yyyyyy.."
    "...yyyy..."
    ".y......y."
    "....yy....";
static const char SPR_MOON[] =
    "...mmm...."
    "..mmm....."
    ".mmm......"
    ".mmm......"
    ".mmm......"
    ".mmmm....m"
    ".mmmmm..mm"
    "..mmmmmmm."
    "...mmmmm..";
static const char SPR_PARTLY[] =
    "......yy.."
    "....yyyyy."
    "...yyyyyyy"
    "...wwwyyyy"
    "..wwwwwyy."
    ".wwwwwwww."
    "wwwwwwwwww"
    "wwwwwwwwww"
    ".gggggggg.";
static const char SPR_PARTLY_NIGHT[] =
    ".....mm..."
    "....mm...."
    "....mm...m"
    "...wwwmmmm"
    "..wwwwwmm."
    ".wwwwwwww."
    "wwwwwwwwww"
    "wwwwwwwwww"
    ".gggggggg.";
static const char SPR_CLOUD[] =
    ".........."
    "....www..."
    "..wwwwww.."
    ".wwwwwwww."
    "wwwwwwwwww"
    "wwwwwwwwww"
    ".gggggggg.";
static const char SPR_FOG[] =
    ".........."
    ".wwwwww..."
    ".........."
    "...wwwwwww"
    ".........."
    "wwwwwww..."
    ".........."
    "..wwwwww..";
// Tops for falling weather, five rows, and what falls from them
static const char SPR_TOP[] =
    "...www...."
    ".wwwwwww.."
    "wwwwwwwwww"
    "wwwwwwwwww"
    ".gggggggg.";
static const char SPR_TOP_SUN[] =
    "...wwwyyy."
    ".wwwwwwyyy"
    "wwwwwwwwwy"
    "wwwwwwwwww"
    ".gggggggg.";
static const char SPR_TOP_MOON[] =
    "...www.mm."
    ".wwwwwwm.."
    "wwwwwwwwmm"
    "wwwwwwwwww"
    ".gggggggg.";
static const char SPR_TOP_DARK[] =
    "...ggg...."
    ".ggggggg.."
    "gggggggggg"
    "gggggggggg"
    ".ggggyygg.";
static const char SPR_DRIZZLE[] =
    ".........."
    "..b....b.."
    ".........."
    ".....b....";
static const char SPR_RAIN[] =
    ".........."
    ".b..b..b.."
    ".b..b..b.."
    "..b..b..b."
    "..b..b..b.";
static const char SPR_HEAVY[] =
    ".b.b.b.b.b"
    ".b.b.b.b.b"
    ".........."
    "b.b.b.b.b."
    "b.b.b.b.b.";
static const char SPR_SLEET[] =
    ".........."
    ".b..w..b.."
    ".b.....b.."
    "...b..w..."
    ".w.b.....w";
static const char SPR_SNOW_LIGHT[] =
    ".........."
    "..w....w.."
    ".........."
    ".....w....";
static const char SPR_SNOW[] =
    ".........."
    ".w...w..w."
    ".........."
    "...w...w.."
    ".w...w...w";
static const char SPR_SNOW_HEAVY[] =
    ".........."
    "w.w.w.w.w."
    ".........."
    ".w.w.w.w.w"
    "w.w.w.w.w.";
static const char SPR_BOLT[] =
    "...yy....."
    "..yyyy...."
    "....yy...."
    "...yy....."
    "...y......";
static const char SPR_BOLT_HAIL[] =
    "...yy....."
    ".wyyyy..w."
    "....yy...."
    "w..yy..w.."
    "...y.....w";

// Runs of one color become one box
static void draw_sprite(lv_layer_t* layer, const char* cells, int x, int y, int cell)
{
  for (int i = 0; cells[i];)
  {
    int n = 1;
    while (cells[i + n] == cells[i] && (i + n) % 10) n++;
    if (cells[i] != '.')
    {
      const char c = cells[i];
      const uint32_t color = c == 'y'   ? 0xffd541
                             : c == 'm' ? 0xfff1c9
                             : c == 'w' ? 0xffffff
                             : c == 'g' ? 0xaebfd4
                                        : 0x6fd0ff;
      draw_box(layer, x + i % 10 * cell, y + i / 10 * cell, n * cell, cell, hex(color));
    }
    i += n;
  }
}

static void pixel_icon(lv_layer_t* layer, int x, int y, int size, const Sky& sky)
{
  const int cell = size / 10;
  const char* top = SPR_TOP;
  const char* below = nullptr;
  switch (sky.look)
  {
    case LOOK_CLEAR:
      top = sky.is_day ? SPR_SUN : SPR_MOON;
      break;
    case LOOK_PARTLY:
      top = sky.is_day ? SPR_PARTLY : SPR_PARTLY_NIGHT;
      break;
    case LOOK_CLOUDY:
      top = SPR_CLOUD;
      break;
    case LOOK_FOG:
      top = SPR_FOG;
      break;
    case LOOK_RAIN:
      top = !sky.disc ? SPR_TOP : sky.is_day ? SPR_TOP_SUN : SPR_TOP_MOON;
      below = sky.level == 1 ? SPR_DRIZZLE : sky.level == 2 ? SPR_RAIN : SPR_HEAVY;
      break;
    case LOOK_SLEET:
      below = SPR_SLEET;
      break;
    case LOOK_SNOW:
      below = sky.level == 1 ? SPR_SNOW_LIGHT : sky.level == 2 ? SPR_SNOW : SPR_SNOW_HEAVY;
      break;
    case LOOK_STORM:
      top = SPR_TOP_DARK;
      below = sky.level == 3 ? SPR_BOLT_HAIL : SPR_BOLT;
      break;
  }
  draw_sprite(layer, top, x, y, cell);
  if (below)
    draw_sprite(layer, below, x, y + 5 * cell, cell);
}

// ---------------------------------------------------------------- the five main screens

static int display_temp(float celsius)
{
  return lroundf(use_fahrenheit ? celsius * 9 / 5 + 32 : celsius);
}

static Text temp_text(float celsius)
{
  Text t;
  snprintf(t.s, sizeof(t.s), "%d°", display_temp(celsius));
  return t;
}

static Text current_temp() { return weather.valid ? temp_text(weather.temp) : Text{"--°"}; }

// Low temperature or chance of rain
static Text row_left(const ForecastRow& row)
{
  Text t = temp_text(row.left);
  if (show_hourly)
    snprintf(t.s, sizeof(t.s), "%d%%", (int)lroundf(row.left));
  return t;
}

static Text hour_text(int hour)
{
  Text t;
  if (use_24_hour)
    snprintf(t.s, sizeof(t.s), "%02d:00", hour);
  else
    snprintf(t.s, sizeof(t.s), "%d%s", hour % 12 ? hour % 12 : 12, hour < 12 ? tr().am : tr().pm);
  return t;
}

static Text row_name(int i, const ForecastRow& row, bool narrow)
{
  Text t;
  if (i == 0 && current_language != LANG_FR)  // the French words are too long for the column
    snprintf(t.s, sizeof(t.s), "%s", show_hourly ? tr().now : tr().today);
  else if (!show_hourly)
    snprintf(t.s, sizeof(t.s), "%s", tr().weekdays[row.when]);
  else if (use_24_hour && narrow)
    snprintf(t.s, sizeof(t.s), "%02dh", row.when);
  else if (!use_24_hour && row.when == 12 && !narrow)
    snprintf(t.s, sizeof(t.s), "%s", tr().noon);
  else
    t = hour_text(row.when);
  return t;
}

static const ForecastRow* forecast() { return show_hourly ? weather.hourly : weather.daily; }

static bool starry() { return mood() == MOOD_NIGHT && current_sky.look <= LOOK_PARTLY; }

static void draw_rows(lv_layer_t* layer, const Rows& r)
{
  for (int i = 0; i < 7; i++)
  {
    const ForecastRow& row = forecast()[i];
    const int y = r.baseline + i * r.pitch;
    const lv_font_t* font = STYLES[style_id].font;
    const bool bold = style_id == STYLE_ALMANAC && i == 0;
    draw_text(layer, bold ? r.strong : font, r.ink, r.name_x, y, row_name(i, row, false).s);
    STYLES[style_id].icon(layer, r.icon_x, y - 6 - r.icon_size / 2, r.icon_size,
                          sky_for(row.code, row.is_day));
    const bool wet = style_id == STYLE_ALMANAC && show_hourly && row.left >= 50;
    draw_text(layer, font, wet ? hex(is_dark() ? 0xff7a6b : 0xc0152f) : r.left, r.left_x, y,
              row_left(row).s, LV_TEXT_ALIGN_RIGHT);
    draw_text(layer, r.strong, r.temp, r.temp_x, y, temp_text(row.temp).s, LV_TEXT_ALIGN_RIGHT);
  }
}

// --- 1. Sky: a blend that follows the weather, and a glass panel

static const uint32_t SKY_COLORS[][2] = {
    {0x1f68b8, 0x6fabdc}, {0x36485d, 0x6a8199}, {0x2a2f4d, 0x5b5f86}, {0x0b1233, 0x374a86}};

static lv_color_t sky_at(int y)
{
  const uint32_t* c = SKY_COLORS[mood()];
  return lv_color_mix(hex(c[1]), hex(c[0]), LV_CLAMP(0, y * 255 / (SCREEN_HEIGHT - 1), 255));
}
static lv_color_t glass_at(int y)
{
  return lv_color_mix(hex(is_dark() ? 0x0a1130 : 0x0c2c55), sky_at(y), is_dark() ? 140 : 107);
}

static void draw_sky(lv_layer_t* layer)
{
  const lv_color_t white = lv_color_white();
  draw_box(layer, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, sky_at(0), sky_at(SCREEN_HEIGHT - 1));
  if (starry())
  {
    static const uint8_t STARS[][2] = {{20, 40}, {104, 40}, {228, 34}, {224, 126}, {12, 126}};
    for (const uint8_t* s : STARS) draw_box(layer, s[0], s[1], 2, 2, white);
  }
  draw_text(layer, &aura_sky_16, white, 12, 20, clock_text);
  draw_wifi(layer, 210, 20, white, sky_at(12));
  backdrop = sky_at;
  if (weather.valid)
    shape_icon(layer, 10, 32, 90, current_sky);
  const Text temp = current_temp();
  draw_text(layer, &aura_sky_68, white, LV_MIN(110, 236 - text_width(&aura_sky_68, temp.s)), 86,
            temp.s);
  draw_text(layer, &aura_sky_16, white, LV_MIN(114, 234 - text_width(&aura_sky_16, detail_text)),
            108, detail_text);
  draw_text_fit(layer, &aura_sky_16, white, 114, 127, location.c_str(), 118);

  draw_box(layer, 8, 132, 224, 180, glass_at(132), glass_at(311), 14);
  backdrop = glass_at;
  if (weather.valid)
    draw_rows(layer,
              {20, 100, 172, 222, 22, 177, 21, &aura_sky_bold_16, white, hex(0xc3e2fb), white});
}

// --- 2. Almanac: ink on paper

static void draw_almanac(lv_layer_t* layer)
{
  const lv_font_t* font = &aura_almanac_16;
  draw_box(layer, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, pal.bg);
  const int clock_x = 204 - text_width(font, clock_text);
  draw_text_fit(layer, &aura_almanac_bold_16, pal.ink, 12, 20, location.c_str(), clock_x - 20);
  draw_text(layer, font, pal.ink, clock_x, 20, clock_text);
  draw_wifi(layer, 210, 20, pal.ink, pal.bg);
  draw_box(layer, 12, 28, 216, 2, pal.ink);
  draw_box(layer, 12, 32, 216, 1, pal.ink);

  backdrop = backdrop_plain;
  const Text temp = current_temp();
  draw_text(layer, &aura_almanac_84, pal.ink, 8, 104, temp.s);
  const int icon_x = LV_MAX(138, 14 + text_width(&aura_almanac_84, temp.s));
  if (weather.valid)
    shape_icon(layer, icon_x, 38, 230 - icon_x, current_sky);
  draw_text(layer, font, pal.ink, 12, 130, detail_text);

  if (!weather.valid)
    return;
  for (int i = 1; i < 7; i++)
    draw_box(layer, 12, 161 + i * 22, 216, 1, lv_color_mix(pal.ink, pal.bg, 60));
  draw_rows(layer,
            {12, 96, 176, 228, 20, 178, 22, &aura_almanac_bold_16, pal.ink, pal.dim, pal.ink});
}

// --- 3. Gauge: today's range on a dial, the forecast as bars

static lv_color_t gauge_face() { return hex(is_dark() ? 0x181c21 : 0x31383e); }
static lv_color_t backdrop_face(int) { return gauge_face(); }

static void draw_gauge(lv_layer_t* layer)
{
  const lv_font_t* font = &aura_gauge_16;
  const lv_font_t* small = &aura_gauge_13;
  const lv_color_t cold = hex(0x69c3d6);
  const int cx = 120, cy = 96;
  draw_box(layer, 0, 0, SCREEN_WIDTH, 190, pal.bg);
  draw_box(layer, cx - 92, cy - 92, 185, 185, gauge_face(), LV_RADIUS_CIRCLE);

  // Six numbers on 240 degrees, starting low enough for the weather outside
  const int step = use_fahrenheit ? 20 : 10;
  const int now = weather.valid ? display_temp(weather.temp) : 0;
  int base = use_fahrenheit ? 10 : -10;
  while (now < base) base -= step;
  while (now > base + 5 * step) base += step;
  const auto angle = [&](int v)
  { return 150 + (LV_CLAMP(base, v, base + 5 * step) - base) * 240 / (5 * step); };
  const auto tick = [&](int deg, int r1, int r2, int width, lv_color_t color)
  {
    const float c = cosf(deg * (float)M_PI / 180), s = sinf(deg * (float)M_PI / 180);
    draw_line(layer, cx + c * r1, cy + s * r1, cx + c * r2, cy + s * r2, width, color);
  };
  for (int i = 0; i <= 25; i++)
  {
    const int deg = 150 + i * 240 / 25;
    if (i % 5)
    {
      tick(deg, 83, 88, 1, pal.dim);
      continue;
    }
    tick(deg, 78, 88, 2, pal.ink);
    char buf[8];
    snprintf(buf, sizeof(buf), "%d", base + i / 5 * step);
    draw_text(layer, small, pal.dim, cx + lroundf(cosf(deg * (float)M_PI / 180) * 66),
              cy + 4 + lroundf(sinf(deg * (float)M_PI / 180) * 66), buf, LV_TEXT_ALIGN_CENTER);
  }
  if (weather.valid)
  {
    const int from = angle(display_temp(weather.daily[0].left));
    const int to = angle(display_temp(weather.daily[0].temp));
    if (to > from)
      draw_arc(layer, cx, cy, 88, from, to, 6, cold);
    tick(angle(now), 76, 90, 5, pal.accent);
  }

  draw_text(layer, &aura_gauge_56, pal.ink, cx + 5, cy + 18, current_temp().s,
            LV_TEXT_ALIGN_CENTER);
  draw_text(layer, small, pal.dim, cx, cy + 54, detail_text, LV_TEXT_ALIGN_CENTER);
  backdrop = backdrop_face;
  if (weather.valid)
    shape_icon(layer, cx - 14, cy + 58, 28, current_sky);

  char day[sizeof(clock_text)];
  strlcpy(day, clock_text, sizeof(day));
  if (char* space = strchr(day, ' '))
  {
    *space = 0;
    draw_text(layer, font, pal.ink, 8, 35, space + 1);
  }
  draw_text(layer, font, pal.ink, 8, 19, day);
  draw_wifi(layer, 212, 19, pal.ink, pal.bg);
  draw_text_fit(layer, small, pal.ink, 8, 182, location.c_str(), 66);

  draw_box(layer, 0, 190, SCREEN_WIDTH, 130, gauge_face());
  if (!weather.valid)
    return;
  const ForecastRow* rows = forecast();
  float low = rows[0].left, high = rows[0].temp;
  for (int i = 1; i < 7; i++)
  {
    low = LV_MIN(low, rows[i].left);
    high = LV_MAX(high, rows[i].temp);
  }
  for (int i = 0; i < 7; i++)
  {
    const int x = 18 + i * 34;
    draw_text(layer, small, i ? pal.dim : pal.ink, x, 228, row_name(i, rows[i], true).s,
              LV_TEXT_ALIGN_CENTER);
    shape_icon(layer, x - 11, 231, 22, sky_for(rows[i].code, rows[i].is_day));
    const Text temp = temp_text(rows[i].temp), left = row_left(rows[i]);
    if (show_hourly)
    {
      const int h = LV_MAX(2, lroundf(rows[i].left * 0.3f));
      draw_text(layer, font, pal.ink, x, 268, temp.s, LV_TEXT_ALIGN_CENTER);
      draw_box(layer, x - 6, 302 - h, 12, h, cold);
      draw_text(layer, small, pal.dim, x, 314, left.s, LV_TEXT_ALIGN_CENTER);
      continue;
    }
    const float scale = 35 / LV_MAX(high - low, 1.0f);
    const int top = 267 + lroundf((high - rows[i].temp) * scale);
    const int bottom = LV_MAX(top + 4, 267 + (int)lroundf((high - rows[i].left) * scale));
    draw_box(layer, x - 3, top, 6, bottom - top, cold, 3);
    draw_text(layer, small, pal.ink, x + 2, top - 3, temp.s, LV_TEXT_ALIGN_CENTER);
    draw_text(layer, small, pal.dim, x + 2, bottom + 13, left.s, LV_TEXT_ALIGN_CENTER);
  }
}

// --- 4. Pixel town: everything sits on a grid of 4 pixels

static void draw_pixel(lv_layer_t* layer)
{
  struct Scene
  {
    uint32_t high, low, hill, grass, roof, wall, wood, window;
  };
  static const Scene SCENES[] = {
      {0x3d97d6, 0x5fb0e2, 0x58b368, 0x2f8a57, 0xe8704f, 0xfff0d6, 0x5a3b4d, 0x3d7fb0},
      {0x5b6b8c, 0x6c7d9c, 0x4a8562, 0x2f6650, 0xa8534a, 0xd8ccc4, 0x3f3345, 0xffd541},
      {0x3a3c63, 0x4f5180, 0x3a6a5c, 0x265046, 0x84404a, 0xb0a3ac, 0x2d2438, 0xffd541},
      {0x141238, 0x2a2560, 0x234a56, 0x173640, 0x5b2f4a, 0x8d7f9c, 0x1d1730, 0xffd541}};
  const Scene& c = SCENES[mood()];
  const lv_color_t white = lv_color_white();
  const auto cell = [&](int x, int y, int w, int h, uint32_t color)
  { draw_box(layer, x * 4, y * 4, w * 4, h * 4, hex(color)); };

  cell(0, 0, 60, 20, c.high);
  cell(0, 20, 60, 19, c.low);
  for (int x = 0; x < 60; x += 2) cell(x, 19, 1, 1, c.low);  // dithered edge
  if (starry())
  {
    static const uint8_t STARS[][2] = {{36, 4}, {34, 12}, {36, 21}, {57, 18}, {31, 17}, {58, 9}};
    for (const uint8_t* s : STARS) cell(s[0], s[1], 1, 1, 0xffffff);
  }

  if (weather.valid)
  {
    const Look look = current_sky.look;
    if (look <= LOOK_PARTLY)
    {
      draw_sprite(layer, current_sky.is_day ? SPR_SUN : SPR_MOON, 160, 24, 6);
      if (look == LOOK_PARTLY)
        draw_sprite(layer, SPR_CLOUD, 188, 48, 4);
      if (look == LOOK_PARTLY && current_sky.level > 1)
        draw_sprite(layer, SPR_CLOUD, 140, 60, 4);
    }
    else if (look == LOOK_FOG)
    {
      for (int i = 0; i < 6; i++) cell(33 + i % 2 * 5, 8 + i * 3, 22, 1, 0xd5deea);
    }
    else
    {
      if (current_sky.disc)
        draw_sprite(layer, current_sky.is_day ? SPR_SUN : SPR_MOON, 178, 22, 5);
      draw_sprite(layer, look == LOOK_STORM ? SPR_TOP_DARK : SPR_TOP, 148, 32, 8);
      if (look == LOOK_CLOUDY)
        draw_sprite(layer, SPR_CLOUD, 132, 60, 4);
      if (look == LOOK_STORM)
        draw_sprite(layer, SPR_BOLT, 172, 72, 6);
    }
  }

  static const uint8_t HILL[] = {5, 5, 5, 5, 5, 5, 4, 4, 4, 3, 3, 2, 2, 2, 1, 1, 1, 1, 1, 1,
                                 1, 1, 1, 1, 1, 1, 2, 2, 2, 3, 3, 4, 4, 4, 5, 5, 5, 5, 5, 5,
                                 5, 5, 5, 5, 5, 5, 5, 4, 4, 4, 3, 3, 2, 2, 2, 1, 1, 1, 1, 1};
  for (int x = 0, n; x < 60; x += n)
  {
    for (n = 1; x + n < 60 && HILL[x + n] == HILL[x];) n++;
    cell(x, 36 - HILL[x], n, HILL[x] + 1, c.hill);
  }
  cell(0, 36, 60, 3, c.grass);
  cell(44, 23, 2, 5, c.wood);  // house
  for (int i = 0; i < 5; i++) cell(39 - i, 25 + i, 3 + 2 * i, 1, c.roof);
  cell(36, 30, 9, 7, c.wall);
  cell(38, 32, 2, 2, c.window);
  cell(42, 33, 2, 4, c.wood);
  cell(52, 31, 1, 6, c.wood);  // trees
  cell(50, 26, 5, 5, c.grass);
  cell(51, 25, 3, 1, c.grass);
  cell(30, 34, 1, 3, c.wood);
  cell(29, 31, 3, 3, c.grass);

  if (weather.valid && current_sky.look >= LOOK_RAIN)
  {
    const Look look = current_sky.look;
    const bool snow = look == LOOK_SNOW;
    const int n = 10 + current_sky.level * 5;
    for (int i = 0; i < n; i++)
    {
      const bool flake = snow || (look == LOOK_SLEET && i % 2);
      cell(33 + i * 17 % 27, 18 + i * 7 % 17, 1, flake ? 1 : 2, flake ? 0xffffff : 0xa9d9f5);
    }
    if (snow)
      cell(0, 36, 60, 1, 0xffffff);
  }

  const lv_font_t* font = &aura_pixel_16;
  draw_text(layer, font, white, 10, 20, clock_text);
  draw_wifi(layer, 210, 20, white, hex(c.high));
  draw_text(layer, &aura_pixel_80, white, 8, 84, current_temp().s);
  draw_text(layer, font, white, 10, 104, detail_text);
  draw_text_fit(layer, font, white, 10, 122, location.c_str(), 110);

  draw_box(layer, 0, 148, SCREEN_WIDTH, 172, pal.bg);
  backdrop = backdrop_plain;
  if (weather.valid)
    draw_rows(layer, {10, 100, 178, 230, 20, 188, 21, font, white, hex(0x8fd9ff), hex(0xffd541)});
}

// --- 5. Hills: the front hill follows the temperatures

struct HillScene
{
  uint32_t sky_top, sky_bottom, far, middle, front, ink;
};
static const HillScene HILL_SCENES[] = {
    {0xa9def0, 0xe3f5ee, 0x7fc4b4, 0x2b7d77, 0x0f4650, 0x0c3a47},
    {0x8fa3b3, 0xc4cfd4, 0x7b95a0, 0x4b6b79, 0x1c3a48, 0x18303d},
    {0x4c4f73, 0x9a93b3, 0x5f5f86, 0x434569, 0x23244a, 0xffffff},
    {0x1a1440, 0x4a2f6b, 0x3d2d63, 0x2b2350, 0x130f30, 0xf0e8ff}};

static lv_color_t hills_backdrop(int y)
{
  const HillScene& c = HILL_SCENES[mood()];
  if (y > 200)
    return hex(c.front);
  return lv_color_mix(hex(c.sky_bottom), hex(c.sky_top), LV_CLAMP(0, y * 255 / 199, 255));
}

// Fills below a smooth line through the points. The top pixel of a column is see-through by the
// part of it the hill does not cover, which keeps the edge smooth. Writes to the strip itself: a
// draw task for every column took most of the time of the whole screen.
static void draw_hill(lv_layer_t* layer, const float (*points)[2], int count, lv_color_t color)
{
  const lv_area_t& clip = layer->_clip_area;
  float highest = points[0][1], lowest = highest;
  for (int i = 1; i < count; i++)
  {
    highest = LV_MIN(highest, points[i][1]);
    lowest = LV_MAX(lowest, points[i][1]);
  }
  if ((int)highest > clip.y2)
    return;
  if ((int)lowest < clip.y1)
  {
    draw_box(layer, 0, clip.y1, SCREEN_WIDTH, clip.y2 - clip.y1 + 1, color);
    return;
  }

  // What is behind the hill has to be in the strip first
  while (layer->draw_task_head)
  {
    lv_draw_dispatch_wait_for_request();
    lv_draw_dispatch();
  }
  const uint16_t color16 = lv_color_to_u16(color);
  const int stride = layer->draw_buf->header.stride / sizeof(uint16_t);
  int seg = 0;
  for (int x = clip.x1; x <= clip.x2; x++)
  {
    while (seg < count - 2 && x >= points[seg + 1][0]) seg++;
    const float* a = points[seg];
    const float* b = points[seg + 1];
    const float t = (x - a[0]) / (b[0] - a[0]);
    const float y = a[1] + (b[1] - a[1]) * t * t * (3 - 2 * t);
    const int top = (int)y;
    if (top > clip.y2)
      continue;
    int row = LV_MAX(top, clip.y1);
    uint16_t* px =
        (uint16_t*)lv_draw_layer_go_to_xy(layer, x - layer->buf_area.x1, row - layer->buf_area.y1);
    if (row == top)
    {
      *px = lv_color_16_16_mix(color16, *px, 255 - (int)((y - top) * 255));
      px += stride;
      row++;
    }
    for (; row <= clip.y2; row++, px += stride) *px = color16;
  }
}

static void draw_hills(lv_layer_t* layer)
{
  const HillScene& c = HILL_SCENES[mood()];
  const lv_color_t ink = hex(c.ink), white = lv_color_white();
  const lv_font_t* font = &aura_hills_15;
  draw_box(layer, 0, 0, SCREEN_WIDTH, 200, hex(c.sky_top), hex(c.sky_bottom));
  if (starry())
  {
    static const uint8_t STARS[][2] = {{136, 34}, {150, 104}, {228, 38}, {146, 60}, {226, 112}};
    for (const uint8_t* s : STARS) draw_box(layer, s[0], s[1], 2, 2, white);
  }
  backdrop = hills_backdrop;
  if (weather.valid)
    shape_icon(layer, 142, 32, 90, current_sky);
  draw_text(layer, font, ink, 12, 20, clock_text);
  draw_wifi(layer, 210, 20, ink, hex(c.sky_top));
  draw_text(layer, &aura_hills_76, ink, 8, 90, current_temp().s);
  draw_text(layer, font, ink, 12, 111, detail_text);
  draw_text_fit(layer, font, ink, 12, 129, location.c_str(), 128);

  static const float FAR[][2] = {{0, 188}, {60, 162}, {130, 186}, {200, 162}, {240, 172}};
  draw_hill(layer, FAR, 5, hex(c.far));

  const ForecastRow* rows = forecast();
  float low = rows[0].temp, high = rows[0].temp;
  for (int i = 1; i < 7; i++)
  {
    low = LV_MIN(low, rows[i].temp);
    high = LV_MAX(high, rows[i].temp);
  }
  // A quiet day should not look like the Alps
  const float scale = 44 / LV_MAX(high - low, 8.0f);
  float front[9][2], middle[9][2];
  for (int i = 0; i < 9; i++)
  {
    const ForecastRow& row = rows[LV_CLAMP(0, i - 1, 6)];
    front[i][0] = middle[i][0] = i == 0 ? 0 : i == 8 ? SCREEN_WIDTH : 18 + (i - 1) * 34;
    front[i][1] = 192 + (high - row.temp) * scale + (i == 0 || i == 8 ? 4 : 0);
    middle[i][1] = front[i][1] - 24;
  }
  draw_hill(layer, middle, 9, hex(c.middle));
  draw_hill(layer, front, 9, hex(c.front));
  if (!weather.valid)
    return;

  for (int i = 0; i < 7; i++)
  {
    const int x = 18 + i * 34;
    draw_text(layer, &aura_hills_bold_16, white, x + 2, (int)front[i + 1][1] - 6,
              temp_text(rows[i].temp).s, LV_TEXT_ALIGN_CENTER);
    shape_icon(layer, x - 13, 246, 26, sky_for(rows[i].code, rows[i].is_day));
    draw_text(layer, &aura_hills_12, white, x, 289, row_name(i, rows[i], true).s,
              LV_TEXT_ALIGN_CENTER);
    draw_text(layer, &aura_hills_12, hex(0xa6def0), x + 1, 307, row_left(rows[i]).s,
              LV_TEXT_ALIGN_CENTER);
  }
}

// The name of the forecast that shows, and a dot for each of the two
static void draw_marker(lv_layer_t* layer)
{
  const Style& s = STYLES[style_id];
  const int x = style_id == STYLE_SKY ? 20 : style_id == STYLE_PIXEL ? 10 : 12;
  const bool white = style_id == STYLE_SKY || style_id == STYLE_PIXEL;
  const lv_color_t ink = white                      ? lv_color_white()
                         : style_id == STYLE_HILLS ? hex(HILL_SCENES[mood()].ink)
                                                   : pal.ink;
  const lv_color_t faint = lv_color_mix(ink, backdrop(s.split + 12), 60);
  draw_text(layer, s.font, ink, x, s.split + 17, show_hourly ? tr().hourly : tr().daily);
  for (int i = 0; i < 2; i++)
    draw_box(layer, SCREEN_WIDTH - x - 18 + i * 12, s.split + 9, 6, 6,
             i == !show_hourly ? ink : faint, s.radius ? 3 : 0);
}

static void main_draw_cb(lv_event_t* e)
{
  lv_layer_t* layer = lv_event_get_layer(e);
  STYLES[style_id].draw(layer);
  if (weather.valid)
    draw_marker(layer);
}

// ---------------------------------------------------------------- widgets

static lv_obj_t* make_box(lv_obj_t* parent, int x, int y, int w, int h)
{
  lv_obj_t* obj = lv_obj_create(parent);
  lv_obj_set_pos(obj, x, y);
  lv_obj_set_size(obj, w, h);
  lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
  return obj;
}

static lv_obj_t* make_canvas(lv_obj_t* parent, int x, int y, int w, int h, lv_event_cb_t draw)
{
  lv_obj_t* obj = make_box(parent, x, y, w, h);
  lv_obj_add_event_cb(obj, draw, LV_EVENT_DRAW_MAIN, NULL);
  return obj;
}

static lv_obj_t* make_label(lv_obj_t* parent, const char* text, int x, int y, int w = 0)
{
  lv_obj_t* lbl = lv_label_create(parent);
  if (w)
    lv_obj_set_width(lbl, w);
  lv_label_set_text(lbl, text);
  lv_obj_set_pos(lbl, x, y);
  return lbl;
}

static lv_obj_t* make_button(lv_obj_t* parent, const char* text, int x, int y, int w,
                             lv_event_cb_t cb, bool primary = false)
{
  lv_obj_t* btn = lv_button_create(parent);
  lv_obj_set_pos(btn, x, y);
  lv_obj_set_size(btn, w, 40);
  lv_obj_set_state(btn, LV_STATE_CHECKED, primary);
  lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, NULL);
  lv_obj_t* lbl = lv_label_create(btn);
  lv_label_set_text(lbl, text);
  lv_obj_center(lbl);
  return btn;
}

// Full-screen panel, with a header if it has a title
static lv_obj_t* make_panel(lv_obj_t* parent, const char* title)
{
  lv_obj_t* panel = make_box(parent, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
  lv_obj_add_style(panel, &st_ground, 0);
  if (title)
  {
    lv_obj_t* header = make_box(panel, 0, 0, SCREEN_WIDTH, 34);
    lv_obj_add_style(header, &st_accent, 0);
    lv_obj_set_style_radius(header, 0, 0);
    make_label(header, title, 10, 8);
  }
  return panel;
}

// Shortens text that does not fit with dots
static void fit_label(lv_obj_t* lbl, int w)
{
  lv_label_set_long_mode(lbl, LV_LABEL_LONG_MODE_DOTS);
  lv_obj_set_size(lbl, w, STYLES[style_id].font->line_height);
}

// One line of a list in the format of dropdown options
static Text list_item(const char* list, int index)
{
  while (index--) list = strchr(list, '\n') + 1;
  Text t;
  snprintf(t.s, sizeof(t.s), "%.*s", (int)strcspn(list, "\n"), list);
  return t;
}

// Buttons for a list of options, the current one filled
static void make_choice(lv_obj_t* page, int y, const char* options, int count, int columns,
                        int selected, lv_event_cb_t cb)
{
  const int gap = 6, w = (SCREEN_WIDTH - 20 + gap) / columns - gap;
  lv_obj_t* box = make_box(page, 10, y, SCREEN_WIDTH - 20, (count + columns - 1) / columns * 44);
  for (int i = 0; i < count; i++)
    make_button(box, list_item(options, i).s, i % columns * (w + gap), i / columns * 44, w, cb,
                i == selected);
}

// The option that was tapped, which becomes the filled one
static int picked(lv_event_t* e)
{
  lv_obj_t* btn = (lv_obj_t*)lv_event_get_target(e);
  lv_obj_t* box = lv_obj_get_parent(btn);
  for (uint32_t i = 0; i < lv_obj_get_child_count(box); i++)
    lv_obj_set_state(lv_obj_get_child(box, i), LV_STATE_CHECKED, lv_obj_get_child(box, i) == btn);
  return lv_obj_get_index(btn);
}

static Brightness brightness_day = {&day_brightness, "dayBrightness"};
static Brightness brightness_night = {&night_brightness, "nightBrightness"};

static void brightness_cb(lv_event_t* e)
{
  const Brightness* b = (const Brightness*)lv_event_get_user_data(e);
  *b->value = lv_slider_get_value((lv_obj_t*)lv_event_get_target(e));
  apply_backlight();
  if (lv_event_get_code(e) == LV_EVENT_RELEASED)  // not on every step: flash wears out
    prefs.putUInt(b->key, *b->value);
}

static lv_obj_t* make_brightness(lv_obj_t* page, const char* text, int y, Brightness* b, int max)
{
  make_label(page, text, 10, y);
  lv_obj_t* slider = lv_slider_create(page);
  lv_obj_set_pos(slider, 21, y + 34);  // room for the knob at the end stops
  lv_obj_set_size(slider, SCREEN_WIDTH - 42, 12);
  lv_obj_set_ext_click_area(slider, 14);
  lv_slider_set_range(slider, 1, max);
  lv_slider_set_value(slider, *b->value, LV_ANIM_OFF);
  lv_obj_set_style_pad_all(slider, 5, LV_PART_KNOB);
  lv_obj_add_event_cb(slider, brightness_cb, LV_EVENT_VALUE_CHANGED, b);
  lv_obj_add_event_cb(slider, brightness_cb, LV_EVENT_RELEASED, b);
  return slider;
}

// 36px rows for a resistive panel. Such a list is taller than the space above or below its
// dropdown, so once LVGL has opened it, show it whole against the bottom edge.
static void dropdown_open_cb(lv_event_t* e)
{
  lv_obj_t* dd = (lv_obj_t*)lv_event_get_target(e);
  if (!lv_dropdown_is_open(dd))
    return;
  lv_obj_t* list = lv_dropdown_get_list(dd);
  lv_obj_set_height(list, LV_SIZE_CONTENT);
  lv_obj_update_layout(list);
  if (lv_obj_get_height(list) > SCREEN_HEIGHT)  // search results can still need to scroll
    lv_obj_set_height(list, SCREEN_HEIGHT);
  lv_obj_set_y(list, SCREEN_HEIGHT - lv_obj_get_height(list));
}

static lv_obj_t* make_dropdown(lv_obj_t* parent, int w, const char* options, int selected,
                               lv_event_cb_t cb)
{
  lv_obj_t* dd = lv_dropdown_create(parent);
  lv_obj_set_width(dd, w);
  lv_obj_set_ext_click_area(dd, 4);
  lv_dropdown_set_options(dd, options);
  lv_dropdown_set_selected(dd, selected);
  lv_obj_t* list = lv_dropdown_get_list(dd);
  lv_obj_set_style_text_line_space(list, 18, 0);
  lv_obj_set_style_text_line_space(list, 18, LV_PART_SELECTED);
  // The dropdown's own handler opens the list on RELEASED; CLICKED comes after it
  lv_obj_add_event_cb(dd, dropdown_open_cb, LV_EVENT_CLICKED, NULL);
  if (cb)
    lv_obj_add_event_cb(dd, cb, LV_EVENT_VALUE_CHANGED, NULL);
  return dd;
}

// ---------------------------------------------------------------- main screen

static void update_texts()
{
  if (!main_view)
    return;
  char detail[sizeof(detail_text)] = "";
  const uint32_t age = millis() - last_weather_ok_ms;
  if (weather.valid && age > WEATHER_STALE_MS)
  {
    const unsigned mins = age / 60000;
    char num[12];
    if (mins < 60)
      snprintf(num, sizeof(num), "%um", mins);
    else if (mins < 48 * 60)
      snprintf(num, sizeof(num), "%uh", mins / 60);
    else
      snprintf(num, sizeof(num), "%ud", mins / 1440);
    snprintf(detail, sizeof(detail), tr().stale_fmt, num);
  }
  else if (weather.valid)
  {
    snprintf(detail, sizeof(detail), "%s %d°%c", tr().feels_like_temp,
             display_temp(weather.feels_like), use_fahrenheit ? 'F' : 'C');
  }
  if (strcmp(detail, detail_text) != 0)
  {
    strcpy(detail_text, detail);
    const lv_area_t top = {0, 0, SCREEN_WIDTH - 1, STYLES[style_id].split};
    lv_obj_invalidate_area(main_view, &top);
  }

  const char* note = !weather.valid
                         ? WiFi.status() == WL_CONNECTED ? tr().no_weather_data : tr().no_wifi
                     : hint_shows ? tr().hint_settings
                                  : "";
  // LVGL repaints a label for the same text or position too
  if (strcmp(lv_label_get_text(lbl_note), note) == 0)
    return;
  lv_label_set_text(lbl_note, note);
  lv_obj_set_flag(lbl_note, LV_OBJ_FLAG_HIDDEN, !note[0]);
  lv_obj_align(lbl_note, LV_ALIGN_BOTTOM_MID, 0, weather.valid ? -8 : -50);
}

// After the first good fetch of every boot a note teaches where the settings are.
static void hint_cb(lv_timer_t* timer)
{
  hint_shows = false;
  lv_timer_delete(timer);
  update_texts();
}

static void render_weather()
{
  if (!main_view)
    return;
  current_sky =
      weather.valid ? sky_for(weather.code, weather.is_day) : Sky{LOOK_PARTLY, 2, true, true};
  apply_palette();
  update_texts();
  lv_obj_invalidate(main_view);
}

static void main_cb(lv_event_t* e)
{
  (void)e;
  lv_point_t p;
  lv_indev_get_point(lv_indev_active(), &p);
  const int split = STYLES[style_id].split;
  if (p.y < split)
  {
    create_settings(PAGE_HOME);
    return;
  }
  show_hourly = !show_hourly;
  const lv_area_t below = {0, split, SCREEN_WIDTH - 1, SCREEN_HEIGHT - 1};
  lv_obj_invalidate_area(main_view, &below);
}

static void create_ui()
{
  lv_obj_t* scr = lv_screen_active();
  lv_obj_clean(scr);
  settings_panel = nullptr;
  loading_icon = nullptr;

  main_view = make_canvas(scr, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, main_draw_cb);
  lv_obj_add_event_cb(main_view, main_cb, LV_EVENT_CLICKED, NULL);
  lbl_note = make_label(main_view, "", 0, 0, SCREEN_WIDTH - 16);
  lv_obj_add_style(lbl_note, &st_raised, 0);
  lv_obj_set_style_pad_all(lbl_note, 7, 0);
  lv_obj_set_style_text_align(lbl_note, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_add_flag(lbl_note, LV_OBJ_FLAG_HIDDEN);

  tick_cb(nullptr);
  render_weather();
}

// ---------------------------------------------------------------- splash screens

// Runs through the weather while the device connects. User data is the step.
static void loading_draw_cb(lv_event_t* e)
{
  static const Sky SKIES[] = {{LOOK_PARTLY, 2, true, true},
                              {LOOK_CLEAR, 0, true, true},
                              {LOOK_CLOUDY, 3, false, true},
                              {LOOK_RAIN, 2, false, true},
                              {LOOK_SNOW, 2, false, true}};
  lv_obj_t* obj = (lv_obj_t*)lv_event_get_target(e);
  lv_area_t a;
  lv_obj_get_coords(obj, &a);
  backdrop = backdrop_plain;
  STYLES[style_id].icon(lv_event_get_layer(e), a.x1, a.y1, lv_area_get_width(&a),
                        SKIES[(intptr_t)lv_obj_get_user_data(obj) % 5]);
}

// Paints the splash in a color that white clouds stand out from
static lv_obj_t* clear_to_splash()
{
  main_view = nullptr;
  settings_panel = nullptr;
  loading_icon = nullptr;
  lv_obj_clean(lv_screen_active());
  lv_obj_t* panel = make_panel(lv_screen_active(), nullptr);
  if (style_id == STYLE_SKY)
  {
    lv_obj_set_style_bg_color(panel, pal.accent, 0);
    lv_obj_set_style_text_color(panel, pal.on_accent, 0);
  }
  return panel;
}

static void loading_anim_cb(lv_timer_t* timer)
{
  if (!loading_icon)
  {
    lv_timer_delete(timer);
    return;
  }
  lv_obj_set_user_data(loading_icon, (void*)((intptr_t)lv_obj_get_user_data(loading_icon) + 1));
  lv_obj_invalidate(loading_icon);
}

static void show_loading_screen(const char* message, bool animate)
{
  lv_obj_t* panel = clear_to_splash();
  lv_obj_t* icon = make_canvas(panel, 70, 70, 100, 100, loading_draw_cb);
  lv_obj_t* lbl = make_label(panel, message, 0, 192, SCREEN_WIDTH);
  lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, 0);
  if (!animate)
    return;
  loading_icon = icon;
  lv_timer_create(loading_anim_cb, 700, NULL);
}

static void show_wifi_setup_screen()
{
  lv_obj_t* panel = clear_to_splash();
  make_canvas(panel, 95, 8, 50, 50, loading_draw_cb);
  make_label(panel, tr().wifi_config, 12, 64, SCREEN_WIDTH - 24);
}

// ---------------------------------------------------------------- location dialog

// Stock LVGL maps with ten letter keys per row, and one localized "Go" key for Enter and OK.
#define KB(flags, width) ((lv_buttonmatrix_ctrl_t)((flags) | (width)))
#define KEY KB(0, 2)
#define KEYS_10 KEY, KEY, KEY, KEY, KEY, KEY, KEY, KEY, KEY, KEY
#define KEYS_7 KEY, KEY, KEY, KEY, KEY, KEY, KEY
#define KEY_ACTION(width) KB(LV_BUTTONMATRIX_CTRL_CHECKED, width)
#define KEY_MODE(width) KB(LV_BUTTONMATRIX_CTRL_NO_REPEAT | LV_BUTTONMATRIX_CTRL_CLICK_TRIG, width)
static char kb_go[8];

// clang-format off
static const char* const KB_MAP_LOWER[] = {
    "q", "w", "e", "r", "t", "y", "u", "i", "o", "p", "\n",
    "a", "s", "d", "f", "g", "h", "j", "k", "l", LV_SYMBOL_BACKSPACE, "\n",
    "ABC", "z", "x", "c", "v", "b", "n", "m", kb_go, "\n",
    "1#", LV_SYMBOL_KEYBOARD, LV_SYMBOL_LEFT, " ", LV_SYMBOL_RIGHT, ""};
static const char* const KB_MAP_UPPER[] = {
    "Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P", "\n",
    "A", "S", "D", "F", "G", "H", "J", "K", "L", LV_SYMBOL_BACKSPACE, "\n",
    "abc", "Z", "X", "C", "V", "B", "N", "M", kb_go, "\n",
    "1#", LV_SYMBOL_KEYBOARD, LV_SYMBOL_LEFT, " ", LV_SYMBOL_RIGHT, ""};
static const char* const KB_MAP_SYMBOLS[] = {
    "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "\n",
    "-", "_", ".", ",", ":", ";", "'", "\"", "/", "@", "\n",
    "abc", "+", "&", "*", "=", "%", "!", "?", LV_SYMBOL_BACKSPACE, "\n",
    LV_SYMBOL_KEYBOARD, LV_SYMBOL_LEFT, " ", LV_SYMBOL_RIGHT, kb_go, ""};
// clang-format on
static const lv_buttonmatrix_ctrl_t KB_CTRL_TEXT[] = {
    KEYS_10,     KEYS_10,     KEY_MODE(3), KEYS_7,    KEY_ACTION(3),
    KEY_MODE(3), KEY_MODE(3), KEY,         KB(0, 10), KEY};
static const lv_buttonmatrix_ctrl_t KB_CTRL_SYMBOLS[] = {
    KEYS_10,     KEYS_10, KEY_MODE(3), KEYS_7, KB(0, 3),
    KEY_MODE(3), KEY,     KB(0, 10),   KEY,    KEY_ACTION(3)};

static String urlencode(const char* str)
{
  String encoded;
  char buf[4];
  for (; *str; str++)
  {
    if (isalnum((unsigned char)*str) || strchr("-_.~", *str))
    {
      encoded += *str;
    }
    else
    {
      snprintf(buf, sizeof(buf), "%%%02X", (unsigned char)*str);
      encoded += buf;
    }
  }
  return encoded;
}

// Parses straight from the socket: no copy of the body in RAM. HTTP/1.0 rules out chunked encoding.
static bool fetch_json(const String& url, JsonDocument& doc, const JsonDocument& filter)
{
  WiFiClient client;
  HTTPClient http;
  http.useHTTP10(true);
  http.begin(client, url);
  const int status = http.GET();
  bool ok = false;
  if (status == HTTP_CODE_OK)
  {
    const DeserializationError err =
        deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filter));
    ok = !err;
    if (err)
      Serial.println(String("JSON parse failed (") + err.c_str() + ") on result from " + url);
  }
  else
  {
    Serial.println(String("HTTP GET failed (") + String(status) + ") at " + url);
  }
  http.end();
  return ok;
}

// Shows a status ("...", "No results") in the empty results dropdown and disables Save
static void show_results_status(const char* text)
{
  lv_dropdown_set_options(results_dropdown, "");
  lv_dropdown_set_text(results_dropdown, text);
  lv_obj_remove_flag(results_dropdown, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_state(btn_save_location, LV_STATE_DISABLED);
}

static String place_name(JsonObject place)
{
  String name = place["name"].as<const char*>();
  if (place["admin1"].is<const char*>())
  {
    name += ", ";
    name += place["admin1"].as<const char*>();
  }
  return name;
}

static void search_location(const char* query)
{
  show_results_status("...");
  lv_refr_now(nullptr);  // the request below blocks the UI

  JsonDocument filter;
  JsonObject wanted = filter["results"].add<JsonObject>();
  wanted["name"] = wanted["admin1"] = wanted["latitude"] = wanted["longitude"] = true;

  geo_doc.clear();
  const String url = String("http://geocoding-api.open-meteo.com/v1/search?name=") +
                     urlencode(query) + "&count=15";
  const bool ok = fetch_json(url, geo_doc, filter);
  JsonArray results = geo_doc["results"].as<JsonArray>();
  if (!ok || results.size() == 0)
  {
    show_results_status("No results");
    return;
  }
  Serial.println("Completed location search at open-meteo: " + url);

  String options;
  for (JsonObject place : results)
  {
    if (options.length())
      options += "\n";
    options += place_name(place);
  }
  lv_dropdown_set_text(results_dropdown, nullptr);  // show the selected result again
  lv_dropdown_set_options(results_dropdown, options.c_str());
  lv_dropdown_set_selected(results_dropdown, 0);
  lv_obj_add_flag(results_dropdown, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_state(btn_save_location, LV_STATE_DISABLED);
}

static void keyboard_cb(lv_event_t* e)
{
  const uint32_t id = lv_buttonmatrix_get_selected_button(keyboard);
  const bool go = id != LV_BUTTONMATRIX_BUTTON_NONE &&
                  strcmp(lv_buttonmatrix_get_button_text(keyboard, id), kb_go) == 0;
  if (lv_event_get_code(e) == LV_EVENT_VALUE_CHANGED && !go)
  {
    lv_keyboard_def_event_cb(e);
    return;
  }
  lv_obj_add_flag(keyboard, LV_OBJ_FLAG_HIDDEN);  // Go or the hide key
  const char* query = lv_textarea_get_text(location_input);
  if (go && query[0])
    search_location(query);
}

static void location_input_cb(lv_event_t* e)
{
  if (lv_event_get_code(e) == LV_EVENT_CLICKED)
  {
    lv_keyboard_set_textarea(keyboard, location_input);
    lv_obj_remove_flag(keyboard, LV_OBJ_FLAG_HIDDEN);
  }
  else if (lv_event_get_code(e) == LV_EVENT_DEFOCUSED)
    lv_obj_add_flag(keyboard, LV_OBJ_FLAG_HIDDEN);
}

static void close_panel_cb(lv_event_t* e)
{
  lv_obj_delete_async(lv_obj_get_parent((lv_obj_t*)lv_event_get_target(e)));
}

static void close_settings()
{
  if (settings_panel)
    lv_obj_delete_async(settings_panel);
  settings_panel = nullptr;
}

static void close_settings_cb(lv_event_t* e)
{
  (void)e;
  close_settings();
}

static void save_location_cb(lv_event_t* e)
{
  (void)e;
  JsonObject place = geo_doc["results"][lv_dropdown_get_selected(results_dropdown)];
  if (place.isNull())
    return;
  snprintf(latitude, sizeof(latitude), "%.6f", place["latitude"].as<double>());
  snprintf(longitude, sizeof(longitude), "%.6f", place["longitude"].as<double>());
  location = place_name(place);
  prefs.putString("latitude", latitude);
  prefs.putString("longitude", longitude);
  prefs.putString("location", location);
  geo_doc.clear();

  weather.valid = false;  // it belongs to the old place
  fetch_and_update_weather();
  close_settings();
}

static void create_location_dialog(lv_event_t* e)
{
  (void)e;
  lv_obj_t* panel = make_panel(settings_panel, tr().change_location);
  make_label(panel, tr().city, 10, 38);
  location_input = lv_textarea_create(panel);
  lv_textarea_set_one_line(location_input, true);
  lv_textarea_set_placeholder_text(location_input, tr().city_placeholder);
  lv_obj_set_width(location_input, SCREEN_WIDTH - 20);
  lv_obj_set_pos(location_input, 10, 58);
  lv_obj_add_event_cb(location_input, location_input_cb, LV_EVENT_ALL, NULL);

  make_label(panel, tr().search_results, 10, 98);
  results_dropdown = make_dropdown(panel, SCREEN_WIDTH - 20, "", 0, NULL);
  lv_obj_set_pos(results_dropdown, 10, 118);

  make_button(panel, tr().cancel, 10, 272, 105, close_panel_cb);
  btn_save_location = make_button(panel, tr().save, 125, 272, 105, save_location_cb, true);
  show_results_status("");

  keyboard = lv_keyboard_create(panel);
  strlcpy(kb_go, tr().kb_go, sizeof(kb_go));
  lv_keyboard_set_map(keyboard, LV_KEYBOARD_MODE_TEXT_LOWER, KB_MAP_LOWER, KB_CTRL_TEXT);
  lv_keyboard_set_map(keyboard, LV_KEYBOARD_MODE_TEXT_UPPER, KB_MAP_UPPER, KB_CTRL_TEXT);
  lv_keyboard_set_map(keyboard, LV_KEYBOARD_MODE_SPECIAL, KB_MAP_SYMBOLS, KB_CTRL_SYMBOLS);
  lv_obj_remove_event_cb(keyboard, lv_keyboard_def_event_cb);
  lv_obj_add_event_cb(keyboard, keyboard_cb, LV_EVENT_VALUE_CHANGED, NULL);
  lv_obj_add_event_cb(keyboard, keyboard_cb, LV_EVENT_CANCEL, NULL);
  lv_obj_add_flag(keyboard, LV_OBJ_FLAG_HIDDEN);
}

// ---------------------------------------------------------------- settings

static void reset_wifi_cb(lv_event_t* e)
{
  (void)e;
  Serial.println("Clearing Wi-Fi creds and rebooting");
  WiFiManager wm;
  wm.resetSettings();
  delay(100);
  esp_restart();
}

static void create_reset_dialog(lv_event_t* e)
{
  (void)e;
  lv_obj_t* panel = make_panel(settings_panel, tr().reset_wifi);
  make_label(panel, tr().reset_confirmation, 10, 50, SCREEN_WIDTH - 20);
  make_button(panel, tr().cancel, 10, 272, 92, close_panel_cb);
  lv_obj_t* btn = make_button(panel, tr().reset, 112, 272, 118, reset_wifi_cb);
  lv_obj_set_style_bg_color(btn, lv_color_hex(DANGER), 0);
  lv_obj_set_style_text_color(btn, lv_color_white(), 0);
}

// After the control has finished with its event, back on the page the change was made on
static void rebuild_ui()
{
  lv_async_call(
      [](void*)
      {
        apply_palette();
        create_ui();
        create_settings(PAGE_LOOK);
      },
      nullptr);
}

static void language_cb(lv_event_t* e)
{
  const Language lang = (Language)lv_dropdown_get_selected((lv_obj_t*)lv_event_get_target(e));
  if (lang == current_language)
    return;
  current_language = lang;
  prefs.putUInt("language", lang);
  rebuild_ui();
}

static void style_cb(lv_event_t* e)
{
  const uint32_t style = picked(e);
  if (style == style_id)
    return;
  style_id = style;
  prefs.putUInt("style", style);
  rebuild_ui();
}

static void night_cb(lv_event_t* e)
{
  use_night_mode = lv_obj_has_state((lv_obj_t*)lv_event_get_target(e), LV_STATE_CHECKED);
  prefs.putBool("useNightMode", use_night_mode);
  lv_obj_set_state((lv_obj_t*)lv_event_get_user_data(e), LV_STATE_DISABLED, !use_night_mode);
  tick_cb(nullptr);
  render_weather();
}

static void timeout_cb(lv_event_t* e)
{
  const uint32_t seconds = SCREEN_TIMEOUTS[picked(e)];
  use_screen_off = seconds > 0;
  prefs.putBool("useScreenOff", use_screen_off);
  if (!use_screen_off)
    return;
  screen_off_timeout = seconds;
  prefs.putUInt("scrOffTimeout", seconds);
}

static void unit_cb(lv_event_t* e)
{
  use_fahrenheit = picked(e);
  prefs.putBool("useFahrenheit", use_fahrenheit);
  render_weather();
}

static void clock_cb(lv_event_t* e)
{
  use_24_hour = picked(e);
  prefs.putBool("use24Hour", use_24_hour);
  tick_cb(nullptr);
  render_weather();
}

static void page_cb(lv_event_t* e)
{
  create_settings((SettingsPage)(intptr_t)lv_event_get_user_data(e));
}

static const char* wifi_state()
{
  return WiFi.status() == WL_CONNECTED ? tr().connected : tr().not_connected;
}

static Text night_hours()
{
  Text t;
  snprintf(t.s, sizeof(t.s), tr().hours_fmt, hour_text(NIGHT_MODE_START_HOUR).s,
           hour_text(NIGHT_MODE_END_HOUR).s);
  return t;
}

static int percent(uint32_t brightness) { return LV_MAX(1, (brightness * 100 + 127) / 255); }

static void make_summary(lv_obj_t* home, SettingsPage page, const char* values)
{
  lv_obj_t* row = make_box(home, 0, (page - 1) * 53, SCREEN_WIDTH, 53);
  lv_obj_add_style(row, &st_raised, LV_STATE_PRESSED);
  lv_obj_add_event_cb(row, page_cb, LV_EVENT_CLICKED, (void*)(intptr_t)page);
  make_label(row, tr().settings_pages[page - 1], 10, 6);
  lv_obj_t* lbl = make_label(row, values, 10, 27);
  lv_obj_add_style(lbl, &st_placeholder, 0);
  fit_label(lbl, SCREEN_WIDTH - 38);
  lbl = make_label(row, LV_SYMBOL_RIGHT, SCREEN_WIDTH - 20, 17);
  lv_obj_add_style(lbl, &st_placeholder, 0);
  lv_obj_add_style(make_box(row, 10, 52, SCREEN_WIDTH - 20, 1), &st_raised, 0);
}

static void create_home(lv_obj_t* page)
{
  char text[96];
  int len = snprintf(text, sizeof(text), "%d%%", percent(day_brightness));
  if (use_screen_off)
  {
    snprintf(text + len, sizeof(text) - len, ", %s %u %s", tr().turn_off_after,
             (unsigned)screen_off_timeout, tr().seconds_short);
    text[len + 2] = tolower(text[len + 2]);
  }
  make_summary(page, PAGE_SCREEN, text);

  snprintf(text, sizeof(text), "%d%%, %s", percent(night_brightness), night_hours().s);
  make_summary(page, PAGE_NIGHT, use_night_mode ? text : tr().off);

  // Without the region, which would push the units out
  snprintf(text, sizeof(text), "%.*s, %s, %s", (int)strcspn(location.c_str(), ","),
           location.c_str(), list_item(UNIT_NAMES, use_fahrenheit).s, use_24_hour ? "24h" : "12h");
  make_summary(page, PAGE_WEATHER, text);

  snprintf(text, sizeof(text), "%s, %s", list_item(tr().style_names, style_id).s,
           list_item(LANGUAGE_NAMES, current_language).s);
  make_summary(page, PAGE_LOOK, text);

  make_summary(page, PAGE_WIFI, wifi_state());
}

static void create_screen_page(lv_obj_t* page)
{
  make_brightness(page, tr().day_brightness, 48, &brightness_day, 255);
  make_label(page, tr().turn_off_after, 10, 122);
  char options[64];
  int len = snprintf(options, sizeof(options), "%s", tr().never);
  int selected = 0;
  for (int i = 1; i < NUM_TIMEOUTS; i++)
  {
    len += snprintf(options + len, sizeof(options) - len, "\n%u %s", SCREEN_TIMEOUTS[i],
                    tr().seconds_short);
    if (use_screen_off && SCREEN_TIMEOUTS[i] == screen_off_timeout)
      selected = i;
  }
  make_choice(page, 146, options, NUM_TIMEOUTS, 3, selected, timeout_cb);
}

static void create_night_page(lv_obj_t* page)
{
  lv_obj_t* slider = make_brightness(page, tr().night_brightness, 102, &brightness_night, 128);
  lv_obj_set_state(slider, LV_STATE_DISABLED, !use_night_mode);
  make_label(page, tr().use_night_mode, 10, 56);
  lv_obj_t* sw = lv_switch_create(page);
  lv_obj_set_pos(sw, SCREEN_WIDTH - 56, 53);
  lv_obj_set_size(sw, 46, 24);
  lv_obj_set_ext_click_area(sw, 9);
  lv_obj_set_state(sw, LV_STATE_CHECKED, use_night_mode);
  lv_obj_add_event_cb(sw, night_cb, LV_EVENT_VALUE_CHANGED, slider);
  lv_obj_add_style(make_label(page, night_hours().s, 10, 174), &st_placeholder, 0);
}

static void create_weather_page(lv_obj_t* page)
{
  make_label(page, tr().location, 10, 42);
  lv_obj_t* btn =
      make_button(page, location.c_str(), 10, 64, SCREEN_WIDTH - 20, create_location_dialog);
  fit_label(lv_obj_get_child(btn, 0), SCREEN_WIDTH - 44);
  make_label(page, tr().temperature, 10, 114);
  make_choice(page, 136, UNIT_NAMES, 2, 2, use_fahrenheit, unit_cb);
  make_label(page, tr().clock, 10, 186);
  make_choice(page, 208, "12h\n24h", 2, 2, use_24_hour, clock_cb);
}

static void create_look_page(lv_obj_t* page)
{
  make_label(page, tr().style, 10, 42);
  make_choice(page, 64, tr().style_names, STYLE_COUNT, 2, style_id, style_cb);
  make_label(page, tr().language_label, 10, 215);
  lv_obj_t* dd = make_dropdown(page, 128, LANGUAGE_NAMES, current_language, language_cb);
  lv_obj_set_pos(dd, SCREEN_WIDTH - 138, 206);
}

static void create_wifi_page(lv_obj_t* page)
{
  make_label(page, wifi_state(), 10, 50);
  make_button(page, tr().reset_wifi, 10, 84, SCREEN_WIDTH - 20, create_reset_dialog);
}

static void create_settings(SettingsPage page)
{
  static void (*const CREATE[PAGE_COUNT])(lv_obj_t*) = {create_home,       create_screen_page,
                                                        create_night_page, create_weather_page,
                                                        create_look_page,  create_wifi_page};
  close_settings();
  if (page == PAGE_HOME)
  {
    settings_panel = make_panel(lv_screen_active(), nullptr);
  }
  else
  {
    char title[48];
    snprintf(title, sizeof(title), LV_SYMBOL_LEFT "  %s", tr().settings_pages[page - 1]);
    settings_panel = make_panel(lv_screen_active(), title);
    lv_obj_t* header = lv_obj_get_child(settings_panel, 0);
    lv_obj_set_ext_click_area(header, 6);
    lv_obj_add_event_cb(header, page_cb, LV_EVENT_CLICKED, (void*)PAGE_HOME);
  }
  lv_obj_set_user_data(settings_panel, (void*)(intptr_t)page);  // the simulator restyles any page
  CREATE[page](settings_panel);
  make_button(settings_panel, tr().close, 10, 272, SCREEN_WIDTH - 20, close_settings_cb, true);
}

// ---------------------------------------------------------------- backlight, clock, touch

static void apply_backlight()
{
  analogWrite(LCD_BACKLIGHT_PIN,
              screen_off_active ? 0 : (night_mode_active ? night_brightness : day_brightness));
}

// The strip with the clock and the Wi-Fi bars
static void invalidate_status()
{
  const lv_area_t strip = {0, 0, SCREEN_WIDTH - 1, STYLES[style_id].status_h - 1};
  lv_obj_invalidate_area(main_view, &strip);
}

// Once a second. Every step redraws only what changed.
static void tick_cb(lv_timer_t* timer)
{
  (void)timer;
  struct tm now;
  const bool have_time = getLocalTime(&now, 0);  // the default would block for 5 s before NTP

  const bool night = use_night_mode && have_time &&
                     (now.tm_hour >= NIGHT_MODE_START_HOUR || now.tm_hour < NIGHT_MODE_END_HOUR);
  if (night != night_mode_active)
  {
    night_mode_active = night;
    apply_palette();
    apply_backlight();
  }

  const uint32_t idle_ms = millis() - last_interaction_ms;
  if (use_screen_off && !screen_off_active && idle_ms >= screen_off_timeout * 1000)
  {
    screen_off_active = true;
    apply_backlight();
  }
  if (screen_off_active || idle_ms >= SETTINGS_TIMEOUT_MS)
    close_settings();

  if (!main_view)
    return;
  update_texts();

  int8_t level = -1;
  if (WiFi.status() == WL_CONNECTED)
  {
    const int rssi = WiFi.RSSI();
    level = rssi >= -50 ? 4 : rssi >= -60 ? 3 : rssi >= -70 ? 2 : rssi >= -80 ? 1 : 0;
  }
  if (level != wifi_level)
  {
    wifi_level = level;
    invalidate_status();
  }

  if (!have_time)
    return;
  char buf[sizeof(clock_text)];
  const char* day = tr().weekdays[now.tm_wday];
  if (use_24_hour)
    snprintf(buf, sizeof(buf), "%s %02d:%02d", day, now.tm_hour, now.tm_min);
  else
    snprintf(buf, sizeof(buf), "%s %d:%02d%s", day, now.tm_hour % 12 ? now.tm_hour % 12 : 12,
             now.tm_min, now.tm_hour < 12 ? tr().am : tr().pm);
  if (strcmp(buf, clock_text) == 0)
    return;
  strcpy(clock_text, buf);
  invalidate_status();
}

// Returns while the pixels are still on their way, so the next strip is drawn meanwhile
static void flush_cb(lv_display_t* disp, const lv_area_t* area, uint8_t* pixels)
{
  const int w = lv_area_get_width(area), h = lv_area_get_height(area);
  tft.dmaWait();  // for the other buffer, which LVGL draws in next
  tft.setAddrWindow(area->x1, area->y1, w, h);
  tft.pushPixelsDMA((uint16_t*)pixels, w * h);
  lv_display_flush_ready(disp);
}

static void touchscreen_read(lv_indev_t* indev, lv_indev_data_t* data)
{
  (void)indev;
  data->state = LV_INDEV_STATE_RELEASED;
  if (!touchscreen.tirqTouched() || !touchscreen.touched())
    return;
  if (millis() - woke_ms < WAKE_IGNORE_MS)
    return;

  last_interaction_ms = millis();
  if (screen_off_active)
  {
    // This touch only wakes the screen; ignore the rest of it
    screen_off_active = false;
    apply_backlight();
    woke_ms = millis();
    return;
  }

  const TS_Point p = touchscreen.getPoint();
  data->point.x = map(p.x, 200, 3700, 1, SCREEN_WIDTH);
  data->point.y = map(p.y, 240, 3800, 1, SCREEN_HEIGHT);
  data->state = LV_INDEV_STATE_PRESSED;
}

// ---------------------------------------------------------------- weather

static int day_of_week(int y, int m, int d)
{
  static const int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
  if (m < 3)
    y -= 1;
  return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;
}

static bool fetch_weather()
{
  if (WiFi.status() != WL_CONNECTED)
  {
    Serial.println("WiFi no longer connected. Attempting to reconnect...");
    WiFi.reconnect();  // does not block; the retry interval picks up the result
    return false;
  }

  const String url = String("http://api.open-meteo.com/v1/forecast?latitude=") + latitude +
                     "&longitude=" + longitude +
                     "&current=temperature_2m,apparent_temperature,is_day,weather_code"
                     "&daily=temperature_2m_min,temperature_2m_max,weather_code"
                     "&hourly=temperature_2m,precipitation_probability,is_day,weather_code"
                     "&forecast_hours=7&timezone=auto";
  JsonDocument filter;
  filter["utc_offset_seconds"] = filter["current"] = filter["daily"] = filter["hourly"] = true;
  JsonDocument doc;
  if (!fetch_json(url, doc, filter))
    return false;

  configTime(doc["utc_offset_seconds"].as<int>(), 0, "pool.ntp.org", "time.nist.gov");

  JsonObject current = doc["current"];
  JsonObject daily = doc["daily"];
  JsonObject hourly = doc["hourly"];
  if (current.isNull() || daily["time"].size() < 7 || hourly["time"].size() < 7)
  {
    Serial.println("Incomplete forecast from " + url);
    return false;
  }

  weather.temp = current["temperature_2m"];
  weather.feels_like = current["apparent_temperature"];
  weather.code = current["weather_code"];
  weather.is_day = current["is_day"].as<int>();
  for (int i = 0; i < 7; i++)
  {
    const char* date = daily["time"][i] | "2000-01-01";  // "YYYY-MM-DD"
    weather.daily[i].when = day_of_week(atoi(date), atoi(date + 5), atoi(date + 8));
    weather.daily[i].code = daily["weather_code"][i];
    weather.daily[i].is_day = i > 0 || weather.is_day;
    weather.daily[i].left = daily["temperature_2m_min"][i];
    weather.daily[i].temp = daily["temperature_2m_max"][i];

    const char* hour = hourly["time"][i] | "2000-01-01T00:00";  // "YYYY-MM-DDTHH:MM"
    weather.hourly[i].when = atoi(hour + 11);
    weather.hourly[i].code = hourly["weather_code"][i];
    weather.hourly[i].is_day = hourly["is_day"][i].as<int>();
    weather.hourly[i].left = hourly["precipitation_probability"][i];
    weather.hourly[i].temp = hourly["temperature_2m"][i];
  }
  weather.valid = true;
  last_weather_ok_ms = millis();
  Serial.println("Updated weather from open-meteo: " + url);
  return true;
}

static void fetch_and_update_weather()
{
  weather_failed = !fetch_weather();
  last_fetch_ms = millis();

  static bool hint_shown = false;  // once per boot
  if (weather.valid && !hint_shown)
  {
    hint_shown = true;
    hint_shows = true;
    lv_timer_create(hint_cb, HINT_MS, NULL);
  }
  render_weather();
}

// ---------------------------------------------------------------- setup and loop

static void run_ui(uint32_t ms)
{
  const uint32_t start = millis();
  while (millis() - start < ms)
  {
    lv_timer_handler();
    delay(5);
  }
}

static void ap_mode_cb(WiFiManager* wm)
{
  (void)wm;
  show_wifi_setup_screen();
  run_ui(100);
}

static void connect_wifi()
{
  WiFi.mode(WIFI_STA);
  WiFi.persistent(true);
  WiFi.setAutoReconnect(true);
  WiFi.begin();  // saved credentials

  const uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 8000) run_ui(50);
  if (WiFi.status() == WL_CONNECTED)
    return;

  WiFiManager wm;
  wm.setAPCallback(ap_mode_cb);
  // A configured device whose router is down moves on and reconnects later. A new one has nothing
  // else to do, so its setup portal stays up.
  if (wm.getWiFiIsSaved())
    wm.setTimeout(180);
  wm.autoConnect(DEFAULT_CAPTIVE_SSID);
}

void setup()
{
  Serial.begin(115200);
  pinMode(LCD_BACKLIGHT_PIN, OUTPUT);
  analogWrite(LCD_BACKLIGHT_PIN, 0);

  touchscreenSPI.begin(XPT2046_CLK, XPT2046_MISO, XPT2046_MOSI, XPT2046_CS);
  touchscreen.begin(touchscreenSPI);
  touchscreen.setRotation(0);

  prefs.begin("weather", false);
  strlcpy(latitude, prefs.getString("latitude", LATITUDE_DEFAULT).c_str(), sizeof(latitude));
  strlcpy(longitude, prefs.getString("longitude", LONGITUDE_DEFAULT).c_str(), sizeof(longitude));
  location = prefs.getString("location", LOCATION_DEFAULT);
  use_fahrenheit = prefs.getBool("useFahrenheit", false);
  use_24_hour = prefs.getBool("use24Hour", false);
  use_night_mode = prefs.getBool("useNightMode", false);
  use_screen_off = prefs.getBool("useScreenOff", false);
  day_brightness = prefs.getUInt("dayBrightness", day_brightness);
  night_brightness = prefs.getUInt("nightBrightness", night_brightness);
  screen_off_timeout = prefs.getUInt("scrOffTimeout", screen_off_timeout);
  const uint32_t lang = prefs.getUInt("language", LANG_EN);
  current_language = lang < LANG_COUNT ? (Language)lang : LANG_EN;
  style_id = prefs.getUInt("style", STYLE_SKY);
  if (style_id >= STYLE_COUNT)
    style_id = STYLE_SKY;

  lv_init();
  lv_tick_set_cb([]() -> uint32_t { return millis(); });
  tft.begin();
  tft.setSwapBytes(true);
  tft.initDMA();
  tft.startWrite();  // for good: nothing else is on this bus
  lv_display_t* disp = lv_display_create(SCREEN_WIDTH, SCREEN_HEIGHT);
  lv_display_set_flush_cb(disp, flush_cb);
  lv_display_set_buffers(disp, draw_bufs[0], draw_bufs[1], sizeof(draw_bufs[0]),
                         LV_DISPLAY_RENDER_MODE_PARTIAL);
  init_theme(disp);
  lv_obj_add_style(lv_screen_active(), &st_ground, 0);  // created before the theme
  lv_indev_t* indev = lv_indev_create();
  lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(indev, touchscreen_read);

  show_loading_screen(tr().wifi_connecting, true);
  lv_refr_now(disp);  // paint before the backlight comes on
  apply_backlight();
  connect_wifi();

  show_loading_screen(tr().weather_updating, false);
  lv_refr_now(disp);  // the fetch blocks
  fetch_and_update_weather();

  last_interaction_ms = millis();
  create_ui();
  lv_timer_create(tick_cb, 1000, NULL);
}

void loop()
{
  if (millis() - last_fetch_ms >=
      (weather_failed ? WEATHER_RETRY_INTERVAL : WEATHER_UPDATE_INTERVAL))
    fetch_and_update_weather();

  // Sleep until LVGL has something to do, but keep polling touch responsively
  const uint32_t idle_ms = lv_timer_handler();  // LV_CLAMP would call it up to four times
  delay(LV_CLAMP(1, idle_ms, 10));
}
