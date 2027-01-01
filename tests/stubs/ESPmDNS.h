#pragma once
#include "Arduino.h"
struct MDNST {
  std::string n;
  bool begin(const String &s) {
    n = s.s;
    return true;
  }
  bool addService(const char *, const char *, int) { return true; }
  void end() { n = ""; }
};
inline MDNST MDNS;
