// The 1 kHz system tick. Everything periodic runs from SysTick_Handler:
// buttons, the battery, the motors' dead-man and the encoders now, then the IMU and balance loop in later steps.
#include "TM4C123.h"
#include "battery.h"
#include "clock.h"
#include "cycles.h"
#include "encoder.h"
#include "motor.h"
#include "tick.h"
#include "ui.h"

#define STCTRL_ENABLE (1U << 0)
#define STCTRL_INTEN  (1U << 1)
#define STCTRL_CLKSRC (1U << 2)

static volatile uint32_t ms;
static volatile uint32_t cost_last, cost_max;

void tick_init(void)
{
	cycles_init();
	SysTick->CTRL = 0;
	SysTick->LOAD = CPU_HZ / TICK_HZ - 1;
	SysTick->VAL = 0;
	SysTick->CTRL = STCTRL_CLKSRC | STCTRL_INTEN | STCTRL_ENABLE;
}

void SysTick_Handler(void)
{
	uint32_t start = cycles();

	ms++;
	ui_tick();
	battery_tick();
	motor_tick();
	encoder_tick();

	uint32_t cost = cycles() - start;
	cost_last = cost;
	if (cost > cost_max) cost_max = cost;
}

uint32_t millis(void) { return ms; }

void delay_ms(uint32_t n)
{
	uint32_t start = ms;
	while (ms - start < n) {}
}

uint32_t tick_cycles_last(void) { return cost_last; }

uint32_t tick_cycles_max(void)
{
	uint32_t m = cost_max;
	cost_max = 0;
	return m;
}
