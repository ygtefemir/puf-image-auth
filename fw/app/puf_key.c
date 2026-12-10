#include <string.h>
#include "puf_key.h"
#include "sha256.h"
#include "p256-m.h"

static const uint8_t *kg_w;         // NULL degilse: keygen modu
static unsigned       kg_w_bytes;
static uint8_t        kg_sayac;

// p256-m bu fonksiyonu hem keygen'de (d) hem imzada (nonce k) cagirir.
// Yalniz keygen sirasinda PUF'tan; imzada her zaman gercek rastgele.
int p256_generate_random(uint8_t *output, unsigned output_size)
{
    if (kg_w == NULL)
        return platform_random(output, output_size);

    if (output_size != 32)
        return -1;

    static const char etiket[] = "PUF-P256";
    sha256_ctx ctx;
    sha256_init(&ctx);
    sha256_update(&ctx, etiket, sizeof etiket - 1);
    sha256_update(&ctx, &kg_sayac, 1);
    sha256_update(&ctx, kg_w, kg_w_bytes);
    sha256_final(&ctx, output);
    kg_sayac++;
    return 0;
}

int puf_derive_keypair(const uint8_t *w, unsigned w_bits, uint8_t priv[32], uint8_t pub[64])
{
    uint8_t wb[32];
    unsigned nb = (w_bits + 7) / 8;

    memcpy(wb, w, nb);
    if (w_bits & 7)
        wb[nb - 1] &= (uint8_t)((1u << (w_bits & 7)) - 1);   // kullanilmayan bitler 0

    kg_w = wb;
    kg_w_bytes = nb;
    kg_sayac = 0;
    int ret = p256_gen_keypair(priv, pub);
    kg_w = NULL;                                             // imzada PUF modu kapali

    memset(wb, 0, sizeof wb);
    return ret;
}
