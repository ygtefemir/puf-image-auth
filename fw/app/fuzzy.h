// Code-offset fuzzy extractor.
// Kayıt:          c = Enc(m)  (m random),  h = w XOR c   -> h kayıtlanır
// Yeniden uretim: c' = w' XOR h = c XOR e,  m = Dec(c'),  c = Enc(m),  w = h XOR c
#ifndef FUZZY_H
#define FUZZY_H

#include <stdint.h>

void fe_enroll(const uint8_t *w, const uint8_t *m, unsigned msg_bits, unsigned n,
               uint8_t *h);

// w_out: duzeltilmis w (msg_bits*n bit). Donus: duzeltilen bit sayisi.
unsigned fe_reproduce(const uint8_t *w2, const uint8_t *h, unsigned msg_bits, unsigned n,
                      uint8_t *w_out);

#endif
