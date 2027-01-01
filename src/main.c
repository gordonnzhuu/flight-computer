#include <stdint.h>

#include "registers.h"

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
/* Steps to setup hardware
 * 1. Clock     How do I turn it on?
 * 2. Pins      Which pins, and how do I connect them?
 * 3. Settings  What speed and options do I need?
 * 4. Enable    How do I start it?
 * 5. Use it    How do I know it's ready, and where does the data go?
 * 
 * 1-4 init, 5 in loop
 */
static void uart_init(void) {
    // 1.
    RCC_APB1ENR |= (1u << 17); // enable USART2EN clock enable on bit 17
    (void)RCC_APB1ENR; // short wait for it to start
    // 2. 
    GPIOA_MODER &= ~(3u << 4); // clear PA2's mode bits before setting the new mode
    GPIOA_MODER |= (2u << 4); // makes PA2 an alternative function

    GPIOA_AFRL &= ~(15u << 8);   // clear AFRL2
    GPIOA_AFRL |= (7u << 8); // (page 58 datasheet, look up the AF7 number and set it using page 189 rm0390)
    // 3. 
    USART2_BRR = 139; // 16Mhz / 115200 baud = 138.9
    // 4. 
    USART2_CR1 = (1u << 13) | (1u << 3); // set USART enable (bit 13) and TE transmitter enable (bit 3)
}

static void uart_send_char(char c) {
    // 1. wait until the UART is ready for a letter
    while ((USART2_SR & (1u << 7)) == 0);
    // 2. give it the letter
    USART2_DR = c;
}

static void uart_send_string(const char *s) {
    while (*s != 0) { // loop until it reaches the null character, '\0' = 0
        uart_send_char(*s); 
        s++; // next character
    }
}

static void uart_send_number(uint32_t n) {
    char digits[10];    // uint32_t has at most 10 digits
    uint32_t count = 0; // # of digits stored
    
    // extract digits
    do {
        digits[count] = n % 10 + '0'; // convert digit into its ASCII character
        count++;
        n = n / 10;
    } while (n != 0);

    // send digits
    while (count > 0) {
        count--;
        uart_send_char(digits[count]);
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