// LaunchPad buttons and RGB LED: the robot's only user interface
#include "TM4C123.h"
#include "tick.h"
#include "ui.h"

#define RCGC_GPIOF  (1U << 5)
#define LEDS        LED_WHITE
#define BUTTONS     (BTN_SW1 | BTN_SW2)
#define GPIO_KEY    0x4C4F434BU          // Unlocks GPIOCR
#define DEBOUNCE_MS 20
#define FLASH_MS    150

static uint8_t held_ms[2];               // SW2, SW1
static volatile uint32_t presses;        // Latched press events, one bit per button

void ui_init(void)
{
	SYSCTL->RCGCGPIO |= RCGC_GPIOF;
	while ((SYSCTL->PRGPIO & RCGC_GPIOF) == 0) {}

	GPIOF->LOCK = GPIO_KEY;              // PF0 is locked (NMI): unlock it
	GPIOF->CR |= BTN_SW2;                // before PUR and DEN, or they're dropped
	GPIOF->DIR = (GPIOF->DIR | LEDS) & ~BUTTONS;
	GPIOF->PUR |= BUTTONS;
	GPIOF->DEN |= LEDS | BUTTONS;
	led_set(LED_OFF);
}

// Debounce: a press counts once the pin has read low DEBOUNCE_MS in a row
static void debounce(uint32_t button, uint8_t *held, uint32_t down)
{
	if (!down)
		*held = 0;
	else if (*held < DEBOUNCE_MS && ++*held == DEBOUNCE_MS)
		presses |= button;
}

void ui_tick(void)
{
	uint32_t down = ~GPIOF->DATA & BUTTONS;
	debounce(BTN_SW2, &held_ms[0], down & BTN_SW2);
	debounce(BTN_SW1, &held_ms[1], down & BTN_SW1);
}

uint32_t button_pressed(uint32_t button)
{
	__disable_irq();                     // The tick may set another bit mid-update
	uint32_t hit = presses & button;
	presses &= ~button;
	__enable_irq();
	return hit != 0;
}

void led_set(uint32_t colour)
{
	GPIOF->DATA = (GPIOF->DATA & ~LEDS) | (colour & LEDS);
}

// SW1 steps through n options shown as colours, SW2 picks one: three flashes, then return it
uint32_t ui_menu(const uint32_t *colours, uint32_t n, uint32_t i)
{
	button_pressed(BUTTONS);             // Forget presses from before the menu
	while (1)
	{
		led_set(colours[i]);
		if (button_pressed(BTN_SW1)) i = (i + 1) % n;
		if (button_pressed(BTN_SW2)) break;
	}
	for (uint32_t k = 0; k < 3; k++)
	{
		led_set(LED_OFF);
		delay_ms(FLASH_MS);
		led_set(colours[i]);
		delay_ms(FLASH_MS);
	}
	return i;
}
