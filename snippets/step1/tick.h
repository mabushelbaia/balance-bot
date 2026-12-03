#pragma once
#include <stdint.h>

#define TICK_HZ 1000U

void tick_init(void);
uint32_t millis(void);
void delay_ms(uint32_t ms);
