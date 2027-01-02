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
  R r{NO, d.got_fix, d.is_time, d.time_data_valid};
  if (d.is_time && d.time_data_valid && d.got_fix) {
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
  ok("other sentences are not the time", !feed(cs("GPGGA,082710.00,5003.9,N,01955.2,E,1,05,1.0,200.0,M,40.0,M,,")).zda && !feed(cs("GPGLL,5003.9,N,01955.2,E,082710.00,A,A")).zda);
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
  // what is counted for the test page
  UP_US = 1000000;
  ok("GPS: nothing yet", gps_stats().sentences == 0 && gps_stats().last_time_ms == 0 && !*gps_stats().types && !*gps_stats().time_line);
  for (std::string b : {"GNRMC,1", "GNGGA,2", "GNRMC,3", "GNZDA,204507.00,01,01,2027,00,00"}) gps_count_line(cs(b).c_str());
  GpsStats st = gps_stats();
  ok("GPS: types and the last ZDA", st.sentences == 4 && st.damaged == 0 && !strcmp(st.types, "RMC, GGA, ZDA") && !strcmp(st.time_line, "$GNZDA,204507.00,01,01,2027,00,00*7B"));
  gps_count_line("$GPZDA,11*00\r");
  gps_count_line("\r");
  gps_count_line("");
  gps_count_line("$");
  gps_count_line("$GN\r");
  gps_count_line("\x91\xff garbage");
  st = gps_stats();
  ok("GPS: damaged and noise", st.sentences == 5 && st.damaged == 1 && st.noise == 3 && !strcmp(st.time_line, "$GNZDA,204507.00,01,01,2027,00,00*7B"));
  for (int i = 0; i < 20; i++) gps_count_line(cs(std::string("GNX") + char('A' + i) + "Z,1").c_str());
  ok("GPS: more types than places", strlen(gps_stats().types) < sizeof(st.types));
  gps_count_line(cs("GNZDA," + std::string(900, '1')).c_str());
  ok("GPS: long line cut", strlen(gps_stats().time_line) == sizeof(st.time_line) - 1);
  UP_US += 11000000;
  ok("GPS: types disappear after 10 s", !*gps_stats().types && gps_stats().last_time_ms == 1000);

  // RMC in place of ZDA. No ZDA has come for 11 seconds.
  auto rmc = [&](const char *time, const char *status, const char *date) {
    return cs(std::string("GPRMC,") + time + "," + status + ",5003.96521,N,01955.21843,E,0.012,77.52," + date + ",,,A");
  };
  std::string r1 = rmc("082710.00", "A", "160926");
  ok("RMC: the same moment as from ZDA", feed(r1).t == 1789547230 && feed(r1).fix);
  gps_count_line(r1.c_str());
  ok("RMC: no position on the page", !strcmp(gps_stats().time_line, "$GPRMC,082710.00,A,...,160926") && gps_stats().last_time_ms == millis());
  bad = 0;
  for (int i = 0; i < 300000; i++) {
    time_t t = 1735689600 + g() % (54ull * 365 * 86400);
    tm u;
    gmtime_r(&t, &u);
    char b[20], c[20];
    snprintf(b, 20, "%02d%02d%02d%s", u.tm_hour, u.tm_min, u.tm_sec, frac[g() % 5]);
    snprintf(c, 20, "%02d%02d%02d", u.tm_mday, u.tm_mon + 1, u.tm_year % 100);
    if (feed(rmc(b, "A", c)).t != t) bad++;
  }
  ok("RMC: 300000 random moments 2025-2078", bad == 0);
  bad = 0;
  for (size_t i = 0; i < r1.size(); i++)
    for (int c = 1; c < 256; c++) {
      std::string l = r1;
      l[i] = c;
      time_t t = feed(l).t;
      if (t != NO && t != 1789547230) bad++;
    }
  for (size_t n = 0; n < r1.size() - 1; n++)
    if (feed(r1.substr(0, n)).t != NO) bad++;
  ok("RMC: changed or cut off is never a wrong time", bad == 0);
  for (std::string l : {rmc("082710.00", "V", "160926"), rmc("", "V", ""), rmc("082710.00", "A", ""), rmc("000010.00", "A", "060180"), rmc("000010.00", "A", "060120"), cs("GPRMC,,V,,,,,,,,,,N")})
    ok(("RMC no signal: " + l.substr(0, l.size() - 1)).c_str(), feed(l).t == NO && feed(l).zda && !feed(l).fix);
  for (std::string l : {rmc("240000", "A", "160926"), rmc("126100", "A", "160926"), rmc("0827", "A", "160926"), rmc("082710x", "A", "160926"), rmc("082710", "A", "1609"), rmc("082710", "A", "1609261"), rmc("082710", "A", "310226"), rmc("082710", "A", "001126"), rmc("082710", "A", "161326"), rmc("082710", "X", "160926"), cs("GPRMC,082710,A"), cs("GPRMC"), cs("GPRMC,"), std::string("$GPRMC,082710.00,A,1,N,2,E,0,0,160926,,,A\r")})
    ok(("RMC rejected: " + l.substr(0, l.size() - 1)).c_str(), feed(l).t == NO);
  gps_count_line(cs("GNZDA,204507.00,01,01,2027,00,00").c_str());
  gps_count_line(r1.c_str());
  ok("RMC: not used when ZDA comes", !feed(r1).zda && !strncmp(gps_stats().time_line, "$GNZDA", 6));
  UP_US += 11000000;
  ok("RMC: used again 10 s after the last ZDA", feed(r1).t == 1789547230);

  for (int i = 0; i < 300000; i++) {
    std::string r(random() % 100, 0);
    for (char &c : r) c = random() % 4 ? "$GNZDARMC,*0\r"[random() % 13] : 1 + random() % 255;
    gps_count_line(r.c_str());
  }
  ok("GPS: 300000 random lines", gps_stats().sentences > 25);
  return done();
}
