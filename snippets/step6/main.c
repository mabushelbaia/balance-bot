// The robot's main program. Each step fills in a mode; Test shows the tick's health, the battery, the
// encoders and the IMU on the serial log and the display, and SW1 steps the motors through a check.
#include <stdio.h>
#include "TM4C123.h"
#include "battery.h"
#include "clock.h"
#include "cycles.h"
#include "encoder.h"
#include "i2c.h"
#include "imu.h"
#include "motor.h"
#include "oled.h"
#include "tick.h"
#include "uart.h"
#include "ui.h"

enum { MODE_BALANCE, MODE_DRIVE, MODE_CALIBRATE, MODE_TEST, N_MODES };
static const uint32_t mode_colour[N_MODES] = { LED_GREEN, LED_BLUE, LED_YELLOW, LED_MAGENTA };
static const char *const mode_name[N_MODES] = { "balance", "drive", "calibrate", "test" };
static const char *const batt_name[] = { "usb", "ok", "LOW", "DEAD" };
static int have_oled, have_imu;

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

// One IMU read, timed: Step 7 has to fit it into the tick
static int imu_sample(struct imu_raw *r, uint32_t *us)
{
	uint32_t t0 = cycles();
	int err = imu_read(r);
	*us = (cycles() - t0) / 80;
	return err;
}

static void oled_status(uint32_t check, const struct imu_raw *r, uint32_t us)
{
	uint32_t mv = battery_mv();
	oled_printf(0, "TEST %lu.%02luV %s", mv / 1000, mv % 1000 / 10, batt_name[battery_state()]);
	oled_text(1, motor_check[check].name);
	oled_printf(2, "L%6ld R%6ld", (long)encoder_count(WHEEL_L), (long)encoder_count(WHEEL_R));
	if (!have_imu)
	{
		oled_text(3, "no IMU");
		oled_flush();
		return;
	}
	oled_printf(3, "a %5ld%5ld%5ld", (long)imu_mg(r->ax), (long)imu_mg(r->ay), (long)imu_mg(r->az));
	oled_printf(4, "g %5ld%5ld%5ld", (long)imu_ddps(r->gx), (long)imu_ddps(r->gy), (long)imu_ddps(r->gz));
	oled_printf(5, "%ld.%01ldC read %luus", (long)(imu_temp_cc(r->temp) / 100),
	            (long)(imu_temp_cc(r->temp) / 10 % 10), (unsigned long)us);
	oled_text(6, "ax:");
	oled_bar(7, imu_mg(r->ax), 1000);
	oled_flush();
}

// Until SW2: the motor check, the display ten times a second, the serial log twice a second
static void test_status(void)
{
	uint32_t next_log = millis(), next_oled = millis(), check = 0;
	struct imu_raw r = { 0 };
	uint32_t us = 0;
	printf("%s (SW1: next)\n", motor_check[check].name);
	while (!button_pressed(BTN_SW2))
	{
		if (button_pressed(BTN_SW1))
		{
			check = (check + 1) % N_CHECKS;
			printf("%s\n", motor_check[check].name);
		}
		motor_volts(motor_check[check].left_mv, motor_check[check].right_mv);   // Every pass: the dead-man

		if (have_oled && (int32_t)(millis() - next_oled) >= 0)
		{
			next_oled += 100;
			if (have_imu) imu_sample(&r, &us);
			oled_status(check, &r, us);
		}

		if ((int32_t)(millis() - next_log) < 0) continue;
		next_log += 500;
		uint32_t max = tick_cycles_max();
		print_battery();
		printf("  tick %lu.%02lu%%", max * 100 / 80000, max * 10000 / 80000 % 100);
		for (int w = WHEEL_L; w <= WHEEL_R; w++)
			printf("  %c: %ld cnt %ld mm %ld cnt/s err %lu", w == WHEEL_L ? 'L' : 'R',
			       (long)encoder_count(w), (long)counts_to_mm(encoder_count(w)),
			       (long)encoder_speed(w), (unsigned long)encoder_errors(w));
		printf("\n");

		if (have_imu && imu_sample(&r, &us) == 0)
			printf("  accel %ld %ld %ld mg  gyro %ld %ld %ld x0.1 deg/s  %ld C  read %lu us  i2c err %lu\n",
			       (long)imu_mg(r.ax), (long)imu_mg(r.ay), (long)imu_mg(r.az),
			       (long)imu_ddps(r.gx), (long)imu_ddps(r.gy), (long)imu_ddps(r.gz),
			       (long)(imu_temp_cc(r.temp) / 100), (unsigned long)us, (unsigned long)i2c_errors());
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
	if (have_oled)
	{
		oled_clear();
		oled_printf(0, "mode: %s", mode_name[mode]);
		oled_flush();
	}
	if (battery_state() == BATT_LOW) printf("battery low: charge it after this run\n");

	if (mode == MODE_TEST)
		test_status();
	else
		while (!button_pressed(BTN_SW2)) {}   // Not written yet
	printf("menu\n");
	if (have_oled)
	{
		oled_clear();
		oled_text(0, "menu");
		oled_flush();
	}
}

// Every address that answers: 3c is the display, 68 the IMU
static void i2c_scan(void)
{
	printf("i2c:");
	for (uint8_t a = 0x08; a < 0x78; a++)
		if (i2c_probe(a) == 0) printf(" %02x", a);
	printf("\n");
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
	i2c_init();

	printf("\nbalance-bot: %lu MHz, built " __DATE__ " " __TIME__ "\n", (unsigned long)(CPU_HZ / 1000000));
	print_battery();
	printf("\n");

	// After the tick: imu_init() waits with delay_ms()
	i2c_scan();
	have_oled = oled_init() == 0;
	have_imu = imu_init() == 0;
	printf("display: %s\n", have_oled ? "ok" : "not found");
	if (have_imu) printf("imu: WHO_AM_I %02x%s\n", imu_id(), imu_id() == 0x68 ? "" : " (not an MPU-6050: check the ranges)");
	else          printf("imu: not found\n");
	if (have_oled)
	{
		oled_text(0, "balance-bot");
		oled_text(2, have_imu ? "imu ok" : "imu not found");
		oled_text(4, "menu");
		oled_flush();
	}

	uint32_t mode = MODE_BALANCE;
	while (1)
	{
		mode = ui_menu(mode_colour, N_MODES, mode);
		run(mode);
	}
}
