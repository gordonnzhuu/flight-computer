#include <stdint.h>

/* Addresses that come from link.ld */
extern uint32_t _estack, _sidata, _sdata, _edata, _sbss, _ebss;

int main(void);

void Reset_Handler(void)
{
    uint32_t *src = &_sidata;
    for (uint32_t *dst = &_sdata; dst < &_edata;) {
        *dst++ = *src++; /* copy starting values from flash to RAM */
    }
    for (uint32_t *dst = &_sbss; dst < &_ebss;) {
        *dst++ = 0; /* zero the other globals */
    }
    main();
    while (1) {
    }
}

/* A crash lands here. */
void Fault_Handler(void)
{
    while (1) {
    }
}

/* The CPU reads this table first, from the start of flash. */
__attribute__((section(".isr_vector"), used))
void (*const vector_table[])(void) = {
    (void (*)(void))&_estack, /* 0: where the stack starts */
    Reset_Handler,            /* 1: first code to run */
    Fault_Handler,            /* 2: NMI */
    Fault_Handler,            /* 3: HardFault */
};