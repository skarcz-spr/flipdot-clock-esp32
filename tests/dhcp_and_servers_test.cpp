// Refused router (DHCP filter) and the choice of the time server
#include "dhcp_filter.cpp"
#include "time_server.cpp"
#include <random>
#include <vector>
#include <memory>
typedef std::vector<uint8_t> V;
V frame(V opts, int ipopt = 0, uint8_t ttl = 64) {
  V f(12, 0xAA);
  f.push_back(8);
  f.push_back(0);
  V ip(20 + ipopt, 0);
  ip[0] = 0x40 | (ip.size() / 4);
  ip[8] = ttl;
  ip[9] = 17;
  ip[12] = 192;
  ip[13] = 168;
  ip[14] = 88;
  ip[15] = 1;
  f.insert(f.end(), ip.begin(), ip.end());
  V u = {0, 67, 0, 68, 0, 0, 0, 0};
  f.insert(f.end(), u.begin(), u.end());
  f.resize(f.size() + 236, 0);
  V c = {0x63, 0x82, 0x53, 0x63};
  f.insert(f.end(), c.begin(), c.end());
  f.insert(f.end(), opts.begin(), opts.end());
  return f;
}
uint32_t of(const V &v) {
  std::unique_ptr<uint8_t[]> b(new uint8_t[v.size()]);
  memcpy(b.get(), v.data(), v.size());
  return dhcp_server_of_frame(b.get(), v.size());
}
uint32_t IP(int a, int b, int c, int d) { return a | b << 8 | c << 16 | (uint32_t)d << 24; }
int passed = 0;
int orig(pbuf *, netif *) {
  passed++;
  return 0;
}
int main() {
  V o = {53, 1, 2, 1, 4, 255, 255, 255, 0, 0, 0, 54, 4, 10, 0, 0, 7, 51, 4, 0, 0, 1, 0, 255};
  ok("server from option 54", of(frame(o)) == IP(10, 0, 0, 7));
  ok("longer IP header", of(frame(o, 8)) == IP(10, 0, 0, 7));
  ok("no option 54: the sender", of(frame({53, 1, 5, 255})) == IP(192, 168, 88, 1));
  ok("option 54 after the end mark is ignored", of(frame({255, 54, 4, 1, 2, 3, 4})) == IP(192, 168, 88, 1));
  V f = frame(o);
  V q = f;
  q[12] = 0x86;
  q[13] = 0xDD;
  ok("IPv6 is not touched", !of(q));
  q = f;
  q[23] = 6;
  ok("TCP is not touched", !of(q));
  q = f;
  q[35] = 53;
  ok("DNS is not touched", !of(q));
  q = f;
  q[37] = 67;
  ok("DHCP questions are not touched", !of(q));
  for (size_t n = 0; n < f.size(); n++) of(V(f.begin(), f.begin() + n));
  std::mt19937 g(2);
  for (int i = 0; i < 1000000; i++) {
    V r = f;
    int k = 1 + g() % 6;
    while (k--) r[i % 2 ? g() % r.size() : r.size() - 1 - g() % o.size()] = g();
    if (i % 3 == 0) r.resize(g() % r.size());
    of(r);
  }
  ok("1000000 damaged frames: no reading outside the frame", true);
  IF.input = orig;
  dhcp_filter_init();
  EV(ARDUINO_EVENT_WIFI_STA_START);
  EV(ARDUINO_EVENT_WIFI_STA_CONNECTED);
  pbuf p{f.data(), (uint16_t)f.size()};
  IF.input(&p, &IF);
  ok("answer passes and the router is remembered", passed == 1 && dhcp_filter_last_server() == IP(10, 0, 0, 7));
  dhcp_filter_refuse(IP(10, 0, 0, 7));
  IF.input(&p, &IF);
  ok("answer of the refused router dropped and freed once", passed == 1 && FREED == 1);
  V f2 = frame({54, 4, 10, 0, 0, 8, 255});
  pbuf p2{f2.data(), (uint16_t)f2.size()};
  IF.input(&p2, &IF);
  ok("the other router passes", passed == 2);
  V a(60, 1);
  pbuf p3{a.data(), 60};
  IF.input(&p3, &IF);
  ok("other traffic passes", passed == 3);
  dhcp_filter_save();
  int w = WR;
  dhcp_filter_save();
  ok("refused router saved once", w == 1 && WR == 1);
  refused = 0;
  dhcp_filter_init();
  ok("... and kept after restart", refused == IP(10, 0, 0, 7));
  time_server_init();
  ok("servers: chosen, then two backups",
     SRV[0] == "tempus1.gum.gov.pl" && SRV[1] == "pool.ntp.org" && SRV[2] == "time.cloudflare.com");
  ok("wrong numbers refused", !time_server_choose(-1) && !time_server_choose(4));
  REACH[1] = 1;
  time_server_choose(3);
  ok("the new one is asked first",
     SRV[1] == "ntp.nict.jp" && SRV[2] == "pool.ntp.org" && SRV[0] == "time.cloudflare.com" && RESTARTS == 1);
  chosen = 0;
  time_server_init();
  ok("kept after restart", chosen == 3);
  FL["time_server"] = "gone.example";
  chosen = 0;
  time_server_init();
  ok("server no longer on the list: the first one", chosen == 0);
  return done();
}
