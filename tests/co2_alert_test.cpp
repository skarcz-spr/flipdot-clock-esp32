// CO2 alert: start, end, hiding, settings, and its picture
#include "out/co2_alert.32.cpp"
#include "clock_display.cpp"
bool show_log() { return false; }
void flipdot_write_screen(screen_cursor_t *, bool) {}
double T() { return UP_US / 1e6; }
// passes of the main loop every 5 s (or "step"); returns the second of the first change of the alert, or -1
double run(double s, float ppm, double step = 5, bool valid = true) {
  bool a = active;
  double r = -1, t0 = T();
  for (double e = T() + s; T() < e;) {
    UP_US += (uint64_t)(step * 1e6);
    co2_alert_update(valid, ppm);
    if (r < 0 && active != a) r = T() - t0;
  }
  return r;
}
void fresh() { run(5, 0, 5, false); }
int main() {
  co2_alert_init();
  ok("default 1400, on", co2_alert_threshold() == 1400 && co2_alert_is_enabled());
  double r = run(590, 3000);
  ok("no alert before 10 minutes of readings", r < 0);
  r = run(30, 3000);
  ok("then it begins", r > 0);
  r = run(1200, 600);
  printf("  ends after %.0f s of good air\n", r);
  ok("ends after about half of the 10 minutes", r > 270 && r < 330);
  r = run(1200, 1401);
  printf("  begins after %.0f s of bad air\n", r);
  ok("begins after about half of the 10 minutes", r > 270 && r < 330);
  r = run(1800, 1301);
  ok("1301: still on", r < 0 && active);
  r = run(1800, 1300);
  ok("1300: off", r > 0 && !active);
  r = run(1800, 1400);
  ok("1400 is not above", !active);
  fresh();
  run(900, 800);
  bool any = false;
  for (int i = 0; i < 20; i++) {
    any |= run(240, 9000) > 0;
    any |= run(400, 800) > 0;
  }
  ok("peaks of 4 minutes do not start it", !any);
  run(1200, 2000);
  co2_alert_dismiss();
  ok("dismissed", !active);
  ok("stays dismissed while the air is bad", run(7200, 2000) < 0);
  ok("... and at 1350", run(1200, 1350) < 0);
  ok("... and bad again without getting better", run(1200, 2000) < 0);
  run(1200, 1200);
  ok("comes back after better air", run(1200, 2000) > 0 && active);
  ok("ends when the sensor fails", run(5, 0, 5, false) > 0 && co2_alert_reading() == -1);
  r = run(1200, 2000);
  ok("full 10 minutes needed after a failure", r >= 595 && r <= 620);
  int w = WR;
  ok("399 and 10001 refused", !co2_alert_set_threshold(399) && !co2_alert_set_threshold(10001) && WR == w);
  ok("400 and 10000 accepted", co2_alert_set_threshold(400) && co2_alert_set_threshold(10000) && WR == w + 2);
  co2_alert_set_threshold(10000);
  ok("the same is not written again", WR == w + 2);
  run(900, 2000);
  ok("2000 below 10000", !active);
  co2_alert_set_threshold(1000);
  run(10, 2000);
  ok("lower threshold works with the collected readings", active);
  co2_alert_set_enabled(false);
  run(900, 5000);
  ok("off: no alert, threshold kept", !active && co2_alert_threshold() == 0 && co2_alert_saved_threshold() == 1000);
  threshold = 1;
  enabled = true;
  co2_alert_init();
  ok("kept after restart", !enabled && threshold == 1000);
  FL["co2_alert"] = "77";
  co2_alert_init();
  ok("damaged value: default", threshold == 1400);
  co2_alert_set_enabled(true);
  for (double st : {0.2, 1.0, 4.9, 5.3, 9.9, 11.0, 19.0}) {
    fresh();
    run(1300, 500, st);
    r = run(1300, 2500, st);
    char n[99];
    snprintf(n, 99, "loop every %.1f s: begins after %.0f s", st, r);
    ok(n, r > 240 && r < 340 + (st > 10 ? 300 : 0));
  }
  fresh();
  UP_US = (4294967296ull - 900000) * 1000;
  run(850, 500);
  r = run(1200, 2500);
  printf("  over the 49.7 days overflow of millis(): begins after %.0f s\n", r);
  ok("overflow of millis()", r > 270 && r < 330 && T() > 4294967.296);
  fresh();
  run(900, -5);
  run(30, 1e6);
  ok("values out of range do no harm", !active);
  init_cursor(&screen_cursor);
  co2_alert_draw(true);
  int c0 = 0, c27 = 0, lit = 0;
  for (int y = 0; y < 9; y++)
    for (int x = 0; x < 28; x++) {
      bool p = screen_cursor.scr[y * 28 + x];
      lit += p;
      if (x == 0) c0 += p;
      if (x == 27) c27 += p;
      if (x == 27)
        printf("%c\n", p ? '#' : '.');
      else
        printf("%s%c", x ? "" : "  ", p ? '#' : '.');
    }
  ok("picture fits, edge columns free", lit > 40 && !c0 && !c27);
  int over = 0;
  for (int h = 0; h < 24; h++)
    for (int m = 0; m < 60; m++) {
      char t[9];
      snprintf(t, 9, "%02d:%02d", h, m);
      if (put_centered(&screen_cursor, t)) over++;
    }
  for (int i = 0; i <= 9999; i++)
    if (put_centered(&screen_cursor, std::to_string(i).c_str())) over++;
  ok("all 1440 times and numbers 0-9999 fit on the matrix", !over);
  return done();
}
