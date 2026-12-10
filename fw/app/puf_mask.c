#include <string.h>
#include "puf_mask.h"
#include "bitops.h"

unsigned mask_enroll(const uint16_t *count, unsigned n_ro, unsigned k,
                     uint8_t *helper, uint8_t *bits)
{
    unsigned n_grup = n_ro / k;
    unsigned min_fark = 0xFFFFFFFFu;

    memset(bits, 0, (n_grup + 7) / 8);
    for (unsigned g = 0; g < n_grup; g++) {
        const uint16_t *c = &count[k * g];
        unsigned best_a = 0, best_b = 1, best = 0;

        for (unsigned a = 0; a < k; a++)
            for (unsigned b = a + 1; b < k; b++) {
                unsigned d = c[a] > c[b] ? c[a] - c[b] : c[b] - c[a];
                if (d > best) {
                    best = d;
                    best_a = a;
                    best_b = b;
                }
            }

        helper[g] = (uint8_t)((best_a << 4) | best_b);
        bit_put(bits, g, c[best_a] > c[best_b]);
        if (best < min_fark)
            min_fark = best;
    }
    return min_fark;
}

int mask_reproduce(const uint16_t *count, unsigned n_ro, unsigned k,
                   const uint8_t *helper, uint8_t *bits)
{
    unsigned n_grup = n_ro / k;

    memset(bits, 0, (n_grup + 7) / 8);
    for (unsigned g = 0; g < n_grup; g++) {
        unsigned a = helper[g] >> 4, b = helper[g] & 0x0F;
        if (a >= b || b >= k)        // helper acik veri: bozulmus/oynanmis olabilir
            return -1;
        bit_put(bits, g, count[k * g + a] > count[k * g + b]);
    }
    return 0;
}
