#pragma once
#include "esp_partition.h"
#include <string>
// two places for programs; "esp_ota_end" accepts a program that begins with E9, like the real one
struct OtaT {
  std::string got;
  bool open = false;
  int aborts = 0, confirmed = 0;
  bool boot_new = false;
  bool pending = false;
};
inline OtaT OTA;
struct esp_partition_t2 : esp_partition_t {};
typedef int esp_ota_handle_t;
enum esp_ota_img_states_t { ESP_OTA_IMG_VALID, ESP_OTA_IMG_PENDING_VERIFY };
#define OTA_WITH_SEQUENTIAL_WRITES 1
inline esp_partition_t P0 = {1310720, "app0"}, P1 = {1310720, "app1"};
inline const esp_partition_t *esp_ota_get_running_partition() { return &P0; }
inline const esp_partition_t *esp_ota_get_next_update_partition(const esp_partition_t *) { return &P1; }
inline int esp_ota_begin(const esp_partition_t *, int, int *) {
  OTA.got = "";
  OTA.open = true;
  return 0;
}
inline int esp_ota_write(int, const void *b, size_t n) {
  if (!OTA.open) abort();
  OTA.got.append((const char *)b, n);
  return 0;
}
inline int esp_ota_end(int) {
  OTA.open = false;
  return (uint8_t)OTA.got[0] == 0xE9 ? 0 : 1;
}
inline int esp_ota_abort(int) {
  OTA.open = false;
  OTA.aborts++;
  return 0;
}
inline int esp_ota_set_boot_partition(const esp_partition_t *) {
  OTA.boot_new = true;
  return 0;
}
inline int esp_ota_get_state_partition(const esp_partition_t *, esp_ota_img_states_t *s) {
  *s = OTA.pending ? ESP_OTA_IMG_PENDING_VERIFY : ESP_OTA_IMG_VALID;
  return 0;
}
inline int esp_ota_mark_app_valid_cancel_rollback() {
  OTA.confirmed++;
  OTA.pending = false;
  return 0;
}
