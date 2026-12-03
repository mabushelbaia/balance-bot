// The settings in EEPROM. The TM4C123 has 2 KB of it, in blocks of 16 words; the settings take
// the first block. Each word is written on its own: the EEPROM controller erases and programs it,
// and EEDONE says when it has finished.
#include <string.h>
#include "TM4C123.h"
#include "settings.h"

#define EEDONE_WORKING  (1U << 0)
#define EESUPP_ERRORS   ((1U << 2) | (1U << 3))   // ERETRY, PRETRY: the last erase or program failed
#define WORDS           ((sizeof(struct settings) + 3) / 4)

struct settings cfg;

static const struct settings defaults = {
	.version = SETTINGS_VERSION,
	.gyro_bias = { 0, 0, 0 },
	.calibrated = 0,
	.level_deg = 0.0f,
};

_Static_assert(sizeof(struct settings) <= 64, "settings must fit in one 16-word EEPROM block");

static int eeprom_init(void)
{
	SYSCTL->RCGCEEPROM |= 1U;
	while (!(SYSCTL->PREEPROM & 1U)) {}
	while (EEPROM->EEDONE & EEDONE_WORKING) {}   // Finishing anything a reset interrupted
	return (EEPROM->EESUPP & EESUPP_ERRORS) ? -1 : 0;
}

void settings_load(void)
{
	uint32_t words[WORDS];
	cfg = defaults;
	if (eeprom_init()) return;

	EEPROM->EEBLOCK = 0;
	EEPROM->EEOFFSET = 0;
	for (uint32_t i = 0; i < WORDS; i++) words[i] = EEPROM->EERDWRINC;   // The offset moves on by itself

	struct settings stored;
	memcpy(&stored, words, sizeof stored);
	if (stored.version == SETTINGS_VERSION) cfg = stored;
}

int settings_save(void)
{
	uint32_t words[WORDS] = { 0 };
	cfg.version = SETTINGS_VERSION;
	memcpy(words, &cfg, sizeof cfg);

	EEPROM->EEBLOCK = 0;
	EEPROM->EEOFFSET = 0;
	for (uint32_t i = 0; i < WORDS; i++)
	{
		EEPROM->EERDWRINC = words[i];
		while (EEPROM->EEDONE & EEDONE_WORKING) {}   // About 0.1 ms per word, more when it erases
		if (EEPROM->EEDONE) return -1;               // Any other bit set: the write failed
	}
	return 0;
}
