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
 * 
 *  * naming convention:  register = PART->REG   (USART2->CR1)
 *                        bit      = PART_REG_BIT (USART_CR1_UE)
 * 
 */
void uart_init(void) {
    // 1.
    RCC->APB1ENR |= RCC_APB1ENR_USART2EN; // enable USART2EN clock enable on bit 17
    (void)RCC->APB1ENR; // short wait for it to start
    // 2. 
    GPIOA->MODER &= ~(3u << 4); // clear PA2's mode bits before setting the new mode
    GPIOA->MODER |= (2u << 4); // makes PA2 an alternative function

    GPIOA->AFR[0] &= ~(15u << 8);   // clear AFRL2
    GPIOA->AFR[0] |= (7u << 8);     // AF7 = USART2_TX (PA2, datasheet page 58, RM0390 page 189)
    // 3. 
    USART2->BRR = 139; // 16Mhz / 115200 baud = 138.9
    // 4. 
    USART2->CR1 = USART_CR1_UE | USART_CR1_TE; // set USART enable (bit 13) and TE transmitter enable (bit 3)
}

void uart_send_char(char c) {
    // 1. wait until the UART is ready for a letter
    while ((USART2->SR & USART_SR_TXE) == 0); // waits until uart is ready for the next letter, bit 7 is TXE (page 814) 
    // 2. give it the letter
    USART2->DR = c;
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