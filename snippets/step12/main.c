// The robot's main program. Balance stands the robot up when you hold it upright and keeps it where
// it started, with the serial console for tuning; Drive does the same and takes keys from the
// Bluetooth remote. Calibrate measures the gyro's offsets and the
// balance point and saves them; Test shows the battery, wheels and tilt angle on the serial log and
// the display, and SW1 steps the motors through a check: fixed voltages, then the speed loop.
#include <stdio.h>
#include <stdlib.h>
#include "TM4C123.h"
#include "balance.h"
#include "battery.h"
#include "bt.h"
#include "clock.h"
#include "console.h"
#include "drive.h"
#include "encoder.h"
#include "i2c.h"
#include "imu.h"
#include "motor.h"
#include "oled.h"
#include "settings.h"
#include "tick.h"
#include "tilt.h"
#include "uart.h"
#include "ui.h"
#include "wheel.h"

enum { MODE_BALANCE, MODE_DRIVE, MODE_CALIBRATE, MODE_TEST, N_MODES };
static const uint32_t mode_colour[N_MODES] = { LED_GREEN, LED_BLUE, LED_YELLOW, LED_MAGENTA };
static const char *const mode_name[N_MODES] = { "balance", "drive", "calibrate", "test" };
static const char *const batt_name[] = { "usb", "ok", "LOW", "DEAD" };
static int have_oled, have_imu;

// Fixed-point printing: newlib-nano's printf has no %f
#define CENTI(x) ((long)((x) * 100.0f))
#define WHOLE(c) ((c) < 0 ? "-" : ""), (labs(c) / 100), (labs(c) % 100)   // For "%s%ld.%02ld"

static void print_battery(void)
{
	uint32_t mv = battery_mv();
	printf("bat %lu.%02lu V %s", mv / 1000, mv % 1000 / 10, batt_name[battery_state()]);
}

// A message on the display: up to three lines, the rest blank
static void show(const char *a, const char *b, const char *c)
{
	if (!have_oled) return;
	oled_clear();
	oled_text(0, a);
	if (b) oled_text(2, b);
	if (c) oled_text(4, c);
	oled_flush();
}

// Test's motor check: SW1 moves to the next line. Wheels off the ground. The first lines set
// voltages; the speed lines give the speed loop a target in mm/s.
enum { VOLTS, SPEED };
static const struct { const char *name; int kind; int32_t left, right; } motor_check[] = {
	{ "motors off",        VOLTS,     0,     0 },
	{ "left 3 V",          VOLTS,  3000,     0 },
	{ "left -3 V",         VOLTS, -3000,     0 },
	{ "right 3 V",         VOLTS,     0,  3000 },
	{ "right -3 V",        VOLTS,     0, -3000 },
	{ "both 3 V",          VOLTS,  3000,  3000 },
	{ "both 6 V",          VOLTS,  6000,  6000 },
	{ "speed 0",           SPEED,     0,     0 },
	{ "speed 300 mm/s",    SPEED,   300,   300 },
	{ "speed 800 mm/s",    SPEED,   800,   800 },
	{ "speed -800 mm/s",   SPEED,  -800,  -800 },
	{ "spin 300/-300",     SPEED,   300,  -300 },
};
#define N_CHECKS (sizeof motor_check / sizeof motor_check[0])

static void oled_status(uint32_t check)
{
	uint32_t mv = battery_mv();
	long a = CENTI(tilt_angle()), w = CENTI(tilt_rate());
	oled_printf(0, "TEST %lu.%02luV %s", mv / 1000, mv % 1000 / 10, batt_name[battery_state()]);
	oled_text(1, motor_check[check].name);
	oled_printf(2, "L%5ld R%5ld mm/s", (long)wheel_mmps(WHEEL_L), (long)wheel_mmps(WHEEL_R));
	oled_printf(3, "L%5ld R%5ld mV", (long)wheel_mv(WHEEL_L), (long)wheel_mv(WHEEL_R));
	if (!have_imu) oled_text(4, "no IMU");
	else if (!tilt_ok()) oled_text(4, "IMU not answering");
	else
	{
		oled_printf(4, "angle %s%ld.%02ld deg", WHOLE(a));
		oled_printf(5, "rate %s%ld.%02ld deg/s", WHOLE(w));
	}
	oled_bar(7, (int32_t)tilt_angle(), 45);
	oled_flush();
}

// Until SW2: the motor check, the display when it's free, the serial log twice a second
static void test_status(void)
{
	uint32_t next_log = millis(), check = 0;
	printf("%s (SW1: next)\n", motor_check[check].name);
	while (!button_pressed(BTN_SW2))
	{
		if (button_pressed(BTN_SW1))
		{
			check = (check + 1) % N_CHECKS;
			printf("%s\n", motor_check[check].name);
		}
		if (motor_check[check].kind == SPEED)
			wheel_speed(motor_check[check].left, motor_check[check].right);
		else
		{
			wheel_off();
			motor_volts(motor_check[check].left, motor_check[check].right);   // Every pass: the dead-man
		}

		if (have_oled && !oled_busy()) oled_status(check);

		if ((int32_t)(millis() - next_log) < 0) continue;
		next_log += 500;
		uint32_t max = tick_cycles_max();
		long a = CENTI(tilt_angle()), w = CENTI(tilt_rate());
		print_battery();
		printf("  tick %lu.%02lu%%", max * 100 / 80000, max * 10000 / 80000 % 100);
		for (int wh = WHEEL_L; wh <= WHEEL_R; wh++)
			printf("  %c: %ld mm %ld mm/s %ld mV err %lu", wh == WHEEL_L ? 'L' : 'R',
			       (long)wheel_mm(wh), (long)wheel_mmps(wh), (long)wheel_mv(wh),
			       (unsigned long)encoder_errors(wh));
		printf("\n  angle %s%ld.%02ld deg  rate %s%ld.%02ld deg/s  imu err %lu\n",
		       WHOLE(a), WHOLE(w), (unsigned long)tilt_errors());
	}
	wheel_off();
}

static const char *const bal_name[] = { "off", "WAIT: hold upright", "BALANCING" };

static void oled_balance(int driving)
{
	uint32_t mv = battery_mv();
	long a = CENTI(tilt_angle());
	oled_printf(0, "%s %lu.%02luV", driving ? "DRIVE" : "BALANCE", mv / 1000, mv % 1000 / 10);
	oled_text(1, bal_name[balance_state()]);
	oled_printf(3, "angle %s%ld.%02ld", WHOLE(a));
	long t = CENTI(balance_target());
	oled_printf(2, "target %s%ld.%02ld", WHOLE(t));
	oled_printf(4, "speed %5ld mm/s", (long)balance_speed());
	oled_printf(5, "from home %5ld mm", (long)balance_position());
	oled_printf(6, "falls %lu", (unsigned long)balance_falls());
	oled_bar(7, (int32_t)tilt_angle(), 15);
	oled_flush();
}

// Until SW2: balance whenever it's held upright. The console changes the gains as it runs; in
// Drive, the Bluetooth keys move it.
static void balance_mode(int driving)
{
	if (!have_imu || !cfg.calibrated)
	{
		printf("needs the IMU and a Calibrate first\n");
		return;
	}
	printf("hold it upright and let go when it takes over. Console: list, kp 650, save, log\n");
	printf("# log: ms, angle x0.01 deg, target x0.01 deg, rate x0.1 deg/s, speed cmd mm/s, position mm\n");
	if (driving)
	{
		printf("drive: w a s d, q e, x stops. Each key lasts %d ms\n", DRIVE_HOLD_MS);
		bt_puts("\r\nbalance-bot: w a s d, q e, x stops\r\n");
	}
	balance_start();
	uint32_t next_log = millis();
	while (!button_pressed(BTN_SW2))
	{
		console_poll();
		if (driving)
		{
			int c;
			while ((c = bt_getc()) >= 0) drive_key((char)c);
			drive_update();
		}
		int running = balance_state() == BAL_RUN;
		uint32_t colour = driving ? LED_BLUE : LED_GREEN;
		led_set(running || millis() / 250 % 2 ? colour : LED_OFF);
		if (have_oled && !oled_busy()) oled_balance(driving);

		if ((int32_t)(millis() - next_log) < 0) continue;
		next_log += 20;                     // 50 Hz
		if (console_logging())
			printf("%lu,%ld,%ld,%ld,%ld,%ld\n", (unsigned long)millis(), CENTI(tilt_angle()),
			       CENTI(balance_target()), (long)(tilt_rate() * 10.0f), (long)balance_speed(),
			       (long)balance_position());
	}
	balance_stop();
}

// Wait for SW1 (go on) or SW2 (give up)
static int wait_sw1(void)
{
	while (1)
	{
		if (button_pressed(BTN_SW1)) return 1;
		if (button_pressed(BTN_SW2)) return 0;
	}
}

// Calibrate: the gyro's readings at rest, then the accelerometer angle at the balance point
static void calibrate(void)
{
	int16_t gyro[3];
	float accel;

	if (!have_imu)
	{
		printf("no IMU\n");
		return;
	}
	printf("lay the robot down, still, and press SW1\n");
	show("CALIBRATE", "1. lay it down still", "   then SW1");
	if (!wait_sw1()) return;
	delay_ms(500);                          // Let go of it first
	tilt_average_start(TILT_HZ);            // One second
	while (!tilt_average_done()) {}
	tilt_average_result(gyro, &accel);
	printf("gyro at rest: %d %d %d counts\n", gyro[0], gyro[1], gyro[2]);

	printf("hold the robot upright at its balance point and press SW1\n");
	show("CALIBRATE", "2. hold it upright,", "   balanced, SW1");
	if (!wait_sw1()) return;
	int16_t unused[3];
	tilt_average_start(TILT_HZ);
	while (!tilt_average_done()) {}
	tilt_average_result(unused, &accel);
	long l = CENTI(accel);
	printf("balance point: %s%ld.%02ld deg\n", WHOLE(l));

	for (int i = 0; i < 3; i++) cfg.gyro_bias[i] = gyro[i];
	cfg.level_deg = accel;
	cfg.calibrated = 1;
	int err = settings_save();
	printf("%s\n", err ? "EEPROM write failed" : "saved");
	show("CALIBRATE", err ? "EEPROM write failed" : "saved", "SW2: menu");
	while (!button_pressed(BTN_SW2)) {}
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
	// Test and Calibrate still run on a dead battery: they don't need the motors
	if (mode < MODE_CALIBRATE && battery_state() == BATT_DEAD)
	{
		refuse();
		return;
	}
	printf("mode: %s\n", mode_name[mode]);
	if (battery_state() == BATT_LOW) printf("battery low: charge it after this run\n");
	show(mode_name[mode], 0, 0);

	if (mode == MODE_BALANCE || mode == MODE_DRIVE)
		balance_mode(mode == MODE_DRIVE);
	else if (mode == MODE_TEST)
		test_status();
	else if (mode == MODE_CALIBRATE)
		calibrate();
	printf("menu\n");
	show("menu", 0, 0);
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
	bt_init();
	ui_init();
	settings_load();
	battery_init();                     // Before the tick, which reads it
	motor_init();
	encoder_init();
	tick_init();
	i2c_init();

	printf("\nbalance-bot: %lu MHz, built " __DATE__ " " __TIME__ "\n", (unsigned long)(CPU_HZ / 1000000));
	print_battery();
	printf("\n");

	// After the tick: imu_init() waits with delay_ms(). Before the tick takes the bus.
	i2c_scan();
	have_oled = oled_init() == 0;
	have_imu = imu_init() == 0;
	printf("display: %s\n", have_oled ? "ok" : "not found");
	if (have_imu) printf("imu: WHO_AM_I %02x%s\n", imu_id(), imu_id() == 0x68 ? "" : " (not an MPU-6050: check the ranges)");
	else          printf("imu: not found\n");
	if (!cfg.calibrated) printf("not calibrated: run Calibrate\n");
	tick_bus_start(have_imu);
	show("balance-bot", have_imu ? "imu ok" : "imu not found", cfg.calibrated ? "menu" : "run Calibrate");

	uint32_t mode = MODE_BALANCE;
	while (1)
	{
		mode = ui_menu(mode_colour, N_MODES, mode);
		run(mode);
	}
}
