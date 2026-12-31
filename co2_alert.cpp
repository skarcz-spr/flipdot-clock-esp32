#include "co2_alert.hpp"

#include <Arduino.h>
#include <Preferences.h>
#include <algorithm>

#include "clock_display.hpp"
#include "config.hpp"

static bool enabled = true;
static int threshold = CO2_ALERT_DEFAULT;
static int reading = -1;

static bool active = false;
static bool dismissed = false;

// the latest readings, the oldest one is replaced first
static const int N_SAMPLES = CO2_ALERT_WINDOW_MS / CO2_ALERT_SAMPLE_MS;
static uint16_t samples[N_SAMPLES];
static int n_samples = 0;
static int next_sample = 0;
static unsigned long last_sample_ms = 0;

static void reset() {
  active = false;
  dismissed = false;
}

static void add_sample(float ppm) {
  unsigned long now = millis();
  if (n_samples > 0 && now - last_sample_ms < CO2_ALERT_SAMPLE_MS) return;

  // keep the pace even if the call came a bit late
  bool on_time = n_samples > 0 && now - last_sample_ms < 2 * CO2_ALERT_SAMPLE_MS;
  last_sample_ms = on_time ? last_sample_ms + CO2_ALERT_SAMPLE_MS : now;

  samples[next_sample] = ppm < 0 ? 0 : ppm > 65535 ? 65535 : (uint16_t)ppm;
  next_sample = (next_sample + 1) % N_SAMPLES;
  if (n_samples < N_SAMPLES) n_samples += 1;
}

static int median() {
  static uint16_t sorted[N_SAMPLES];
  std::copy(samples, samples + N_SAMPLES, sorted);
  std::sort(sorted, sorted + N_SAMPLES);
  return (sorted[(N_SAMPLES - 1) / 2] + sorted[N_SAMPLES / 2]) / 2;
}

static bool is_allowed(int ppm) {
  return ppm >= CO2_ALERT_MIN && ppm <= CO2_ALERT_MAX;
}

void co2_alert_init() {
  Preferences preferences;
  preferences.begin("esp-clock", false);
  threshold = preferences.getInt(CO2_ALERT_PREF, CO2_ALERT_DEFAULT);
  enabled = preferences.getInt(CO2_ALERT_ON_PREF, 1) != 0;
  preferences.end();
  if (!is_allowed(threshold)) threshold = CO2_ALERT_DEFAULT;
}

int co2_alert_threshold() { return enabled ? threshold : 0; }
int co2_alert_saved_threshold() { return threshold; }
bool co2_alert_is_enabled() { return enabled; }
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

void co2_alert_set_enabled(bool on) {
  if (on == enabled) return;

  enabled = on;
  reset();

  Preferences preferences;
  preferences.begin("esp-clock", false);
  preferences.putInt(CO2_ALERT_ON_PREF, enabled);
  preferences.end();
}

void co2_alert_dismiss() {
  if (!active) return;
  active = false;
  dismissed = true;
}

void co2_alert_update(bool reading_valid, float ppm) {
  reading = reading_valid ? (int)ppm : -1;
  if (!reading_valid) {
    n_samples = 0;
    next_sample = 0;
    reset();
    return;
  }

  add_sample(ppm);
  if (!enabled || n_samples < N_SAMPLES) return;

  // The median ignores short peaks, like somebody breathing on the sensor
  int typical = median();
  if (typical > threshold) {
    if (!dismissed) active = true;
  } else if (typical <= threshold - CO2_ALERT_HYSTERESIS) {
    // a bit lower than the threshold, so that it does not go on and off
    reset();
  }
}

// The first and the last column of the display stay free
static const int TRIANGLE_X = 1;
static const int TRIANGLE_W = 7;
static const char *const TRIANGLE[SCREEN_H] = {
  "...#...",
  "..###..",
  "..#.#..",
  "..#.#..",
  ".##.##.",
  ".##.##.",
  ".#####.",
  "###.###",
  "#######",
};

void co2_alert_draw(bool triangle_visible) {
  clear_screen(&screen_cursor);
  if (triangle_visible) {
    for (int y = 0; y < SCREEN_H; y += 1) {
      for (int x = 0; x < TRIANGLE_W; x += 1) {
        screen_cursor.scr[y * SCREEN_W + TRIANGLE_X + x] = TRIANGLE[y][x] == '#';
      }
    }
  }
  screen_cursor.x = TRIANGLE_X + TRIANGLE_W + 2;
  check_error(put_string(&screen_cursor, "CO2"), "co2_alert_draw()");
}
