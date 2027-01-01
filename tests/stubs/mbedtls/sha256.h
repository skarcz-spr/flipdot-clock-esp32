#pragma once
#include <CommonCrypto/CommonDigest.h>
typedef CC_SHA256_CTX mbedtls_sha256_context;
inline void mbedtls_sha256_init(mbedtls_sha256_context *) {}
inline void mbedtls_sha256_free(mbedtls_sha256_context *) {}
inline int mbedtls_sha256_starts(mbedtls_sha256_context *c, int) {
  CC_SHA256_Init(c);
  return 0;
}
inline int mbedtls_sha256_update(mbedtls_sha256_context *c, const uint8_t *b, size_t n) {
  CC_SHA256_Update(c, b, n);
  return 0;
}
inline int mbedtls_sha256_finish(mbedtls_sha256_context *c, uint8_t *o) {
  CC_SHA256_Final(o, c);
  return 0;
}
