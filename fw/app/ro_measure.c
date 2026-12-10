// RO dizisi ölçümü: her RO'yu REPEAT kez ölçer, JTAG UART'a CSV basar.
// pio_ctrl  (7 bit çıkış): bit0 = start, bit6..1 = ro sel
// pio_count (17 bit giriş): bit16 = done, bit15..0 = count
#include <stdio.h>
#include "system.h"
#include "altera_avalon_pio_regs.h"

#define N_RO     1024
#define REPEAT   6
#define DONE_BIT (1u << 16)

static unsigned measure(unsigned sel)
{
    unsigned v;

    IOWR_ALTERA_AVALON_PIO_DATA(PIO_CTRL_BASE, sel << 1);        // önce sel, start=0
    IOWR_ALTERA_AVALON_PIO_DATA(PIO_CTRL_BASE, (sel << 1) | 1);  // start=1

    do {
        v = IORD_ALTERA_AVALON_PIO_DATA(PIO_COUNT_BASE);
    } while (!(v & DONE_BIT));                                   // ~82 mikrosn sürer

    IOWR_ALTERA_AVALON_PIO_DATA(PIO_CTRL_BASE, sel << 1);        // start=0
    while (IORD_ALTERA_AVALON_PIO_DATA(PIO_COUNT_BASE) & DONE_BIT)
        ;                                                        // FSM IDLE'a dönsün

    return v & 0xFFFF;
}

int main(void)
{
    printf("tur,ro,count\n");
    for (int r = 0; r < REPEAT; r++)
        for (unsigned i = 0; i < N_RO; i++)
            printf("%d,%u,%u\n", r, i, measure(i));
    printf("bitti\n");
    while (1)
        ;
    return 0;
}
