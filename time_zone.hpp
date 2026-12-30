#pragma once

#include <Arduino.h>

// The time zone of the clock: TIMEZONE from config.hpp or one sent by a phone.

void time_zone_init();

// "rule" is a POSIX TZ string as in config.hpp, "name" is only shown to the user.
void time_zone_set(const String &rule, const String &name);
String time_zone_rule();
String time_zone_name();

// Changes the zone only until the next change, to test a rule. Returns false when
// the rule cannot be correct.
bool time_zone_try(const String &rule);
// Difference between local time and UTC at this moment, in minutes
int time_zone_offset(time_t when);
