#include "systick.h"
#include "registers.h"

void systick_init(void) {
    STK_LOAD = (SYSCLK_HZ / 1000u) - 1; // (16000000 ticks/1 sec) * (1 sec/1000 ms) = 16000 ticks/ms, 15999
    STK_VAL = 0;
    /*
     * STK_CTRL: SysTick control and status register (PM0214, section 4.5.1, page 247)
     *
     * Bit 16  COUNTFLAG  1 = timer reached 0 since the last read (reading clears it)
     * Bit 2   CLKSOURCE  0 = AHB/8 (2 MHz), 1 = processor clock (16 MHz)
     * Bit 1   TICKINT    0 = no interrupt at 0, 1 = interrupt at 0
     * Bit 0   ENABLE     0 = timer off, 1 = timer on
     *
     * All other bits are reserved, keep them 0.
     * When on: loads STK_LOAD, counts down to 0, sets COUNTFLAG, then repeats.
     */
    STK_CTRL = (1u << 2) | (1u << 0); // set bit 2 and bit 0
}

void delay_ms(uint32_t ms) { 
    STK_VAL = 0;
    while (ms > 0) {
        if (STK_CTRL & (1u << 16)) { // COUNTFLAG: 1 ms has passed
            ms--;
        }
    }
}