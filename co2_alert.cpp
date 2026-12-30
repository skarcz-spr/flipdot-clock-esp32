#include "co2_alert.hpp"

#include <Arduino.h>
#include <Preferences.h>

#include "clock_display.hpp"
#include "config.hpp"

const int co2_thresholds[N_CO2_THRESHOLDS] = {0, 800, 1000, 1400, 2000};

static int threshold = CO2_ALERT_DEFAULT;
static int reading = -1;

static bool active = false;
static bool dismissed = false;
// above the threshold, but maybe not long enough yet
static bool above = false;
static unsigned long above_since_ms = 0;

static void reset() {
  active = false;
  dismissed = false;
  above = false;
}

static bool is_allowed(int ppm) {
  for (int allowed : co2_thresholds) {
    if (ppm == allowed) return true;
  }
  return false;
}

void co2_alert_init() {
  Preferences preferences;
  preferences.begin("esp-clock", false);
  threshold = preferences.getInt(CO2_ALERT_PREF, CO2_ALERT_DEFAULT);
  preferences.end();
  if (!is_allowed(threshold)) threshold = CO2_ALERT_DEFAULT;
}

int co2_alert_threshold() { return threshold; }
int co2_alert_reading() { return reading; }
bool co2_alert_is_active() { return active; }

bool co2_alert_set_threshold(int ppm) {
  if (!is_allowed(ppm)) return false;
  if (ppm == threshold) return true;

  threshold = ppm;
  reset();

  Preferences preferences;
  preferences.begin("esp-clock", false);
  preferences.putInt(CO2_ALERT_PREF, threshold);
  preferences.end();
  return true;
}

void co2_alert_dismiss() {
  if (!active) return;
  active = false;
  dismissed = true;
}

void co2_alert_update(bool reading_valid, float ppm) {
  reading = reading_valid ? (int)ppm : -1;
  if (!reading_valid || threshold == 0) {
    reset();
    return;
  }

  if (ppm > threshold) {
    if (!above) above_since_ms = millis();
    above = true;
    if (!dismissed && millis() - above_since_ms >= CO2_ALERT_DELAY_MS) active = true;
  } else {
    above = false;
    // a bit lower than the threshold, so that it does not go on and off
    if (ppm <= threshold - CO2_ALERT_HYSTERESIS) reset();
  }
}

static const int TRIANGLE_SZ = 9;
static const char *const TRIANGLE[TRIANGLE_SZ] = {
  "....#....",
  "...###...",
  "...#.#...",
  "..##.##..",
  "..##.##..",
  ".###.###.",
  ".#######.",
  "####.####",
  "#########",
};

void co2_alert_draw(bool triangle_visible) {
  clear_screen(&screen_cursor);
  if (triangle_visible) {
    for (int y = 0; y < TRIANGLE_SZ; y += 1) {
      for (int x = 0; x < TRIANGLE_SZ; x += 1) {
        screen_cursor.scr[y * SCREEN_W + x] = TRIANGLE[y][x] == '#';
      }
    }
  }
  screen_cursor.x = TRIANGLE_SZ + 2;
  check_error(put_string(&screen_cursor, "CO2"), "co2_alert_draw()");
}
