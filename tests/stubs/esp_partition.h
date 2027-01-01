#pragma once
#include <vector>
#include "Arduino.h"
typedef int esp_err_t;
#define ESP_OK 0
enum { ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS };
struct esp_partition_t {
  uint32_t size;
  const char *label = "";
};
inline esp_partition_t PART = {0x160000};
inline bool HAS_PART = true;
inline std::vector<uint8_t> FLASH(0x160000, 0xFF);
inline long BUDGET = -1; // bytes until the power goes off, -1 = never
inline int RULE = 0, ERASES = 0;
struct PowerCut {};
inline const esp_partition_t *esp_partition_find_first(int, int, const char *) { return HAS_PART ? &PART : nullptr; }
inline int esp_partition_read(const esp_partition_t *p, size_t a, void *d, size_t n) {
  if (a + n > p->size) return 1;
  memcpy(d, &FLASH[a], n);
  return 0;
}
inline int esp_partition_write(const esp_partition_t *p, size_t a, const void *s, size_t n) {
  if (a + n > p->size) return 1;
  for (size_t i = 0; i < n; i++) {
    if (BUDGET == 0) throw PowerCut();
    if (BUDGET > 0) BUDGET--;
    uint8_t v = ((const uint8_t *)s)[i];
    if ((FLASH[a + i] & v) != v) RULE++;
    FLASH[a + i] &= v;
  }
  return 0;
}
inline int esp_partition_erase_range(const esp_partition_t *p, size_t a, size_t n) {
  if (a % 4096 || n % 4096 || a + n > p->size) return 1;
  ERASES++;
  if (BUDGET == 0) throw PowerCut();
  if (BUDGET > 0) BUDGET--;
  memset(&FLASH[a], 0xFF, n);
  return 0;
}
