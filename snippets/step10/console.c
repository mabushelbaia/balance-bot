// The serial console: change the balance gains while the robot runs, without rebuilding. Characters
// are collected into a line; Enter runs it. Nothing here blocks, so main() can poll it in its loop.
#include <stdio.h>
#include <string.h>
#include "console.h"
#include "settings.h"
#include "uart.h"

#define LINE_MAX 32

static char line[LINE_MAX];
static uint32_t len;
static int logging;

void print_fixed(float x, int decimals)
{
	int32_t scale = 1;
	for (int i = 0; i < decimals; i++) scale *= 10;
	int32_t v = (int32_t)(x * scale + (x < 0 ? -0.5f : 0.5f));
	if (v < 0) { putchar('-'); v = -v; }
	printf("%ld", (long)(v / scale));
	if (decimals) printf(".%0*ld", decimals, (long)(v % scale));
}

// A decimal number like -12.5. No exponents; 0 = parsed.
static int parse_float(const char *s, float *out)
{
	float sign = 1.0f, v = 0.0f, place = 0.0f;
	int digits = 0;
	if (*s == '-') { sign = -1.0f; s++; }
	for (; *s; s++)
	{
		if (*s == '.' && place == 0.0f) place = 1.0f;
		else if (*s >= '0' && *s <= '9')
		{
			if (place == 0.0f) v = v * 10.0f + (*s - '0');
			else { place *= 0.1f; v += (*s - '0') * place; }
			digits++;
		}
		else return -1;
	}
	if (!digits) return -1;
	*out = sign * v;
	return 0;
}

static void list(void)
{
	for (uint32_t i = 0; i < n_params; i++)
	{
		printf("%-4s ", params[i].name);
		print_fixed(*params[i].value, 3);
		printf("  %s\n", params[i].unit);
	}
}

static void run(char *cmd)
{
	char *arg = strchr(cmd, ' ');
	if (arg) *arg++ = '\0';

	if (!strcmp(cmd, "list")) { list(); return; }
	if (!strcmp(cmd, "save")) { printf(settings_save() ? "EEPROM write failed\n" : "saved\n"); return; }
	if (!strcmp(cmd, "defaults")) { settings_defaults(); list(); return; }
	if (!strcmp(cmd, "log")) { logging = !logging; printf("log %s\n", logging ? "on" : "off"); return; }

	for (uint32_t i = 0; i < n_params; i++)
	{
		if (strcmp(cmd, params[i].name)) continue;
		float v;
		if (arg && parse_float(arg, &v) == 0) *params[i].value = v;   // One 32-bit store: the tick sees old or new
		printf("%s ", params[i].name);
		print_fixed(*params[i].value, 3);
		printf("\n");
		return;
	}
	printf("? list, <name> <value>, save, defaults, log\n");
}

void console_poll(void)
{
	int c;
	while ((c = uart_getc()) >= 0)
	{
		if (c == '\r' || c == '\n')
		{
			if (!len) continue;
			line[len] = '\0';
			len = 0;
			putchar('\n');
			run(line);
		}
		else if ((c == '\b' || c == 0x7F) && len)
		{
			len--;
			printf("\b \b");
		}
		else if (c >= ' ' && c < 0x7F && len < LINE_MAX - 1)
		{
			line[len++] = (char)c;
			putchar(c);                  // Echo, so you see what you type
		}
	}
}

int console_logging(void) { return logging; }
