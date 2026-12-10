#include <string.h>
#include "fuzzy.h"
#include "ecc_rep.h"
#include "bitops.h"

#define FE_MAX_BYTES 32   // 256 bit'e kadar (1-of-4)

// out = a XOR b, yalniz ilk n_bits bit; artan bitler 0 (hash'e sızmasın).
static void xor_bits(const uint8_t *a, const uint8_t *b, unsigned n_bits, uint8_t *out)
{
    unsigned nb = (n_bits + 7) / 8;
    for (unsigned i = 0; i < nb; i++)
        out[i] = a[i] ^ b[i];
    if (n_bits & 7)
        out[nb - 1] &= (uint8_t)((1u << (n_bits & 7)) - 1);
}

void fe_enroll(const uint8_t *w, const uint8_t *m, unsigned msg_bits, unsigned n,
               uint8_t *h)
{
    uint8_t c[FE_MAX_BYTES];

    rep_encode(m, msg_bits, n, c);
    xor_bits(w, c, msg_bits * n, h);
    memset(c, 0, sizeof c);
}

unsigned fe_reproduce(const uint8_t *w2, const uint8_t *h, unsigned msg_bits, unsigned n,
                      uint8_t *w_out)
{
    uint8_t c[FE_MAX_BYTES], m[FE_MAX_BYTES];
    unsigned cw_bits = msg_bits * n;

    xor_bits(w2, h, cw_bits, c);                 // c' = c XOR e
    unsigned duzeltilen = rep_decode(c, msg_bits, n, m);
    rep_encode(m, msg_bits, n, c);               // temiz c
    xor_bits(h, c, cw_bits, w_out);              // w = h XOR c

    memset(c, 0, sizeof c);
    memset(m, 0, sizeof m);
    return duzeltilen;
}
