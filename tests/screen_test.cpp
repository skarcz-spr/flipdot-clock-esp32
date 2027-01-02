// What the matrix shows: update_screen() is taken out of the .ino by run.sh
#include "out/co2_alert.32.cpp"
#include "clock_display.cpp"
#include <set>
bool show_log() { return false; }
void flipdot_write_screen(screen_cursor_t *, bool) {}
enum DisplayedContent { TIME, TEMPERATURE, HUMIDITY, CO2 };
enum SetupMessage { MESSAGE_NONE, MESSAGE_WIFI, MESSAGE_OK, MESSAGE_DATA };
DisplayedContent displayed_content = TIME;
SetupMessage setup_message = MESSAGE_NONE;
tm timeinfo{};
bool got_time_at_all = false, scd30_data_valid = true, dark_ = false, download_on_screen = false, alert_on_screen,
     alert_picture_on_screen;
int download_percent = 0, drawn_address_step;
int address[4];
float co2 = 1650, temperature = 23.4, humidity = 45;
bool is_dark() { return dark_; }
bool download_is_old() { return false; }
int address_step() { return -1; }
void draw_download() {}
bool wifi_is_configured() { return false; }
enum { GPS, NTP, LOCAL } time_source = LOCAL;
bool gps_got_fix = false;
enum ScreenTest { SCREEN_TEST_NONE, SCREEN_TEST_DOTS, SCREEN_TEST_ALERT };
ScreenTest screen_test = SCREEN_TEST_NONE;
unsigned long screen_test_since_ms = 0;
int drawn_test_step = -1;
#include "config.hpp"
#include "out/screen_part.inc"
std::string pic() { return std::string((char *)screen_cursor.scr, SCREEN_SZ); }
std::string txt(const char *s) {
  put_centered(&screen_cursor, s);
  return pic();
}
std::string show() {
  std::string r, last;
  for (int i = 0; i < 60; i++) {
    timeinfo.tm_sec = i;
    update_screen();
    std::string p = pic(), n = "?";
    co2_alert_draw(true);
    if (p == pic()) n = "TRI";
    clear_screen(&screen_cursor);
    put_string(&screen_cursor, " (Z");
    if (p == pic()) n = "MOON";
    for (const char *t : {"1650", "23C", "45%", "Temp.", "Rh%", "CO2:", "14:25", "9999", "-5C", "100%"})
      if (p == txt(t)) n = t;
    if (i % 5 == 0) {
      r += (i ? " " : "") + n;
      last = n;
    } else if (n != last)
      r += "!" + n;
  }
  return r;
}
void is(const char *n, std::string want) {
  std::string g = show();
  if (g != want) printf("  got %s\n", g.c_str());
  ok(n, g == want);
}
int main() {
  init_cursor(&screen_cursor);
  timeinfo.tm_hour = 14;
  timeinfo.tm_min = 25;
  const std::string q = "TRI 1650 23C 45%", z = "23C Rh% 45% CO2: 1650 Temp.";
  is("no time, good air: as before", z + " " + z);
  ok("nothing to dismiss", !alert_on_screen);
  active = true;
  is("no time, bad air: 4 pictures, 5 s each", q + " " + q + " " + q);
  ok("TIME can dismiss it", alert_on_screen);
  co2 = 12000;
  temperature = -5;
  humidity = 100;
  is("extreme values fit", "TRI 9999 -5C 100% TRI 9999 -5C 100% TRI 9999 -5C 100%");
  co2 = 1650;
  temperature = 23.4;
  humidity = 45;
  displayed_content = CO2;
  is("CO2 chosen: only CO2", "1650 CO2: 1650 CO2: 1650 CO2: 1650 CO2: 1650 CO2: 1650 CO2:");
  displayed_content = TIME;
  dark_ = true;
  is("dark: the moon", "MOON MOON MOON MOON MOON MOON MOON MOON MOON MOON MOON MOON");
  dark_ = false;
  got_time_at_all = true;
  is("time known, bad air: as before", "TRI 1650 14:25 TRI 1650 14:25 TRI 1650 14:25 TRI 1650 14:25");
  got_time_at_all = false;
  co2_alert_dismiss();
  is("dismissed: the normal readings", z + " " + z);
  // tests started from the page, also in the dark
  for (bool d : {false, true}) {
    dark_ = d;
    std::string n = d ? " (dark)" : "", all(SCREEN_SZ, 1), none(SCREEN_SZ, 0);
    auto at = [&](ScreenTest t, double s) {
      screen_test = t;
      UP_US = 100000000;
      screen_test_since_ms = millis();
      UP_US += s * 1e6;
      update_screen();
      return pic();
    };
    ok("all dots, then none" + n, at(SCREEN_TEST_DOTS, 0) == all && at(SCREEN_TEST_DOTS, 2.9) == all && at(SCREEN_TEST_DOTS, 3) == none && at(SCREEN_TEST_DOTS, 5.9) == none);
    at(SCREEN_TEST_DOTS, 6);
    ok("... 6 s" + n, drawn_test_step == -1 && pic() != none);
    at(SCREEN_TEST_ALERT, 1);
    ok("CO2 alert: picture that blinks" + n, alert_picture_on_screen && !alert_on_screen);
    std::string v = at(SCREEN_TEST_ALERT, 6);
    ok("... value" + n, v == txt("1650"));
    v = at(SCREEN_TEST_ALERT, 11);
    ok("... temperature without the time" + n, v == txt("23C"));
    got_time_at_all = true;
    v = at(SCREEN_TEST_ALERT, 11);
    ok("... or the time" + n, v == txt("14:25"));
    got_time_at_all = false;
    at(SCREEN_TEST_ALERT, 16);
    ok("... picture again" + n, alert_picture_on_screen);
    at(SCREEN_TEST_ALERT, 20);
    ok("... 20 s" + n, drawn_test_step == -1 && !alert_picture_on_screen);
  }

  // the columns are counted from 1 here
  bool two_digits = true, one_digit = true;
  for (int minute = 0; minute < 24 * 60; minute += 1) {
    char text[8];
    snprintf(text, sizeof(text), "%d:%02d", minute / 60, minute % 60);
    std::string p = txt(text);
    int first = SCREEN_W, last = 0;
    for (int i = 0; i < SCREEN_SZ; i += 1) {
      if (!p[i]) continue;
      first = std::min(first, i % SCREEN_W + 1);
      last = std::max(last, i % SCREEN_W + 1);
    }
    if (minute >= 600) two_digits &= first == 2 && last < SCREEN_W;
    else one_digit &= first == (text[0] == '1' ? 6 : 5) && last <= 24;
  }
  ok("10:00-23:59 begin in the second column", two_digits);
  ok("0:00-9:59 stay in the middle", one_digit);
  return done();
}
