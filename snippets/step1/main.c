// The robot's main program. Each step fills in a mode; for now they only show their colour.
#include "TM4C123.h"
#include "clock.h"
#include "tick.h"
#include "ui.h"

enum { MODE_BALANCE, MODE_DRIVE, MODE_CALIBRATE, MODE_TEST, N_MODES };
static const uint32_t mode_colour[N_MODES] = { LED_GREEN, LED_BLUE, LED_YELLOW, LED_MAGENTA };

static void run(uint32_t mode)
{
	// Later steps: balance in place, drive by remote, calibrate the IMU, bench tests.
	// Until then a mode "runs" until SW2 is pressed.
	(void)mode;
	while (!button_pressed(BTN_SW2)) {}
}

int main(void)
{
	clock_init();
	ui_init();
	tick_init();

	uint32_t mode = MODE_BALANCE;
	while (1)
	{
		mode = ui_menu(mode_colour, N_MODES, mode);
		run(mode);
	}
}
