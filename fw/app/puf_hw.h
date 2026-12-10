// RO dizisinden ham sayim okuma (ro_measure.c'deki measure() ile ayni el sikismasi).
#ifndef PUF_HW_H
#define PUF_HW_H

#include <stdint.h>

void puf_read_counts(uint16_t *count, unsigned n_ro);

// Tek RO (platform_random icin).
void puf_read_counts_one(unsigned ro, uint16_t *count);

#endif
