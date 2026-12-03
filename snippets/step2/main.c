// The robot's main program. Each step fills in a mode; Test now prints the tick's health.
#include <stdio.h>
#include "TM4C123.h"
#include "clock.h"
#include "tick.h"
#include "uart.h"
#include "ui.h"

enum { MODE_BALANCE, MODE_DRIVE, MODE_CALIBRATE, MODE_TEST, N_MODES };
static const uint32_t mode_colour[N_MODES] = { LED_GREEN, LED_BLUE, LED_YELLOW, LED_MAGENTA };
static const char *const mode_name[N_MODES] = { "balance", "drive", "calibrate", "test" };

// Once a second until SW2: uptime and how much of each 1 ms tick the handler uses
static void test_status(void)
{
	uint32_t next = millis();
	while (!button_pressed(BTN_SW2))
	{
		if ((int32_t)(millis() - next) < 0) continue;
		next += 1000;
		uint32_t max = tick_cycles_max();
		printf("t=%lu s  tick: last %lu cyc, max %lu cyc (%lu.%02lu%% of 1 ms)\n",
		       millis() / 1000, tick_cycles_last(), max,
		       max * 100 / 80000, max * 10000 / 80000 % 100);
	}
}

static void run(uint32_t mode)
{
	printf("mode: %s\n", mode_name[mode]);
	if (mode == MODE_TEST)
		test_status();
	else
		while (!button_pressed(BTN_SW2)) {}   // Not written yet
	printf("menu\n");
}

int main(void)
{
	clock_init();
	uart_init();
	ui_init();
	tick_init();

	printf("\nbalance-bot: %lu MHz, built " __DATE__ " " __TIME__ "\n", (unsigned long)(CPU_HZ / 1000000));

	uint32_t mode = MODE_BALANCE;
	while (1)
	{
		mode = ui_menu(mode_colour, N_MODES, mode);
		run(mode);
	}
}
