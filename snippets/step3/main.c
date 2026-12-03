// The robot's main program. Each step fills in a mode; Test prints the tick's health and the battery.
#include <stdio.h>
#include "TM4C123.h"
#include "battery.h"
#include "clock.h"
#include "tick.h"
#include "uart.h"
#include "ui.h"

enum { MODE_BALANCE, MODE_DRIVE, MODE_CALIBRATE, MODE_TEST, N_MODES };
static const uint32_t mode_colour[N_MODES] = { LED_GREEN, LED_BLUE, LED_YELLOW, LED_MAGENTA };
static const char *const mode_name[N_MODES] = { "balance", "drive", "calibrate", "test" };
static const char *const batt_name[] = { "usb", "ok", "LOW", "DEAD" };

static void print_battery(void)
{
	uint32_t mv = battery_mv();
	printf("bat %lu.%02lu V %s", mv / 1000, mv % 1000 / 10, batt_name[battery_state()]);
}

// Once a second until SW2: uptime, battery, and how much of each 1 ms tick the handler uses
static void test_status(void)
{
	uint32_t next = millis();
	while (!button_pressed(BTN_SW2))
	{
		if ((int32_t)(millis() - next) < 0) continue;
		next += 1000;
		uint32_t max = tick_cycles_max();
		printf("t=%lu s  ", millis() / 1000);
		print_battery();
		printf("  tick: max %lu cyc (%lu.%02lu%% of 1 ms)\n",
		       max, max * 100 / 80000, max * 10000 / 80000 % 100);
	}
}

// A dead battery: three seconds of red, then back to the menu
static void refuse(void)
{
	printf("refused: ");
	print_battery();
	printf(", charge it\n");
	for (int i = 0; i < 6; i++)
	{
		led_set(i % 2 ? LED_OFF : LED_RED);
		delay_ms(500);
	}
}

static void run(uint32_t mode)
{
	// Test still runs on a dead battery, so you can watch the voltage
	if (mode != MODE_TEST && battery_state() == BATT_DEAD)
	{
		refuse();
		return;
	}
	printf("mode: %s\n", mode_name[mode]);
	if (battery_state() == BATT_LOW) printf("battery low: charge it after this run\n");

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
	battery_init();                     // Before the tick, which reads it
	tick_init();

	printf("\nbalance-bot: %lu MHz, built " __DATE__ " " __TIME__ "\n", (unsigned long)(CPU_HZ / 1000000));
	print_battery();
	printf("\n");

	uint32_t mode = MODE_BALANCE;
	while (1)
	{
		mode = ui_menu(mode_colour, N_MODES, mode);
		run(mode);
	}
}
