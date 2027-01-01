#pragma once
#include <CommonCrypto/CommonHMAC.h>
enum { MBEDTLS_MD_SHA256 };
inline int mbedtls_md_info_from_type(int) { return 0; }
inline int mbedtls_md_hmac(int, const uint8_t *k, size_t kn, const uint8_t *m, size_t n, uint8_t *o) {
  CCHmac(kCCHmacAlgSHA256, k, kn, m, n, o);
  return 0;
}
