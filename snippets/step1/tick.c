// The 1 kHz system tick. Everything periodic runs from SysTick_Handler:
// buttons now, then the IMU, encoders and balance loop in later steps.
#include "TM4C123.h"
#include "clock.h"
#include "tick.h"
#include "ui.h"

#define STCTRL_ENABLE (1U << 0)
#define STCTRL_INTEN  (1U << 1)
#define STCTRL_CLKSRC (1U << 2)

static volatile uint32_t ms;

void tick_init(void)
{
	SysTick->CTRL = 0;
	SysTick->LOAD = CPU_HZ / TICK_HZ - 1;
	SysTick->VAL = 0;
	SysTick->CTRL = STCTRL_CLKSRC | STCTRL_INTEN | STCTRL_ENABLE;
}

void SysTick_Handler(void)
{
	ms++;
	ui_tick();
}

uint32_t millis(void) { return ms; }

void delay_ms(uint32_t n)
{
	uint32_t start = ms;
	while (ms - start < n) {}
}
