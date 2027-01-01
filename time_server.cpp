#include "time_server.hpp"

#include <Preferences.h>

#include "config.hpp"
#include "esp_sntp.h"

// Official servers, one for each continent. The first one is used until another is chosen.
const TimeServer TIME_SERVERS[] = {
  {"Europe", "tempus1.gum.gov.pl"},   // Central Office of Measures, Poland
  {"North America", "time.nist.gov"}, // NIST, USA
  {"South America", "a.st1.ntp.br"},  // NTP.br, Brazil
  {"Asia", "ntp.nict.jp"},            // NICT, Japan
};
const int N_TIME_SERVERS = sizeof(TIME_SERVERS) / sizeof(TIME_SERVERS[0]);

static const int N_SLOTS = 3;
static_assert(SNTP_MAX_SERVERS >= N_SLOTS, "the SNTP library has too few places for servers");

static int chosen = 0;

// The library asks the servers in a circle and does not say which one is next. After
// a restart it begins with the one that answered last, so the chosen one goes there.
static void set_servers() {
  int first = 0;
  for (int i = 0; i < N_SLOTS; i += 1) {
    if (esp_sntp_getreachability(i) & 1) first = i;
  }
  const char *hosts[N_SLOTS] = {TIME_SERVERS[chosen].host, TIME_SERVER_BACKUP_1, TIME_SERVER_BACKUP_2};
  for (int i = 0; i < N_SLOTS; i += 1) esp_sntp_setservername((first + i) % N_SLOTS, hosts[i]);
}

void time_server_init() {
  // the name is kept, not the number, so the list can change in a new program
  Preferences preferences;
  preferences.begin("esp-clock", false);
  String host = preferences.getString(TIME_SERVER_PREF, "");
  preferences.end();
  for (int i = 0; i < N_TIME_SERVERS; i += 1) {
    if (host == TIME_SERVERS[i].host) chosen = i;
  }

  esp_sntp_setoperatingmode(ESP_SNTP_OPMODE_POLL);
  set_servers();
  esp_sntp_init();
}

void time_server_restart() {
  set_servers();
  sntp_restart();
}

int time_server_chosen() { return chosen; }

bool time_server_choose(int number) {
  if (number < 0 || number >= N_TIME_SERVERS) return false;
  if (number == chosen) return true;
  chosen = number;
  Preferences preferences;
  preferences.begin("esp-clock", false);
  preferences.putString(TIME_SERVER_PREF, TIME_SERVERS[number].host);
  preferences.end();
  time_server_restart();
  return true;
}
