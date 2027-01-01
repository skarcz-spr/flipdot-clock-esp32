// Time sentences from GPS: right ones, damaged ones and random characters
#include "gps_interface.cpp"
#include <unistd.h>
#include <random>
#include <memory>
bool show_log() { return false; }
// exactly what on_gps_uart_rx() does with a line: -1 = the clock is not set
static const time_t NO = -1;
struct R {
  time_t t;
  bool fix, zda, valid;
};
R feed(const std::string &l) {
  std::unique_ptr<char[]> b(new char[l.size() + 1]);
  memcpy(b.get(), l.c_str(), l.size() + 1);
  // like a used stack on the clock: fields that are not filled in hold anything
  GPSTimeUpdateData d = parse_gps_message(b.get(), l.size() + 1);
  R r{NO, d.got_fix, d.is_gpzda, d.time_data_valid};
  if (d.is_gpzda && d.time_data_valid && d.got_fix) {
    r.t = my_timegm(&d.utc_timeinfo);
    if (r.t == NO) r.t = -2;
  }
  return r;
}
std::string cs(const std::string &b) {
  uint8_t s = 0;
  for (char c : b) s ^= c;
  char t[8];
  snprintf(t, 8, "*%02X\r", s);
  return "$" + b + t;
}
int main() {
  alarm(100);
  setenv("TZ", "STD-1DST-2,M3.5.0/2,M10.5.0/3", 1);
  tzset();
  std::mt19937 g(1);
  ok("sentence from the documentation of u-blox", feed(cs("GPZDA,082710.00,16,09,2026,00,00")).t == 1789547230);
  int bad = 0;
  const char *frac[] = {"", ".0", ".00", ".000", ".123456789"};
  const char *tz[] = {"00,00", "-05,00", "05,30", "-03,-30", ",", "13,00", "-13,00"};
  for (int i = 0; i < 300000; i++) {
    time_t t = 1735689600 + g() % (74ull * 365 * 86400);
    tm u;
    gmtime_r(&t, &u);
    char b[99];
    snprintf(b, 99, "%s,%02d%02d%02d%s,%02d,%02d,%04d,%s", i % 2 ? "GPZDA" : "GNZDA", u.tm_hour, u.tm_min, u.tm_sec,
             frac[g() % 5], u.tm_mday, u.tm_mon + 1, u.tm_year + 1900, tz[g() % 7]);
    if (feed(cs(b)).t != t) {
      if (!bad) printf("  first: %s\n", b);
      bad++;
    }
  }
  ok("300000 random moments 2025-2098, both kinds, 5 forms of seconds, 7 zones", bad == 0);
  ok("time zone of the clock stays after reading GPS", !strcmp(getenv("TZ"), "STD-1DST-2,M3.5.0/2,M10.5.0/3"));
  std::string good = cs("GPZDA,082710.00,16,09,2026,00,00");
  time_t gt = feed(good).t;
  bad = 0;
  for (size_t i = 0; i < good.size(); i++)
    for (int c = 1; c < 256; c++) {
      std::string l = good;
      l[i] = c;
      time_t t = feed(l).t;
      if (t != NO && t != gt) bad++;
    }
  ok("every change of one character: never a wrong time", bad == 0);
  bad = 0;
  for (size_t n = 0; n < good.size() - 1; n++)
    if (feed(good.substr(0, n)).t != NO) bad++;
  ok("cut off at every place: not accepted", bad == 0);
  ok("without checksum", feed("$GPZDA,082710.00,16,09,2026,00,00\r").t == NO);
  ok("two sentences glued together", feed(good.substr(0, 20) + good).t == NO);
  for (const char *b : {"GPZDA,,,,,00,00", "GPZDA,,,,,,", "GPZDA,082710.00,,,,00,00", "GPZDA,000010.00,06,01,1980,00,00",
                        "GPZDA,000010.00,22,08,1999,00,00"}) {
    R r = feed(cs(b));
    ok((std::string("no signal: ") + b).c_str(), r.t == NO && !r.fix);
  }
  ok("other sentences are not ZDA", !feed(cs("GPRMC,082710.00,A,5003.9,N,01955.2,E,0.0,,160926,,,A")).zda);
  // damaged contents with a correct checksum
  for (const char *b : {"GPZDA,250000.00,16,09,2026,00,00",
                        "GPZDA,126100.00,16,09,2026,00,00",
                        "GPZDA,120099.00,16,09,2026,00,00",
                        "GPZDA,120000.00,32,09,2026,00,00",
                        "GPZDA,120000.00,16,13,2026,00,00",
                        "GPZDA,120000.00,31,02,2026,00,00",
                        "GPZDA,120000.00,16,09,2026,14,00",
                        "GPZDA,120000.00,16,09,2026,00,61",
                        "GPZDA,120000.00,16,09,2026,00,00,1",
                        "GPZDA,120000.00,16",
                        "GPZDA,120000.00,16,09,2026",
                        "GPZDA",
                        "GPZDAX,1",
                        "GPZDA,-10000.00,16,09,2026,00,00",
                        "GPZDA,1200,16,09,2026,00,00",
                        "GPZDA,120000.00,1,9,2026,00,00",
                        "GPZDA,120000.00,-16,09,2026,00,00",
                        "GPZDA,120000.00,16,-09,2026,00,00",
                        "GPZDA,120000.00,16,09,-2026,00,00",
                        "GPZDA,12-3000.00,16,09,2026,00,00"}) {
    R r = feed(cs(b));
    tm u;
    gmtime_r(&r.t, &u);
    char n[200];
    if (r.t == NO)
      snprintf(n, 200, "rejected: %s", b);
    else
      snprintf(n, 200, "rejected: %s  -> THE CLOCK IS SET TO year %ld, %02d-%02d %02d:%02d:%02d", b, u.tm_year + 1900L,
               u.tm_mon + 1, u.tm_mday, u.tm_hour, u.tm_min, u.tm_sec);
    ok(n, r.t == NO);
  }
  ok("29 Feb 2028 accepted", feed(cs("GPZDA,120000.00,29,02,2028,00,00")).t == 1835438400);
  ok("29 Feb 2027 rejected", feed(cs("GPZDA,120000.00,29,02,2027,00,00")).t == NO);
  ok("31 Apr rejected", feed(cs("GPZDA,120000.00,31,04,2027,00,00")).t == NO);
  ok("leap second 23:59:60 accepted", feed(cs("GPZDA,235960.00,31,12,2026,00,00")).t == 1798761600);
  ok("rejected one still counts as ZDA, without a valid time",
     feed(cs("GPZDA,250000.00,16,09,2026,00,00")).zda && !feed(cs("GPZDA,250000.00,16,09,2026,00,00")).valid);
  {
    int b = 0;
    for (time_t t = 0; t < 7258118400; t += 86400 - 7) {
      tm u;
      gmtime_r(&t, &u);
      if (my_timegm(&u) != t) b++;
    }
    ok("conversion of time, every day 1970-2199", !b);
  }
  const char al[] = "0123456789,,,,..-*$GPZDAN\r";
  for (int i = 0; i < 600000; i++) {
    std::string b = i % 3 ? "GPZDA," : "";
    int n = g() % 45;
    while (n--) b += al[g() % 26];
    feed(i % 2 ? cs(b) : "$" + b);
  }
  ok("600000 random lines: no endless loop and no reading outside the buffer", true);
  return done();
}
