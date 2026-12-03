#pragma once
#include <stdint.h>

// LED colours (PF1 red, PF2 blue, PF3 green)
#define LED_OFF     0U
#define LED_RED     (1U << 1)
#define LED_BLUE    (1U << 2)
#define LED_GREEN   (1U << 3)
#define LED_YELLOW  (LED_RED | LED_GREEN)
#define LED_MAGENTA (LED_RED | LED_BLUE)
#define LED_CYAN    (LED_BLUE | LED_GREEN)
#define LED_WHITE   (LED_RED | LED_BLUE | LED_GREEN)

// Buttons (active low)
#define BTN_SW2     (1U << 0)   // PF0: start / back
#define BTN_SW1     (1U << 4)   // PF4: next

void ui_init(void);
void ui_tick(void);                       // Called every 1 ms from the tick
void led_set(uint32_t colour);
uint32_t button_pressed(uint32_t button);  // 1 once per press, then 0 until the next
uint32_t ui_menu(const uint32_t *colours, uint32_t n, uint32_t start);
