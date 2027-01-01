// Saved readings in a simulated flash: bits change only from 1 to 0, and the power can go off after any byte
#include "data_log.cpp"
void message(const String &) {}
#include <random>
#include <map>
static time_t WALL0 = 0; // wall clock at power-up, 0 = time not known
time_t time(time_t *p) {
  time_t t = (WALL0 ? WALL0 : 0) + UP_US / 1000000;
  if (p) *p = t;
  return t;
}
void boot() {
  UP_US = 0;
  n_sectors = sector = sector_number = 0;
  slot = SLOTS;
  n_saved = 0;
  pending_first = n_pending = n_readings = 0;
  minute_start_s = 0;
  partition = nullptr;
  data_log_init();
}
void wipe() {
  std::fill(FLASH.begin(), FLASH.end(), 0xFF);
  BUDGET = -1;
  RULE = 0;
}
std::vector<LogEntry> all(uint32_t since = 0) {
  std::vector<LogEntry> v;
  data_log_for_each(
      [](const LogEntry &e, void *c) {
        ((std::vector<LogEntry> *)c)->push_back(e);
        return true;
      },
      &v, since);
  return v;
}
std::map<uint32_t, int> TRUE_;
int seq = 0;
#include <set>
std::set<uint32_t> FALSE_;
int C(int s) { return 400 + s % 9000; }
int TE(int s) { return s % 800 - 350; }
int H(int s) { return s % 101; }
// minutes with readings; value depends on a running number, so every reading can be recognised
void live(int minutes, bool remember = true) {
  for (int m = 0; m < minutes; m++) {
    int s = seq++;
    for (int i = 0; i < 12; i++) {
      UP_US += 5000000;
      if (i == 3 || i == 6 || i == 9) data_log_add_reading(C(s) + (i - 6) * 10, TE(s) / 10.f, H(s));
      if (i == 11) {
        if (remember && WALL0) TRUE_[time(0) / 60] = s;
      }
      data_log_update();
    }
  }
}
bool same(const LogEntry &e, int s) { return e.co2 == C(s) && e.temp10 == TE(s) && e.humidity == H(s); }
// every returned reading must be a real one with the right minute, in order
bool honest(const std::vector<LogEntry> &v, size_t *n = 0) {
  uint32_t last = 0;
  for (auto &e : v) {
    bool f = false;
    for (int d = -1; d <= 1; d++) {
      auto i = TRUE_.find(e.minute + d);
      if (i != TRUE_.end() && same(e, i->second)) f = true;
    }
    if (!f || e.minute < last) {
      printf("  minute %u co2 %d last %u\n", e.minute, e.co2, last);
      return false;
    }
    last = e.minute;
  }
  if (n) *n = v.size();
  return true;
}
int main() {
  const time_t T0 = 1798761600 + 77;
  char n[160];
  size_t k;
  int bad = 0;
  for (int c : {1, 400, 16383, 16384, 40000})
    for (int t = -500; t <= 1700; t += 1)
      for (int h : {0, 50, 100, 130}) {
        LogEntry e = unpack(7, pack(c, t / 10.f, h));
        if (e.co2 != std::min(c, 16383) || e.temp10 != std::max(-400, std::min(t, 1647)) || e.humidity != std::min(h, 100)) bad++;
      }
  ok("packing and limits of values", !bad);
  bad = 0;
  {
    uint32_t v = pack(1234, 21.5, 45), m = 1051200;
    uint8_t c = checksum(m, v);
    for (int a = 0; a < 56; a++)
      for (int b = a; b < 56; b++) {
        uint32_t m2 = m, v2 = v;
        (a < 32 ? v2 : m2) ^= 1u << (a % 32);
        if (b != a) (b < 32 ? v2 : m2) ^= 1u << (b % 32);
        if (checksum(m2, v2) == c) bad++;
      }
  }
  ok("checksum finds every error of 1 or 2 bits", !bad);
  WALL0 = T0;
  boot();
  ok("empty flash", all().empty() && data_log_count() == 0);
  live(9);
  ok("9 readings wait, none in flash", n_saved == 0 && all().size() == 9);
  live(1);
  ok("10 saved together", n_saved == 10 && n_pending == 0);
  live(1234);
  auto v = all();
  ok("all readings back, right minutes and values", v.size() == 1244 && honest(v));
  live(7);
  WALL0 = time(0) + 20;
  boot();
  v = all();
  ok("plug pulled: only the last unsaved ones (up to 9) are lost", v.size() == 1250 && honest(v) && data_log_count() == 1250);
  live(5);
  data_log_save();
  WALL0 = time(0) + 20;
  boot();
  ok("planned restart loses nothing", all().size() == 1255 && honest(all()));
  // full last sector at start
  wipe();
  TRUE_.clear();
  WALL0 = T0;
  boot();
  live(520);
  while (slot < SLOTS) live(10);
  snprintf(n, 160, "restart with a full sector (slot %u)", slot);
  size_t before = all().size();
  data_log_save();
  before = all().size();
  WALL0 = time(0) + 20;
  boot();
  live(30);
  v = all();
  ok(n, v.size() == before + 30 && honest(v) && RULE == 0);
  // ring
  wipe();
  TRUE_.clear();
  WALL0 = T0;
  boot();
  int er = ERASES;
  live(100000);
  v = all();
  snprintf(n, 160, "69 days of readings: %zu kept = %.1f days, %u sectors, %d erases", v.size(), v.size() / 1440., n_sectors,
           ERASES - er);
  ok(n, honest(v) && v.size() >= 30 * 1440 && RULE == 0);
  ok("no gaps in them", v.back().minute - v.front().minute + 1 == v.size());
  snprintf(n, 160, "number of readings after overwriting: says %zu, there are %zu", data_log_count(), v.size());
  ok(n, data_log_count() == v.size());
  WALL0 = time(0) + 20;
  boot();
  data_log_save();
  v = all();
  snprintf(n, 160, "the same after a restart: says %zu, there are %zu", data_log_count(), v.size());
  ok(n, data_log_count() == v.size());
  bad = 0;
  uint32_t end = time(0) / 60;
  for (int ago : {0, 1, 100, 510, 511, 512, 1440, 2880, 10080, 20000, 43200, 44000, 90000}) {
    auto w = all(end - ago);
    size_t want = 0, got = 0;
    for (auto &e : v) want += e.minute >= end - ago;
    for (auto &e : w) got += e.minute >= end - ago;
    if (want != got || !honest(w) || w.size() > want + 2 * 511) bad++;
  }
  ok("only newer than: nothing missing, little too much", !bad);
  // no time
  wipe();
  TRUE_.clear();
  WALL0 = 0;
  boot();
  int s0 = seq;
  live(300, false);
  ok("time not known: nothing written, nothing shown", n_saved == 0 && all().empty() && data_log_count() == 300);
  WALL0 = T0;
  for (int i = 0; i < 300; i++) TRUE_[(T0 + 60 * (i + 1)) / 60] = s0 + i;
  v = all();
  ok("time comes later: old readings get the right minutes", v.size() == 300 && honest(v));
  live(10);
  printf("  saved %zu, waiting %d\n", n_saved, n_pending);
  ok("... and are saved", n_saved == 301 && n_pending == 9 && all().size() == 310 && honest(all()));
  wipe();
  WALL0 = 0;
  boot();
  live(4000, false);
  ok("2 days at most without time", n_pending == 2880);
  HAS_PART = false;
  boot();
  WALL0 = T0;
  live(100);
  ok("no place in flash: kept in memory", all().size() == 100 && n_saved == 0);
  HAS_PART = true;
  // power cuts at a random byte, 4000 times, also near the change of a sector and after the ring is full
  std::mt19937 g(3);
  wipe();
  TRUE_.clear();
  WALL0 = T0;
  boot();
  live(44500);
  int cuts = 0, wrong = 0, lost = 0;
  size_t maxlost = 0;
  for (int i = 0; i < 4000; i++) {
    size_t b = all(time(0) / 60 - 1000).size();
    (void)b;
    BUDGET = 1 + g() % (i % 3 ? 170 : 4300);
    uint32_t lastsaved = 0;
    try {
      for (int j = 0; j < 60; j++) {
        live(10);
        lastsaved = time(0) / 60;
      }
    } catch (PowerCut &) {
      cuts++;
      TRUE_[time(0) / 60] = seq - 1;
    }
    BUDGET = -1;
    WALL0 = time(0) + 30;
    boot();
    v = all(time(0) / 60 - 700);
    if (!honest(v)) {
      wrong++;
    }
    for (auto &e : v) {
      bool f = false;
      for (int d = -1; d <= 1; d++) {
        auto q = TRUE_.find(e.minute + d);
        if (q != TRUE_.end() && same(e, q->second)) f = true;
      }
      if (!f) FALSE_.insert(e.minute);
    }
    uint32_t newest = v.empty() ? 0 : v.back().minute;
    if (lastsaved && newest + 1 < lastsaved) {
      lost++;
      maxlost = std::max<size_t>(maxlost, lastsaved - newest);
    }
  }
  printf("  different false readings: %zu\n", FALSE_.size());
  v = all();
  snprintf(n, 160,
           "%d power cuts while writing: %zu false readings (the 8-bit checksum lets 1 in 256 through), saved ones lost %d times",
           cuts, FALSE_.size(), lost);
  ok(n, cuts > 3000 && FALSE_.size() <= (size_t)cuts / 128 && !lost);
  snprintf(n, 160, "... flash rule (only 1 to 0) broken %d times", RULE);
  ok(n, RULE == 0);
  snprintf(n, 160, "... count says %zu, there are %zu", data_log_count(), v.size());
  printf("  %s\n", n);
  // random damage
  for (int i = 0; i < 3000; i++) FLASH[g() % (86 * 4096)] ^= 1 << (g() % 8);
  boot();
  v = all();
  size_t h = 0;
  for (auto &e : v) {
    for (int d = -1; d <= 1; d++) {
      auto q = TRUE_.find(e.minute + d);
      if (q != TRUE_.end() && same(e, q->second)) {
        h++;
        break;
      }
    }
  }
  snprintf(n, 160, "3000 damaged bits: %zu readings left, %zu false", v.size(), v.size() - h);
  ok(n, v.size() > 30000 && v.size() - h <= 12);
  for (auto &b : FLASH) b = g();
  boot();
  v = all();
  live(20);
  snprintf(n, 160, "flash full of random data: %zu readings, %zu after 20 minutes", v.size(), all().size());
  ok(n, v.size() < 50 && all().size() >= 20);
  boot();
  WALL0 = T0;
  wipe();
  boot();
  data_log_add_reading(NAN, 20, 50);
  data_log_add_reading(0, 20, 50);
  ok("starting sensor is ignored", n_readings == 0);
  return done();
}
