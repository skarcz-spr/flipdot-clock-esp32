// GPS sets the time in another task. The local time must be right also at that moment.
#include "util.h"
#include <thread>
#include <atomic>
bool show_log() { return false; }
int main() {
  setenv("TZ", "STD-1DST-2,M3.5.0/2,M10.5.0/3", 1);
  tzset();
  std::atomic<bool> stop{false};
  long calls = 0, wrong = 0, gps = 0;
  std::thread t([&] {
    while (!stop) {
      tm u{};
      u.tm_year = 127;
      u.tm_mday = 1;
      u.tm_hour = 12;
      my_timegm(&u);
      gps++;
      std::this_thread::sleep_for(std::chrono::microseconds(200));
    }
  });
  time_t w = 1798804800;
  auto e = std::chrono::steady_clock::now() + std::chrono::seconds(4);
  while (std::chrono::steady_clock::now() < e) {
    tm l;
    localtime_r(&w, &l);
    calls++;
    if (l.tm_hour != 13) wrong++;
  }
  stop = true;
  t.join();
  char n[120];
  snprintf(n, 120, "%ld GPS times, %ld local times asked, %ld with a wrong hour", gps, calls, wrong);
  ok(n, gps > 1000 && calls > 100000 && !wrong);
  return done();
}
