// PUF parametreleri
#ifndef PUF_CONFIG_H
#define PUF_CONFIG_H

#define PUF_N_RO      1024u   // donanimdaki RO sayisi
#define PUF_K         8u      // 1-of-k maskeleme: 8 -> 128 bit, 4 -> 256 bit
#define PUF_REP_N     3u      // tekrar kodu uzunlugu (tek sayi; 1 = hata duzeltme yok)

#define PUF_W_BITS    (PUF_N_RO / PUF_K)              // maskelemeden cikan bit sayisi
#define PUF_MSG_BITS  (PUF_W_BITS / PUF_REP_N)        // kodun tasidigi mesaj biti
#define PUF_CW_BITS   (PUF_MSG_BITS * PUF_REP_N)      // FE'ye giren (kullanilan) w biti
#define PUF_W_BYTES   ((PUF_W_BITS + 7u) / 8u)

#endif
