#pragma once
#include <string>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include <ctime>
#include <cctype>
#include <strings.h>
#include <algorithm>
struct String {
  std::string s;
  String() {}
  String(const std::string &x) : s(x) {}
  String(const char *x) : s(x ? x : "") {}
  explicit String(int v) : s(std::to_string(v)) {}
  bool isEmpty() const { return s.empty(); }
  void reserve(size_t) {}
  size_t length() const { return s.size(); }
  const char *c_str() const { return s.c_str(); }
  char operator[](size_t i) const { return i < s.size() ? s[i] : 0; }
  String &operator+=(const String &o) {
    s += o.s;
    return *this;
  }
  String &operator+=(const char *o) {
    s += o;
    return *this;
  }
  String &operator+=(char c) {
    s += c;
    return *this;
  }
  bool operator==(const String &o) const { return s == o.s; }
  bool operator!=(const String &o) const { return s != o.s; }
  long toInt() const { return atol(s.c_str()); }
  String substring(size_t a, size_t b = std::string::npos) const {
    if (a > s.size()) return String();
    return String(s.substr(a, b == std::string::npos ? b : b - a));
  }
  void trim() {
    while (!s.empty() && isspace((unsigned char)s.back())) s.pop_back();
    while (!s.empty() && isspace((unsigned char)s[0])) s.erase(0, 1);
  }
  bool startsWith(const char *p) const { return s.rfind(p, 0) == 0; }
  void remove(size_t i) { s.erase(i); }
};
inline String operator+(const String &a, const String &b) { return String(a.s + b.s); }
inline String operator+(const char *a, const String &b) { return String(a + b.s); }
inline String operator+(const String &a, const char *b) { return String(a.s + b); }
#define constrain(a, l, h) ((a) < (l) ? (l) : ((a) > (h) ? (h) : (a)))
inline uint64_t UP_US = 0;
inline unsigned long millis() { return (uint32_t)(UP_US / 1000); }
inline void delay(uint32_t m) { UP_US += m * 1000ull; }
struct IPAddress {
  uint8_t b[4] = {0, 0, 0, 0};
  IPAddress() {}
  IPAddress(int a, int c, int d, int e) : b{(uint8_t)a, (uint8_t)c, (uint8_t)d, (uint8_t)e} {}
  bool operator==(const IPAddress &o) const { return !memcmp(b, o.b, 4); }
  bool operator!=(const IPAddress &o) const { return !(*this == o); }
  String toString() const {
    char t[20];
    snprintf(t, 20, "%d.%d.%d.%d", b[0], b[1], b[2], b[3]);
    return t;
  }
  bool fromString(const char *s) {
    int x[4];
    if (sscanf(s, "%d.%d.%d.%d", x, x + 1, x + 2, x + 3) != 4) return false;
    for (int i = 0; i < 4; i++) b[i] = x[i];
    return true;
  }
  uint8_t operator[](int i) const { return b[i]; }
};
struct SerialT {
  std::string out, in;
  void add(const char *s) { out += s; }
  void add(const String &s) { out += s.s; }
  void add(const IPAddress &i) { out += i.toString().s; }
  template <class T> void add(T v) { out += std::to_string((long)v); }
  template <class T> void print(const T &v) { add(v); }
  template <class T> void println(const T &v) {
    add(v);
    out += "\n";
  }
  int available() { return in.size(); }
  int read() {
    int c = (unsigned char)in[0];
    in.erase(0, 1);
    return c;
  }
};
inline SerialT Serial;
struct EspT {
  int restarts = 0;
  void restart() { restarts++; }
  uint32_t getFreeHeap() { return 145000; }
  uint32_t getMinFreeHeap() { return 121000; }
};
inline EspT ESP;
inline int BAD = 0, N = 0;
inline void ok(const std::string &n, bool c) {
  N++;
  if (!c) BAD++;
  printf("%s %s\n", c ? "OK   " : "WRONG", n.c_str());
}
inline int done() {
  printf("== %d checks, %d wrong\n", N, BAD);
  return BAD != 0;
}
