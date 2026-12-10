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
    
    // P-256 grup mertebesi n (big-endian).
static const uint8_t p256_n[32] = {
    0xff,0xff,0xff,0xff,0x00,0x00,0x00,0x00,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,
    0xbc,0xe6,0xfa,0xad,0xa7,0x17,0x9e,0x84,0xf3,0xb9,0xca,0xc2,0xfc,0x63,0x25,0x51 };

// 1 <= d < n mi? (p256-m'nin keygen'de kullandigi kural)
static int d_gecerli(const uint8_t d[32])
{
    int sifir = 1;
    for (unsigned i = 0; i < 32; i++)
        if (d[i]) { sifir = 0; break; }
    if (sifir)
        return 0;
    for (unsigned i = 0; i < 32; i++)
        if (d[i] != p256_n[i])
            return d[i] < p256_n[i];
    return 0;                                   // d == n
}

int puf_derive_priv(const uint8_t *w, unsigned w_bits, uint8_t priv[32])
{
    static const char etiket[] = "PUF-P256";
    uint8_t wb[32];
    unsigned nb = (w_bits + 7) / 8;
    int ret = -1;

    memcpy(wb, w, nb);
    if (w_bits & 7)
        wb[nb - 1] &= (uint8_t)((1u << (w_bits & 7)) - 1);

    // keygen ile ayni sira: sayac 0, 1, 2, 3; ilk gecerli aday d olur.
    for (uint8_t sayac = 0; sayac < 4 && ret != 0; sayac++) {
        sha256_ctx ctx;
        sha256_init(&ctx);
        sha256_update(&ctx, etiket, sizeof etiket - 1);
        sha256_update(&ctx, &sayac, 1);
        sha256_update(&ctx, wb, nb);
        sha256_final(&ctx, priv);
        if (d_gecerli(priv))
            ret = 0;
    }
    if (ret != 0)
        guvenli_sil(priv, 32);
    guvenli_sil(wb, sizeof wb);
    return ret;
}

