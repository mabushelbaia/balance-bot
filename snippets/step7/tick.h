#pragma once
#include <stdint.h>

#define TICK_HZ 1000U

void tick_init(void);
void tick_bus_start(int with_imu);       // From now on the tick owns the I2C bus: the display, and the IMU too
uint32_t millis(void);
void delay_ms(uint32_t ms);

// The tick handler's own cost, in CPU cycles (80,000 = the whole 1 ms)
uint32_t tick_cycles_last(void);
uint32_t tick_cycles_max(void);          // Worst case since the last call; reading resets it
