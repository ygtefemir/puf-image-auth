#include <string.h>
#include "ecc_rep.h"
#include "bitops.h"

void rep_encode(const uint8_t *msg, unsigned msg_bits, unsigned n, uint8_t *cw)
{
    memset(cw, 0, (msg_bits * n + 7) / 8);
    for (unsigned i = 0; i < msg_bits; i++) {
        unsigned v = bit_get(msg, i);
        for (unsigned j = 0; j < n; j++)
            bit_put(cw, i * n + j, v);
    }
}

unsigned rep_decode(const uint8_t *cw, unsigned msg_bits, unsigned n, uint8_t *msg)
{
    unsigned duzeltilen = 0;

    memset(msg, 0, (msg_bits + 7) / 8);
    for (unsigned i = 0; i < msg_bits; i++) {
        unsigned birler = 0;
        for (unsigned j = 0; j < n; j++)
            birler += bit_get(cw, i * n + j);

        unsigned v = (2 * birler > n);           // cogunluk
        bit_put(msg, i, v);
        duzeltilen += v ? n - birler : birler;   // azinlikta kalan bitler = duzeltilen
    }
    return duzeltilen;
}
