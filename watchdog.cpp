#include "watchdog.hpp"

#include <Arduino.h>
#include <esp_system.h>
#include <esp_task_wdt.h>

#include "config.hpp"
#include "messages.hpp"

static bool running = false;

static unsigned long last_feed_ms = 0;
static unsigned long longest_pause_ms = 0;

const char *watchdog_start_reason() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON: return "power on";
    case ESP_RST_EXT: return "reset button";
    case ESP_RST_SW: return "restarted by the program";
    case ESP_RST_PANIC: return "crash";
    case ESP_RST_TASK_WDT:
    case ESP_RST_INT_WDT:
    case ESP_RST_WDT: return "stuck";
    case ESP_RST_BROWNOUT: return "voltage too low";
    default: return "unknown";
  }
}

// If the reason was a fault
static void print_last_fault() {
  const char *reason = watchdog_start_reason();
  if (strcmp(reason, "stuck") == 0) message("[Watchdog] The clock was stuck and has been restarted.");
  if (strcmp(reason, "crash") == 0) message("[Watchdog] The program crashed and has been restarted.");
}

void watchdog_init() {
  message(String("[Clock] Started: ") + watchdog_start_reason() + ", version " FIRMWARE_VERSION);
  print_last_fault();
  last_feed_ms = millis();

  // The Arduino core has already started it for the system tasks on core 0, with 5 s.
  // There is one time limit for all, so they get the longer one too.
  esp_task_wdt_config_t config = {};
  config.timeout_ms = WATCHDOG_MS;
  config.idle_core_mask = 1 << 0;
  config.trigger_panic = true; // restart, not only a message

  esp_err_t result = esp_task_wdt_reconfigure(&config);
  if (result == ESP_ERR_INVALID_STATE) result = esp_task_wdt_init(&config);
  if (result == ESP_OK) result = esp_task_wdt_add(nullptr); // this task
  running = result == ESP_OK;
  message(running ? "[Watchdog] init success" : "[Watchdog] init failed.");
}

void watchdog_feed() {
  if (running) esp_task_wdt_reset();
  unsigned long now = millis();
  if (now - last_feed_ms > longest_pause_ms) longest_pause_ms = now - last_feed_ms;
  last_feed_ms = now;
}

bool watchdog_is_running() { return running; }
unsigned long watchdog_longest_pause_ms() { return longest_pause_ms; }
