#pragma once
#include <stdint.h>

#define I2C_HZ  400000U     // Fast mode: the most the MPU-6050 takes

// Every call blocks until its transfer ends. 0 = done, -1 = no ACK, lost the bus, or timed out.
void i2c_init(void);                                   // I2C0 on PB2 (SCL) / PB3 (SDA)
int i2c_write(uint8_t addr, const uint8_t *buf, uint32_t n);
int i2c_read_reg(uint8_t addr, uint8_t reg, uint8_t *buf, uint32_t n);
int i2c_probe(uint8_t addr);                           // 0 if a device answers at addr
uint32_t i2c_errors(void);                             // Failed transfers since boot
