#include <stdint.h>

#include "drivers/registers.h"
#include "drivers/uart.h"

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

int main(void) {
    RCC_AHB1ENR |= (1u << 0);    /* turn on GPIO port A */
    RCC_AHB1ENR |= (1u << 2);    /* turn on GPIO port C */
    (void)RCC_AHB1ENR;           /* short wait for it to start */

    GPIOA_MODER &= ~(3u << 10);  // clear old mode, makes PA5 an input by setting its two mode bits to 00
    GPIOA_MODER |= (1u << 10);   // makes PA5 (LED) an output

    GPIOC_MODER &= ~(3u << 26);  // makes PC13 an input by setting its two mode bits to 00
    
    systick_init();
    uart_init();

    uint32_t was_pressed = 0;
    uint32_t led_on = 0;
    uint32_t pressed_count = 0;

    while (1) {
        uint32_t pressed = ((GPIOC_IDR & (1u << 13)) == 0); // 1 if button is pressed, o/w 0

        if (was_pressed == 0 && pressed == 1) {
            led_on = !led_on; // flip state

            pressed_count++;
            uart_send_number(pressed_count);
            uart_send_string("\r\n");

            if (led_on) {
                GPIOA_BSRR = (1u << 5); // LED on, BS5, Bit Set Pin 5 (page 187)
                uart_send_string("LED on\r\n");

            } else {
                GPIOA_BSRR = (1u << 21); // LED off, BR5, Bit Reset Pin 5 (page 187)
                uart_send_string("LED off\r\n");
            }
        }
        was_pressed = pressed; // saves what the button is doing now
        delay_ms(20); // debounce
    }
}