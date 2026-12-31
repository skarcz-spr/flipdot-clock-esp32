#include "dhcp_filter.hpp"

#include <Preferences.h>
#include <WiFi.h>
#include "esp_netif_net_stack.h"
#include "lwip/netif.h"
#include "lwip/pbuf.h"

#define REFUSED_PREF "bad-router"

static volatile uint32_t refused = 0;
static volatile uint32_t last_server = 0;
static netif_input_fn original_input = nullptr;

static uint32_t read_ip(const uint8_t *p) {
  uint32_t ip;
  memcpy(&ip, p, 4); // the same byte order as in IPAddress
  return ip;
}

uint32_t dhcp_server_of_frame(const uint8_t *frame, size_t length) {
  const size_t ETHERNET = 14, UDP = 8, BOOTP = 236, COOKIE = 4;
  if (length < ETHERNET + 20 || frame[12] != 0x08 || frame[13] != 0x00) return 0;
  const uint8_t *ip = frame + ETHERNET;
  size_t ip_length = (ip[0] & 0x0f) * 4;
  if (ip[0] >> 4 != 4 || ip_length < 20 || ip[9] != 17) return 0;
  size_t options = ETHERNET + ip_length + UDP + BOOTP + COOKIE;
  if (length < options) return 0;
  const uint8_t *udp = ip + ip_length;
  if (udp[0] != 0 || udp[1] != 67 || udp[2] != 0 || udp[3] != 68) return 0;

  for (size_t i = options; i < length && frame[i] != 255;) {
    if (frame[i] == 0) {
      i += 1;
      continue;
    }
    if (i + 1 >= length || i + 2 + frame[i + 1] > length) break;
    if (frame[i] == 54 && frame[i + 1] == 4) return read_ip(frame + i + 2);
    i += 2 + frame[i + 1];
  }
  return read_ip(ip + 12); // the sender
}

static err_t filtered_input(struct pbuf *p, struct netif *interface) {
  uint32_t server = dhcp_server_of_frame((const uint8_t *)p->payload, p->len);
  if (server != 0) {
    if (server == refused) {
      pbuf_free(p);
      return ERR_OK;
    }
    last_server = server;
  }
  return original_input(p, interface);
}

static void install() {
  esp_netif_t *station = WiFi.STA.netif();
  if (station == nullptr) return;
  struct netif *interface = (struct netif *)esp_netif_get_netif_impl(station);
  if (interface == nullptr || interface->input == nullptr || interface->input == filtered_input) return;
  original_input = interface->input;
  interface->input = filtered_input;
}

void dhcp_filter_init() {
  Preferences preferences;
  preferences.begin("esp-clock", true);
  refused = preferences.getUInt(REFUSED_PREF, 0);
  preferences.end();

  // the network interface is ready before it asks for an address
  WiFi.onEvent([](arduino_event_id_t) { install(); }, ARDUINO_EVENT_WIFI_STA_START);
  WiFi.onEvent([](arduino_event_id_t) { install(); }, ARDUINO_EVENT_WIFI_STA_CONNECTED);
}

uint32_t dhcp_filter_last_server() { return last_server; }
uint32_t dhcp_filter_refused() { return refused; }
void dhcp_filter_refuse(uint32_t server) { refused = server; }

void dhcp_filter_save() {
  Preferences preferences;
  preferences.begin("esp-clock", false);
  if (preferences.getUInt(REFUSED_PREF, 0) != refused) preferences.putUInt(REFUSED_PREF, refused);
  preferences.end();
}
