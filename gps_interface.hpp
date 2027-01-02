#pragma once
#include <cstdint>
#include <ctime>
#include <stddef.h>

enum RMC_Status {
  OK_WITH_CHECKSUM = 0,
  NOT_RMC = 1,
  ERR_MALFORMED_TIME = 5,
  ERR_INVALID_MONTH = 6,
  ERR_INVALID_DAY = 7,
  ERR_WRONG_CHECKSUM = 10,
  ERR_NO_GPS = 15,
};

typedef struct {
  RMC_Status status;
  uint8_t hour;
  uint8_t minute;
  uint8_t second;
  // 1-31
  uint8_t day;
  // 1-12
  uint8_t month;
  uint16_t year;
} RMC_Data;

bool starts_with(const char* str, const char* prefix);
RMC_Data parse_gps_rmc(const char *line);

struct GPSTimeUpdateData {
  struct tm utc_timeinfo = {};
  bool got_fix = false;
  bool is_time = false; // RMC, the sentence with the time
  bool time_data_valid = true;
};

// Reads the time from RMC, other sentences are skipped
GPSTimeUpdateData parse_gps_message(const char *message);

// What comes from the GPS module, for the test page
struct GpsStats {
  uint32_t sentences;       // since the start
  uint32_t damaged;         // of them with a wrong checksum
  uint32_t noise;           // lines that are not sentences: wrong speed or a bad wire
  unsigned long last_ms;    // when the last sentence came
  unsigned long last_time_ms;
  char time_line[84];       // the last RMC without the position, empty = none
  char types[64];           // types of sentences from the last 10 seconds
};
// Call with every line from the module
void gps_count_line(const char *line);
// Can be called from another task than gps_count_line()
GpsStats gps_stats();
