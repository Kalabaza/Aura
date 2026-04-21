// Runs aura.ino as a desktop process. The browser page (or the visual tests) is the hardware:
//
// stdin, one command per line
//   touch X Y | release      finger on the panel, in screen pixels
//   wifi 0|1                 network down or up
//   rssi N                   signal strength in dBm
//   time EPOCH_SECONDS       device clock, as local time
//   http STATUS BODY         answer to the pending request (BODY on one line)
//   style N                  switch to that row of STYLES[]
//   refresh                  fetch the weather now
//   run MS                   (virtual clock only) let the firmware run that long
//
// stdout, frames of [type:1][length:4 LE][payload]
//   F  x y w h (u16 LE each) + RGB565 LE pixels: a flush to the panel
//   B  backlight duty (1 byte)      L  serial line      H  HTTP request URL
//   R  a "run" finished      S  current style, then the style names, one per line
//
// AURA_VIRTUAL_CLOCK=MS  time only advances by delay(), so tests are instant and repeatable. MS is
//                       the uptime to start from
// AURA_PREFS=FILE       where preferences persist

#include <poll.h>
#include <unistd.h>

#include <chrono>
#include <deque>
#include <fstream>
#include <map>
#include <thread>

#include "../../aura/aura.ino"

HardwareSerial Serial;
WiFiClass WiFi;

static const bool virtual_clock = getenv("AURA_VIRTUAL_CLOCK");
static uint32_t virtual_ms = virtual_clock ? strtoul(getenv("AURA_VIRTUAL_CLOCK"), nullptr, 10) : 0;
static uint32_t run_until = 0;
static std::deque<std::string> pending;  // commands that arrived while waiting for an HTTP answer
static bool wifi_up = true;
static int rssi = -45;
static bool finger_down = false;
static int finger_x, finger_y;
static long long clock_offset_ms = 0;  // local time minus steady time
static bool refresh_wanted = false;

static void send_frame(char type, const void* data, uint32_t size)
{
  fputc(type, stdout);
  fwrite(&size, 4, 1, stdout);
  fwrite(data, 1, size, stdout);
}
static void send_frame(char type, const std::string& s) { send_frame(type, s.data(), s.size()); }

// ---------------------------------------------------------------- commands

static std::string input;

static bool read_line(std::string& line, int timeout_ms)
{
  size_t end;
  while ((end = input.find('\n')) == std::string::npos)
  {
    fflush(stdout);
    struct pollfd p = {STDIN_FILENO, POLLIN, 0};
    if (poll(&p, 1, timeout_ms) <= 0)
      return false;
    char buf[65536];
    const ssize_t n = read(STDIN_FILENO, buf, sizeof(buf));
    if (n <= 0)
      exit(0);  // the page went away
    input.append(buf, n);
  }
  line = input.substr(0, end);
  input.erase(0, end + 1);
  return true;
}

static void set_clock(long long local_ms) { clock_offset_ms = local_ms - millis(); }

static void send_style()
{
  const uint32_t style = prefs.getUInt("style", STYLE_SKY);
  send_frame('S', std::to_string(style) + "\n" + STRINGS[LANG_EN].style_names);
}

// What the Style menu does, but from any screen. Commands run in delay(), outside LVGL.
static void set_style(uint32_t style)
{
  if (style >= STYLE_COUNT || style == style_id)
    return;
  style_id = style;
  prefs.putUInt("style", style);
  if (!main_view)
    esp_restart();  // still starting: show the start-up screens in the new style
  const bool settings_open = settings_panel;
  const auto page =
      (SettingsPage)(settings_open ? (intptr_t)lv_obj_get_user_data(settings_panel) : PAGE_HOME);
  apply_palette();
  create_ui();
  if (settings_open)
    create_settings(page);
}

static void execute(const std::string& line)
{
  const char* s = line.c_str();
  long long n;
  int x, y;
  if (sscanf(s, "touch %d %d", &x, &y) == 2)
  {
    finger_down = true;
    finger_x = x;
    finger_y = y;
  }
  else if (line == "release")
    finger_down = false;
  else if (sscanf(s, "wifi %lld", &n) == 1)
    wifi_up = n;
  else if (sscanf(s, "rssi %lld", &n) == 1)
    rssi = n;
  else if (sscanf(s, "style %lld", &n) == 1)
    set_style(n);
  else if (sscanf(s, "time %lld", &n) == 1)
    set_clock(n * 1000);
  else if (sscanf(s, "run %lld", &n) == 1)
    run_until = millis() + n;
  else if (line == "refresh")
    refresh_wanted = true;
}

// ---------------------------------------------------------------- Arduino core

uint32_t millis()
{
  if (virtual_clock)
    return virtual_ms;
  static const auto start = std::chrono::steady_clock::now();
  return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() -
                                                               start)
      .count();
}

void delay(uint32_t ms)
{
  const uint32_t until = millis() + ms;
  std::string line;
  do
  {
    if (virtual_clock && virtual_ms < run_until)
    {
      if (++virtual_ms == run_until)
        send_frame('R', "");
      continue;
    }
    const int wait = virtual_clock ? -1 : until > millis() ? until - millis() : 0;
    if (!pending.empty())
    {
      line = pending.front();
      pending.pop_front();
      execute(line);
    }
    else if (read_line(line, wait))
      execute(line);
  } while ((int32_t)(until - millis()) > 0);
}

void analogWrite(int, int value)
{
  const uint8_t duty = value;
  send_frame('B', &duty, 1);
}

void HardwareSerial::println(const std::string& line) { send_frame('L', line); }

void configTime(long, int, const char*, const char*) {}  // the clock is already local time

bool getLocalTime(struct tm* info, uint32_t)
{
  const time_t t = (clock_offset_ms + millis()) / 1000;
  gmtime_r(&t, info);
  return t > 1500000000;  // like the device before NTP
}

void esp_restart()
{
  fflush(stdout);
  exit(0);  // the server starts a new process
}

// ---------------------------------------------------------------- peripherals

static uint16_t window[4];

void TFT_eSPI::setAddrWindow(int x, int y, int w, int h)
{
  const uint16_t area[4] = {(uint16_t)x, (uint16_t)y, (uint16_t)w, (uint16_t)h};
  memcpy(window, area, sizeof(window));
}

void TFT_eSPI::pushPixelsDMA(uint16_t* pixels, uint32_t count)
{
  const uint32_t size = sizeof(window) + count * 2;
  fputc('F', stdout);
  fwrite(&size, 4, 1, stdout);
  fwrite(window, sizeof(window), 1, stdout);
  fwrite(pixels, 2, count, stdout);
}

bool XPT2046_Touchscreen::touched() { return finger_down; }

TS_Point XPT2046_Touchscreen::getPoint()
{
  // Inverse of the calibration in touchscreen_read(), rounded up because map() truncates
  return {(int)ceil(200 + (finger_x - 1) * 3500.0 / (SCREEN_WIDTH - 1)),
          (int)ceil(240 + (finger_y - 1) * 3560.0 / (SCREEN_HEIGHT - 1)), 1000};
}

static std::map<std::string, std::string>& stored_prefs()
{
  static std::map<std::string, std::string> values;
  static bool loaded = false;
  if (!loaded)
  {
    loaded = true;
    if (const char* path = getenv("AURA_PREFS"))
    {
      std::ifstream f(path);
      std::string key, value;
      while (std::getline(f, key, '=') && std::getline(f, value)) values[key] = value;
    }
  }
  return values;
}

String Preferences::getString(const char* key, const char* fallback)
{
  const auto it = stored_prefs().find(key);
  return it == stored_prefs().end() ? String(fallback) : String(it->second);
}

void Preferences::putString(const char* key, const std::string& value)
{
  stored_prefs()[key] = value;
  if (const char* path = getenv("AURA_PREFS"))
  {
    std::ofstream f(path);
    for (const auto& kv : stored_prefs()) f << kv.first << '=' << kv.second << '\n';
  }
  if (!strcmp(key, "style"))
    send_style();  // also when picked on the device
}

// ---------------------------------------------------------------- network

int HTTPClient::GET()
{
  send_frame('H', url_);
  std::string line;
  while (read_line(line, -1))
  {
    if (line.compare(0, 5, "http ") != 0)
    {
      pending.push_back(line);
      continue;
    }
    const size_t space = line.find(' ', 5);
    body_ = std::istringstream(space == std::string::npos ? "" : line.substr(space + 1));
    return atoi(line.c_str() + 5);
  }
  return -1;
}

// "Reset Wi-Fi" forgets the network for good; joining it again is the page's Wi-Fi switch.
static bool wifi_saved() { return prefs.getBool("simWifiSaved", true); }

int WiFiClass::status() { return wifi_up && wifi_saved() ? WL_CONNECTED : WL_DISCONNECTED; }
int WiFiClass::RSSI() { return rssi; }
bool WiFiManager::getWiFiIsSaved() { return wifi_saved(); }
void WiFiManager::resetSettings() { prefs.putBool("simWifiSaved", false); }

bool WiFiManager::autoConnect(const char*)
{
  if (WiFi.status() == WL_CONNECTED)
    return true;
  if (ap_cb_)
    ap_cb_(this);
  if (!wifi_saved())
    wifi_up = false;  // wait for the phone to finish the portal
  const uint32_t start = millis();
  while (!wifi_up && (!timeout_s_ || millis() - start < timeout_s_ * 1000)) delay(20);
  if (wifi_up)
    prefs.putBool("simWifiSaved", true);
  return wifi_up;
}

int main()
{
  static char out[1 << 18];
  setvbuf(stdout, out, _IOFBF, sizeof(out));
  if (!virtual_clock)
  {
    const time_t now = time(nullptr);
    struct tm local;
    localtime_r(&now, &local);
    set_clock((long long)timegm(&local) * 1000);
  }
  send_style();
  setup();
  for (;;)
  {
    loop();
    if (refresh_wanted)
    {
      refresh_wanted = false;
      fetch_and_update_weather();
    }
  }
}
