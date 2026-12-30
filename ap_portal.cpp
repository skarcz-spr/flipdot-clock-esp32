#include "ap_portal.hpp"

#include <Arduino.h>
#include <DNSServer.h>
#include <WebServer.h>
#include <WiFi.h>
#include <sys/time.h>

#include "co2_alert.hpp"
#include "config.hpp"
#include "data_page.hpp"
#include "time_data.hpp"
#include "util.h"
#include "wifi_manager.hpp"

static WebServer server(80);
static DNSServer dns;

static bool active = false;
static bool data_mode = false; // the page with the readings, not the setup
static void (*download_callback)(int percent) = nullptr;
static bool scanning = false;
static unsigned long started_ms = 0;
static unsigned long duration_ms = 0;
static unsigned long last_info_ms = 0;
static bool settings_saved = false;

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
bool ap_portal_is_scanning() { return scanning; }
bool ap_portal_is_in_use() { return active && WiFi.softAPgetStationNum() > 0; }
bool ap_portal_has_clients() { return !data_mode && ap_portal_is_in_use(); }
void ap_portal_on_download(void (*callback)(int percent)) { download_callback = callback; }

bool ap_portal_take_settings_saved() {
  bool result = settings_saved;
  settings_saved = false;
  return result;
}

static void print_info() {
  last_info_ms = millis();
  if (data_mode) {
    Serial.println("==============================================");
    Serial.println(" SAVED READINGS");
    Serial.println(" 1. Connect to the network: " DATA_AP_SSID);
    Serial.println("    Password:               " DATA_AP_PASSWORD);
    Serial.println(" 2. Open in the browser:    http://" AP_IP);
    Serial.println("==============================================");
    return;
  }
  Serial.println("==============================================");
  Serial.println(" WIFI SETUP FROM A PHONE");
  Serial.println(" 1. Connect to the network: " AP_SSID);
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

// Network names come from strangers, never put them on the page directly
static String escape(const String &text) {
  String out;
  for (size_t i = 0; i < text.length(); i += 1) {
    char c = text[i];
    if (c == '&') out += "&amp;";
    else if (c == '<') out += "&lt;";
    else if (c == '>') out += "&gt;";
    else if (c == '"') out += "&quot;";
    else if (c == '\'') out += "&#39;";
    else out += c;
  }
  return out;
}

static void send_page(const String &body, int refresh_s = 0) {
  String page = "<!DOCTYPE html><html lang=en><meta charset=utf-8>"
    "<meta name=viewport content='width=device-width,initial-scale=1'>";
  if (refresh_s) {
    page += "<meta http-equiv=refresh content='";
    page += refresh_s;
    page += ";url=/'>";
  }
  // colours of the clock: yellow dots on black
  page += "<title>Clock WiFi</title><style>"
    "*{box-sizing:border-box}html{background:#1b1b19;color-scheme:dark;accent-color:#f2e01e}"
    "body{margin:0 auto;max-width:420px;padding:20px;color:#f1f1ea;font:16px/1.45 system-ui,sans-serif}"
    "svg{display:block;width:100%}h1{font-size:21px}"
    ".n{display:flex;gap:10px;align-items:center;padding:10px 2px;border-bottom:1px solid #3d3d38;overflow-wrap:anywhere}"
    ".l{max-height:38vh;overflow-y:auto;border:1px solid #77786e;border-radius:6px;padding:0 10px}.l .n:last-child{border:0}"
    ".n span{margin-left:auto;font-size:13px;color:#b4b5aa;text-align:right}.f{display:block;font-weight:600;margin:16px 0 5px}"
    ".t{width:100%;font:inherit;padding:11px;color:inherit;background:#2a2a27;border:1px solid #77786e;border-radius:6px}"
    ".s{display:flex;gap:8px;margin:9px 0 16px;font-size:14px}"
    "button{width:100%;font:inherit;font-weight:600;padding:12px;border:0;border-radius:6px;background:#f2e01e;color:#1b1b19}"
    ".e{background:#4a1d16;color:#ffdcd4;padding:11px;border-radius:6px}a{color:#f2e01e}"
    "h2{font-size:18px;margin:28px 0 8px}.o{background:none;color:#f2e01e;border:1px solid #f2e01e}</style>";
  // "WIFI" on a 28 x 9 flipdot matrix
  page += "<svg viewBox='0 0 280 90' aria-hidden=true><pattern id=d width=10 height=10 patternUnits=userSpaceOnUse>"
    "<circle cx=5 cy=5 r=4.3 fill=#363632 /></pattern><path fill=url(#d) d='M0 0h280v90H0z'/>"
    "<path stroke=#f2e01e stroke-width=8.6 stroke-linecap=round d='"
    "M55 15h0M95 15h0M55 25h0M95 25h0M55 35h0M95 35h0M55 45h0M75 45h0M95 45h0M55 55h0M75 55h0M95 55h0M55 "
    "65h0M65 65h0M85 65h0M95 65h0M55 75h0M95 75h0M115 15h0M125 15h0M135 15h0M125 25h0M125 35h0M125 45h0M1"
    "25 55h0M125 65h0M115 75h0M125 75h0M135 75h0M155 15h0M165 15h0M175 15h0M185 15h0M195 15h0M155 25h0M15"
    "5 35h0M155 45h0M165 45h0M175 45h0M185 45h0M155 55h0M155 65h0M155 75h0M215 15h0M225 15h0M235 15h0M225"
    " 25h0M225 35h0M225 45h0M225 55h0M225 65h0M215 75h0M225 75h0M235 75h0""'/></svg>";
  page += body;
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "text/html", page);
}

static String clock_time() {
  char text[6];
  struct tm now;
  time_t seconds = time(nullptr);
  localtime_r(&seconds, &now);
  strftime(text, sizeof(text), "%H:%M", &now);
  return text;
}

// The browser knows the time even without internet access
static void add_time_section(String &body) {
  body += "<h2>Time</h2><p>";
  if (got_time_at_all) {
    body += "The clock shows ";
    body += clock_time();
    body += time_source == NTP ? ", from the internet.</p>" : time_source == GPS ? ", from GPS.</p>" : ".</p>";
  } else {
    body += "The clock does not know the time.</p>";
  }
  if (time_source != LOCAL) return;
  body += "<form method=post action=/time onsubmit='u.value=Date.now()'><input type=hidden name=ms id=u>"
    "<button class=o>Set time from this phone</button></form>";
}

// Only for clocks with the sensor
static void add_co2_section(String &body) {
  if (co2_alert_reading() < 0) return;

  body += "<h2>CO2 alert</h2><p>When the air gets worse than this, the clock shows CO2 and not only the time. CO2 is now ";
  body += co2_alert_reading();
  body += " ppm.</p><form method=post action=/co2><select class=t name=ppm aria-label='CO2 alert'>";
  for (int ppm : co2_thresholds) {
    body += "<option value=";
    body += ppm;
    body += ppm == co2_alert_threshold() ? " selected>" : ">";
    if (ppm == 0) {
      body += "Off";
      continue;
    }
    body += ppm;
    body += ppm == 800 ? " ppm (early reminder)" : ppm == 1000 ? " ppm (stricter)"
      : ppm == 1400 ? " ppm (recommended)" : " ppm (bad air only)";
  }
  body += "</select><p></p><button class=o>Save</button></form>";
}

static void send_form(const char *error, const String &ssid) {
  if (scanning) {
    send_page("<h1>Clock WiFi</h1><p>Scanning for networks...</p>", 3);
    return;
  }

  String tried = escape(ssid);
  bool checked = false;
  String body = "<h1>Clock WiFi</h1>";
  if (error) {
    body += "<p class=e>";
    if (!tried.isEmpty()) { body += tried; body += ": "; }
    body += error;
    body += " Settings were not changed.</p>";
  }
  if (n_networks == 0) body += "<p>No networks found.</p>";
  // the name field (w) is visible only when "Other network" (q) is selected
  body += "<form method=post action=/connect autocomplete=off onchange='w.hidden=!q.checked'><div class=l>";
  for (int i = 0; i < n_networks; i += 1) {
    String name = escape(networks[i].ssid);
    // the strongest one, unless the user has already chosen
    bool select = tried.isEmpty() ? i == 0 : name == tried;
    checked |= select;
    body += "<label class=n><input type=radio name=ssid value=\"";
    body += name;
    body += select ? "\" checked>" : "\">";
    body += name;
    body += networks[i].rssi > -60 ? "<span>strong" : networks[i].rssi > -75 ? "<span>medium" : "<span>weak";
    if (networks[i].open) body += ", no password";
    body += "</span></label>";
  }
  body += "<label class=n><input type=radio id=q name=ssid value=\"\"";
  if (!checked) body += " checked";
  body += ">Other network</label></div><div id=w";
  if (checked) body += " hidden";
  body += "><label class=f for=o>Other network name</label><input class=t id=o name=other maxlength=32 autocapitalize=none value=\"";
  if (!checked) body += tried;
  body += "\"></div>"
    "<label class=f for=p>Password</label><input class=t id=p name=password type=password maxlength=64>"
    "<label class=s><input type=checkbox onchange=\"p.type=this.checked?'text':'password'\">Show password</label>"
    "<button>Connect</button></form>"
    "<script>document.querySelector('.l :checked').scrollIntoView({block:'nearest'})</script>"
    "<p><a href=/scan>Scan again</a></p>";
  add_co2_section(body);
  add_time_section(body);
  send_page(body);
}

static void send_connecting() {
  String body = "<h1>Connecting to ";
  body += escape(wifi_trial_ssid());
  body += "...</h1><p>This can take up to 20 seconds.</p>"
    "<p>If your phone disconnects, connect it to <b>" AP_SSID "</b> again and open http://" AP_IP "</p>";
  send_page(body, 3);
}

// The page is only for the clock's own network, not for the home network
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
  data_page_send_csv(server, [](int percent) {
    if (download_callback) download_callback(percent);
  });
  started_ms = millis();
}

// The button on the page. A download is always finished first, because
// requests are handled one after another.
static void on_disconnect() {
  if (refuse_data()) return;
  server.send(200, "text/plain", "OK");
  duration_ms = DATA_AP_CLOSE_DELAY_MS;
}

static void on_root() {
  if (refuse_outsider()) return;
  if (data_mode) {
    // does not count as use: phones open it by themselves to check for internet
    data_page_send(server);
    return;
  }
  switch (wifi_trial_state()) {
    case TRIAL_RUNNING: send_connecting(); break;
    case TRIAL_OK: {
      String body = "<h1>Connected</h1><p>The clock now uses <b>";
      body += escape(wifi_trial_ssid());
      body += "</b>. Settings are saved.</p><p>The " AP_SSID " network will close in a moment. You can close this page.</p>";
      send_page(body);
      break;
    }
    case TRIAL_FAILED: send_form("could not connect, check the password.", wifi_trial_ssid()); break;
    case TRIAL_NOT_FOUND: send_form("network not found.", wifi_trial_ssid()); break;
    default: send_form(nullptr, ""); break;
  }
}

static void on_connect() {
  if (refuse_setup()) return;
  if (wifi_trial_state() == TRIAL_RUNNING) {
    send_connecting();
    return;
  }
  String ssid = server.arg("ssid");
  if (ssid.isEmpty()) ssid = server.arg("other");
  String password = server.arg("password");

  if (ssid.isEmpty() || ssid.length() > 32) {
    send_form("Choose a network or type its name.", "");
  } else if (!wifi_password_is_valid(password)) {
    send_form("the password must have 8 to 64 characters.", ssid);
  } else {
    ap_portal_start(); // the user is busy here, don't close the network now
    wifi_start_trial(ssid, password, true);
    send_connecting();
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
    send_page("<h1>Time not set</h1><p>The phone sent a wrong time. Check its date.</p><p><a href=/>Back</a></p>");
    return;
  }

  // internet and GPS are more accurate
  if (time_source == LOCAL) {
    struct timeval tv;
    tv.tv_sec = ms / 1000;
    tv.tv_usec = (ms % 1000) * 1000;
    settimeofday(&tv, NULL);
    got_time_at_all = true;
    if (!data_mode) settings_saved = true;
    Serial.println("[AP] Time set from the phone.");
  }

  String body = "<h1>Time set</h1><p>The clock shows ";
  body += clock_time();
  body += ".</p><p>It will lose the time when the power is off, unless it finds WiFi or GPS.</p><p><a href=/>Back to WiFi</a></p>";
  send_page(body);
}

static void on_co2() {
  if (refuse_setup()) return;
  // toInt() gives 0 for a missing value, which would mean "off"
  String ppm = server.arg("ppm");
  if (ppm.isEmpty() || !co2_alert_set_threshold(ppm.toInt())) {
    send_page("<h1>CO2 alert not changed</h1><p>Choose a value from the list.</p><p><a href=/>Back</a></p>");
    return;
  }

  settings_saved = true;

  String body = "<h1>CO2 alert saved</h1><p>";
  if (co2_alert_threshold() == 0) {
    body += "The alert is off.</p>";
  } else {
    body += "The clock will warn you above ";
    body += co2_alert_threshold();
    body += " ppm. To hide a warning, press the TIME button.</p>";
  }
  body += "<p><a href=/>Back to WiFi</a></p>";
  send_page(body);
}

static void on_scan() {
  if (refuse_setup()) return;
  if (!scanning && wifi_trial_state() != TRIAL_RUNNING) start_scan();
  go_to_root();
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
  bool started = for_data ? WiFi.softAP(DATA_AP_SSID, DATA_AP_PASSWORD, 1, 0, 1) // one phone
                          : WiFi.softAP(AP_SSID, AP_PASSWORD);
  if (!started) {
    Serial.println("[AP] Could not start the network.");
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    return;
  }
  active = true;

  dns.start(53, "*", ip);
  static bool routes_added = false;
  if (!routes_added) {
    routes_added = true;
    server.on("/", on_root);
    server.on("/connect", HTTP_POST, on_connect);
    server.on("/scan", on_scan);
    server.on("/time", HTTP_POST, on_time);
    server.on("/co2", HTTP_POST, on_co2);
    server.on("/data", on_data);
    server.on("/clock.csv", on_csv);
    server.on("/disconnect", HTTP_POST, on_disconnect);
    server.onNotFound(on_other);
  }
  server.begin();
  if (!for_data) start_scan();
  print_info();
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
  duration_ms = AP_CLOSE_DELAY_MS;
  Serial.println("[AP] The " AP_SSID " network will close in a moment.");
}

static void stop() {
  active = false;
  scanning = false;
  server.stop();
  dns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.setAutoReconnect(true);
  Serial.println("[AP] The network of the clock is closed.");
}

void ap_portal_update() {
  if (!active) return;

  dns.processNextRequest();
  server.handleClient();
  poll_scan();

  if (show_log() && millis() - last_info_ms >= AP_INFO_INTERVAL_MS) print_info();

  if (millis() - started_ms >= duration_ms && (data_mode || wifi_trial_state() != TRIAL_RUNNING)) stop();
}
