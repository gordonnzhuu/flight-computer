#include "i2c.h"
#include "board.h"

/*
 *   Sensor   Nucleo   Chip pin   Function   AF
 *   SCL      D15      PB8        I2C1_SCL   AF4
 *   SDA      D14      PB9        I2C1_SDA   AF4
 *   VIN      3V3
 *   GND      GND
 *
 *   AF numbers      datasheet, page 58, Table 11
 *   GPIO registers  RM0390, page 185
 *   Board pins      UM1724, page 26
 */

/*
 * I2C controller setup (RM0390, page 749, section 24.3.3)
 *
 *   1. Clocks      RCC->AHB1ENR, RCC->APB1ENR    port B and I2C1 on
 *   2. Pins        GPIOB->MODER                  alternate function (page 185)
 *                  GPIOB->OTYPER                 open-drain (page 185)
 *                  GPIOB->AFR[1]                 AF4 = I2C1
 *   3. Settings    I2C1->CR2                     input clock speed (page 764)
 *                  I2C1->CCR                     speed on the wire (page 770)
 *                  I2C1->TRISE                   rise time (page 771)
 *   4. Enable      I2C1->CR1                     turn on, always last (page 762)
 *
 * CCR and TRISE can only be set while I2C is off (pages 771, 772)
 */

// The following is the required sequence in controller mode.
// • Program the peripheral input clock in I2C_CR2 Register to generate correct timings
// • Configure the clock control registers
// • Configure the rise time register
// • Program the I2C_CR1 register to enable the peripheral
// • Set the START bit in the I2C_CR1 register to generate a Start condition

void i2c_init(void) {
    // 1. Clock
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN; // enable GPIOB clock
    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;  // enable I2C1EN clock
    (void)RCC->APB1ENR; // short wait
    // 2. Pins
    GPIOB->MODER &= ~GPIO_MODER_MODER8;  // clear PB8's mode bits 
    GPIOB->MODER |= GPIO_MODER_MODER8_1; // make PB8 an alternate function
    GPIOB->MODER &= ~GPIO_MODER_MODER9;  // clear PB9's mode bits 
    GPIOB->MODER |= GPIO_MODER_MODER9_1; // make PB9 an alternate function

    GPIOB->OTYPER |= GPIO_OTYPER_OT8;   // set PB8's output type register to output open-drain (page 185)
    GPIOB->OTYPER |= GPIO_OTYPER_OT9;   // set PB9's to open-drain as well

    GPIOB->AFR[1] &= ~GPIO_AFRH_AFSEL8;            // clear PB8's alternate function high register
    GPIOB->AFR[1] |= (4u << GPIO_AFRH_AFSEL8_Pos); // set PB8 to AF4, I2C1_SCL
    GPIOB->AFR[1] &= ~GPIO_AFRH_AFSEL9;            // clear PB9's alternate function high register
    GPIOB->AFR[1] |= (4u << GPIO_AFRH_AFSEL9_Pos); // set PB9 to AF4, I2C1_SDA
    // 3. Settings
    I2C1->CR2 = SYSCLK_HZ / 1000000u;        // i2c control reg 2, 16MHz (page 764)
    I2C1->CCR = SYSCLK_HZ / (2u * 100000u);  // i2c clock control reg, 100 kHz (standard) (page 771)
    I2C1->TRISE = SYSCLK_HZ / 1000000u + 1u; // i2c rise time register (page 772)
    // 4. Enable
    I2C1->CR1 = I2C_CR1_PE; // peripheral enable
}

uint8_t i2c_read_reg(uint8_t addr, uint8_t reg) {
    // 1. START
    I2C1->CR1 |= I2C_CR1_START;              // send START
    while ((I2C1->SR1 & I2C_SR1_SB) == 0);   // wait until SB = 1, START bit sent
    // 2. Address + write 
    I2C1->DR = addr << 1;                    // address shifted left, last bit 0 = write
    while ((I2C1->SR1 & I2C_SR1_ADDR) == 0); // wait until ADDR = 1, sensor answered
    (void)I2C1->SR2;                         // reading SR2 clears ADDR
    // 3. Register number
    I2C1->DR = reg;                          // send the register number
    while ((I2C1->SR1 & I2C_SR1_BTF) == 0);  // wait until BTF = 1, byte was sent
    // 4. START again, to switch from writing to reading
    I2C1->CR1 |= I2C_CR1_START;              // send START
    while ((I2C1->SR1 & I2C_SR1_SB) == 0);   // wait until SB = 1, START bit sent
    // 5. Address + read
    I2C1->DR = (addr << 1) | 1u;             // shifted address, with the last bit turned on
    while ((I2C1->SR1 & I2C_SR1_ADDR) == 0); // wait until ADDR = 1, sensor answered
    // 6. Take one byte, then STOP
    I2C1->CR1 &= ~I2C_CR1_ACK;               // turn ACK off: don't ask for more
    (void)I2C1->SR2;                         // clear ADDR, start sending
    I2C1->CR1 |= I2C_CR1_STOP;               // send STOP after this byte
    while ((I2C1->SR1 & I2C_SR1_RXNE) == 0); // wait until RXNE = 1, a byte arrived
    // 7. Give the byte back
    return I2C1->DR;
}

void i2c_write_reg(uint8_t addr, uint8_t reg, uint8_t value) {
    // 1. START
    I2C1->CR1 |= I2C_CR1_START;              // send START
    while ((I2C1->SR1 & I2C_SR1_SB) == 0);   // wait until SB = 1, START bit sent
    // 2. Address + write 
    I2C1->DR = addr << 1;                    // address shifted left, last bit 0 = write
    while ((I2C1->SR1 & I2C_SR1_ADDR) == 0); // wait until ADDR = 1, sensor answered
    (void)I2C1->SR2;                         // reading SR2 clears ADDR
    // 3. Register number
    I2C1->DR = reg;                          // send the register number
    while ((I2C1->SR1 & I2C_SR1_BTF) == 0);  // wait until BTF = 1, byte was sent
    // 4. Value
    I2C1->DR = value;                        // send value
    while ((I2C1->SR1 & I2C_SR1_BTF) == 0);   // wait until BTF = 1, byte was sent
    // 5.
    I2C1->CR1 |= I2C_CR1_STOP;               // send STOP after this byte
    while (I2C1->CR1 & I2C_CR1_STOP);        // wait until STOP has been sent (page 764)
}