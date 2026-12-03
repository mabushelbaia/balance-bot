// The 1 kHz system tick. Everything periodic runs from SysTick_Handler: buttons, the battery, the
// motors' dead-man and the encoders every 1 ms. Once it owns the I2C bus, odd ticks read the IMU and
// update the tilt angle, then run the balance loop and the wheel speed loop (500 Hz); even ticks
// send a piece of the display's frame. Only the tick
// uses the bus from then on, so two transfers can never overlap.
#include "TM4C123.h"
#include "balance.h"
#include "battery.h"
#include "clock.h"
#include "cycles.h"
#include "encoder.h"
#include "imu.h"
#include "motor.h"
#include "oled.h"
#include "tick.h"
#include "tilt.h"
#include "ui.h"
#include "wheel.h"

#define STCTRL_ENABLE (1U << 0)
#define STCTRL_INTEN  (1U << 1)
#define STCTRL_CLKSRC (1U << 2)

static volatile uint32_t ms;
static volatile uint32_t cost_last, cost_max;
static volatile int bus, read_imu;

void tick_init(void)
{
	cycles_init();
	SysTick->CTRL = 0;
	SysTick->LOAD = CPU_HZ / TICK_HZ - 1;
	SysTick->VAL = 0;
	SysTick->CTRL = STCTRL_CLKSRC | STCTRL_INTEN | STCTRL_ENABLE;
}

void tick_bus_start(int with_imu)
{
	oled_async();
	read_imu = with_imu;
	bus = 1;
}

// 500 Hz: the IMU, then everything that runs on the angle
static void control(void)
{
	if (read_imu)
	{
		struct imu_raw r;
		if (imu_read(&r) == 0)
			tilt_update(&r);
		else
			tilt_read_failed();
	}
	balance_tick();
	wheel_tick();
}

void SysTick_Handler(void)
{
	uint32_t start = cycles();

	ms++;
	ui_tick();
	battery_tick();
	motor_tick();
	encoder_tick();
	if (bus)
	{
		if (ms & 1) control();
		else        oled_tick();
	}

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
