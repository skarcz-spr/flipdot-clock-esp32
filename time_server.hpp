#pragma once

// Servers that give the time from the internet: the one chosen on the setup page,
// then the two backups from config.hpp.

struct TimeServer {
  const char *region; // only shown to the user
  const char *host;
};
extern const TimeServer TIME_SERVERS[];
extern const int N_TIME_SERVERS;

// Loads the choice from flash and starts asking for the time
void time_server_init();
// Asks again, beginning with the chosen server. Call it after every connection.
void time_server_restart();

// Number of the chosen one in TIME_SERVERS
int time_server_chosen();
// Keeps the choice in flash and asks that server right away
bool time_server_choose(int number);
