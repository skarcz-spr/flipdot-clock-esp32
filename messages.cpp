#include "messages.hpp"

#include <esp_attr.h>
#include <esp_timer.h>
#include <mutex>
#include <string.h>

#include "config.hpp"
#include "web_page.hpp"

struct Message {
  uint32_t number; // counted from 1, also decides about the place
  uint32_t at_s;
  uint32_t times;
  char text[MESSAGE_LENGTH + 1];
  uint32_t check;
};

// Not cleared at the start. After power-up it holds anything, the checksum tells.
static __NOINIT_ATTR Message kept[MESSAGES_KEPT];
static uint32_t last = 0;
static std::mutex lock;

static uint32_t checksum(const Message &m) {
  uint32_t sum = 2166136261u;
  const uint8_t *bytes = (const uint8_t *)&m;
  for (size_t i = 0; i < offsetof(Message, check); i += 1) sum = (sum ^ bytes[i]) * 16777619u;
  return sum;
}

static bool is_good(uint32_t place) {
  const Message &m = kept[place];
  return m.number != 0 && m.number % MESSAGES_KEPT == place && m.check == checksum(m);
}

void messages_init() {
  last = 0;
  for (uint32_t i = 0; i < MESSAGES_KEPT; i += 1) {
    if (is_good(i)) last = std::max(last, kept[i].number);
    else memset(&kept[i], 0, sizeof(Message));
  }
}

void message(const String &text) {
  Serial.println(text);

  uint32_t now_s = esp_timer_get_time() / 1000000;
  std::lock_guard<std::mutex> guard(lock);
  Message &newest = kept[last % MESSAGES_KEPT];
  if (last != 0 && strncmp(newest.text, text.c_str(), MESSAGE_LENGTH) == 0) {
    newest.at_s = now_s;
    newest.times += 1;
    newest.check = checksum(newest);
    return;
  }
  last += 1;
  Message &m = kept[last % MESSAGES_KEPT];
  memset(&m, 0, sizeof(m));
  m.number = last;
  m.at_s = now_s;
  m.times = 1;
  strncpy(m.text, text.c_str(), MESSAGE_LENGTH);
  m.check = checksum(m);
}

uint32_t messages_last() {
  std::lock_guard<std::mutex> guard(lock);
  return last;
}

void messages_add_json(String &out, uint32_t first) {
  out += '[';
  bool empty = true;
  uint32_t newest = messages_last();
  if (first == 0) first = 1;
  if (newest >= MESSAGES_KEPT && first <= newest - MESSAGES_KEPT) first = newest - MESSAGES_KEPT + 1;
  for (uint32_t number = first; number <= newest; number += 1) {
    Message m;
    {
      std::lock_guard<std::mutex> guard(lock);
      m = kept[number % MESSAGES_KEPT];
    }
    if (m.number != number) continue; // damaged by the restart
    char start[48];
    snprintf(start, sizeof(start), "%s[%lu,%lu,%lu,", empty ? "" : ",", (unsigned long)m.number, (unsigned long)m.at_s, (unsigned long)m.times);
    out += start;
    web_add_json_text(out, m.text);
    out += ']';
    empty = false;
  }
  out += ']';
}
