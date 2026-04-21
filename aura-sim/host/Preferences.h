#pragma once
#include "Arduino.h"

class Preferences
{
 public:
  void begin(const char*, bool) {}
  String getString(const char* key, const char* fallback = "");
  bool getBool(const char* key, bool fallback) { return getUInt(key, fallback); }
  uint32_t getUInt(const char* key, uint32_t fallback)
  {
    return strtoul(getString(key, std::to_string(fallback).c_str()).c_str(), nullptr, 10);
  }
  void putString(const char* key, const std::string& value);
  void putBool(const char* key, bool value) { putUInt(key, value); }
  void putUInt(const char* key, uint32_t value) { putString(key, std::to_string(value)); }
};
