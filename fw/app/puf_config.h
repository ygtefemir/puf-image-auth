// PUF parametreleri. Kod secimi (11 Ara): 1-of-4 maskeleme -> 256 bit, BCH(255,215,5).
#ifndef PUF_CONFIG_H
#define PUF_CONFIG_H

#include "fuzzy.h"

#define PUF_N_RO      1024u   // donanimdaki RO sayisi
#define PUF_K         4u      // 1-of-k maskeleme: 4 -> 256 bit, 8 -> 128 bit

#define PUF_W_BITS    (PUF_N_RO / PUF_K)        // maskelemeden cikan bit sayisi (256)
#define PUF_W_BYTES   ((PUF_W_BITS + 7u) / 8u)
#define PUF_MSG_BITS  FE_M_BITS                 // FE rastgele mesaj biti (215)
#define PUF_CW_BITS   FE_W_BITS                 // FE'ye giren (kullanilan) w biti (255)

#if PUF_CW_BITS > PUF_W_BITS
#error "BCH kod sozcugu maskelemeden cikan bitten uzun: PUF_K'yi kucult"
#endif

#endif
