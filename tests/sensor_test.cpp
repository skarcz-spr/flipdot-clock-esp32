// SCD30 readings: a wrong one must not replace the last good one.
#include "scd30_interface.cpp"
bool show_log() { return false; }
static int n_messages = 0;
void message(const String &) { n_messages += 1; }
static float co2 = -100, t = 0, h = 0;
static bool poll(float c, float new_t, float new_h) {
  SCD_CO2 = c;
  SCD_T = new_t;
  SCD_H = new_h;
  return poll_scd30_data(co2, t, h);
}
static bool are(float c, float new_t, float new_h) { return co2 == c && t == new_t && h == new_h; }
int main() {
  ok("0 ppm at the start is not a reading", !poll(0, 20, 40) && are(-100, 0, 0) && n_messages == 1);
  ok("good reading", poll(588, 22.7, 27) && are(588, 22.7f, 27) && n_messages == 1);
  ok("0 ppm skipped, the last one stays", !poll(0, 23.3, 37) && are(588, 22.7f, 27) && n_messages == 2);
  ok("below 0 skipped", !poll(-5, 1, 1) && are(588, 22.7f, 27));
  ok("NaN skipped", !poll(NAN, 1, 1) && are(588, 22.7f, 27));
  n_messages = 0;
  SCD_ERROR = 1;
  ok("error of the sensor: nothing changes", !poll(700, 1, 1) && are(588, 22.7f, 27) && n_messages == 0);
  SCD_ERROR = 0;
  SCD_READY = 0;
  ok("nothing new", !poll(700, 1, 1) && are(588, 22.7f, 27) && n_messages == 0);
  SCD_READY = 1;
  ok("the next good one is used", poll(568, 23, 30) && are(568, 23, 30) && n_messages == 0);
  return done();
}
