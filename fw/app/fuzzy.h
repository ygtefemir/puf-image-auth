// Code-offset fuzzy extractor
// Kayit:          c = Enc(m)  (m rastgele 215 bit),  h = w XOR c   -> h acik saklanir
// Yeniden uretim: c' = w' XOR h = c XOR e,  c = Dec(c'),  w = h XOR c
// Uzunluk: w'nin ilk 255 biti kullanilir (256. bit kullanilmaz, 0 yapilir).
// Sizinti: h, w hakkinda en fazla 255 - 215 = 40 bit bilgi verir.
#ifndef FUZZY_H
#define FUZZY_H

#include <stdint.h>
#include "ecc_bch.h"

#define FE_W_BITS  BCH_N    // kullanilan w biti
#define FE_M_BITS  BCH_K    // rastgele mesaj biti

void fe_enroll(const uint8_t *w, const uint8_t *m, uint8_t *h);

// w_out: duzeltilmis w (FE_W_BITS bit). Donus: duzeltilen bit sayisi,
// -1: cozulemedi (t'den fazla hata saptandi); w_out o zaman sifirlanir.
int fe_reproduce(const uint8_t *w2, const uint8_t *h, uint8_t *w_out);

#endif
