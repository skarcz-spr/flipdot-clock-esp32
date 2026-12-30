#include "ap_portal.hpp"

#include <Arduino.h>
#include <DNSServer.h>
#include <WebServer.h>
#include <WiFi.h>

#include "config.hpp"
#include "util.h"
#include "wifi_manager.hpp"

static WebServer server(80);
static DNSServer dns;

static bool active = false;
static bool scanning = false;
static unsigned long started_ms = 0;
static unsigned long duration_ms = 0;
static unsigned long last_info_ms = 0;

struct FoundNetwork {
  String ssid;
  int rssi;
  bool open;
};
// strongest first, every name once
static const int MAX_NETWORKS = 40;
static FoundNetwork networks[MAX_NETWORKS];
static int n_networks = 0;

bool ap_portal_is_active() { return active; }
bool ap_portal_is_scanning() { return scanning; }
bool ap_portal_has_clients() { return active && WiFi.softAPgetStationNum() > 0; }

static void print_info() {
  last_info_ms = millis();
  Serial.println("==============================================");
  Serial.println(" WIFI SETUP FROM A PHONE");
  Serial.println(" 1. Connect to the network: " AP_SSID);
  Serial.println("    Password:               " AP_PASSWORD);
  Serial.println(" 2. Open in the browser:    http://" AP_IP);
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
  page += "<title>Clock WiFi</title><style>"
    "*{box-sizing:border-box}html{background:#fff}body{margin:0 auto;max-width:420px;padding:20px;color:#1b1c18;font:16px/1.45 system-ui,sans-serif}"
    "h1{font-size:21px}.n{display:flex;gap:10px;align-items:center;padding:10px 2px;border-bottom:1px solid #d5d5ce;overflow-wrap:anywhere}"
    ".l{max-height:45vh;overflow-y:auto;border:1px solid #85867d;border-radius:6px;padding:0 10px}.l .n:last-child{border:0}"
    ".n span{margin-left:auto;font-size:13px;color:#5b5c55;text-align:right}.f{display:block;font-weight:600;margin:16px 0 5px}"
    ".t{width:100%;font:inherit;padding:11px;border:1px solid #85867d;border-radius:6px}.s{display:flex;gap:8px;margin:9px 0 16px;font-size:14px}"
    "button{width:100%;font:inherit;font-weight:600;padding:12px;border:0;border-radius:6px;background:#1b1c18;color:#f4e04d}"
    ".e{background:#fbe3de;color:#7d1d0c;padding:11px;border-radius:6px}a{color:inherit}</style>";
  page += body;
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "text/html", page);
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

static void on_root() {
  if (refuse_outsider()) return;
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
  if (refuse_outsider()) return;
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

static void go_to_root() {
  server.sendHeader("Location", "http://" AP_IP "/");
  server.send(302, "text/plain", "");
}

static void on_scan() {
  if (refuse_outsider()) return;
  if (!scanning && wifi_trial_state() != TRIAL_RUNNING) start_scan();
  go_to_root();
}

// Phones check for internet access; the redirect makes them open the page
static void on_other() {
  if (refuse_outsider()) return;
  go_to_root();
}

void ap_portal_start() {
  started_ms = millis();
  duration_ms = AP_DURATION_MS;
  wifi_trial_reset();
  if (active) return;

  IPAddress ip;
  ip.fromString(AP_IP);
  WiFi.mode(WIFI_AP_STA);
  // Constant reconnecting changes channels and would throw phones out
  WiFi.setAutoReconnect(false);
  WiFi.softAPConfig(ip, ip, IPAddress(255, 255, 255, 0));
  if (!WiFi.softAP(AP_SSID, AP_PASSWORD)) {
    Serial.println("[AP] Could not start the setup network.");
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
    server.onNotFound(on_other);
  }
  server.begin();
  start_scan();
  print_info();
}

void ap_portal_finish() {
  if (!active) return;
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
  Serial.println("[AP] The " AP_SSID " network is closed.");
}

void ap_portal_update() {
  if (!active) return;

  dns.processNextRequest();
  server.handleClient();
  poll_scan();

  if (show_log() && millis() - last_info_ms >= AP_INFO_INTERVAL_MS) print_info();

  if (millis() - started_ms >= duration_ms && wifi_trial_state() != TRIAL_RUNNING) stop();
}
