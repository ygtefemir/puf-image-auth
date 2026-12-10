// Laptop <-> kart imza protokolu (JTAG UART, hex metin, satir satir).
//   laptop -> kart : SIGN <64 hex ozet><32 hex nonce>\n      (48 bayt)
//   kart -> laptop : SIGNED <128 hex r||s>\n                  (64 bayt)
//   bozuk satir    : ERR <sebep>\n
// Kart imzalar: e = SHA-256(ozet || nonce), imza = ECDSA-P256(d, e).
// PROTO_DEBUG 1 ise kart cozdugu alanlari "DBG ..." satiri olarak da basar;
// laptop SIGNED/ERR disindaki satirlari yok sayar.
#ifndef SIGN_PROTO_H
#define SIGN_PROTO_H

#include <stdint.h>

#define PROTO_OZET_B   32u
#define PROTO_NONCE_B  16u
#define PROTO_SATIR_MAX 128u    // "SIGN " (5) + 96 hex = 101 karakter; pay birakildi

// Bir satiri karakter karakter okur (getchar). \r yutulur, \n satiri bitirir.
// Donus: satir uzunlugu (>= 0); -1 satir tampona sigmadi (sonraki \n'e kadar atlandi);
//        -2 girdi bitti (EOF, yalniz laptop testinde olur).
int proto_satir_oku(char *buf, unsigned cap);

// d'yi ureten fonksiyon
typedef int (*proto_d_fn)(uint8_t d[32]);

// Bir satiri isler, cevabi stdout'a basar. d yalniz imza aninda uretilir ve
// imzadan hemen sonra silinir; RAM'de kalmaz.
// 0 imza basildi, <0 hata satiri basildi.
int proto_isle(const char *satir, proto_d_fn d_uret);

#endif
