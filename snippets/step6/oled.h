#pragma once
#include <stdint.h>

#define OLED_ADDR        0x3C   // 0x3D on some modules (a jumper on the back)
#define OLED_HEIGHT      64     // 32 for the 0.91 inch 128×32 modules
#define OLED_COL_OFFSET  0      // 2 for SH1106 controllers (most 1.3 inch modules)

#define OLED_COLS        21     // Characters per line: 128 / 6
#define OLED_ROWS        (OLED_HEIGHT / 8)

// Drawing only changes the copy in RAM; oled_flush() sends it to the display.
int oled_init(void);                                    // 0 = found and set up
void oled_clear(void);
void oled_text(uint32_t row, const char *s);            // One line, cut at 21 characters
void oled_printf(uint32_t row, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
void oled_bar(uint32_t row, int32_t value, int32_t full); // A bar from the middle: -full to +full
int oled_flush(void);                                   // About 25 ms for the whole screen
