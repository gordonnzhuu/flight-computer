#include <stdint.h>

#define SYSCLK_HZ 16000000u // HSI, internal 16MHz RC oscillator

/* Three hardware registers, by address (from the reference manual, RM0390). */
#define RCC_AHB1ENR (*(volatile uint32_t *)0x40023830)
#define GPIOA_MODER (*(volatile uint32_t *)0x40020000) // GPIOA mode register starting address (page 58)
#define GPIOA_BSRR  (*(volatile uint32_t *)0x40020018) // GPIOA_MODER + BSRR offset (page 187, 7.4.7)
#define GPIOC_MODER (*(volatile uint32_t *)0x40020800) // GPIOC mode register starting address (page 58)
#define GPIOC_IDR   (*(volatile uint32_t *)0x40020810) // GPIOC_MODER + IDR offset (page 187, 7.4.5)

// SysTick Timer (STK) (page 246)
#define STK_CTRL    (*(volatile uint32_t *)0xE000E010) // SysTick control and status register
#define STK_LOAD    (*(volatile uint32_t *)0xE000E014) // SysTick reload value register
#define STK_VAL     (*(volatile uint32_t *)0xE000E018) // SysTick current value register

static void systick_init(void) {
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

static void delay_ms(uint32_t ms) { 
    STK_VAL = 0;
    while (ms > 0) {
        if (STK_CTRL & (1u << 16)) { // COUNTFLAG: 1 ms has passed
            ms--;
        }
    }
}

int main(void)
{
    RCC_AHB1ENR |= (1u << 0);    /* turn on GPIO port A */
    RCC_AHB1ENR |= (1u << 2);    /* turn on GPIO port C */
    (void)RCC_AHB1ENR;           /* short wait for it to start */

    GPIOA_MODER &= ~(3u << 10);  // clear old mode, makes PA5 an input by setting its two mode bits to 00
    GPIOA_MODER |= (1u << 10);   // makes PA5 (LED) an output

    GPIOC_MODER &= ~(3u << 26);  // makes PC13 an input by setting its two mode bits to 00
    
    systick_init();
    
    uint32_t was_pressed = 0;
    uint32_t led_on = 0;

    systick_init();

    while (1) {
        uint32_t pressed = ((GPIOC_IDR & (1u << 13)) == 0); // 1 if button is pressed, o/w 0

        if (was_pressed == 0 && pressed == 1) {
            led_on = !led_on; // flip state

            if (led_on) {
                GPIOA_BSRR = (1u << 5); // LED on, BS5, Bit Set Pin 5 (page 187)
            } else {
                GPIOA_BSRR = (1u << 21); // LED off, BR5, Bit Reset Pin 5 (page 187)
            }
        }
        was_pressed = pressed; // saves what the button is doing now
        delay_ms(20); // debounce
    }
}