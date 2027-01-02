
#include "gps_interface.hpp"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <Arduino.h>
#include <mutex>
#include "util.h"


bool starts_with(const char* str, const char* prefix) {
    while (*prefix && *str && *str == *prefix) ++str, ++prefix;
    return *prefix == 0;
}

// "*XX" at the end is the XOR of all characters between '$' and '*', in hex
bool checksum_ok(const char *line) {
  uint8_t sum = 0;
  const char *c = line + 1;
  while (*c && *c != '*') sum ^= *c++;
  // a sentence without a checksum may be cut off, so it is not accepted
  if (*c != '*' || !isxdigit((unsigned char)c[1]) || !isxdigit((unsigned char)c[2])) return false;
  const char hex[3] = {c[1], c[2], 0};
  return strtol(hex, nullptr, 16) == sum;
}

static int days_in_month(int month, int year) {
  if (month == 2) return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0 ? 29 : 28;
  return month == 4 || month == 6 || month == 9 || month == 11 ? 30 : 31;
}

static bool is_type(const char *line, const char *type) {
  return (starts_with(line, "$GP") || starts_with(line, "$GN")) && starts_with(line + 3, type);
}

// Position of a field in the sentence, 0 is its name. nullptr = there is no such field.
static const char *find_field(const char *line, int number) {
  while (number > 0) {
    if (*line == 0 || *line == '*') return nullptr;
    if (*line == ',') number -= 1;
    line += 1;
  }
  return line;
}

// Two digits at the place, or -1
static int two_digits(const char *c) {
  return isdigit((unsigned char)c[0]) && isdigit((unsigned char)c[1]) ? (c[0] - '0') * 10 + c[1] - '0' : -1;
}

// $GPRMC,hhmmss.ss,A,latitude,N,longitude,E,speed,course,ddmmyy,...*XX with the time in
// UTC. A = the module has a signal, V = it does not.
RMC_Data parse_gps_rmc(const char *line) {
  RMC_Data ret = {.status = NOT_RMC};
  if (!is_type(line, "RMC,")) return ret;
  if (!checksum_ok(line)) {
    ret.status = ERR_WRONG_CHECKSUM;
    return ret;
  }

  const char *time = find_field(line, 1), *status = find_field(line, 2), *date = find_field(line, 9);
  ret.status = ERR_MALFORMED_TIME;
  if (date == nullptr) return ret;
  if (status[0] == 'V' || time[0] == ',' || date[0] == ',') {
    ret.status = ERR_NO_GPS;
    return ret;
  }
  if (status[0] != 'A' || status[1] != ',') return ret;

  // a field that is too short stops at the comma, so nothing is read behind the sentence
  int numbers[6];
  for (int i = 0; i < 6; i += 1) {
    numbers[i] = two_digits(i < 3 ? time + 2 * i : date + 2 * (i - 3));
    if (numbers[i] < 0) return ret;
  }
  const char *end = time + 6;
  if (*end == '.') end += 1 + strspn(end + 1, "0123456789");
  if (*end != ',' || (date[6] != ',' && date[6] != '*')) return ret;

  ret.hour = numbers[0];
  ret.minute = numbers[1];
  ret.second = numbers[2];
  ret.day = numbers[3];
  ret.month = numbers[4];
  // GPS counts from 6 January 1980, and a module without the date can begin there
  ret.year = numbers[5] + (numbers[5] >= 80 ? 1900 : 2000);
  // an old date means a module that does not know it yet
  if (ret.year < 2025) ret.status = ERR_NO_GPS;
  else if (ret.hour > 23 || ret.minute > 59 || ret.second > 60) ret.status = ERR_MALFORMED_TIME;
  else if (ret.month < 1 || ret.month > 12) ret.status = ERR_INVALID_MONTH;
  else if (ret.day < 1 || ret.day > days_in_month(ret.month, ret.year)) ret.status = ERR_INVALID_DAY;
  else ret.status = OK_WITH_CHECKSUM;
  return ret;
}

GPSTimeUpdateData parse_gps_message(const char *message) {
  GPSTimeUpdateData ret;
  RMC_Data time_data = parse_gps_rmc(message);

  ret.is_time = (time_data.status != NOT_RMC);
  ret.got_fix = (time_data.status != ERR_NO_GPS);

  switch(time_data.status) {
    case NOT_RMC: return ret;
    case ERR_NO_GPS: return ret;
    // damaged on the way: skip it as if it never came, the next one is a second away
    case ERR_WRONG_CHECKSUM:
      slogln("[GPS] Wrong checksum, sentence skipped");
      ret.is_time = false;
      return ret;
    case OK_WITH_CHECKSUM: break;
    // after any error some fields may be missing, so the time is not used
    default:
      slog("[GPS] Time not read, error: ");
      slogln(time_data.status);
      ret.time_data_valid = false;
      return ret;
  }

  ret.utc_timeinfo.tm_hour = time_data.hour;
  ret.utc_timeinfo.tm_min = time_data.minute;
  ret.utc_timeinfo.tm_sec = time_data.second;
  ret.utc_timeinfo.tm_mday = time_data.day;
  ret.utc_timeinfo.tm_mon = time_data.month - 1;
  // struct tm expects years from 1900
  ret.utc_timeinfo.tm_year = time_data.year - 1900;

  return ret;

}

static GpsStats stats = {};
static std::mutex stats_lock;
// The module sends up to about ten types, always the same
struct SentenceType {
  char name[4];
  unsigned long seen_ms;
};
static SentenceType types[12] = {};

void gps_count_line(const char *line) {
  std::lock_guard<std::mutex> guard(stats_lock);
  bool is_sentence = line[0] == '$';
  for (int i = 1; is_sentence && i <= 5; i += 1) is_sentence = isupper((unsigned char)line[i]);
  if (!is_sentence) {
    if (line[0] != 0 && line[0] != '\r') stats.noise += 1;
    return;
  }

  stats.sentences += 1;
  stats.last_ms = millis();
  bool good = checksum_ok(line);
  if (!good) {
    stats.damaged += 1;
    return;
  }

  if (is_type(line, "RMC")) {
    stats.last_time_ms = stats.last_ms;
    // only the name, the time, the status and the date: the position is private
    const char *position = find_field(line, 3), *date = find_field(line, 9);
    if (date != nullptr) {
      snprintf(stats.time_line, sizeof(stats.time_line), "%.*s...,%.*s", (int)std::min<size_t>(position - line, 30), line,
               (int)std::min<size_t>(strcspn(date, ",*"), 10), date);
    }
  }
  for (SentenceType &type : types) {
    if (type.name[0] != 0 && strncmp(type.name, line + 3, 3) != 0) continue;
    memcpy(type.name, line + 3, 3);
    type.seen_ms = stats.last_ms;
    return;
  }
}

GpsStats gps_stats() {
  std::lock_guard<std::mutex> guard(stats_lock);
  GpsStats copy = stats;
  copy.types[0] = 0;
  for (const SentenceType &type : types) {
    if (type.name[0] == 0 || millis() - type.seen_ms >= 10000) continue;
    size_t used = strlen(copy.types);
    snprintf(copy.types + used, sizeof(copy.types) - used, "%s%s", used > 0 ? ", " : "", type.name);
  }
  return copy;
}
