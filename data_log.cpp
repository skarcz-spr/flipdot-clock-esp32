#include "data_log.hpp"

#include <Arduino.h>
#include "config.hpp"
#include "messages.hpp"
#include <algorithm>
#include <esp_partition.h>
#include <esp_timer.h>
#include <math.h>
#include <time.h>

// The flash partition meant for files is used directly as a ring of sectors.
// A sector begins with a header, records follow. The highest number in the
// headers marks the sector being written now.

static const uint32_t SECTOR_SZ = 4096;
static const uint32_t MAGIC = 0x474F4C43; // "CLOG"
static const uint32_t BLANK = 0xFFFFFFFF;

struct Header {
  uint32_t magic;
  uint32_t number;
};
struct Record {
  uint32_t when;   // minutes since 2025 (24 bits), checksum (8 bits)
  uint32_t values; // co2 (14 bits), temperature (11 bits), humidity (7 bits)
};
static_assert(sizeof(Header) == sizeof(Record), "the header takes the place of one record");
static const uint32_t SLOTS = SECTOR_SZ / sizeof(Record); // slot 0 is the header

static const uint32_t MINUTE_2025 = 1735689600 / 60;

static const esp_partition_t *partition = nullptr;
static uint32_t n_sectors = 0;
static uint32_t sector = 0;        // being written
static uint32_t sector_number = 0; // 0 = nothing was ever written
static uint32_t slot = SLOTS;      // next free one
static size_t n_saved = 0;

// Readings wait here to be saved together, and until the time is known
struct Pending {
  uint32_t uptime_s;
  uint32_t values;
};
static const int MAX_PENDING = 2 * 24 * 60;
static const int SAVE_TOGETHER = 10;
static Pending pending[MAX_PENDING];
static int pending_first = 0;
static int n_pending = 0;

// Sensor readings from the current minute
static const int MAX_READINGS = 32;
static float minute_co2[MAX_READINGS];
static int n_readings = 0;
static float last_temperature = 0;
static float last_humidity = 0;
static uint32_t minute_start_s = 0;

static uint32_t uptime_s() { return esp_timer_get_time() / 1000000; }

static uint8_t checksum(uint32_t minute, uint32_t values) {
  uint8_t crc = 0x5A;
  uint64_t data = ((uint64_t)minute << 32) | values;
  for (int i = 0; i < 7; i += 1) {
    crc ^= data >> (8 * i);
    for (int bit = 0; bit < 8; bit += 1) crc = crc & 0x80 ? (crc << 1) ^ 0x07 : crc << 1;
  }
  return crc;
}

static uint32_t pack(float co2, float temperature, float humidity) {
  uint32_t c = constrain(lroundf(co2), 0L, 16383L);
  uint32_t t = constrain(lroundf(temperature * 10) + 400, 0L, 2047L);
  uint32_t h = constrain(lroundf(humidity), 0L, 100L);
  return c | t << 14 | h << 25;
}

static LogEntry unpack(uint32_t minute, uint32_t values) {
  LogEntry entry;
  entry.minute = minute;
  entry.co2 = values & 0x3FFF;
  entry.temp10 = (int)(values >> 14 & 0x7FF) - 400;
  entry.humidity = values >> 25;
  return entry;
}

static bool read_header(uint32_t index, Header &header) {
  return esp_partition_read(partition, index * SECTOR_SZ, &header, sizeof(header)) == ESP_OK &&
         header.magic == MAGIC && header.number != 0 && header.number != BLANK;
}

void data_log_init() {
  partition = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS, nullptr);
  if (partition == nullptr || partition->size < 2 * SECTOR_SZ) {
    partition = nullptr;
    message("[Log] No place in flash, readings are kept only until the power is off.");
    return;
  }
  // one sector is being written, and the next one has just been or will be erased
  n_sectors = std::min<uint32_t>(partition->size / SECTOR_SZ, DATA_LOG_DAYS * 24 * 60 / (SLOTS - 1) + 2);

  uint32_t n_used = 0;
  for (uint32_t i = 0; i < n_sectors; i += 1) {
    Header header;
    if (!read_header(i, header)) continue;
    n_used += 1;
    if (header.number > sector_number) {
      sector_number = header.number;
      sector = i;
    }
  }
  if (sector_number == 0) return;

  // the first free slot is after the last used one
  slot = 1;
  static Record records[64];
  for (uint32_t first = 0; first < SLOTS; first += 64) {
    if (esp_partition_read(partition, sector * SECTOR_SZ + first * sizeof(Record), records, sizeof(records)) != ESP_OK) break;
    for (uint32_t i = 0; i < 64; i += 1) {
      if (records[i].when != BLANK || records[i].values != BLANK) slot = first + i + 1;
    }
  }
  n_saved = (n_used - 1) * (SLOTS - 1) + slot - 1;
}

static bool next_sector() {
  uint32_t next = sector_number == 0 ? 0 : (sector + 1) % n_sectors;
  Header old;
  bool was_used = read_header(next, old);
  if (esp_partition_erase_range(partition, next * SECTOR_SZ, SECTOR_SZ) != ESP_OK) return false;
  if (was_used) n_saved -= std::min<size_t>(n_saved, SLOTS - 1);

  Header header = {MAGIC, sector_number + 1};
  // The magic number goes last: if the power goes off before it, the sector is not used,
  // and a half-written number cannot pass for the highest one
  uint32_t address = next * SECTOR_SZ;
  if (esp_partition_write(partition, address + offsetof(Header, number), &header.number, sizeof(header.number)) != ESP_OK) return false;
  if (esp_partition_write(partition, address, &header.magic, sizeof(header.magic)) != ESP_OK) return false;
  sector = next;
  sector_number += 1;
  slot = 1;
  return true;
}

// Current minute, or 0 if the time is not known
static uint32_t current_minute() {
  time_t now = time(nullptr);
  return now < 1735689600 ? 0 : now / 60;
}

static uint32_t minute_of(const Pending &reading, uint32_t now_minute, uint32_t now_s) {
  return now_minute - (now_s - reading.uptime_s + 30) / 60;
}

static void save_pending() {
  uint32_t now_minute = current_minute();
  if (partition == nullptr || now_minute == 0) return;
  uint32_t now_s = uptime_s();

  while (n_pending > 0) {
    if (slot >= SLOTS && !next_sector()) return;

    const Pending &reading = pending[pending_first];
    uint32_t minute = minute_of(reading, now_minute, now_s) - MINUTE_2025;
    if (minute < 0xFFFFFF) {
      Record record = {minute | (uint32_t)checksum(minute, reading.values) << 24, reading.values};
      esp_err_t result = esp_partition_write(partition, sector * SECTOR_SZ + slot * sizeof(Record), &record, sizeof(record));
      slot += 1;
      n_saved += 1;
      if (result != ESP_OK) return;
    }
    pending_first = (pending_first + 1) % MAX_PENDING;
    n_pending -= 1;
  }
}

void data_log_add_reading(float co2, float temperature, float humidity) {
  if (isnan(co2) || isnan(temperature) || isnan(humidity) || co2 <= 0) return; // the sensor is starting
  if (n_readings < MAX_READINGS) minute_co2[n_readings++] = co2;
  last_temperature = temperature;
  last_humidity = humidity;
}

void data_log_update() {
  uint32_t now_s = uptime_s();
  if (now_s - minute_start_s < 60) return;
  // keep the pace even if the call came a bit late
  minute_start_s = now_s - minute_start_s < 120 ? minute_start_s + 60 : now_s;
  if (n_readings == 0) return;

  std::sort(minute_co2, minute_co2 + n_readings);
  uint32_t values = pack(minute_co2[n_readings / 2], last_temperature, last_humidity);
  n_readings = 0;

  if (n_pending == MAX_PENDING) { // forget the oldest one
    pending_first = (pending_first + 1) % MAX_PENDING;
    n_pending -= 1;
  }
  pending[(pending_first + n_pending) % MAX_PENDING] = {now_s, values};
  n_pending += 1;

  if (n_pending >= SAVE_TOGETHER) save_pending();
}

void data_log_save() { save_pending(); }

size_t data_log_count() { return n_saved + n_pending; }
int data_log_waiting() { return n_pending; }
bool data_log_has_flash() { return partition != nullptr; }

// True if the whole sector is older: the next one begins before that minute
static bool sector_is_older(uint32_t index, uint32_t since) {
  if (since <= MINUTE_2025 || index == sector) return false;
  uint32_t next = (index + 1) % n_sectors;
  Header header;
  Record record;
  if (!read_header(next, header)) return false;
  if (esp_partition_read(partition, next * SECTOR_SZ + sizeof(Header), &record, sizeof(record)) != ESP_OK) return false;
  uint32_t minute = record.when & 0xFFFFFF;
  if (minute == 0xFFFFFF || record.when >> 24 != checksum(minute, record.values)) return false;
  return minute + MINUTE_2025 <= since;
}

void data_log_for_each(LogCallback callback, void *context, uint32_t since) {
  if (partition != nullptr && sector_number != 0) {
    static Record records[64];
    for (uint32_t i = 1; i <= n_sectors; i += 1) {
      uint32_t index = (sector + i) % n_sectors; // the current one is the last
      Header header;
      if (!read_header(index, header) || sector_is_older(index, since)) continue;

      for (uint32_t first = 0; first < SLOTS; first += 64) {
        if (esp_partition_read(partition, index * SECTOR_SZ + first * sizeof(Record), records, sizeof(records)) != ESP_OK) break;
        for (uint32_t k = first == 0 ? 1 : 0; k < 64; k += 1) {
          uint32_t minute = records[k].when & 0xFFFFFF;
          // empty, or damaged when the power went off
          if (minute == 0xFFFFFF || records[k].when >> 24 != checksum(minute, records[k].values)) continue;
          if (!callback(unpack(minute + MINUTE_2025, records[k].values), context)) return;
        }
      }
    }
  }

  uint32_t now_minute = current_minute();
  if (now_minute == 0) return;
  uint32_t now_s = uptime_s();
  for (int i = 0; i < n_pending; i += 1) {
    const Pending &reading = pending[(pending_first + i) % MAX_PENDING];
    if (!callback(unpack(minute_of(reading, now_minute, now_s), reading.values), context)) return;
  }
}
