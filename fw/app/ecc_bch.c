#include <string.h>
#include "ecc_bch.h"
#include "bitops.h"

// g(x) = m1*m3*m5*m7*m9.

#define BCH_G  0x1337dd3ad11ULL

#define BCH_S  (2u * BCH_T)          // sendrom sayisi
#define BM_SZ  (2u * BCH_T + 2u)     // BM polinom dizisi boyu

static uint8_t gf_exp[2 * 255];      // alfa^i, i = 0..509 (mod almadan carpim icin)
static uint8_t gf_log[256];
static int gf_hazir;

static void gf_init(void)
{
    unsigned x = 1;
    for (unsigned i = 0; i < 255; i++) {
        gf_exp[i] = (uint8_t)x;
        gf_log[x] = (uint8_t)i;
        x <<= 1;
        if (x & 0x100)
            x ^= 0x11d;
    }
    for (unsigned i = 255; i < 2 * 255; i++)
        gf_exp[i] = gf_exp[i - 255];
    gf_hazir = 1;
}

static uint8_t gf_mul(uint8_t a, uint8_t b)
{
    if (a == 0 || b == 0)
        return 0;
    return gf_exp[gf_log[a] + gf_log[b]];
}

static uint8_t gf_div(uint8_t a, uint8_t b)   // b != 0
{
    if (a == 0)
        return 0;
    return gf_exp[gf_log[a] + 255 - gf_log[b]];
}

void bch_encode(const uint8_t *msg, uint8_t *cw)
{
    // c(x) = m(x) x^40 + (m(x) x^40 mod g(x)). Bolme LFSR'i, en yuksek dereceden baslar.
    const uint64_t maske = (1ULL << BCH_PAR) - 1;
    uint64_t kalan = 0;

    for (int i = (int)BCH_K - 1; i >= 0; i--) {
        unsigned geri = bit_get(msg, (unsigned)i) ^ (unsigned)((kalan >> (BCH_PAR - 1)) & 1u);
        kalan = (kalan << 1) & maske;
        if (geri)
            kalan ^= BCH_G & maske;
    }

    memset(cw, 0, (BCH_N + 7) / 8);
    for (unsigned i = 0; i < BCH_PAR; i++)
        bit_put(cw, i, (unsigned)((kalan >> i) & 1u));
    for (unsigned i = 0; i < BCH_K; i++)
        bit_put(cw, BCH_PAR + i, bit_get(msg, i));
}

void bch_extract(const uint8_t *cw, uint8_t *msg)
{
    memset(msg, 0, (BCH_K + 7) / 8);
    for (unsigned i = 0; i < BCH_K; i++)
        bit_put(msg, i, bit_get(cw, BCH_PAR + i));
}

int bch_decode(uint8_t *cw)
{
    uint8_t S[BCH_S + 1];
    unsigned var = 0;

    if (!gf_hazir)
        gf_init();

    // Sendromlar: S_j = r(alfa^j), j = 1..2t. Hepsi 0 ise hata yok.
    for (unsigned j = 1; j <= BCH_S; j++) {
        uint8_t s = 0;
        for (unsigned i = 0; i < BCH_N; i++)
            if (bit_get(cw, i))
                s ^= gf_exp[(i * j) % 255];
        S[j] = s;
        var |= s;
    }
    if (!var)
        return 0;

    // Berlekamp-Massey: S'yi ureten en kisa LFSR = hata konum polinomu Lambda(x).
    uint8_t C[BM_SZ] = {1}, B[BM_SZ] = {1}, T[BM_SZ];
    unsigned L = 0, m = 1;
    uint8_t b = 1;

    for (unsigned n = 0; n < BCH_S; n++) {
        uint8_t d = S[n + 1];                       // fark (discrepancy)
        for (unsigned i = 1; i <= L; i++)
            d ^= gf_mul(C[i], S[n + 1 - i]);

        if (d == 0) {
            m++;
            continue;
        }
        uint8_t kat = gf_div(d, b);
        memcpy(T, C, sizeof T);
        for (unsigned i = 0; i + m < BM_SZ; i++)    // C(x) -= (d/b) x^m B(x)
            C[i + m] ^= gf_mul(kat, B[i]);
        if (2 * L <= n) {
            L = n + 1 - L;
            memcpy(B, T, sizeof B);
            b = d;
            m = 1;
        } else {
            m++;
        }
    }
    if (L > BCH_T)
        return -1;

    // Chien aramasi: Lambda(alfa^-i) = 0 ise i. bit hatali.
    uint8_t konum[BCH_T];
    unsigned bulunan = 0;
    for (unsigned i = 0; i < BCH_N; i++) {
        uint8_t v = 0;
        for (unsigned k = 0; k <= L; k++)
            v ^= gf_mul(C[k], gf_exp[(255 - (i * k) % 255) % 255]);
        if (v == 0) {
            if (bulunan == BCH_T)
                return -1;
            konum[bulunan++] = (uint8_t)i;
        }
    }
    // Kok sayisi derece kadar degilse: t'den fazla hata (cozulemez).
    if (bulunan != L)
        return -1;

    for (unsigned e = 0; e < bulunan; e++)
        bit_put(cw, konum[e], !bit_get(cw, konum[e]));
    return (int)bulunan;
}
