#pragma once
#include <cstdint>
struct pbuf {
  void *payload;
  uint16_t len;
};
inline int FREED = 0;
inline int pbuf_free(pbuf *) {
  FREED++;
  return 1;
}
