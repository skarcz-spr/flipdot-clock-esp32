#include "ap_portal.hpp"

#include <Arduino.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>
#include <sys/time.h>

#include "clock_name.hpp"
#include "co2_alert.hpp"
#include "config.hpp"
#include "data_log.hpp"
#include "data_page.hpp"
#include "messages.hpp"
#include "setup_page.hpp"
#include "test_page.hpp"
#include "time_data.hpp"
#include "time_server.hpp"
#include "time_zone.hpp"
#include "update_page.hpp"
#include "web_page.hpp"
#include "util.h"
#include "watchdog.hpp"
#include "wifi_manager.hpp"

static WebServer server(80);
static DNSServer dns;

static bool active = false;
static bool data_mode = false; // the page with the readings, not the setup
static void (*download_callback)(int percent) = nullptr;
static void (*update_callback)(int percent) = nullptr;
static void (*press_callback)(int button) = nullptr;
static void (*play_callback)(int animation) = nullptr;
static ClockButtons (*buttons_state)() = nullptr;
static bool scanning = false;
static unsigned long started_ms = 0;
static unsigned long duration_ms = 0;
static unsigned long last_info_ms = 0;
static bool back_to_time = false;

// the page with the readings in the home network
static bool home_page = true;
static bool server_runs = false;
static unsigned long last_home_ms = 0;
static bool name_works = false; // clock.local
static unsigned long last_name_try_ms = 0;
// of the network that is open; a new name of the clock is used from the next time
static String network_name;

struct FoundNetwork {
  String ssid;
  int rssi;
  bool open;
};
// strongest first, every name once
static const int MAX_NETWORKS = 40;
static FoundNetwork networks[MAX_NETWORKS];
static int n_networks = 0;

bool ap_portal_is_active() { return active && !data_mode; }
bool ap_portal_data_is_active() { return active && data_mode; }
const String &ap_portal_network_name() { return network_name; }
bool ap_portal_is_scanning() { return scanning; }
bool ap_portal_is_in_use() { return active && WiFi.softAPgetStationNum() > 0; }
bool ap_portal_home_in_use() { return last_home_ms != 0 && millis() - last_home_ms < 60000; }
bool ap_portal_has_clients() { return !data_mode && ap_portal_is_in_use(); }
void ap_portal_on_download(void (*callback)(int percent)) { download_callback = callback; }
void ap_portal_on_update(void (*callback)(int percent)) { update_callback = callback; }
void ap_portal_on_buttons(void (*press)(int button), void (*play)(int animation), ClockButtons (*state)()) {
  press_callback = press;
  play_callback = play;
  buttons_state = state;
}

bool ap_portal_home_page_is_enabled() { return home_page; }

void ap_portal_init() {
  Preferences preferences;
  preferences.begin("esp-clock", false);
  home_page = preferences.getInt(HOME_PAGE_PREF, 1) != 0;
  preferences.end();
}

bool ap_portal_take_back_to_time() {
  bool result = back_to_time;
  back_to_time = false;
  return result;
}

static void print_info() {
  last_info_ms = millis();
  if (data_mode) {
    Serial.println("==============================================");
    Serial.println(" SAVED READINGS");
    Serial.println(" 1. Connect to the network: " + network_name);
    Serial.println("    Password:               " DATA_AP_PASSWORD);
    Serial.println(" 2. Open in the browser:    http://" AP_IP);
    Serial.println("==============================================");
    return;
  }
  Serial.println("==============================================");
  Serial.println(" WIFI SETUP FROM A PHONE");
  Serial.println(" 1. Connect to the network: " + network_name);
  Serial.println("    Password:               " AP_PASSWORD);
  Serial.println(" 2. Open in the browser:    http://" AP_IP);
  Serial.println(" The time can be set there too, without any WiFi.");
  Serial.println("==============================================");
}

static void start_scan() {
  // Scanning is refused while a connection attempt is in progress
  if (!WiFi.isConnected()) WiFi.disconnect();
  // The time depends on the number of channels, not networks: 13 * 150 ms = 2 s
  scanning = WiFi.scanNetworks(true, false, false, 150) != WIFI_SCAN_FAILED;
}

static void add_network(const String &ssid, int rssi, bool open) {
  if (ssid.isEmpty()) return;

  int pos = 0;
  for (; pos < n_networks; pos += 1) {
    if (networks[pos].ssid == ssid) {
      if (networks[pos].rssi >= rssi) return;
      // the same name with a better signal: remove the weaker one
      for (int i = pos; i < n_networks - 1; i += 1) networks[i] = networks[i + 1];
      n_networks -= 1;
      break;
    }
  }

  pos = 0;
  while (pos < n_networks && networks[pos].rssi >= rssi) pos += 1;
  if (pos == MAX_NETWORKS) return;
  if (n_networks < MAX_NETWORKS) n_networks += 1;
  for (int i = n_networks - 1; i > pos; i -= 1) networks[i] = networks[i - 1];
  networks[pos] = {ssid, rssi, open};
}

static void poll_scan() {
  if (!scanning) return;
  int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING) return;

  scanning = false;
  n_networks = 0;
  for (int i = 0; i < n; i += 1)
    add_network(WiFi.SSID(i), WiFi.RSSI(i), WiFi.encryptionType(i) == WIFI_AUTH_OPEN);
  WiFi.scanDelete();
}

static String clock_time() {
  char text[6];
  struct tm now;
  time_t seconds = time(nullptr);
  localtime_r(&seconds, &now);
  strftime(text, sizeof(text), "%H:%M", &now);
  return text;
}

static bool is_from_home() {
  bool from_home = home_page && WiFi.isConnected() && server.client().localIP() == WiFi.localIP();
  if (from_home) last_home_ms = millis();
  return from_home;
}

// Everything except the readings is only for the clock's own networks
static bool refuse_outsider() {
  if (server.client().localIP() == WiFi.softAPIP()) return false;
  server.send(403, "text/plain", "Forbidden");
  return true;
}

static void go_to_root() {
  server.sendHeader("Location", "http://" AP_IP "/");
  server.send(302, "text/plain", "");
}

// Settings can be changed only in the setup network
static bool refuse_setup() {
  if (refuse_outsider()) return true;
  if (!data_mode) return false;
  go_to_root();
  return true;
}

// Requests to the page with the readings also keep its network open
static bool refuse_data() {
  if (is_from_home()) return false;
  if (refuse_outsider()) return true;
  if (data_mode) {
    // an open page asks for new values by itself, that is not use
    if (server.arg("auto").isEmpty()) started_ms = millis();
    return false;
  }
  go_to_root();
  return true;
}

static void on_data() {
  if (!refuse_data()) data_page_send_json(server);
}

static void on_csv() {
  if (refuse_data()) return;
  bool from_home = is_from_home();
  data_page_send_csv(server, [](int percent) {
    if (download_callback) download_callback(percent);
  });
  // the home network does not keep Clock-Data open
  if (!from_home) started_ms = millis();
}

// The button on both pages. A download is always finished first, because
// requests are handled one after another.
static void on_disconnect() {
  if (refuse_outsider()) return;
  if (!data_mode) {
    if (wifi_trial_state() == TRIAL_RUNNING) {
      server.send(409, "text/plain", "Connecting");
      return;
    }
    back_to_time = true;
  }
  started_ms = millis();
  duration_ms = AP_DISCONNECT_DELAY_MS;
  server.send(200, "text/plain", "OK");
}

// The page has shown that the clock is connected
static void on_seen() {
  if (refuse_setup()) return;
  unsigned long open_ms = millis() - started_ms;
  // only sooner, never later
  if (wifi_trial_state() == TRIAL_OK && open_ms + AP_CLOSE_DELAY_MS < duration_ms) duration_ms = open_ms + AP_CLOSE_DELAY_MS;
  server.send(200, "text/plain", "OK");
}

// Everything the setup page shows
static void on_settings() {
  if (refuse_setup()) return;
  char text[160];
  // the page knows the numbers of WifiTrialState
  snprintf(text, sizeof(text), "{\"scanning\":%d,\"trial\":%d,\"co2\":%d,\"on\":%d,\"limit\":%d,\"range\":[%d,%d],\"source\":\"%s\",\"time\":\"",
    scanning, wifi_trial_state(), co2_alert_reading(), co2_alert_is_enabled(), co2_alert_saved_threshold(), CO2_ALERT_MIN, CO2_ALERT_MAX,
    time_source == NTP ? "ntp" : time_source == GPS ? "gps" : "");
  String body = text;
  if (got_time_at_all) body += clock_time();
  body += "\",\"name\":\"" + clock_name() + "\",\"ap\":\"" + network_name + "\",\"home\":";
  body += home_page ? "1" : "0";
  body += ",\"ip\":\"";
  if (WiFi.isConnected()) body += WiFi.localIP().toString();
  body += "\",\"wifi\":";
  web_add_json_text(body, wifi_saved_ssid());
  body += ",\"zone\":";
  web_add_json_text(body, time_zone_name());
  body += ",\"rule\":";
  web_add_json_text(body, time_zone_rule());
  snprintf(text, sizeof(text), ",\"server\":%d,\"servers\":[", time_server_chosen());
  body += text;
  for (int i = 0; i < N_TIME_SERVERS; i += 1) {
    snprintf(text, sizeof(text), "%s[\"%s\",\"%s\"]", i > 0 ? "," : "", TIME_SERVERS[i].region, TIME_SERVERS[i].host);
    body += text;
  }
  body += "],\"ssid\":";
  web_add_json_text(body, wifi_trial_ssid());
  body += ",\"nets\":[";
  for (int i = 0; i < n_networks; i += 1) {
    if (i > 0) body += ',';
    body += '[';
    web_add_json_text(body, networks[i].ssid);
    snprintf(text, sizeof(text), ",%d,%d]", networks[i].rssi, networks[i].open);
    body += text;
  }
  body += "]}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", body);
}

// What the buttons on the page show
static void send_buttons() {
  if (buttons_state == nullptr) {
    server.send(404, "text/plain", "");
    return;
  }
  ClockButtons state = buttons_state();
  char text[64];
  snprintf(text, sizeof(text), "{\"on\":%d,\"play\":%d,\"dark\":%d,\"busy\":%d,\"gps\":%d}", state.selected, state.animation, state.dark, state.busy, state.gps);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", text);
}

// The buttons of the clock and the update are only in the home network
static bool refuse_not_home() {
  if (is_from_home()) return false;
  server.send(403, "text/plain", "Forbidden");
  return true;
}

static void on_buttons() {
  if (!refuse_not_home()) send_buttons();
}

static void on_press() {
  if (refuse_not_home()) return;
  String button = server.arg("on"), animation = server.arg("play");
  if (press_callback && button.length() == 1 && button[0] >= '0' && button[0] <= '3') {
    press_callback(button[0] - '0');
  } else if (play_callback && (animation == "1" || animation == "2")) {
    play_callback(animation[0] - '0');
  } else {
    server.send(400, "text/plain", "Wrong value.");
    return;
  }
  send_buttons();
}

static void on_update_page() {
  if (!refuse_not_home()) update_page_send(server);
}

static void on_update_info() {
  if (!refuse_not_home()) update_page_send_info(server);
}

static void on_update_unlock() {
  if (!refuse_not_home()) update_page_unlock(server);
}

// Everything else waits until the whole file is here, like during a download
static void on_update_part() {
  watchdog_feed();
  // not while somebody is standing at the clock and using one of its networks
  update_page_receive(server, is_from_home() && !active, [](int percent) {
    if (update_callback) update_callback(percent);
  });
}

static void on_update_end() {
  if (!refuse_not_home()) update_page_finish(server);
}

static void on_test() {
  if (!refuse_not_home()) test_page_send(server);
}

static void on_test_login() {
  if (!refuse_not_home()) test_page_login(server);
}

static void on_test_state() {
  if (!refuse_not_home()) test_page_state(server);
}

static void send_ok() { server.send(200, "text/plain", "OK"); }
static void send_error(const char *text) { server.send(400, "text/plain", text); }

static void on_icon() {
  if (is_from_home() || !refuse_outsider()) web_send_icon(server);
}

static void on_root() {
  if (is_from_home()) {
    data_page_send(server, false);
    return;
  }
  if (refuse_outsider()) return;
  if (data_mode) {
    // does not count as use: phones open it by themselves to check for internet
    data_page_send(server, true);
    return;
  }
  setup_page_send(server);
}

static void on_connect() {
  if (refuse_setup()) return;
  if (wifi_trial_state() == TRIAL_RUNNING) {
    send_ok();
    return;
  }
  String ssid = server.arg("ssid");
  String password = server.arg("password");

  if (ssid.isEmpty() || ssid.length() > 32) {
    send_error("Choose a network or type its name.");
  } else if (!wifi_password_is_valid(password)) {
    send_error("The password must have 8 to 64 characters.");
  } else {
    ap_portal_start(); // the user is busy here, don't close the network now
    wifi_start_trial(ssid, password, true);
    send_ok();
  }
}

static void on_time() {
  if (refuse_outsider()) return;
  // the page with the readings sends the time by itself, but may not correct it
  if (data_mode && got_time_at_all) {
    go_to_root();
    return;
  }
  // milliseconds since 1970, UTC; the clock applies its own time zone
  unsigned long long ms = strtoull(server.arg("ms").c_str(), nullptr, 10);
  if (ms < 1735689600000ULL || ms >= 4102444800000ULL) { // 2025 to 2099
    send_error("The phone sent a wrong time. Check its date.");
    return;
  }

  // internet and GPS are more accurate
  if (time_source == LOCAL) {
    struct timeval tv;
    tv.tv_sec = ms / 1000;
    tv.tv_usec = (ms % 1000) * 1000;
    settimeofday(&tv, NULL);
    got_time_at_all = true;
    if (!data_mode) back_to_time = true;
    message("[AP] Time set from the phone.");
  }
  send_ok();
}

static void on_co2() {
  if (refuse_setup()) return;
  // the switch sends "on", the list of thresholds "ppm"
  String on = server.arg("on");
  if (on == "0" || on == "1") {
    co2_alert_set_enabled(on == "1");
    back_to_time = true;
    send_ok();
    return;
  }
  String ppm = server.arg("ppm");
  bool is_number = !ppm.isEmpty() && ppm.length() <= 5;
  for (size_t i = 0; i < ppm.length(); i += 1) is_number &= ppm[i] >= '0' && ppm[i] <= '9';
  if (!is_number || !co2_alert_set_threshold(ppm.toInt())) {
    send_error("The clock did not accept this value.");
    return;
  }
  back_to_time = true;
  send_ok();
}

static void on_home() {
  if (refuse_setup()) return;
  String on = server.arg("on");
  if (on != "0" && on != "1") {
    send_error("Wrong value.");
    return;
  }
  if (home_page != (on == "1")) {
    home_page = !home_page;
    Preferences preferences;
    preferences.begin("esp-clock", false);
    preferences.putInt(HOME_PAGE_PREF, home_page);
    preferences.end();
  }
  send_ok();
}

// The page makes the rule from what the phone knows about its time zone. It also
// sends two moments with their offsets, to check that the clock understands the rule.
static void on_zone() {
  if (refuse_setup()) return;
  String rule = server.arg("rule");
  String name = server.arg("name");
  bool good = !name.isEmpty() && name.length() <= 40;
  for (size_t i = 0; i < name.length(); i += 1) good &= isalnum((unsigned char)name[i]) || strchr("/_+-", name[i]) != nullptr;
  good = good && time_zone_try(rule);
  const char *moments[2][2] = {{"t1", "o1"}, {"t2", "o2"}};
  for (auto &moment : moments) {
    long long seconds = strtoll(server.arg(moment[0]).c_str(), nullptr, 10);
    good = good && !server.arg(moment[1]).isEmpty() && time_zone_offset(seconds) == server.arg(moment[1]).toInt();
  }
  if (!good) {
    time_zone_set(time_zone_rule(), time_zone_name()); // back to the previous one
    send_error("The clock did not accept this time zone.");
    return;
  }
  time_zone_set(rule, name);
  back_to_time = true;
  send_ok();
}

// The first server to ask for the time, its number on the list
static void on_server() {
  if (refuse_setup()) return;
  String number = server.arg("n");
  if (number.length() != 1 || !isdigit((unsigned char)number[0]) || !time_server_choose(number[0] - '0')) {
    send_error("The clock did not accept this server.");
    return;
  }
  send_ok();
}

// The new address in the home network works right away, the clock's own networks
// get the new name when they open the next time
static void on_name() {
  if (refuse_setup()) return;
  String old_name = clock_name();
  if (!clock_name_set(server.arg("name"))) {
    send_error("The clock did not accept this name.");
    return;
  }
  if (name_works && clock_name() != old_name) {
    MDNS.end();
    name_works = false;
  }
  last_name_try_ms = 0;
  send_ok();
}

static void on_scan() {
  if (refuse_setup()) return;
  if (!scanning && wifi_trial_state() != TRIAL_RUNNING) start_scan();
  send_ok();
}

// Phones check for internet access; the redirect makes them open the page
static void on_other() {
  if (refuse_outsider()) return;
  go_to_root();
}

static void stop();

static void open_network(bool for_data) {
  if (active && data_mode != for_data) stop();
  started_ms = millis();
  duration_ms = for_data ? DATA_AP_IDLE_MS : AP_DURATION_MS;
  if (active) return;
  data_mode = for_data;

  IPAddress ip;
  ip.fromString(AP_IP);
  WiFi.mode(WIFI_AP_STA);
  // Constant reconnecting changes channels and would throw phones out
  WiFi.setAutoReconnect(false);
  WiFi.softAPConfig(ip, ip, IPAddress(255, 255, 255, 0));
  network_name = clock_name_network(for_data);
  bool started = for_data ? WiFi.softAP(network_name, DATA_AP_PASSWORD, 1, 0, DATA_AP_MAX_CLIENTS)
                          : WiFi.softAP(network_name, AP_PASSWORD);
  if (!started) {
    message("[AP] Could not start the network.");
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    return;
  }
  active = true;
  message("[AP] Opened the " + network_name + " network.");

  dns.start(53, "*", ip);
  if (!for_data) start_scan();
  print_info();
}

// The server is on when one of the clock's own networks is open or when the
// readings are available in the home network
static void run_server(bool on) {
  if (on == server_runs) return;
  server_runs = on;
  if (!on) {
    server.stop();
    return;
  }

  static bool routes_added = false;
  if (!routes_added) {
    routes_added = true;
    server.on("/", on_root);
    server.on("/icon.png", on_icon);
    server.on("/connect", HTTP_POST, on_connect);
    server.on("/settings", on_settings);
    server.on("/seen", HTTP_POST, on_seen);
    server.on("/home", HTTP_POST, on_home);
    server.on("/zone", HTTP_POST, on_zone);
    server.on("/server", HTTP_POST, on_server);
    server.on("/name", HTTP_POST, on_name);
    server.on("/scan", HTTP_POST, on_scan);
    server.on("/time", HTTP_POST, on_time);
    server.on("/co2", HTTP_POST, on_co2);
    server.on("/data", on_data);
    server.on("/clock.csv", on_csv);
    server.on("/disconnect", HTTP_POST, on_disconnect);
    server.on("/buttons", on_buttons);
    server.on("/press", HTTP_POST, on_press);
    static const char *headers[] = {UPDATE_HEADER};
    server.collectHeaders(headers, 1);
    server.on("/update", HTTP_GET, on_update_page);
    server.on("/update", HTTP_POST, on_update_end, on_update_part);
    server.on("/update/info", on_update_info);
    server.on("/update/unlock", HTTP_POST, on_update_unlock);
    server.on("/test", HTTP_GET, on_test);
    server.on("/test/login", HTTP_POST, on_test_login);
    server.on("/test/state", HTTP_POST, on_test_state);
    server.onNotFound(on_other);
  }
  server.begin();
}

// The name follows changes of the connection by itself
static void run_name(bool on) {
  if (on == name_works) return;
  if (!on) {
    MDNS.end();
    name_works = false;
    last_name_try_ms = 0;
    return;
  }
  if (last_name_try_ms != 0 && millis() - last_name_try_ms < 60000) return;
  last_name_try_ms = millis();
  name_works = MDNS.begin(clock_name()) && MDNS.addService("http", "tcp", 80);
  if (!name_works) {
    MDNS.end();
    return;
  }
  slog("[Web] Saved readings: http://" + clock_name() + ".local or http://");
  slogln(WiFi.localIP());
}

void ap_portal_start() {
  wifi_trial_reset();
  open_network(false);
}

void ap_portal_start_data() {
  // do not interrupt somebody setting up the WiFi
  if (wifi_trial_state() == TRIAL_RUNNING) return;
  open_network(true);
}

void ap_portal_finish() {
  if (!ap_portal_is_active()) return;
  started_ms = millis();
  duration_ms = home_page ? AP_CLOSE_ADDRESS_MS : AP_CLOSE_MAX_MS;
  message("[AP] The " + network_name + " network will close in a moment.");
}

static void stop() {
  active = false;
  scanning = false;
  dns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.setAutoReconnect(true);
  message("[AP] The network of the clock is closed.");
}

void ap_portal_update() {
  bool at_home = home_page && WiFi.isConnected();
  run_server(active || at_home);
  if (at_home || !home_page) run_name(at_home);
  if (server_runs) server.handleClient();
  if (update_page_wants_restart()) {
    data_log_save();
    ESP.restart();
  }
  test_page_update();
  if (WiFi.isConnected() && millis() >= UPDATE_CONFIRM_MS) update_page_confirm();
  if (!active) return;

  dns.processNextRequest();
  poll_scan();

  if (show_log() && millis() - last_info_ms >= AP_INFO_INTERVAL_MS) print_info();

  if (millis() - started_ms >= duration_ms && (data_mode || wifi_trial_state() != TRIAL_RUNNING)) stop();
}
