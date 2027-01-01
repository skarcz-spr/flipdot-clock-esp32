#pragma once
#include <string>
#define SNTP_MAX_SERVERS 3
#define ESP_SNTP_OPMODE_POLL 0
inline std::string SRV[3];
inline int REACH[3], RESTARTS = 0;
inline int esp_sntp_getreachability(int i) { return REACH[i]; }
inline void esp_sntp_setservername(int i, const char *h) { SRV[i] = h; }
inline void esp_sntp_setoperatingmode(int) {}
inline void esp_sntp_init() {}
inline void sntp_restart() { RESTARTS++; }
