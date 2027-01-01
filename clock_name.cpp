#include "clock_name.hpp"

#include <Preferences.h>

#include "config.hpp"

// "Clock-Setup-" and the name take two lines of the OLED display at most
static const size_t MAX_LENGTH = 15;

static String name = HOME_NAME;

static bool is_valid(const String &text) {
  if (text.isEmpty() || text.length() > MAX_LENGTH) return false;
  for (size_t i = 0; i < text.length(); i += 1) {
    char c = text[i];
    bool is_inside = i > 0 && i < text.length() - 1;
    if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || (c == '-' && is_inside))) return false;
  }
  return true;
}

void clock_name_init() {
  Preferences preferences;
  preferences.begin("esp-clock", false);
  String saved = preferences.getString(CLOCK_NAME_PREF, "");
  preferences.end();
  if (is_valid(saved)) name = saved;
}

const String &clock_name() { return name; }

bool clock_name_is_default() { return name == HOME_NAME; }

bool clock_name_set(const String &new_name) {
  if (!is_valid(new_name)) return false;
  if (new_name == name) return true;
  name = new_name;
  Preferences preferences;
  preferences.begin("esp-clock", false);
  preferences.putString(CLOCK_NAME_PREF, name);
  preferences.end();
  return true;
}

String clock_name_network(bool for_data) {
  String network = for_data ? DATA_AP_SSID : AP_SSID;
  if (!clock_name_is_default()) network += "-" + name;
  return network;
}
