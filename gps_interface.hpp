#pragma once
#include <cstdint>
#include <ctime>
#include <stddef.h>

enum GPZDA_Status {
  OK_WITH_CHECKSUM = 0,
  NOT_GPZDA = 1,
  ERR_TRAILING_COMMA = 2,
  ERR_FIRST_COMMA_MISSING = 3,
  ERR_BUFFER_OVERFLOW = 4,
  ERR_MALFORMED_TIME = 5,
  ERR_INVALID_MONTH = 6,
  ERR_INVALID_DAY = 7,
  ERR_INVALID_TZ = 8,
  ERR_INVALID_MZ = 9,
  ERR_WRONG_CHECKSUM = 10,
  ERR_UNEXPECTED_COMMA = 12,
  ERR_UNEXPECTED_STAR = 13,
  ERR_INVALID_CHAR = 14,
  ERR_NO_GPS = 15,
};

typedef struct {
  GPZDA_Status status;
  int8_t hour = -1;
  uint8_t minute;
  uint8_t second;
  uint16_t millisecond;
  // 1-31
  uint8_t day;
  // 1-12
  uint8_t month;
  uint16_t year;
  int8_t timezone;
  int8_t timezone_min;
} GPZDA_Data;

bool starts_with(const char* str, const char* prefix);
GPZDA_Data parse_gps_time_data(const char *line, size_t len);

struct GPSTimeUpdateData {
  struct tm utc_timeinfo = {};
  bool got_fix = false;
  bool is_time = false; // a sentence with the time: ZDA or RMC
  bool time_data_valid = true;
};

// Reads the time from ZDA, or from RMC when the module does not send ZDA. Call
// gps_count_line() with the same line before, because it notes which ones come.
GPSTimeUpdateData parse_gps_message(const char *message, size_t len);

// What comes from the GPS module, for the test page
struct GpsStats {
  uint32_t sentences;       // since the start
  uint32_t damaged;         // of them with a wrong checksum
  uint32_t noise;           // lines that are not sentences: wrong speed or a bad wire
  unsigned long last_ms;    // when the last sentence came
  unsigned long last_time_ms;
  char time_line[84];       // the last ZDA or RMC the time is read from, without the position, empty = none
  char types[64];           // types of sentences from the last 10 seconds
};
// Call with every line from the module
void gps_count_line(const char *line);
// Can be called from another task than gps_count_line()
GpsStats gps_stats();
