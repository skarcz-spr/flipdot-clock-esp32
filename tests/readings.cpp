// Makes 41 days of readings and the answers of the readings page (JSON and CSV). check_readings.py
// counts the same in another way. The argument (0 to 3) chooses the days: summer time begins,
// winter time begins, new year, winter.
#include "data_log.cpp"
void message(const String &) {}
#undef N_POINTS
#include "data_page.cpp"
#include "out/co2_alert.32.cpp"
#include "clock_display.cpp"
#include "clock_name.cpp"
#include <random>
bool show_log() { return false; }
void flipdot_write_screen(screen_cursor_t *, bool) {}
void watchdog_feed() {}
void web_send_page(WebServer &, const char *, const char *, const char *, const char *, bool, bool) {}
static time_t NOW_ = 0;
time_t time(time_t *p) {
  if (p) *p = NOW_;
  return NOW_;
}
int main(int, char **a) {
  int part = atoi(a[1]);
  setenv("TZ", TIMEZONE, 1);
  tzset();
  data_log_init();
  co2_alert_init();
  std::mt19937 g(part);
  const time_t ends[4] = {1806192000, 1824940800, 1830384000, 1798761600 + 40 * 86400};
  time_t start = ends[part] - 38 * 86400;
  std::string dir = "out/p" + std::string(a[1]);
  FILE *fl = fopen((dir + ".log").c_str(), "w"), *fj = fopen((dir + ".json").c_str(), "w"),
       *fc = fopen((dir + ".csvs").c_str(), "w");
  double c = 900;
  int shots = 0;
  long m = 0, total = 41 * 1440;
  int gap = 0;
  NOW_ = start;
  bool th2 = false;
  for (; m < total; m++) {
    NOW_ += 60;
    UP_US += 60000000;
    if (gap > 0)
      gap--;
    else if (g() % 9000 == 0)
      gap = 1 + g() % 700;
    if (g() % 400 == 0) c = 450 + g() % 2200;
    c += ((int)(g() % 61) - 30);
    if (c < 400) c = 400;
    if (!gap) {
      data_log_add_reading(c, (float)((int)(g() % 700) - 250) / 10, g() % 101);
      data_log_update();
    }
    if (!th2 && m > 20 * 1440) {
      th2 = true;
      co2_alert_set_threshold(1000);
    }
    if (m % 14400 == 0)
      data_log_for_each(
          [](const LogEntry &e, void *f) {
            fprintf((FILE *)f, "%u %d %d %d\n", e.minute, e.co2, e.temp10, e.humidity);
            return true;
          },
          fl);
    bool shot = m < 30 || (m > 25 * 1440 && g() % 700 == 0) || (m > 37.8 * 1440 && m < 39.6 * 1440 && m % 37 == 0);
    if (!shot) continue;
    shots++;
    for (const char *h : {"24", "168", "720", "x"}) {
      WebServer s;
      s.a["h"] = h;
      data_page_send_json(s);
      fprintf(fj, "%ld %s %s\n", (long)NOW_, h, s.body.c_str());
    }
    if (shots % 12 == 0) {
      WebServer s;
      static int last, calls;
      last = -1;
      calls = 0;
      data_page_send_csv(s, [](int p) {
        if (p < last || p > 100) calls = 1000;
        last = p;
      });
      fprintf(fc, "#%ld %d %d\n%s", (long)NOW_, last, calls, s.body.c_str());
      WebServer d;
      d.up = false;
      data_page_send_csv(d, [](int) {});
    }
    fprintf(fl, "#%ld\n", (long)NOW_);
  }
  data_log_for_each(
      [](const LogEntry &e, void *f) {
        fprintf((FILE *)f, "%u %d %d %d\n", e.minute, e.co2, e.temp10, e.humidity);
        return true;
      },
      fl);
  NOW_ = 1000;
  WebServer s;
  data_page_send_json(s);
  fprintf(fj, "1000 24 %s\n", s.body.c_str());
  printf("%d moments\n", shots);
  return 0;
}
