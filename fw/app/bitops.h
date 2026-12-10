// bit dizisinden bit okuma
#ifndef BITOPS_H
#define BITOPS_H

#include <stdint.h>

static inline unsigned bit_get(const uint8_t *buf, unsigned b)
{
    return (buf[b >> 3] >> (b & 7)) & 1u;
}

static inline void bit_put(uint8_t *buf, unsigned b, unsigned v)
{
    if (v)
        buf[b >> 3] |= (uint8_t)(1u << (b & 7));
    else
        buf[b >> 3] &= (uint8_t)~(1u << (b & 7));
}

#endif
