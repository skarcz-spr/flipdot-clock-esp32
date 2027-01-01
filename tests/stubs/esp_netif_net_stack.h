#pragma once
#include "WiFi.h"
#include "lwip/netif.h"
inline netif IF;
inline void *esp_netif_get_netif_impl(esp_netif_t *) { return &IF; }
