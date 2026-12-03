// The robot's main program. Each step fills in a mode; Test prints the tick's health, the battery and
// the encoders, and SW1 steps the motors through a check.
#include <stdio.h>
#include "TM4C123.h"
#include "battery.h"
#include "clock.h"
#include "encoder.h"
#include "motor.h"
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

// Test's motor check: SW1 moves to the next line. Wheels off the ground.
static const struct { const char *name; int32_t left_mv, right_mv; } motor_check[] = {
	{ "motors off",         0,     0 },
	{ "left forward",    3000,     0 },
	{ "left backward",  -3000,     0 },
	{ "right forward",      0,  3000 },
	{ "right backward",     0, -3000 },
	{ "both forward",    MOTOR_MAX_MV, MOTOR_MAX_MV },
};
#define N_CHECKS (sizeof motor_check / sizeof motor_check[0])

// Until SW2: the motor check, and twice a second the battery, encoders and tick cost
static void test_status(void)
{
	uint32_t next = millis(), check = 0;
	printf("%s (SW1: next)\n", motor_check[check].name);
	while (!button_pressed(BTN_SW2))
	{
		if (button_pressed(BTN_SW1))
		{
			check = (check + 1) % N_CHECKS;
			printf("%s\n", motor_check[check].name);
		}
		motor_volts(motor_check[check].left_mv, motor_check[check].right_mv);   // Every pass: the dead-man

		if ((int32_t)(millis() - next) < 0) continue;
		next += 500;
		uint32_t max = tick_cycles_max();
		print_battery();
		printf("  tick %lu.%02lu%%", max * 100 / 80000, max * 10000 / 80000 % 100);
		for (int w = WHEEL_L; w <= WHEEL_R; w++)
			printf("  %c: %ld cnt %ld mm %ld cnt/s err %lu", w == WHEEL_L ? 'L' : 'R',
			       (long)encoder_count(w), (long)counts_to_mm(encoder_count(w)),
			       (long)encoder_speed(w), (unsigned long)encoder_errors(w));
		printf("\n");
	}
	motor_stop();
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
	motor_init();
	encoder_init();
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
