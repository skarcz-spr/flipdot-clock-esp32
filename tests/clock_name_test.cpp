// Name of the clock
#include "clock_name.cpp"
#include <cstdio>
int main() {
  clock_name_init();
  ok("default", clock_name() == "clock" && clock_name_is_default() && clock_name_network(0) == "Clock-Setup" &&
                    clock_name_network(1) == "Clock-Data");
  for (const char *s : {"kuchnia", "a", "zegar-2", "abcdefghijklmno", "7"}) ok(s, clock_name_set(s) && clock_name() == s);
  for (const char *s : {"", "-a", "a-", "Kuchnia", "pok\xc3\xb3j", "a b", "abcdefghijklmnop", "a\"b", "<b>", "a.b", "-"})
    ok(std::string("refused: ") + s, !clock_name_set(s) && clock_name() == "7");
  clock_name_set("kuchnia");
  int w = WR;
  clock_name_set("kuchnia");
  ok("the same name is not written again", w == WR);
  ok("networks", clock_name_network(0) == "Clock-Setup-kuchnia" && clock_name_network(1) == "Clock-Data-kuchnia");
  name = "clock";
  clock_name_init();
  ok("kept after restart", clock_name() == "kuchnia");
  FL["clock_name"] = "x y";
  name = "clock";
  clock_name_init();
  ok("damaged value ignored", clock_name() == "clock");
  clock_name_set("abcdefghijklmno");
  ok("network name fits in 32", clock_name_network(0).length() <= 32);
  return done();
}
