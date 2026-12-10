// pio_ctrl : bit0 = start, bit10..1 = sel
// pio_count : bit16 = done, bit15..0 = count
#include "puf_hw.h"
#include "system.h"
#include "altera_avalon_pio_regs.h"

#define DONE_BIT (1u << 16)

static uint16_t measure(unsigned sel)
{
    unsigned v;

    IOWR_ALTERA_AVALON_PIO_DATA(PIO_CTRL_BASE, sel << 1);
    IOWR_ALTERA_AVALON_PIO_DATA(PIO_CTRL_BASE, (sel << 1) | 1);
    do {
        v = IORD_ALTERA_AVALON_PIO_DATA(PIO_COUNT_BASE);
    } while (!(v & DONE_BIT));

    IOWR_ALTERA_AVALON_PIO_DATA(PIO_CTRL_BASE, sel << 1);
    while (IORD_ALTERA_AVALON_PIO_DATA(PIO_COUNT_BASE) & DONE_BIT)
        ;
    return (uint16_t)(v & 0xFFFF);
}

void puf_read_counts(uint16_t *count, unsigned n_ro)
{
    for (unsigned i = 0; i < n_ro; i++)
        count[i] = measure(i);
}

void puf_read_counts_one(unsigned ro, uint16_t *count)
{
    *count = measure(ro);
}
