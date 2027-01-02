#include "uart.h"
#include "board.h"

#define UART_BAUD 115200u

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

/*
 * GPIO MODER: 2 bits per pin (RM0390, page 185). Example: pin 5
 *
 *   Clear first:  GPIOA->MODER &= ~GPIO_MODER_MODER5;
 *
 *   Then set:     (nothing)              00 = input
 *                 GPIO_MODER_MODER5_0    01 = output
 *                 GPIO_MODER_MODER5_1    10 = alternate function (UART, I2C, SPI)
 *                 GPIO_MODER_MODER5      11 = analog
 *
 *   _0 = lower bit, _1 = upper bit, no ending = both bits
 */

void uart_init(void) {
    // 1.
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;  // enable GPIOAEN clock 
    RCC->APB1ENR |= RCC_APB1ENR_USART2EN; // enable USART2EN clock 
    (void)RCC->APB1ENR; // short wait for it to start
    // 2. 
    GPIOA->MODER &= ~GPIO_MODER_MODER2;   // clear PA2's mode bits before setting the new mode
    GPIOA->MODER |= GPIO_MODER_MODER2_1;  // makes PA2 an alternate function

    GPIOA->AFR[0] &= ~GPIO_AFRL_AFSEL2;                // clear PA2's alternate function low register
    GPIOA->AFR[0] |= (7u << GPIO_AFRL_AFSEL2_Pos);     // AF7 = USART2_TX (PA2, datasheet page 58, RM0390 page 189)
    // 3. 
    USART2->BRR = (SYSCLK_HZ + UART_BAUD / 2u) / UART_BAUD; // 16Mhz / 115200 baud = 138.9, rounded to 139 (adding half the baud makes C round to nearest)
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