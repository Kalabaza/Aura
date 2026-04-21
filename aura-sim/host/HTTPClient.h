#pragma once
#include <sstream>

#include "Arduino.h"

struct WiFiClient
{
};
#define HTTP_CODE_OK 200

class HTTPClient
{
 public:
  void useHTTP10(bool) {}
  void begin(WiFiClient&, const String& url) { url_ = url; }
  int GET();
  std::istringstream& getStream() { return body_; }
  void end() {}

 private:
  String url_;
  std::istringstream body_;
};
