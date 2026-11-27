

#include "timer.h"
#include "io.h"
#include "types.h"

#define PIT_CMD     0x43u
#define PIT_CH0     0x40u
#define TICK_MS     10u
#define PIT_DIVISOR 11932u

static void pit_wait_tick(void)
{

    outb(PIT_CMD, 0x30);
    outb(PIT_CH0, (u8)(PIT_DIVISOR & 0xFFu));
    outb(PIT_CH0, (u8)(PIT_DIVISOR >> 8));

    for (;;) {
        outb(PIT_CMD, 0x00);
        u16 count = (u16)(inb(PIT_CH0) | ((u16)inb(PIT_CH0) << 8));
        if (count == 0 || count > 0x8000u)
            return;
    }
}

void timer_delay_ms(u32 ms)
{
    while (ms >= TICK_MS) {
        pit_wait_tick();
        ms -= TICK_MS;
    }
    if (ms)
        pit_wait_tick();
}
