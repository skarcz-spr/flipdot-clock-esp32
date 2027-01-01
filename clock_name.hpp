#pragma once

#include <Arduino.h>

// The name of this clock, for homes with more than one. It is its address in the
// home network (name.local) and the end of the names of its own networks.

void clock_name_init();
const String &clock_name();
// HOME_NAME from config.hpp, nothing else was chosen
bool clock_name_is_default();
// Keeps the name in flash. Only a-z, 0-9 and hyphens inside, up to 15 characters.
bool clock_name_set(const String &name);
// "Clock-Setup" or "Clock-Data", with the name at the end if it is not the default one
String clock_name_network(bool for_data);
