// The slice of the ESP32 Arduino core that aura.ino uses, for the simulator. Implemented in main.cpp.
#pragma once
#include <ctype.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <string>

#define degrees(rad) ((rad) * 57.2957795f)  // a macro on the device too, so its name is taken

class String : public std::string
{
 public:
  String(const char* s = "") : std::string(s ? s : "") {}
  String(const std::string& s) : std::string(s) {}
  explicit String(int n) : std::string(std::to_string(n)) {}
};

uint32_t millis();
void delay(uint32_t ms);
void analogWrite(int pin, int value);
inline void pinMode(int, int) {}
#define OUTPUT 1
inline long map(long x, long in_min, long in_max, long out_min, long out_max)
{
  return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

inline void aura_strlcpy(char* dst, const char* src, size_t size)
{
  snprintf(dst, size, "%s", src);
}
#define strlcpy aura_strlcpy  // glibc only has it since 2.38

struct HardwareSerial
{
  void begin(int) {}
  void println(const std::string& line);
};
extern HardwareSerial Serial;

void configTime(long utc_offset, int dst_offset, const char* server1, const char* server2);
bool getLocalTime(struct tm* info, uint32_t timeout_ms = 5000);
void esp_restart();

#define VSPI 3
struct SPIClass
{
  explicit SPIClass(int) {}
  void begin(int, int, int, int) {}
};
