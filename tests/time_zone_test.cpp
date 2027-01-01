// Time zones. The offsets go to out/zones.txt, check_zones.py compares them with the zone database.
#include "time_zone.cpp"
int main() {
  time_zone_init();
  ok("default", time_zone_name() == "Europe/Warsaw" && WR == 0);
  struct {
    const char *n, *r;
  } z[] = {{"Europe/Warsaw", "STD-1DST-2,M3.5.0/2,M10.5.0/3"},
           {"Europe/London", "STD0DST-1,M3.5.0/1,M10.5.0/2"},
           {"America/New_York", "STD5DST4,M3.2.0/2,M11.1.0/2"},
           {"Asia/Kolkata", "STD-5:30"},
           {"Asia/Kathmandu", "STD-5:45"},
           {"Australia/Sydney", "STD-10DST-11,M10.1.0/2,M4.1.0/3"},
           {"Australia/Lord_Howe", "STD-10:30DST-11,M10.1.0/2,M4.1.0/2"},
           {"America/St_Johns", "STD3:30DST2:30,M3.2.0/2,M11.1.0/2"},
           {"Pacific/Kiritimati", "STD-14"},
           {"Pacific/Pago_Pago", "STD11"}};
  FILE *f = fopen("out/zones.txt", "w");
  for (auto &q : z) {
    ok(q.n, time_zone_try(q.r));
    for (time_t t = 1798761600; t < 1798761600 + 6LL * 366 * 86400; t += 900)
      fprintf(f, "%s %ld %d\n", q.n, (long)t, time_zone_offset(t));
  }
  fclose(f);
  for (const char *r : {"", "STD", "UTC0", "STD-1;rm", "std-1", "CET-1CEST,M3.5.0,M10.5.0/3"})
    ok((std::string("rejected: '") + r + "'").c_str(), !time_zone_try(r));
  ok("61 characters rejected", !time_zone_try(String("STD" + std::string(58, '1'))));
  time_zone_set("STD5DST4,M3.2.0/2,M11.1.0/2", "America/New_York");
  int w = WR;
  time_zone_set("STD5DST4,M3.2.0/2,M11.1.0/2", "America/New_York");
  ok("the same zone is not written again", w == 2 && WR == 2);
  saved_rule = TIMEZONE;
  saved_name = TIMEZONE_NAME;
  time_zone_init();
  ok("kept after restart", time_zone_name() == "America/New_York" && time_zone_offset(1798761600) == -300);
  FL.erase("tz_name");
  saved_rule = TIMEZONE;
  saved_name = TIMEZONE_NAME;
  time_zone_init();
  ok("only half saved (power cut): default used", time_zone_name() == "Europe/Warsaw" && time_zone_offset(1798761600) == 60);
  return done();
}
