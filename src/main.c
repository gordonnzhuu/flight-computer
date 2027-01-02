#include <stdint.h>

#include "board.h"
#include "i2c.h"
#include "uart.h"
#include "systick.h"

int main(void) {
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN; // turn on GPIO port A 
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN; // turn on GPIO port C 
    (void)RCC->AHB1ENR;                  // short wait for it to start 

    GPIOA->MODER &= ~GPIO_MODER_MODER5;  // clear PA5's old mode
    GPIOA->MODER |= GPIO_MODER_MODER5_0; // 01, makes PA5 (LED) an output

    GPIOC->MODER &= ~GPIO_MODER_MODER13; // makes PC13 an input by setting its two mode bits to 00
    
    systick_init();
    uart_init();
    i2c_init();

    // bmp581 i2c chip id test
    delay_ms(10);
    uart_send_string("Asking sensor...\r\n");
    uint8_t id = i2c_read_reg(BMP581_ADDR, 0x01); // every BMP581 has 0x50 stored in register 0x01, and it never changes
    uart_send_string("Sensor ID: ");
    uart_send_number(id); // prints 80, which is 0x50
    uart_send_string("\r\n");

    // bmp581 i2c write reg test
    i2c_write_reg(BMP581_ADDR, 0x36, 0x00); // pressure off
    uart_send_string("Before: ");
    uart_send_number(i2c_read_reg(BMP581_ADDR, 0x36));
    i2c_write_reg(BMP581_ADDR, 0x36, 0x40);          // turn on pressure readings
    uart_send_string("\r\nAfter: ");
    uart_send_number(i2c_read_reg(BMP581_ADDR, 0x36));
    uart_send_string("\r\n");

    uint32_t was_pressed = 0;
    uint32_t led_on = 0;
    uint32_t pressed_count = 0;

    while (1) {
        uint32_t pressed = ((GPIOC->IDR & GPIO_IDR_ID13) == 0); // 1 if button (PC13) is pressed, o/w 0

        if (was_pressed == 0 && pressed == 1) {
            led_on = !led_on; // flip state

            pressed_count++;
            uart_send_number(pressed_count);
            uart_send_string("\r\n");

            if (led_on) {
                GPIOA->BSRR = GPIO_BSRR_BS5; // LED on, BS5, Bit Set Pin 5 (page 187)
                uart_send_string("LED on\r\n");

            } else {
                GPIOA->BSRR = GPIO_BSRR_BR5; // LED off, BR5, Bit Reset Pin 5 (page 187)
                uart_send_string("LED off\r\n");
            }
        }
        was_pressed = pressed; // saves what the button is doing now
        delay_ms(20); // debounce
    }
}