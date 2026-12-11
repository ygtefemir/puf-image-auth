// BCH(255,215,5), x^8+x^4+x^3+x^2+1 (0x11d).

#ifndef ECC_BCH_H
#define ECC_BCH_H

#include <stdint.h>

#define BCH_N    255u
#define BCH_T    5u
#define BCH_PAR  40u                  // derece(g) = m*t
#define BCH_K    (BCH_N - BCH_PAR)    // 215

// msg: BCH_K bit (paketli, LSB once)
void bch_encode(const uint8_t *msg, uint8_t *cw);

// cw yerinde duzeltilir. Donus: duzeltilen bit sayisi (0..T),
// -1: T'den fazla hata saptandi (cw degismez)
int bch_decode(uint8_t *cw);

// Mesaj bitlerini kod sozcugunden ayirir
void bch_extract(const uint8_t *cw, uint8_t *msg);

#endif
