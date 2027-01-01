#pragma once

#include <stddef.h>
#include <stdint.h>

// Saves CO2, temperature and humidity every minute in flash. The oldest
// readings are overwritten when there is no more space (after DATA_LOG_DAYS).

struct LogEntry {
  uint32_t minute;  // minutes since 1970, UTC
  uint16_t co2;     // ppm
  int16_t temp10;   // 0.1 degree C
  uint8_t humidity; // %
};

void data_log_init();

// Call with every new sensor reading.
void data_log_add_reading(float co2, float temperature, float humidity);
// Call often.
void data_log_update();
// Call before a restart: saves the readings still waiting for it.
void data_log_save();

// How many readings there are, also those waiting to be saved
size_t data_log_count();
// Only those waiting
int data_log_waiting();
// False: there is no place for them in flash
bool data_log_has_flash();

// Calls the function for every reading, from the oldest one, until it returns false.
// Readings without a known time are skipped. With "since" (a minute) most of the
// older readings are left out, which is much faster than reading all of them.
typedef bool (*LogCallback)(const LogEntry &entry, void *context);
void data_log_for_each(LogCallback callback, void *context, uint32_t since = 0);
