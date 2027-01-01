#pragma once

#include <Arduino.h>
#include <time.h>
#include <stdlib.h>

extern bool show_log();

template <typename T>
void slog(T v) {
  if (show_log()) {
    Serial.print(v);
  }
}

template <typename T>
void slogln(T v) {
  if (show_log()) {
    Serial.println(v);
  }
}

// Seconds since 1970 of a UTC time. Does not change TZ for a moment, like the usual way
// with mktime(), because another task could then read a wrong local time.
inline time_t my_timegm(const struct tm *tm) {
  // the year begins in March, so that the leap day is the last one
  int month = (tm->tm_mon + 10) % 12;
  int64_t year = tm->tm_year + 1900 - (tm->tm_mon < 2 ? 1 : 0);
  int64_t days = year * 365 + year / 4 - year / 100 + year / 400 + (month * 153 + 2) / 5 + tm->tm_mday - 1 - 719468;
  return ((days * 24 + tm->tm_hour) * 60 + tm->tm_min) * 60 + tm->tm_sec;
}
