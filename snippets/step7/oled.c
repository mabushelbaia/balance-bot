// The SSD1306 OLED, 128×64 pixels on the I2C bus at 0x3C. The picture lives in a 1 KB buffer here:
// eight pages of 128 bytes, each byte a column of 8 pixels with bit 0 on top. Drawing writes the
// buffer; oled_flush() copies it to a second buffer that goes out a page at a time, with the
// controller's page addressing, which the SH1106 on 1.3 inch modules understands too.
// Once the tick owns the bus, the frame goes out from the tick, 16 bytes per call, so no transfer
// is ever cut in half by another one.
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "font5x7.h"
#include "i2c.h"
#include "oled.h"

#define PIECE       16      // Bytes per oled_tick(): 0.5 ms of bus time
#define WIDTH       128
#define CTRL_CMD    0x00    // First byte of a transfer: the rest are commands
#define CTRL_DATA   0x40    // The rest are pixel data

static uint8_t fb[OLED_ROWS][WIDTH];      // What main() draws on
static uint8_t tx[OLED_ROWS][WIDTH];      // The frame going out
static volatile int sending, async;
static uint32_t at_page, at_col;

static int commands(const uint8_t *list, uint32_t n)
{
	uint8_t buf[32];
	buf[0] = CTRL_CMD;
	memcpy(buf + 1, list, n);
	return i2c_write(OLED_ADDR, buf, n + 1);
}

int oled_init(void)
{
	static const uint8_t init[] = {
		0xAE,                       // Display off while setting up
		0xD5, 0x80,                 // Clock divider: the default
		0xA8, OLED_HEIGHT - 1,      // Multiplex: how many rows the panel has
		0xD3, 0x00,                 // No vertical offset
		0x40,                       // Start at RAM line 0
		0x8D, 0x14,                 // Charge pump on: the panel's high voltage from 3.3 V
		0xA1,                       // Column 127 on the left: with C8, the picture the right way up
		0xC8,                       // Scan rows bottom to top
		0xDA, OLED_HEIGHT == 64 ? 0x12 : 0x02,   // How the row pins are wired on this panel size
		0x81, 0xCF,                 // Contrast
		0xD9, 0xF1,                 // Pre-charge period, for the internal charge pump
		0xDB, 0x40,                 // VCOMH level
		0xA4,                       // Show the RAM (A5 would light every pixel)
		0xA6,                       // Not inverted
	};
	static const uint8_t on[] = { 0xAF };

	if (commands(init, sizeof init)) return -1;
	oled_clear();
	if (oled_flush()) return -1;
	return commands(on, sizeof on);    // On only once the RAM is blank: no flash of noise
}

void oled_clear(void) { memset(fb, 0, sizeof fb); }

void oled_text(uint32_t row, const char *s)
{
	if (row >= OLED_ROWS) return;
	memset(fb[row], 0, WIDTH);
	for (uint32_t c = 0; c < OLED_COLS && s[c]; c++)
	{
		char ch = s[c];
		if (ch < ' ' || ch > '~') ch = '?';
		memcpy(&fb[row][c * 6], font5x7[ch - ' '], 5);   // The 6th column stays blank
	}
}

void oled_printf(uint32_t row, const char *fmt, ...)
{
	char line[OLED_COLS + 1];
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(line, sizeof line, fmt, ap);
	va_end(ap);
	oled_text(row, line);
}

// A tick at the centre, and a 6-pixel-high bar from it to the value's side
void oled_bar(uint32_t row, int32_t value, int32_t full)
{
	if (row >= OLED_ROWS || full <= 0) return;
	if (value >  full) value =  full;
	if (value < -full) value = -full;
	int32_t mid = WIDTH / 2, end = mid + value * (WIDTH / 2 - 1) / full;
	memset(fb[row], 0, WIDTH);
	for (int32_t x = (end < mid ? end : mid); x <= (end < mid ? mid : end); x++) fb[row][x] = 0x7E;
	fb[row][mid] = 0xFF;
}

static int set_page(uint32_t p)
{
	uint32_t col = OLED_COL_OFFSET;
	const uint8_t at[] = { 0xB0 | p, 0x00 | (col & 0xF), 0x10 | (col >> 4) };   // Page p, column 0
	return commands(at, sizeof at);
}

static int send(const uint8_t *data, uint32_t n)
{
	uint8_t buf[1 + WIDTH];
	buf[0] = CTRL_DATA;
	memcpy(buf + 1, data, n);
	return i2c_write(OLED_ADDR, buf, n + 1);
}

int oled_flush(void)
{
	while (sending) {}
	memcpy(tx, fb, sizeof tx);
	if (async)
	{
		at_page = 0;
		at_col = 0;
		sending = 1;                     // The tick takes it from here
		return 0;
	}
	for (uint32_t p = 0; p < OLED_ROWS; p++)
		if (set_page(p) || send(tx[p], WIDTH)) return -1;
	return 0;
}

int oled_busy(void)   { return sending; }
void oled_async(void) { async = 1; }

void oled_tick(void)
{
	if (!sending) return;
	if (at_col == 0 && set_page(at_page)) { sending = 0; return; }   // A failed piece drops the frame
	if (send(&tx[at_page][at_col], PIECE)) { sending = 0; return; }
	at_col += PIECE;
	if (at_col == WIDTH)
	{
		at_col = 0;
		if (++at_page == OLED_ROWS) sending = 0;
	}
}
