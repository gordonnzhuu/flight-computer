#include <stdint.h>

/* Three hardware registers, by address (from the reference manual, RM0390). */
#define RCC_AHB1ENR (*(volatile uint32_t *)0x40023830)
#define GPIOA_MODER (*(volatile uint32_t *)0x40020000)
#define GPIOA_BSRR  (*(volatile uint32_t *)0x40020018)

static void delay(void)
{
    for (volatile uint32_t i = 0; i < 800000; i++) {
    }
}

int main(void)
{
    RCC_AHB1ENR |= (1u << 0);    /* turn on GPIO port A */
    (void)RCC_AHB1ENR;           /* short wait for it to start */

    GPIOA_MODER &= ~(3u << 10);  /* clear the 2 mode bits for pin 5 */
    GPIOA_MODER |= (1u << 10);   /* 01 = output */

    while (1) {
        GPIOA_BSRR = (1u << 5);  /* LED on */
        delay();
        GPIOA_BSRR = (1u << 21); /* LED off (5 + 16) */
        delay();
    }
}