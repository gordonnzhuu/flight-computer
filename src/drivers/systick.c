#include "systick.h"
#include "registers.h"

/*
 * ARM naming (core_cm4.h, PM0214): CPU parts such as SysTick
 *   register = PART->REG            SysTick->CTRL
 *   bit      = PART_REG_BIT_Msk     SysTick_CTRL_ENABLE_Msk
 *   bit num  = PART_REG_BIT_Pos     SysTick_CTRL_ENABLE_Pos
 *
 * _Pos = the bit's number               COUNTFLAG_Pos = 16
 * _Msk = the value with that bit on     COUNTFLAG_Msk = (1u << 16)
 *
 * Turn on or check a bit:     use _Msk
 * Put a number in a field:    (value << ..._Pos)
 */

void systick_init(void) {
    SysTick->LOAD = (SYSCLK_HZ / 1000u) - 1; // (16000000 ticks/1 sec) * (1 sec/1000 ms) = 16000 ticks/ms, 15999
    SysTick->VAL = 0;
    /*
     * SysTick->CTRL: SysTick control and status register (PM0214, section 4.5.1, page 247)
     *
     * Bit 16  COUNTFLAG  1 = timer reached 0 since the last read (reading clears it)
     * Bit 2   CLKSOURCE  0 = AHB/8 (2 MHz), 1 = processor clock (16 MHz)
     * Bit 1   TICKINT    0 = no interrupt at 0, 1 = interrupt at 0
     * Bit 0   ENABLE     0 = timer off, 1 = timer on
     *
     * All other bits are reserved, keep them 0.
     * When on: loads STK_LOAD, counts down to 0, sets COUNTFLAG, then repeats.
     */
    SysTick->CTRL = SysTick_CTRL_ENABLE_Msk | SysTick_CTRL_CLKSOURCE_Msk; // set bit 2 and bit 0
}

void delay_ms(uint32_t ms) { 
    SysTick->VAL = 0;
    while (ms > 0) {
        if (SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) { // COUNTFLAG: 1 ms has passed
            ms--;
        }
    }
}