// The web server, WiFi setup, the dialog on the serial port and the update of the program
#include "WebServer.h"
#include "WiFi.h"
#include "Preferences.h"
#include "ESPmDNS.h"
#include "esp_ota_ops.h"
#include <mbedtls/md.h>
#include <mbedtls/sha256.h>
#include <sys/time.h>
#include "ap_portal.hpp"
#include "wifi_manager.hpp"
#include "clock_display.hpp"
#include "clock_name.hpp"
#include "co2_alert.hpp"
#include "config.hpp"
#include "data_log.hpp"
#include "time_data.hpp"
#include "time_server.hpp"
#include "time_zone.hpp"
#include "update_page.hpp"
#include "test_page.hpp"
#include "messages.hpp"
#include "gps_interface.hpp"
bool show_log();
void flipdot_write_screen(screen_cursor_t *, bool) {}
void watchdog_feed() {}
bool DOG = true;
bool watchdog_is_running() { return DOG; }
unsigned long watchdog_longest_pause_ms() { return 1200; }
const char *watchdog_start_reason() { return "power on"; }
void dhcp_filter_init() {}
void dhcp_filter_refuse(uint32_t) {}
static int64_t WALL = 0;
time_t time(time_t *p) {
  time_t t = WALL + UP_US / 1000000;
  if (p) *p = t;
  return t;
}
extern "C" int settimeofday(const struct timeval *t, const struct timezone *) {
  WALL = t->tv_sec - (int64_t)(UP_US / 1000000);
  return 0;
}
const IPAddress HOME(10, 0, 0, 5), AP(192, 168, 4, 1);
FILE *J;
typedef std::map<std::string, std::string> A;
int req(HTTPMethod m, const std::string &p, IPAddress ip = AP, A a = {}) {
  WebServer &s = *SV;
  s.a = a;
  s.ip = ip;
  s.body = s.loc = "";
  s.code = 0;
  s.sends = 0;
  WebServer::F f = s.nf;
  if (s.r.count(p))
    for (auto &r : s.r[p])
      if (r.m == HTTP_ANY || r.m == m) {
        f = r.f;
        break;
      }
  if (!s.runs) return -1;
  f();
  if (s.sends != 1) printf("  %s: %d answers\n", p.c_str(), s.sends);
  return s.code;
}
int post(const char *p, A a = {}, IPAddress ip = AP) { return req(HTTP_POST, p, ip, a); }
int get(const char *p, IPAddress ip = AP, A a = {}) {
  int c = req(HTTP_GET, p, ip, a);
  if (SV->body.size() && SV->body[0] == '{') fprintf(J, "%s\n", SV->body.c_str());
  return c;
}
bool has(const char *t) { return SV->body.find(t) != std::string::npos; }
std::string val(const char *k) {
  auto i = SV->body.find("\"" + std::string(k) + "\":");
  if (i == std::string::npos) return "";
  i += strlen(k) + 3;
  bool q = SV->body[i] == '"';
  if (q) i++;
  return SV->body.substr(i, SV->body.find_first_of(q ? "\"" : ",}", i) - i);
}
void run(double s) {
  for (uint64_t e = UP_US + s * 1e6; UP_US < e;) {
    UP_US += 50000;
    wifi_manager_poll_serial();
    wifi_manager_update();
    ap_portal_update();
  }
}
std::string hex(const uint8_t *b) {
  char t[65];
  for (int i = 0; i < 32; i++) snprintf(t + 2 * i, 3, "%02x", b[i]);
  return t;
}
std::string hm(const std::string &k, const std::string &m) {
  uint8_t o[32];
  CCHmac(kCCHmacAlgSHA256, k.data(), k.size(), m.data(), m.size(), o);
  return hex(o);
}
std::string sh(const std::string &d) {
  uint8_t o[32];
  CC_SHA256(d.data(), d.size(), o);
  return hex(o);
}
std::string nonce(IPAddress ip = HOME) {
  get("/update/info", ip);
  return val("nonce");
}
std::string unlock(const std::string &pw, std::string n = "") {
  if (n == "") n = nonce();
  post("/update/unlock", {{"nonce", n}, {"code", hm(pw, "unlock:" + n)}}, HOME);
  return val("result");
}
std::vector<int> PROG;
std::string upload(const std::string &f, const std::string &pw, std::string sum = "", IPAddress ip = HOME, size_t claim = 0,
                   std::string n = "", double cut = 1) {
  if (n == "") n = nonce();
  if (sum == "") sum = sh(f);
  WebServer &s = *SV;
  s.ip = ip;
  s.a = {};
  s.h["X-Update"] = n + sum + hm(pw, "update:" + n + ":" + sum);
  s.clen = claim ? claim : f.size();
  auto &rt = *std::find_if(s.r["/update"].begin(), s.r["/update"].end(), [](auto &r) { return r.m == HTTP_POST; });
  PROG.clear();
  s.rw.status = RAW_START;
  s.rw.totalSize = 0;
  rt.u();
  s.rw.status = RAW_WRITE;
  for (size_t i = 0; i < f.size() * cut; i += 1436) {
    size_t k = std::min<size_t>(1436, f.size() - i);
    memcpy(s.rw.buf, &f[i], k);
    s.rw.currentSize = k;
    s.rw.totalSize += k;
    rt.u();
  }
  if (cut < 1) {
    s.rw.status = RAW_ABORTED;
    rt.u();
    return "aborted";
  }
  s.rw.status = RAW_END;
  rt.u();
  s.body = "";
  s.code = 0;
  s.sends = 0;
  rt.f();
  fprintf(J, "%s\n", s.body[0] == '{' ? s.body.c_str() : "{}");
  return s.code == 403 ? "403" : val("result");
}
int main() {
  J = fopen("out/srv.json", "w");
  FL["wifi_dummy"] = "";
  WiFi.air = {{"Home", "secret123"}, {"Cafe", ""}, {"Other", "password9"}};
  WiFi.found = {{"Home", -50, 0},  {"Cafe", -70, 1}, {"Home", -40, 0}, {"", -30, 0}, {"a\"b\\c\n\x01</script>", -60, 0},
                {"Zażółć", -65, 0}};
  for (int i = 0; i < 60; i++) WiFi.found.push_back({"n" + std::to_string(i), -90 + i % 7, 0});
  ap_portal_on_update([](int p) { PROG.push_back(p); });
  wifi_manager_init();
  co2_alert_init();
  data_log_init();
  ap_portal_init();
  clock_name_init();
  time_zone_init();
  time_server_init();
  run(1);
  ok("no WiFi saved: Clock-Setup opens right away",
     ap_portal_is_active() && WiFi.apname == "Clock-Setup" && WiFi.appw == "clock1234");
  run(3);
  ok("setup page", get("/") == 200 && SV->body.size() > 5000);
  ok("settings", get("/settings") == 200 && val("name") == "clock" && val("time") == "" && val("scanning") == "0");
  {
    size_t a = SV->body.find("[\"Home\",-40,0]"), b = SV->body.find("Home", a + 5),
           c = SV->body.find("\\u0022b\\u005cc\\u000a\\u0001");
    ok("networks: strongest first, each once, strange names escaped",
       a != std::string::npos && b == std::string::npos && c != std::string::npos);
    int k = 0;
    for (size_t i = SV->body.find("nets"); (i = SV->body.find("\",-", i + 1)) != std::string::npos;) k++;
    ok("at most 40 networks", k == 40);
  }
  ok("any other address leads to the page", get("/generate_204") == 302 && SV->loc == "http://192.168.4.1/");
  ok("readings are not in Clock-Setup", get("/data") == 302 && get("/clock.csv") == 302);
  // time from the phone
  for (const char *t : {"", "abc", "0", "1735689599999", "4102444800000", "99999999999999999999999", "-5"})
    ok(std::string("time refused: '") + t + "'", post("/time", {{"ms", t}}) == 400 && !got_time_at_all);
  ok("time accepted", post("/time", {{"ms", "1798801200500"}}) == 200 && time(0) == 1798801200 && got_time_at_all &&
                          ap_portal_take_back_to_time() && !ap_portal_take_back_to_time());
  get("/settings");
  ok("settings show the time in the zone of the clock", val("time") == "12:00");
  time_source = GPS;
  post("/time", {{"ms", "1900000000000"}});
  ok("time of GPS is not replaced", time(0) == 1798801200);
  time_source = LOCAL;
  // CO2, zone, server, name, home
  for (A a : {A{}, A{{"ppm", "399"}}, A{{"ppm", "10001"}}, A{{"ppm", "99999999999"}}, A{{"ppm", "-800"}}, A{{"ppm", "8e3"}},
              A{{"ppm", " 800"}}, A{{"on", "2"}}})
    ok("CO2 refused: " + (a.size() ? a.begin()->second : "nothing"),
       post("/co2", a) == 400 && co2_alert_saved_threshold() == 1400 && co2_alert_is_enabled());
  ok("CO2 800", post("/co2", {{"ppm", "800"}}) == 200 && co2_alert_saved_threshold() == 800);
  ok("CO2 off and on", post("/co2", {{"on", "0"}}) == 200 && !co2_alert_is_enabled() && post("/co2", {{"on", "1"}}) == 200 &&
                           co2_alert_threshold() == 800);
  A z = {{"rule", "STD5DST4,M3.2.0/2,M11.1.0/2"},
         {"name", "America/New_York"},
         {"t1", "1798801200"},
         {"o1", "-300"},
         {"t2", "1814400000"},
         {"o2", "-240"}};
  {
    A b = z;
    b["o2"] = "-300";
    ok("zone with a wrong check refused, the old one stays",
       post("/zone", b) == 400 && time_zone_name() == "Europe/Warsaw" && time_zone_offset(1798801200) == 60);
    b = z;
    b["name"] = "<b>";
    ok("zone with a wrong name refused", post("/zone", b) == 400);
    b = z;
    b["rule"] = "STD\n";
    ok("zone with a wrong rule refused", post("/zone", b) == 400);
    b = z;
    b.erase("o1");
    ok("zone without the check refused", post("/zone", b) == 400 && time_zone_offset(1798801200) == 60);
  }
  ok("zone accepted", post("/zone", z) == 200 && time_zone_name() == "America/New_York" && time_zone_offset(1798801200) == -300);
  for (const char *n : {"", "4", "-1", "12", "a"})
    ok(std::string("time server refused: '") + n + "'", post("/server", {{"n", n}}) == 400 && time_server_chosen() == 0);
  ok("time server 2", post("/server", {{"n", "2"}}) == 200 && time_server_chosen() == 2);
  for (const char *n : {"", "A", "a b", "-a", "\"", "abcdefghijklmnop"})
    ok(std::string("name refused: '") + n + "'", post("/name", {{"name", n}}) == 400 && clock_name() == "clock");
  ok("name accepted, network keeps the old one",
     post("/name", {{"name", "kuchnia"}}) == 200 && clock_name() == "kuchnia" && ap_portal_network_name() == "Clock-Setup");
  ok("home page switch", post("/home", {{"on", "x"}}) == 400 && post("/home", {{"on", "0"}}) == 200 &&
                             !ap_portal_home_page_is_enabled() && post("/home", {{"on", "1"}}) == 200 &&
                             ap_portal_home_page_is_enabled());
  // WiFi
  ok("no name / short password / long name refused",
     post("/connect", {{"password", "12345678"}}) == 400 &&
         post("/connect", {{"ssid", "Home"}, {"password", "1234567"}}) == 400 &&
         post("/connect", {{"ssid", std::string(33, 'a')}}) == 400 &&
         post("/connect", {{"ssid", "Home"}, {"password", std::string(65, 'a')}}) == 400);
  WiFi.stations = 1;
  ok("wrong password: trial", post("/connect", {{"ssid", "Home"}, {"password", "wrong1234"}}) == 200);
  run(5);
  ok("trial runs, disconnect has to wait", wifi_trial_state() == TRIAL_RUNNING && post("/disconnect") == 409);
  run(18);
  get("/settings");
  ok("trial failed, nothing saved", val("trial") == "3" && !wifi_is_configured() && !FL.count("ssid"));
  post("/connect", {{"ssid", "Nowhere"}, {"password", "wrong1234"}});
  run(23);
  get("/settings");
  ok("network not found", val("trial") == "4");
  post("/connect", {{"ssid", "Home"}, {"password", "secret123"}});
  run(5);
  get("/settings");
  ok("connected and saved",
     val("trial") == "2" && val("ip") == "10.0.0.5" && FL["ssid"] == "Home" && FL["password"] == "secret123");
  post("/seen");
  run(4);
  ok("still open just after success", ap_portal_is_active());
  run(3);
  ok("closes by itself after success", !ap_portal_is_active() && !WiFi.ap);
  ok("name in the home network", MDNS.n == "kuchnia");
  // home network
  IPAddress other(172, 16, 0, 1);
  ok("home: readings", get("/", HOME) == 200 && get("/data", HOME, {{"h", "24"}}) == 200 && get("/clock.csv", HOME) == 200 &&
                           get("/icon.png", HOME) == 200);
  int nope = 0;
  for (const char *p : {"/settings"}) nope += get(p, HOME) != 403;
  for (const char *p : {"/connect", "/seen", "/home", "/zone", "/server", "/name", "/scan", "/time", "/co2", "/disconnect"})
    if (post(p, {{"ssid", "Cafe"}, {"on", "0"}, {"ppm", "2000"}, {"ms", "1900000000000"}, {"n", "1"}, {"name", "x"}}, HOME) !=
        403) {
      nope++;
      printf("  %s %d\n", p, SV->code);
    }
  ok("home: no settings can be changed",
     !nope && co2_alert_saved_threshold() == 800 && clock_name() == "kuchnia" && time(0) < 1800000000);
  ok("stranger address: nothing",
     get("/", other) == 403 && get("/data", other) == 403 && get("/update", other) == 403 && get("/buttons", other) == 403);
  static int pressed = -1, played = -1;
  ap_portal_on_buttons([](int b) { pressed = b; }, [](int a) { played = a; },
                       [] { return ClockButtons{1, 0, false, false, true}; });
  ok("buttons", get("/buttons", HOME) == 200 && val("gps") == "true" | val("gps") == "1");
  ok("press 3, play 2",
     post("/press", {{"on", "3"}}, HOME) == 200 && pressed == 3 && post("/press", {{"play", "2"}}, HOME) == 200 && played == 2);
  pressed = played = -1;
  ok("wrong buttons refused", post("/press", {{"on", "4"}}, HOME) == 400 && post("/press", {{"play", "3"}}, HOME) == 400 &&
                                  post("/press", {{"on", "11"}}, HOME) == 400 && post("/press", {}, HOME) == 400 &&
                                  pressed == -1 && played == -1);
  // Clock-Data
  ap_portal_start_data();
  run(1);
  ok("Clock-Data opens with the new name, 2 devices",
     ap_portal_data_is_active() && WiFi.apname == "Clock-Data-kuchnia" && WiFi.apmax == 2);
  ok("Clock-Data: readings yes, settings no",
     get("/") == 200 && get("/data") == 200 && get("/settings") == 302 && post("/co2", {{"ppm", "2000"}}) == 302 &&
         post("/connect", {{"ssid", "Cafe"}}) == 302 && co2_alert_saved_threshold() == 800);
  ok("Clock-Data: cannot correct a known time", post("/time", {{"ms", "1900000000000"}}) == 302 && time(0) < 1800000000);
  ok("Clock-Data: no update, no buttons", get("/update") == 403 && get("/buttons") == 403 && get("/update/info") == 403);
  for (int i = 0; i < 5; i++) {
    run(50);
    get("/data", AP, {{"auto", "1"}});
  }
  run(45);
  ok("open page alone does not keep it open: still there at 4:56", ap_portal_data_is_active());
  run(10);
  ok("... closed after 5 minutes", !ap_portal_data_is_active());
  ap_portal_start_data();
  for (int i = 0; i < 8; i++) {
    run(100);
    get("/data");
  }
  ok("use keeps it open", ap_portal_data_is_active());
  post("/disconnect");
  run(2);
  ok("Disconnect closes it", !ap_portal_data_is_active());
  // update
  std::string good = "\xE9" + std::string(400000, 'x');
  for (size_t i = 1; i < good.size(); i++) good[i] = i * 7;
  const std::string PW = "secret123";
  ok("unlock with the right password", unlock(PW) == "ok");
  {
    std::string n = nonce();
    ok("a question works only once", unlock(PW, n) == "ok" && unlock(PW, n) == "old");
  }
  ok("wrong checksum", upload(good, PW, sh("other")) == "failed" && !OTA.boot_new);
  ok("not a program", upload("X" + good, PW) == "failed" && !OTA.boot_new);
  ok("too big", upload(good, PW, "", HOME, 1310721) == "failed" && !OTA.boot_new);
  ok("empty", upload("", PW) == "failed");
  ok("shorter than announced", upload(good, PW, "", HOME, 500000) == "failed" && !OTA.boot_new);
  ok("broken off", upload(good, PW, "", HOME, 0, "", .5) == "aborted" && !OTA.open && !OTA.boot_new);
  ok("from Clock networks / strangers",
     upload(good, PW, "", other) == "403" && upload(good, PW, "", AP) == "403" && !OTA.boot_new);
  ap_portal_start_data();
  ok("busy while Clock-Data is open", upload(good, PW) == "busy" && !OTA.boot_new);
  post("/disconnect");
  run(2);
  {
    std::string n = nonce();
    WebServer &s = *SV;
    ok("wrong password with a file", upload(good, "wrongpass", "", HOME, 0, n) == "wrong" && !OTA.boot_new);
  }
  std::string r;
  for (int i = 0; i < 3; i++) r = unlock("bad" + std::to_string(i));
  ok("4 wrong ones: can still try", r == "wrong");
  ok("the 5th blocks", unlock("bad") == "wait" && val("wait") == "60");
  ok("blocked also for the right password", unlock(PW) == "wait" && upload(good, PW) == "wait" && !OTA.boot_new);
  run(58);
  ok("... after 58 s too", unlock(PW) == "wait");
  run(3);
  ok("... free after 61 s", unlock(PW) == "ok");
  for (int i = 0; i < 9; i++) data_log_add_reading(600, 20, 40);
  size_t before = data_log_count();
  ok("good file accepted", upload(good, PW) == "ok" && OTA.boot_new && OTA.got == good);
  ok("progress from 0 to 100, never back", PROG.front() == 0 && PROG.back() == 100 && std::is_sorted(PROG.begin(), PROG.end()));
  run(1);
  ok("the page gets the answer before the restart", ESP.restarts == 0);
  run(1);
  ok("then it restarts", ESP.restarts >= 1);
  ESP.restarts = 0;
  // serial dialog
  Serial.out = "";
  Serial.in = "config\r\nOther\r\nshort\r\npassword9\r\n";
  run(1);
  ok("serial: password never printed",
     Serial.out.find("password9") == std::string::npos && Serial.out.find("at least 8") != std::string::npos);
  run(6);
  ok("serial: connected and saved", FL["ssid"] == "Other" && FL["password"] == "password9" && show_log());
  Serial.in = "config\ncancel\n";
  run(1);
  ok("serial: cancel changes nothing", show_log() && FL["ssid"] == "Other");
  Serial.in = "config\nHome\nbadbadbad\n";
  run(25);
  ok("serial: wrong password keeps the old network", FL["ssid"] == "Other" && !show_log());
  Serial.in = "cancel\n";
  run(5);
  ok("... and goes back to it", WiFi.isConnected() && WiFi.cur == "Other");
  Serial.in = std::string(5000, 'z') + "\n\x7f\x7f\b\r\r\n\n";
  run(1);
  ok("serial: garbage does no harm", show_log());
  // router off and on again
  WiFi.air.erase("Other");
  run(130);
  int b = WiFi.begins;
  run(120);
  ok("network gone: tries again every minute", WiFi.begins - b == 2);
  WiFi.air["Other"] = "password9";
  run(63);
  ok("network back: connected", WiFi.isConnected());
  // open WiFi: no password, so no update
  ap_portal_start();
  run(3);
  post("/connect", {{"ssid", "Cafe"}, {"password", ""}});
  run(5);
  ok("open network works", FL["ssid"] == "Cafe" && WiFi.isConnected());
  post("/seen");
  run(8);
  get("/update/info", HOME);
  ok("open network: update refused", val("pass") == "0" && unlock("") == "wrong");
  // setup closes after 5 minutes
  ap_portal_start();
  run(298);
  ok("Clock-Setup open at 4:58", ap_portal_is_active());
  run(4);
  ok("closed at 5:02", !ap_portal_is_active());
  // the test page
  {
    static std::vector<int> ran;
    static bool busy = false;
    test_page_init([] { return TestState{true, 1506, 20.6, 47, false, 112, 4013, -1, 2, 2259, 720}; },
                   [](ClockTest t) { if (busy) return false; ran.push_back(t); return true; });
    // earlier checks may have left the pages blocked after wrong passwords
    run(70);
    std::string PW;
    std::string s;
    int n = 0;
    auto login = [&](const std::string &pw, const char *start = "test:") {
      std::string q = nonce();
      run(0.1);
      post("/test/login", {{"nonce", q}, {"code", hm(pw, start + q)}}, HOME);
      s = val("session");
      n = 0;
      return val("result");
    };
    auto ask = [&](const std::string &act, int number, const std::string &signed_act, const std::string &first = "0") {
      std::string k = std::to_string(number);
      int c = post("/test/state", {{"s", s}, {"n", k}, {"do", act}, {"first", first}, {"code", hm(PW, "test:" + s + ":" + k + ":" + signed_act)}}, HOME);
      if (c == 200) fprintf(J, "%s\n", SV->body.c_str());
      return c == 200 ? val("result") : std::to_string(c);
    };
    ok("open network: no test page", login("") == "wrong" && s == "");
    ap_portal_start();
    run(1);
    post("/connect", {{"ssid", "Home"}, {"password", "secret123"}});
    run(40);
    PW = FL["password"];
    message("[WiFi] marker");
    ok("test page: only from home", get("/test") == 403 && get("/test", other) == 403 && post("/test/login") == 403 && post("/test/state") == 403 && get("/test", HOME) == 200 && has("Clock test") && has("WiFi password"));
    ok("test page alone tells nothing", !has("Home") && !has("[Clock]"));
    ok("no session: nothing", post("/test/state", {}, HOME) == 200 && SV->body == "{\"result\":\"login\"}");
    ok("wrong password", login("wrong-pass") == "wrong" && s == "");
    ok("answer meant for the update page refused", login(PW, "unlock:") == "wrong" && s == "");
    ok("right password", login(PW) == "ok" && s.size() == 32);
    ok("state", ask("", ++n, "") == "ok" && val("version") == FIRMWARE_VERSION && val("rssi") == "-61" && val("heap") == "145000" && has("\"sensor\":[1,1506,20.6,47]") && has("\"button\":[4013,-1,2,2259]") && has("[WiFi] Connected: 10.0.0.5, router 10.0.0.1"));
    ok("no password and no name of the WiFi in the state", !has(PW.c_str()) && !has("\"Home\""));
    ok("the same request again refused", ask("", n, "") == "login");
    ok("test starts", ask("dots", ++n, "dots") == "ok" && val("did") == "1" && ran == std::vector<int>{TEST_DOTS});
    ok("unknown test", ask("format", ++n, "format") == "ok" && val("did") == "0" && ran.size() == 1);
    busy = true;
    ok("busy", ask("alert", ++n, "alert") == "ok" && val("did") == "0");
    busy = false;
    std::string old = s;
    ok("changed request refused and the session ends", ask("restart", ++n, "") == "login" && ask("", ++n, "") == "login" && ran.size() == 1);
    for (const char *bad : {"", "-1", "1x", "9999999999"}) {
      login(PW);
      post("/test/state", {{"s", s}, {"n", bad}, {"code", hm(PW, "test:" + s + ":" + bad + ":")}}, HOME);
      ok(std::string("wrong number '") + bad + "'", val("result") == "login");
    }
    login(PW);
    std::string first = s;
    login(PW);
    std::string second = s;
    login(PW);
    s = first;
    ok("three pages at once", ask("", 1, "") == "ok");
    run(1);
    s = second;
    ok("... each with its own numbers", ask("", 1, "") == "ok");
    login(PW);
    s = second;
    ok("the fourth takes the place of the least used one", ask("", 2, "") == "ok");
    message("quote \" back \\ line\n");
    std::string from = std::to_string(messages_last());
    ok("only new messages, strange characters escaped", ask("", 3, "", from) == "ok" && has("quote \\u0022 back \\u005c line\\u000a") && !has("[WiFi]"));
    for (const char *l : {"$GPRMC,174233.00,A,5200.00000,N,01900.00000,E,0.01,,311226,,,A*4B\r", "$GNRMC,1*00\r", "xx\x80"}) gps_count_line(l);
    ok("GPS in the state", ask("", 4, "") == "ok" && has("$GPRMC,174233.00,A,...,311226\"") && !has("5200.0") && has("\"lines\":2,") && has("\"noise\":1,") && has("\"fix\":false,\"time\":\"\","));
    // 2 January 2027, 13:29:02 UTC, and 10 January
    setenv("TZ", "STD-1DST-2,M3.5.0/2,M10.5.0/3", 1);
    tzset();
    gps_time_s = 1798896542;
    gps_time_ms = millis();
    ok("local time from GPS", ask("", 5, "") == "ok" && has("\"fix\":true,\"time\":\"14:29:02, 2 Jan 2027\","));
    gps_time_s = gps_time_s + 8 * 86400;
    ok("... with two digits of the day", ask("", 6, "") == "ok" && has("\"time\":\"14:29:02, 10 Jan 2027\","));
    run(3);
    ok("... it goes on between the sentences", ask("", 7, "") == "ok" && has("\"time\":\"14:29:05, 10 Jan 2027\","));
    run(6);
    ok("... and disappears without a signal", ask("", 8, "") == "ok" && has("\"fix\":false,\"time\":\"\","));
    int r0 = ran.size();
    DOG = false;
    ok("no freezing without the watchdog", ask("freeze", 9, "freeze") == "ok" && val("did") == "0" && val("freeze") == "0");
    DOG = true;
    run(3);
    ok("... really not", (int)ran.size() == r0);
    ok("freeze: the answer first", ask("freeze", 10, "freeze") == "ok" && val("did") == "1" && (int)ran.size() == r0);
    ok("nothing else before it", ask("dots", 11, "dots") == "ok" && val("did") == "0");
    run(3);
    ok("then the freeze, once", (int)ran.size() == r0 + 1 && ran.back() == TEST_FREEZE);
    ask("restart", 12, "restart");
    run(3);
    ok("restart", ran.back() == TEST_RESTART);
    for (int i = 0; i < 5; i++) login("wrong-pass");
    ok("5 wrong passwords: wait, also with the right one and on the update page", login(PW) == "wait" && s == "" && unlock(PW) == "wait");
    s = second;
    ok("a page already open still works", ask("", 13, "") == "ok");
    run(61);
    ok("works again after a minute", login(PW) == "ok");
  }
  fclose(J);
  return done();
}
