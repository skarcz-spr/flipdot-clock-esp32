#pragma once
#include <map>
#include "Arduino.h"
inline std::map<std::string, std::string> FL;
inline int WR = 0;
struct Preferences {
  void begin(const char *, bool) {}
  void end() {}
  String getString(const char *k, const char *d = "") { return FL.count(k) ? String(FL[k]) : String(d); }
  void putString(const char *k, const String &v) {
    FL[k] = v.s;
    WR++;
  }
  int getInt(const char *k, int d) { return FL.count(k) ? atoi(FL[k].c_str()) : d; }
  void putInt(const char *k, int v) {
    FL[k] = std::to_string(v);
    WR++;
  }
  uint32_t getUInt(const char *k, uint32_t d) { return FL.count(k) ? strtoul(FL[k].c_str(), 0, 10) : d; }
  void putUInt(const char *k, uint32_t v) {
    FL[k] = std::to_string(v);
    WR++;
  }
};
