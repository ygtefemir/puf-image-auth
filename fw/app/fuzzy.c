#include <string.h>
#include "fuzzy.h"
#include "bitops.h"

#define FE_BYTES ((FE_W_BITS + 7) / 8)

// out = a XOR b
static void xor_bits(const uint8_t *a, const uint8_t *b, unsigned n_bits, uint8_t *out)
{
    unsigned nb = (n_bits + 7) / 8;
    for (unsigned i = 0; i < nb; i++)
        out[i] = a[i] ^ b[i];
    if (n_bits & 7)
        out[nb - 1] &= (uint8_t)((1u << (n_bits & 7)) - 1);
}

void fe_enroll(const uint8_t *w, const uint8_t *m, uint8_t *h)
{
    uint8_t c[FE_BYTES];

    bch_encode(m, c);
    xor_bits(w, c, FE_W_BITS, h);
    memset(c, 0, sizeof c);
}

int fe_reproduce(const uint8_t *w2, const uint8_t *h, uint8_t *w_out)
{
    uint8_t c[FE_BYTES];

    xor_bits(w2, h, FE_W_BITS, c);               // c' = c XOR e
    int duzeltilen = bch_decode(c);              // c' -> c 
    if (duzeltilen < 0)
        memset(w_out, 0, FE_BYTES);
    else
        xor_bits(h, c, FE_W_BITS, w_out);        // w = h XOR c

    memset(c, 0, sizeof c);
    return duzeltilen;
}
