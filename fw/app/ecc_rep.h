// Tekrar kodu: her mesaj biti n kez yazilir; cozme = n bitte cogunluk oyu.
// n tek sayi olmali; blok basina en fazla (n-1)/2 hata duzeltir.
// BCH'ye gecilirse ayni iki fonksiyon imzasiyla yeni bir ecc_*.c yazilir,
// fuzzy.c'de yalniz iki cagri degisir.
#ifndef ECC_REP_H
#define ECC_REP_H

#include <stdint.h>

void rep_encode(const uint8_t *msg, unsigned msg_bits, unsigned n, uint8_t *cw);

// Donus: duzeltilen bit sayisi (olcum/rapor icin).
unsigned rep_decode(const uint8_t *cw, unsigned msg_bits, unsigned n, uint8_t *msg);

#endif
