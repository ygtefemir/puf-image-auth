// Kucuk SHA-256 (FIPS 180-4). Tek parca ve artimli kullanim.
#ifndef SHA256_H
#define SHA256_H

#include <stdint.h>
#include <stddef.h>

typedef struct {
    uint32_t s[8];
    uint64_t len;        // islenen toplam bayt
    uint8_t  buf[64];
    unsigned n;          // buf'ta bekleyen bayt
} sha256_ctx;

void sha256_init(sha256_ctx *ctx);
void sha256_update(sha256_ctx *ctx, const void *data, size_t len);
void sha256_final(sha256_ctx *ctx, uint8_t out[32]);
void sha256(const void *data, size_t len, uint8_t out[32]);

#endif
