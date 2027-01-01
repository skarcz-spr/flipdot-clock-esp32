#include "watchdog.hpp"

#include <Arduino.h>
#include <esp_system.h>
#include <esp_task_wdt.h>

#include "config.hpp"

static bool running = false;

// Why the clock has started, if the reason was a fault
static void print_last_fault() {
  switch (esp_reset_reason()) {
    case ESP_RST_TASK_WDT:
    case ESP_RST_INT_WDT:
    case ESP_RST_WDT:
      Serial.println("[Watchdog] The clock was stuck and has been restarted.");
      break;
    case ESP_RST_PANIC:
      Serial.println("[Watchdog] The program crashed and has been restarted.");
      break;
    default:
      break;
  }
}

void watchdog_init() {
  print_last_fault();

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
  Serial.println(running ? "[Watchdog] init success" : "[Watchdog] init failed.");
}

void watchdog_feed() {
  if (running) esp_task_wdt_reset();
}
