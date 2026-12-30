#include "time_zone.hpp"

#include <Preferences.h>
#include <stdlib.h>
#include <time.h>

#include "config.hpp"

static String saved_rule = TIMEZONE;
static String saved_name = TIMEZONE_NAME;

String time_zone_rule() { return saved_rule; }
String time_zone_name() { return saved_name; }

static void apply(const String &rule) {
  setenv("TZ", rule.c_str(), 1);
  tzset();
}

void time_zone_init() {
  Preferences preferences;
  preferences.begin("esp-clock", false);
  String rule = preferences.getString(TIMEZONE_PREF, "");
  String name = preferences.getString(TIMEZONE_NAME_PREF, "");
  preferences.end();
  if (!rule.isEmpty() && !name.isEmpty()) {
    saved_rule = rule;
    saved_name = name;
  }
  apply(saved_rule);
}

bool time_zone_try(const String &rule) {
  // the setup page always uses the names STD and DST
  if (rule.length() < 5 || rule.length() > 60 || strncmp(rule.c_str(), "STD", 3) != 0) return false;
  for (size_t i = 3; i < rule.length(); i += 1) {
    if (strchr("0123456789DSTM.,:/-", rule[i]) == nullptr) return false;
  }
  apply(rule);
  return true;
}

void time_zone_set(const String &rule, const String &name) {
  apply(rule);
  if (rule == saved_rule && name == saved_name) return;
  saved_rule = rule;
  saved_name = name;
  Preferences preferences;
  preferences.begin("esp-clock", false);
  preferences.putString(TIMEZONE_PREF, rule);
  preferences.putString(TIMEZONE_NAME_PREF, name);
  preferences.end();
}

int time_zone_offset(time_t when) {
  struct tm local, utc;
  localtime_r(&when, &local);
  gmtime_r(&when, &utc);
  int days = local.tm_year != utc.tm_year ? local.tm_year - utc.tm_year : local.tm_yday - utc.tm_yday;
  return (days * 24 + local.tm_hour - utc.tm_hour) * 60 + local.tm_min - utc.tm_min;
}
