#pragma once
#include "lwip/pbuf.h"
typedef int err_t;
#define ERR_OK 0
struct netif;
typedef err_t (*netif_input_fn)(pbuf *, netif *);
struct netif {
  netif_input_fn input;
};
