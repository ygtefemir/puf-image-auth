// PUF -> maskeleme -> fuzzy extractor -> P-256 anahtar. Iki mod:
//   PUF_ENROLL 1: kayit. Helper verisini C dizisi olarak basar -> helper_data.h'ye yapistir.
//   PUF_ENROLL 0: yeniden uretim. helper_data.h'yi kullanir, Q'yu basar.
// Ozel anahtar (d) hicbir modda basilmaz.
#include <stdio.h>
#include <string.h>
#include "sys/alt_alarm.h"
#include "puf_config.h"
#include "puf_hw.h"
#include "puf_mask.h"
#include "fuzzy.h"
#include "puf_key.h"
#include "sign_proto.h"

#ifndef PUF_ENROLL
#define PUF_ENROLL 0
#endif

// Hata enjeksiyonu (yalniz acilis modunda): 0 kapali,
// 1 = 255 bite yayilmis 5 bit cevir (beklenen: ayni Q, duzeltilen 5),
// 2 = 6 bit cevir (beklenen: "cozulemedi" ya da farkli Q).
#ifndef PUF_HATA_TESTI
#define PUF_HATA_TESTI 0
#endif

#if !PUF_ENROLL && PUF_HATA_TESTI
static const uint8_t hata_konum[6] = {0, 51, 102, 153, 204, 254};
#endif

#if !PUF_ENROLL
#include "helper_data.h"
#include "bitops.h"   // puf_helper_mask[PUF_W_BITS], puf_helper_fe[PUF_W_BYTES]
#endif

static uint16_t count[PUF_N_RO];

#if !PUF_ENROLL
// Imza isteginde cagrilir: olc -> maske -> FE -> d. d'yi cagiran siler.
static int puf_d_uret(uint8_t d[32])
{
    uint8_t w[PUF_W_BYTES], wr[PUF_W_BYTES];
    int ret = -1;

    puf_read_counts(count, PUF_N_RO);
    if (mask_reproduce(count, PUF_N_RO, PUF_K, puf_helper_mask, w) == 0) {
        if (fe_reproduce(w, puf_helper_fe, wr) >= 0)
            ret = puf_derive_priv(wr, PUF_CW_BITS, d);
    }
    guvenli_sil(w, sizeof w);
    guvenli_sil(wr, sizeof wr);
    guvenli_sil(count, sizeof count);
    return ret;
}
#endif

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

    //printf("PUF: %u RO, 1-of-%u -> w %u bit, BCH(%u,%u,%u), sizinti %u bit\n",
    //       PUF_N_RO, PUF_K, PUF_W_BITS, BCH_N, BCH_K, BCH_T, BCH_N - BCH_K);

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
    fe_enroll(w, m, h);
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
#if PUF_HATA_TESTI
    unsigned n_hata = (PUF_HATA_TESTI == 1) ? 5 : 6;
    for (unsigned i = 0; i < n_hata; i++)
        bit_put(w, hata_konum[i], !bit_get(w, hata_konum[i]));
    printf("hata testi: %u bit cevrildi\n", n_hata);
#endif
    int dz = fe_reproduce(w, puf_helper_fe, wr);
    if (dz < 0) {
        printf("HATA: BCH cozulemedi (5'ten fazla bit donmus)\n");
        return 1;
    }
    printf("yeniden uretim: duzeltilen bit %d\n", dz);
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

#if PUF_ENROLL
    guvenli_sil(d, sizeof d);
    printf("kayit bitti: helper_data.h'yi kaydet, PUF_ENROLL=0 ile derle\n");
    while (1)
        ;
#else
    // Oz-kontrol: imzada kullanilacak yol (puf_d_uret) keygen'deki d'yi veriyor mu?
    uint8_t d2[32];
    int ayni = (puf_d_uret(d2) == 0) && (memcmp(d, d2, 32) == 0);
    guvenli_sil(d, sizeof d);
    guvenli_sil(d2, sizeof d2);
    printf("d tutarli: %s\n", ayni ? "evet" : "HAYIR");

    // Komut dongusu: laptop "SIGN <ozet||nonce>" yollar, kart "SIGNED <r||s>" doner.
    // d RAM'de tutulmaz: her istekte PUF'tan yeniden uretilir, imzadan sonra silinir.
    static char satir[PROTO_SATIR_MAX];
    printf("READY\n");
    fflush(stdout);
    for (;;) {
        int n = proto_satir_oku(satir, sizeof satir);
        if (n == -1) {
            printf("ERR tasma\n");
            fflush(stdout);
            continue;
        }
        if (n <= 0)
            continue;                       // bos satir
        alt_u32 s0 = alt_nticks();
        if (proto_isle(satir, puf_d_uret) == 0)
            printf("DBG d+imza %lu tick\n", (unsigned long)(alt_nticks() - s0));
        fflush(stdout);
    }
#endif
    return 0;
}
