// Rastgele sayi kaynagi: RO olcum gurultusu + SHA-256 (kosullandirma).
// Fikir: ayni RO'yu iki kez olcunce sayimin dusuk bitleri ~%50 ihtimalle degisiyor
// (1.024 RO x 6 tur oda olcumu: bit0 %50,3, bit1 %49,8). Bu bitler gurultu.
// Cok sayida olcumu SHA-256'ya verip 32 bayt cekiyoruz.
// Sinir: NIST SP 800-90B'ye gore dogrulanmis bir TRNG degil; prototip icin.
#include <string.h>
#include "puf_key.h"
#include "puf_hw.h"
#include "puf_config.h"
#include "sha256.h"

#define RNG_OLCUM 256u      // cagri basina olcum (~256 x 82 us = ~21 ms)

int platform_random(uint8_t *output, unsigned output_size)
{
    static uint32_t cagri;          // her cagrida farkli girdi
    static unsigned ro;             // RO'lari sirayla dolas
    uint8_t blok[32];

    while (output_size > 0) {
        sha256_ctx ctx;
        uint16_t c;

        sha256_init(&ctx);
        sha256_update(&ctx, "RNG", 3);
        sha256_update(&ctx, &cagri, sizeof cagri);
        for (unsigned i = 0; i < RNG_OLCUM; i++) {
            puf_read_counts_one(ro, &c);
            ro = (ro + 1) % PUF_N_RO;
            sha256_update(&ctx, &c, sizeof c);
        }
        sha256_final(&ctx, blok);
        cagri++;

        unsigned n = output_size < 32 ? output_size : 32;
        memcpy(output, blok, n);
        output += n;
        output_size -= n;
    }
    memset(blok, 0, sizeof blok);
    return 0;
}
