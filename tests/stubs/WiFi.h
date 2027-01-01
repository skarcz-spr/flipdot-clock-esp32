#pragma once
#include <vector>
#include <map>
#include "Arduino.h"
#define WIFI_AP_STA 3
#define WIFI_STA 1
#define WIFI_SCAN_RUNNING -1
#define WIFI_SCAN_FAILED -2
#define WIFI_AUTH_OPEN 0
enum { WL_NO_SSID_AVAIL = 1, WL_DISCONNECTED = 6 };
enum arduino_event_id_t { ARDUINO_EVENT_WIFI_STA_START, ARDUINO_EVENT_WIFI_STA_CONNECTED };
struct esp_netif_t {
  int x;
};
struct Sta {
  esp_netif_t *netif() {
    static esp_netif_t n;
    return &n;
  }
};
inline void (*EV)(arduino_event_id_t);
struct Net {
  std::string n;
  int r;
  bool o;
};
// the air around the clock: a network answers after 2 s if the password is right
struct WiFiT {
  Sta STA;
  void onEvent(void (*f)(arduino_event_id_t), arduino_event_id_t) { EV = f; }
  std::map<std::string, std::string> air;
  std::vector<Net> found;
  std::string cur, pw;
  uint64_t since = 0;
  bool trying = false, ap = false;
  int begins = 0, stations = 0;
  std::string apname, appw;
  int apmax = 4;
  bool autore = true;
  uint64_t scan_at = 0;
  bool isConnected() { return trying && air.count(cur) && air[cur] == pw && UP_US - since >= 2000000; }
  int status() { return isConnected() ? 3 : air.count(cur) ? WL_DISCONNECTED : WL_NO_SSID_AVAIL; }
  void disconnect(bool = false, bool = false, int = 0) { trying = false; }
  void begin(const char *s, const char *p = "") {
    cur = s;
    pw = p;
    since = UP_US;
    trying = true;
    begins++;
  }
  void mode(int) {}
  void setAutoReconnect(bool b) { autore = b; }
  void softAPConfig(IPAddress, IPAddress, IPAddress) {}
  bool softAP(const String &n, const char *p, int = 1, int = 0, int m = 4) {
    ap = true;
    apname = n.s;
    appw = p;
    apmax = m;
    return true;
  }
  void softAPdisconnect(bool) {
    ap = false;
    stations = 0;
  }
  int softAPgetStationNum() { return stations; }
  IPAddress softAPIP() { return ap ? IPAddress(192, 168, 4, 1) : IPAddress(); }
  IPAddress localIP() { return isConnected() ? IPAddress(10, 0, 0, 5) : IPAddress(); }
  IPAddress gatewayIP() { return IPAddress(10, 0, 0, 1); }
  int scanNetworks(bool, bool, bool, int) {
    scan_at = UP_US;
    return WIFI_SCAN_RUNNING;
  }
  int scanComplete() { return UP_US - scan_at < 2000000 ? WIFI_SCAN_RUNNING : (int)found.size(); }
  void scanDelete() {}
  String SSID(int i) { return found[i].n; }
  int RSSI() { return -61; }
  int RSSI(int i) { return found[i].r; }
  int encryptionType(int i) { return found[i].o ? 0 : 3; }
};
inline WiFiT WiFi;
