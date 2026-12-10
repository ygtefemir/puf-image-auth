// 1-of-k maskeleme. Grup g = RO k*g .. k*g+k-1.
// Kayit: her grupta sayim farki en buyuk cift (a<b, grup ici yerel no) secilir.
// Helper[g] = (a << 4) | b  -> acik veri; hangi RO'nun hizli oldugunu soylemez.
// Bit = count[a] > count[b].
#ifndef PUF_MASK_H
#define PUF_MASK_H

#include <stdint.h>

// helper: n_ro/k bayt, bits: (n_ro/k + 7)/8 bayt. Donus: en kucuk secilen fark (sayim).
unsigned mask_enroll(const uint16_t *count, unsigned n_ro, unsigned k,
                     uint8_t *helper, uint8_t *bits);

// Kayittaki ciftleri kullanir, yeniden secim YAPMAZ. Bozuk helper -> -1, yoksa 0.
int mask_reproduce(const uint16_t *count, unsigned n_ro, unsigned k,
                   const uint8_t *helper, uint8_t *bits);

#endif
