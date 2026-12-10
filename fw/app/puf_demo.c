// PUF -> maskeleme -> fuzzy extractor -> P-256 anahtar. Iki mod:
//   PUF_ENROLL 1: kayit. Helper verisini C dizisi olarak ekrana bastırır
//   PUF_ENROLL 0: yeniden uretim. helper_data.h'yi kullanir, Q bastırır.
// Ozel anahtar (d) hicbir modda basilmaz (puf çıktısı).
#include <stdio.h>
#include <string.h>
#include "sys/alt_alarm.h"
#include "puf_config.h"
#include "puf_hw.h"
#include "puf_mask.h"
#include "fuzzy.h"
#include "puf_key.h"
 
#ifndef PUF_ENROLL
#define PUF_ENROLL 0
#endif
 
// Hata enjeksiyonu (enroll 0 iken hata kontrolü yaptım/yapılmalı): 0 kapali, 1 = her blokta 1 bit cevir
// (beklenen: ayni Q, duzeltilen 42), 2 = blok 5'te 2 bit cevir(2 bit savunmamız yok) (beklenen: farkli Q).
#ifndef PUF_HATA_TESTI
#define PUF_HATA_TESTI 0
#endif
 
#if !PUF_ENROLL
#include "helper_data.h"
#include "bitops.h"   // puf_helper_mask[PUF_W_BITS], puf_helper_fe[PUF_W_BYTES]
#endif
 
static uint16_t count[PUF_N_RO];
 
static void hex_bas(const char *ad, const uint8_t *p, unsigned n)
{
    printf("%s", ad);
    for (unsigned i = 0; i < n; i++)
        printf("%02x", p[i]);
    printf("\n");
}
 
static void c_dizisi_bas(const char *ad, const uint8_t *p, unsigned n)
{
    printf("static const uint8_t %s[%u] = {", ad, n);
    for (unsigned i = 0; i < n; i++)
        printf("%s0x%02x,", (i % 16) ? " " : "\n    ", p[i]);
    printf("\n};\n");
}
 
int main(void)
{
    uint8_t w[PUF_W_BYTES], wr[PUF_W_BYTES];
    uint8_t d[32], q[64];
 
    printf("PUF: %u RO, 1-of-%u, tekrar n=%u -> w %u bit, mesaj %u bit\n",
           PUF_N_RO, PUF_K, PUF_REP_N, PUF_W_BITS, PUF_MSG_BITS);
 
    alt_u32 t0 = alt_nticks();
    puf_read_counts(count, PUF_N_RO);
    alt_u32 t1 = alt_nticks();
 
#if PUF_ENROLL
    uint8_t helper[PUF_W_BITS], m[PUF_W_BYTES] = {0}, h[PUF_W_BYTES];
 
    unsigned min_fark = mask_enroll(count, PUF_N_RO, PUF_K, helper, w);
    if (platform_random(m, (PUF_MSG_BITS + 7) / 8) != 0) {
        printf("HATA: rastgele m uretilemedi\n");
        return 1;
    }
    fe_enroll(w, m, PUF_MSG_BITS, PUF_REP_N, h);
    memset(m, 0, sizeof m);
    memcpy(wr, w, sizeof w);
    printf("kayit: en kucuk fark %u sayim\n", min_fark);
 
    printf("---- helper_data.h ----\n#include <stdint.h>\n");
    c_dizisi_bas("puf_helper_mask", helper, sizeof helper);
    c_dizisi_bas("puf_helper_fe", h, sizeof h);
    printf("---- son ----\n");
#else
    if (mask_reproduce(count, PUF_N_RO, PUF_K, puf_helper_mask, w) != 0) {
        printf("HATA: helper bozuk\n");
        return 1;
    }
#if PUF_HATA_TESTI == 1
    for (unsigned i = 0; i < PUF_MSG_BITS; i++)
        bit_put(w, i * PUF_REP_N, !bit_get(w, i * PUF_REP_N));
    printf("hata testi: her blokta 1 bit cevrildi (%u bit)\n", PUF_MSG_BITS);
#elif PUF_HATA_TESTI == 2
    bit_put(w, 5 * PUF_REP_N, !bit_get(w, 5 * PUF_REP_N));
    bit_put(w, 5 * PUF_REP_N + 1, !bit_get(w, 5 * PUF_REP_N + 1));
    printf("hata testi: blok 5'te 2 bit cevrildi\n");
#endif
    unsigned dz = fe_reproduce(w, puf_helper_fe, PUF_MSG_BITS, PUF_REP_N, wr);
    printf("yeniden uretim: duzeltilen bit %u\n", dz);
#endif
    alt_u32 t2 = alt_nticks();
 
    int ret = puf_derive_keypair(wr, PUF_CW_BITS, d, q);
    alt_u32 t3 = alt_nticks();
    memset(w, 0, sizeof w);
    memset(wr, 0, sizeof wr);
    if (ret != 0) {
        printf("HATA: anahtar turetilemedi (%d)\n", ret);
        return 1;
    }
 
    hex_bas("Q = ", q, 64);
    printf("sure (tick, %u/s): olcum %lu, maske+FE %lu, keygen %lu\n", (unsigned)alt_ticks_per_second(),
           (unsigned long)(t1 - t0), (unsigned long)(t2 - t1), (unsigned long)(t3 - t2));
 
    // d burada imza icin kullanilabilir; is bitince silinmeli.
    memset(d, 0, sizeof d);
    while (1)
        ;
    return 0;
}
 