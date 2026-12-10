// PUF biti (duzeltilmis w) -> P-256 anahtar cifti.
// d = SHA-256("PUF-P256" || sayac || w). p256-m'de d'den Q hesaplayan acik fonksiyon yok;
// bu yuzden p256_gen_keypair()'in cektigi "rastgele" baytlar keygen sirasinda d olarak verilir.
// p256-m d gecersizse (d = 0 ya da d >= n) en fazla 4 kez yeniden ister; sayac her
// istekte artar, sonuc yine deterministik kalir.
#ifndef PUF_KEY_H
#define PUF_KEY_H

#include <stdint.h>

// Senin mevcut rastgele kaynagin. Eskiden p256_generate_random() icindeki kodu
// bu isimli fonksiyona tasi (imza ve nonce icin bu kullanilir).
int platform_random(uint8_t *output, unsigned output_size);

// 0: basarili, digerleri p256-m hata kodu.
int puf_derive_keypair(const uint8_t *w, unsigned w_bits, uint8_t priv[32], uint8_t pub[64]);

// puf_derive_keypair ile aynı d'yi verir:
// ayni sayac sirasi, ayni gecerlilik kurali (1 <= d < n, en fazla 4 deneme).
// 0: basarili, -1: 4 denemede gecerli d yok.
int puf_derive_priv(const uint8_t *w, unsigned w_bits, uint8_t priv[32]);

// memset derleyici tarafindan "kullanilmayan yazma" diye silinebilir;
// volatile isaretci ile yazma silinmez.
static inline void guvenli_sil(void *p, unsigned n)
{
    volatile uint8_t *v = (volatile uint8_t *)p;
    while (n--)
        *v++ = 0;
}
#endif
