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
  bool fix, rmc, valid;
};
R feed(const std::string &l) {
  std::unique_ptr<char[]> b(new char[l.size() + 1]);
  memcpy(b.get(), l.c_str(), l.size() + 1);
  // like a used stack on the clock: fields that are not filled in hold anything
  GPSTimeUpdateData d = parse_gps_message(b.get());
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
// RMC with the time, the status and the date, the position is in the middle
std::string rmc(const char *time, const char *status, const char *date, const char *who = "GP") {
  return cs(std::string(who) + "RMC," + time + "," + status + ",5003.96521,N,01955.21843,E,0.012,77.52," + date + ",,,A");
}
int main() {
  alarm(100);
  setenv("TZ", "STD-1DST-2,M3.5.0/2,M10.5.0/3", 1);
  tzset();
  std::mt19937 g(1);
  // from the documentation of u-blox
  ok("sentence from the documentation of u-blox", feed(cs("GPRMC,083559.00,A,4717.11437,N,00833.91522,E,0.004,77.52,091202,,,A")).rmc);
  int bad = 0;
  const char *frac[] = {"", ".0", ".00", ".000", ".123456789"};
  for (int i = 0; i < 300000; i++) {
    time_t t = 1735689600 + g() % (54ull * 365 * 86400);
    tm u;
    gmtime_r(&t, &u);
    char b[20], c[20];
    snprintf(b, 20, "%02d%02d%02d%s", u.tm_hour, u.tm_min, u.tm_sec, frac[g() % 5]);
    snprintf(c, 20, "%02d%02d%02d", u.tm_mday, u.tm_mon + 1, u.tm_year % 100);
    if (feed(rmc(b, "A", c, i % 2 ? "GP" : "GN")).t != t) bad++;
  }
  ok("300000 random moments 2025-2078, both kinds, 5 forms of seconds", bad == 0);
  ok("time zone of the clock stays after reading GPS", !strcmp(getenv("TZ"), "STD-1DST-2,M3.5.0/2,M10.5.0/3"));
  std::string good = rmc("082710.00", "A", "160926");
  time_t gt = feed(good).t;
  ok("the right moment", gt == 1789547230 && feed(good).fix);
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
  ok("without checksum", feed(good.substr(0, good.size() - 4) + "\r").t == NO);
  ok("two sentences glued together", feed(good.substr(0, 20) + good).t == NO);
  for (std::string l : {rmc("082710.00", "V", "160926"), rmc("", "V", ""), rmc("082710.00", "A", ""), rmc("000010.00", "A", "060180"),
                        rmc("000010.00", "A", "060120"), rmc("000010.00", "A", "220899"), cs("GPRMC,,V,,,,,,,,,,N")})
    ok(("no signal: " + l.substr(0, l.size() - 1)).c_str(), feed(l).t == NO && feed(l).rmc && !feed(l).fix);
  ok("other sentences are not the time", !feed(cs("GPGGA,082710.00,5003.9,N,01955.2,E,1,05,1.0,200.0,M,40.0,M,,")).rmc && !feed(cs("GPGLL,5003.9,N,01955.2,E,082710.00,A,A")).rmc);
  ok("ZDA is not read", !feed(cs("GPZDA,082710.00,16,09,2026,00,00")).rmc && !feed(cs("GNZDA,082710.00,16,09,2026,00,00")).rmc);
  // damaged contents with a correct checksum
  for (std::string l : {rmc("250000.00", "A", "160926"), rmc("240000", "A", "160926"), rmc("126100.00", "A", "160926"), rmc("120099.00", "A", "160926"),
                        rmc("0827", "A", "160926"), rmc("082710x", "A", "160926"), rmc("-10000.00", "A", "160926"), rmc("12-300.00", "A", "160926"),
                        rmc("082710", "A", "320926"), rmc("082710", "A", "310226"), rmc("082710", "A", "001126"), rmc("082710", "A", "161326"),
                        rmc("082710", "A", "160026"), rmc("082710", "A", "1609"), rmc("082710", "A", "1609261"), rmc("082710", "A", "-60926"),
                        rmc("082710", "A", "16-926"), rmc("082710", "A", "1609-6"), rmc("082710", "X", "160926"), rmc("082710", "", "160926"),
                        rmc("082710", "AA", "160926"), cs("GPRMC,082710,A"), cs("GPRMC"), cs("GPRMC,"), cs("GPRMCX,1")})
    ok(("rejected: " + l.substr(0, l.size() - 1)).c_str(), feed(l).t == NO);
  ok("29 Feb 2028 accepted", feed(rmc("120000.00", "A", "290228")).t == 1835438400);
  ok("29 Feb 2027 rejected", feed(rmc("120000.00", "A", "290227")).t == NO);
  ok("31 Apr rejected", feed(rmc("120000.00", "A", "310427")).t == NO);
  ok("leap second 23:59:60 accepted", feed(rmc("235960.00", "A", "311226")).t == 1798761600);
  ok("rejected one still counts as RMC, without a valid time",
     feed(rmc("250000.00", "A", "160926")).rmc && !feed(rmc("250000.00", "A", "160926")).valid);
  {
    int b = 0;
    for (time_t t = 0; t < 7258118400; t += 86400 - 7) {
      tm u;
      gmtime_r(&t, &u);
      if (my_timegm(&u) != t) b++;
    }
    ok("conversion of time, every day 1970-2199", !b);
  }
  const char al[] = "0123456789,,,,..-*$GPRMCA\r";
  for (int i = 0; i < 600000; i++) {
    std::string b = i % 3 ? "GPRMC," : "";
    int n = g() % 45;
    while (n--) b += al[g() % 26];
    feed(i % 2 ? cs(b) : "$" + b);
  }
  ok("600000 random lines: no endless loop and no reading outside the buffer", true);
  // what is counted for the test page
  UP_US = 1000000;
  ok("GPS: nothing yet", gps_stats().sentences == 0 && gps_stats().last_time_ms == 0 && !*gps_stats().types && !*gps_stats().time_line);
  for (const char *b : {"GNVTG,1", "GNGGA,2", "GNVTG,3"}) gps_count_line(cs(b).c_str());
  gps_count_line(rmc("204507.00", "A", "010127").c_str());
  GpsStats st = gps_stats();
  ok("GPS: types and the last RMC, without the position", st.sentences == 4 && st.damaged == 0 && !strcmp(st.types, "VTG, GGA, RMC") && !strcmp(st.time_line, "$GPRMC,204507.00,A,...,010127"));
  gps_count_line("$GPRMC,11*00\r");
  gps_count_line("\r");
  gps_count_line("");
  gps_count_line("$");
  gps_count_line("$GN\r");
  gps_count_line("\x91\xff garbage");
  st = gps_stats();
  ok("GPS: damaged and noise", st.sentences == 5 && st.damaged == 1 && st.noise == 3 && !strcmp(st.time_line, "$GPRMC,204507.00,A,...,010127"));
  for (int i = 0; i < 20; i++) gps_count_line(cs(std::string("GNX") + char('A' + i) + "Z,1").c_str());
  ok("GPS: more types than places", strlen(gps_stats().types) < sizeof(st.types));
  gps_count_line(rmc(std::string(900, '1').c_str(), "A", std::string(900, '2').c_str()).c_str());
  ok("GPS: long line cut", strlen(gps_stats().time_line) < 50);
  gps_count_line(cs("GNZDA,204507.00,01,01,2027,00,00").c_str());
  ok("GPS: ZDA is not shown as the time", !strncmp(gps_stats().time_line, "$GPRMC", 6));
  UP_US += 11000000;
  ok("GPS: types disappear after 10 s", !*gps_stats().types && gps_stats().last_time_ms == 1000);

  for (int i = 0; i < 300000; i++) {
    std::string r(random() % 100, 0);
    for (char &c : r) c = random() % 4 ? "$GNRMCA,*0\r"[random() % 11] : 1 + random() % 255;
    gps_count_line(r.c_str());
  }
  ok("GPS: 300000 random lines", gps_stats().sentences > 25);
  return done();
}
