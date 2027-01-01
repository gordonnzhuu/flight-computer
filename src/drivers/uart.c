
#include "uart.h"
#include "registers.h"

/* Steps to setup hardware
 * 1. Clock     How do I turn it on?
 * 2. Pins      Which pins, and how do I connect them?
 * 3. Settings  What speed and options do I need?
 * 4. Enable    How do I start it?
 * 5. Use it    How do I know it's ready, and where does the data go?
 * 
 * 1-4 init, 5 in loop
 */
void uart_init(void) {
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

void uart_send_char(char c) {
    // 1. wait until the UART is ready for a letter
    while ((USART2_SR & (1u << 7)) == 0);
    // 2. give it the letter
    USART2_DR = c;
}

void uart_send_string(const char *s) {
    while (*s != 0) { // loop until it reaches the null character, '\0' = 0
        uart_send_char(*s); 
        s++; // next character
    }
}

void uart_send_number(uint32_t n) {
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