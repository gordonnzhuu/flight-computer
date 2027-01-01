#include <stdint.h>

/* Three hardware registers, by address (from the reference manual, RM0390). */
#define RCC_AHB1ENR (*(volatile uint32_t *)0x40023830)
#define GPIOA_MODER (*(volatile uint32_t *)0x40020000) // GPIOA mode register starting address (page 58)
#define GPIOA_BSRR  (*(volatile uint32_t *)0x40020018) // GPIOA_MODER + BSRR offset (page 187, 7.4.7)
#define GPIOC_MODER (*(volatile uint32_t *)0x40020800) // GPIOC mode register starting address (page 58)
#define GPIOC_IDR   (*(volatile uint32_t *)0x40020810) // GPIOC_MODER + IDR offset (page 187, 7.4.5)

int main(void)
{
    RCC_AHB1ENR |= (1u << 0);    /* turn on GPIO port A */
    RCC_AHB1ENR |= (1u << 2);    /* turn on GPIO port C */
    (void)RCC_AHB1ENR;           /* short wait for it to start */

    GPIOA_MODER &= ~(3u << 10);  // clear old mode, makes PA5 an input by setting its two mode bits to 00
    GPIOA_MODER |= (1u << 10);   // makes PA5 (LED) an output

    GPIOC_MODER &= ~(3u << 26);  // makes PC13 an input by setting its two mode bits to 00
    
    uint32_t was_pressed = 0;
    uint32_t led_on = 0;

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
    }
}