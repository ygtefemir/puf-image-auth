#include <stdio.h>
#include <string.h>
#include "sign_proto.h"
#include "sha256.h"
#include "p256-m.h"
#include "puf_key.h"

#ifndef PROTO_DEBUG
#define PROTO_DEBUG 0
#endif

int proto_satir_oku(char *buf, unsigned cap)
{
    unsigned n = 0;
    int tasti = 0;

    for (;;) {
        int c = getchar();          // Nios HAL: karakter gelene kadar bekler
        if (c == '\r' || c == '\n') //satır sonu
            break;
        if (c == EOF)
            return -2;
        if (n + 1 < cap)
            buf[n++] = (char)c;
        else
            tasti = 1;              // satir sonuna kadar oku ama sakla(ma)
    }
    buf[n] = '\0';
    return tasti ? -1 : (int)n;
}

// Tek hex karakter -> 0..15, gecersizse -1.
static int hex_deger(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

// 2*n hex karakter -> n bayt. Gecersiz karakter varsa -1.
static int hex_coz(const char *s, uint8_t *out, unsigned n)
{
    for (unsigned i = 0; i < n; i++) {
        int y = hex_deger(s[2 * i]), a = hex_deger(s[2 * i + 1]);
        if (y < 0 || a < 0)
            return -1;
        out[i] = (uint8_t)((y << 4) | a);
    }
    return 0;
}

static void hex_bas(const uint8_t *p, unsigned n)
{
    for (unsigned i = 0; i < n; i++)
        printf("%02x", p[i]);
}

static int hata(const char *sebep)
{
    printf("ERR %s\n", sebep);
    fflush(stdout);
    return -1;
}

int proto_isle(const char *satir, proto_d_fn d_uret)
{
    static const char komut[] = "SIGN ";
    const unsigned hex_uz = 2 * (PROTO_OZET_B + PROTO_NONCE_B);   // 96
    uint8_t veri[PROTO_OZET_B + PROTO_NONCE_B];                  // ozet || nonce
    uint8_t e[32], imza[64], d[32];

    if (strncmp(satir, komut, sizeof komut - 1) != 0)
        return hata("komut");
    satir += sizeof komut - 1;
    if (strlen(satir) != hex_uz)
        return hata("uzunluk");
    if (hex_coz(satir, veri, sizeof veri) != 0)
        return hata("hex");

#if PROTO_DEBUG
    printf("DBG ozet=");  hex_bas(veri, PROTO_OZET_B);
    printf(" nonce=");    hex_bas(veri + PROTO_OZET_B, PROTO_NONCE_B);
    printf("\n");
#endif

    sha256(veri, sizeof veri, e);                   // e = SHA-256(ozet || nonce)
    if (d_uret(d) != 0) {
        guvenli_sil(d, sizeof d);
        return hata("puf");
    }
    int ret = p256_ecdsa_sign(imza, d, e, sizeof e);
    guvenli_sil(d, sizeof d);  
    if (ret != P256_SUCCESS)
        return hata("imza");

#if PROTO_DEBUG
    printf("DBG e=");  hex_bas(e, sizeof e);  printf("\n");
#endif
    printf("SIGNED ");
    hex_bas(imza, sizeof imza);
    printf("\n");
    fflush(stdout);
    return 0;
}
