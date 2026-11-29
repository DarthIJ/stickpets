#pragma once
// SHA-256 as the stick's mbedtls has it, on the simulator (sim/src/sha256.cpp).
#include <cstddef>
#include <cstdint>

struct mbedtls_sha256_context {
  uint32_t state[8];
  uint64_t length;  // bytes so far
  uint8_t block[64];
};
inline void mbedtls_sha256_init(mbedtls_sha256_context *ctx) { *ctx = {}; }
inline void mbedtls_sha256_free(mbedtls_sha256_context *) {}
int mbedtls_sha256_starts(mbedtls_sha256_context *ctx, int is224);
int mbedtls_sha256_update(mbedtls_sha256_context *ctx, const unsigned char *input, size_t length);
int mbedtls_sha256_finish(mbedtls_sha256_context *ctx, unsigned char output[32]);
