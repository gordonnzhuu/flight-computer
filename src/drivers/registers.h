#ifndef REGISTERS_H
#define REGISTERS_H

#include <stdint.h>
#include "stm32f4xx.h"

#define SYSCLK_HZ 16000000u // HSI, internal 16MHz RC oscillator

/* MODERy[1:0]: Port x config bits (y = 0..15)
 * 00: Input (reset state)
 * 01: General purpose output mode
 * 10: Alternate function mode
 * 11: Analog mode
 */

/* Three hardware registers, by address (from the reference manual, RM0390). */
#define RCC_AHB1ENR (*(volatile uint32_t *)0x40023830) // RCC starting address (page 58) + AHB1 address offset (page 143)
#define GPIOA_MODER (*(volatile uint32_t *)0x40020000) // GPIOA mode register starting address (page 58)
#define GPIOA_BSRR  (*(volatile uint32_t *)0x40020018) // GPIOA_MODER + BSRR offset (page 187, 7.4.7)
#define GPIOC_MODER (*(volatile uint32_t *)0x40020800) // GPIOC mode register starting address (page 58)
#define GPIOC_IDR   (*(volatile uint32_t *)0x40020810) // GPIOC_MODER + IDR offset (page 187, 7.4.5)

// SysTick Timer (STK) (page 246)
#define STK_CTRL    (*(volatile uint32_t *)0xE000E010) // SysTick control and status register
#define STK_LOAD    (*(volatile uint32_t *)0xE000E014) // SysTick reload value register
#define STK_VAL     (*(volatile uint32_t *)0xE000E018) // SysTick current value register

#endif