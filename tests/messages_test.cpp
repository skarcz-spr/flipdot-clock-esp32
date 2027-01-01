// Messages for the test page: kept after a restart, never wrong after power-up.
#include "messages.cpp"
#include <random>
void web_add_json_text(String &out, const String &t) { out += "'" + t + "'"; }
std::string all(uint32_t first = 0) {
  String s;
  messages_add_json(s, first);
  return s.s;
}
int main() {
  std::mt19937 g(3);
  int bad = 0;
  for (int k = 0; k < 300; k++) {
    for (size_t i = 0; i < sizeof(kept); i++) ((uint8_t *)kept)[i] = g();
    messages_init();
    bad += all() != "[]" || messages_last() != 0;
  }
  ok("power-up: random memory gives no messages", !bad);
  message("one");
  UP_US += 5000000;
  message("two");
  message("two");
  ok("repeated text takes one place", all() == "[[1,0,1,'one'],[2,5,2,'two']]");
  messages_init();
  ok("restart: still there", all() == "[[1,0,1,'one'],[2,5,2,'two']]");
  UP_US = 0;
  message("three");
  ok("... and the numbers go on", all(2) == "[[2,5,2,'two'],[3,0,1,'three']]");
  ok("a number from the future", all(50) == "[]" && all(4294967295u) == "[]");
  for (int i = 4; i <= 250; i++) message("m" + String(i));
  std::string s = all();
  ok("only the last 100", s.rfind("[[151,", 0) == 0 && s.find("[250,") != s.npos && std::count(s.begin(), s.end(), '[') == 101);
  kept[200 % MESSAGES_KEPT].text[1] ^= 1;
  messages_init();
  s = all();
  ok("damaged one left out after a restart", s.find("[200,") == s.npos && s.find("[199,") != s.npos && s.find("[201,") != s.npos && messages_last() == 250);
  message(std::string(500, 'x'));
  message(std::string(600, 'x'));
  ok("long text cut", all(251) == "[[251,0,2,'" + std::string(MESSAGE_LENGTH, 'x') + "']]");
  ok("everything goes to the serial port too", Serial.out.find(std::string(600, 'x') + "\n") != std::string::npos);
  return done();
}
