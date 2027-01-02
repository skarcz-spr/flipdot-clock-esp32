#pragma once

#include "time.h"
#include "esp_sntp.h"


// current time
inline struct tm timeinfo = {.tm_sec = 50, .tm_min = 0, .tm_hour = 0};

enum TimeSource {
  GPS,
  NTP,
  LOCAL,
};

// Which time source is being used for getting the time
inline TimeSource time_source = LOCAL;
inline bool gps_got_fix = false;
// when GPS last gave a time that the clock could read, 0 = no signal
inline volatile unsigned long gps_time_ms = 0;
// that time, in seconds since 1970 (UTC)
inline volatile uint32_t gps_time_s = 0;
inline bool got_time_at_all = false;


