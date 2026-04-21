#pragma once
#include "Arduino.h"

#define WL_CONNECTED 3
#define WL_DISCONNECTED 6
#define WIFI_STA 1

struct WiFiClass
{
  int status();
  int RSSI();
  void mode(int) {}
  void persistent(bool) {}
  void setAutoReconnect(bool) {}
  void begin() {}
  void reconnect() {}
};
extern WiFiClass WiFi;

class WiFiManager
{
 public:
  void setAPCallback(void (*cb)(WiFiManager*)) { ap_cb_ = cb; }
  void setTimeout(uint32_t seconds) { timeout_s_ = seconds; }
  bool getWiFiIsSaved();
  bool autoConnect(const char* ssid);
  void resetSettings();

 private:
  void (*ap_cb_)(WiFiManager*) = nullptr;
  uint32_t timeout_s_ = 0;
};
