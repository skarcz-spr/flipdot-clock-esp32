#pragma once
#include <map>
#include <vector>
#include <functional>
#include "Arduino.h"
#define CONTENT_LENGTH_UNKNOWN ((size_t)-1)
enum HTTPMethod { HTTP_ANY, HTTP_GET, HTTP_POST };
enum HTTPRawStatus { RAW_START, RAW_WRITE, RAW_END, RAW_ABORTED };
struct HTTPRaw {
  HTTPRawStatus status;
  size_t totalSize = 0, currentSize = 0;
  uint8_t buf[1436];
};
struct Cl {
  IPAddress ip;
  bool up = true;
  bool connected() { return up; }
  IPAddress localIP() { return ip; }
};
struct WebServer {
  typedef std::function<void()> F;
  struct Rt {
    HTTPMethod m;
    F f, u;
  };
  std::map<std::string, std::vector<Rt>> r;
  F nf;
  std::map<std::string, std::string> a, h;
  std::string body, loc;
  int code = 0, sends = 0;
  IPAddress ip;
  bool runs = false, up = true;
  HTTPRaw rw;
  size_t clen = 0;
  WebServer(int = 80);
  void on(const char *p, F f) { r[p].push_back({HTTP_ANY, f, nullptr}); }
  void on(const char *p, HTTPMethod m, F f, F u = nullptr) { r[p].push_back({m, f, u}); }
  void onNotFound(F f) { nf = f; }
  void collectHeaders(const char **, int) {}
  void begin() { runs = true; }
  void stop() { runs = false; }
  void handleClient() {}
  String arg(const char *n) { return a.count(n) ? String(a[n]) : String(); }
  String header(const char *n) { return h.count(n) ? String(h[n]) : String(); }
  Cl client() { return {ip, up}; }
  size_t clientContentLength() { return clen; }
  HTTPRaw &raw() { return rw; }
  void sendHeader(const char *n, const char *v) {
    if (!strcmp(n, "Location")) loc = v;
  }
  void setContentLength(size_t) {}
  void send(int c, const char *, const String &b) {
    code = c;
    body += b.s;
    sends++;
  }
  void sendContent(const char *b, size_t n) { body.append(b, n); }
  void sendContent(const String &b) { body += b.s; }
};
inline WebServer *SV;
inline WebServer::WebServer(int) { SV = this; }
