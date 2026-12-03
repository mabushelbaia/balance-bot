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
	.kp = 600.0f,
	.kd = 60.0f,
	.kv = 0.01f,
	.kx = 0.005f,
	.ky = 1.0f,
	.vmax = 300.0f,
	.wmax = 120.0f,
};

const struct param params[] = {
	{ "kp", &cfg.kp, "mm/s2 per deg" },
	{ "kd", &cfg.kd, "mm/s2 per deg/s" },
	{ "kv", &cfg.kv, "deg per mm/s" },
	{ "kx", &cfg.kx, "deg per mm" },
	{ "ky", &cfg.ky, "mm/s per deg/s" },
	{ "vmax", &cfg.vmax, "mm/s" },
	{ "wmax", &cfg.wmax, "deg/s" },
};
const uint32_t n_params = sizeof params / sizeof params[0];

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
	if (stored.version == SETTINGS_VERSION)
		cfg = stored;
	else if (stored.version >= 7 && stored.version < 100)   // An older layout: the calibration is still where it was
	{
		for (int i = 0; i < 3; i++) cfg.gyro_bias[i] = stored.gyro_bias[i];
		cfg.calibrated = stored.calibrated;
		cfg.level_deg = stored.level_deg;
	}
}

void settings_defaults(void)
{
	struct settings keep = cfg;
	cfg = defaults;
	for (int i = 0; i < 3; i++) cfg.gyro_bias[i] = keep.gyro_bias[i];
	cfg.calibrated = keep.calibrated;
	cfg.level_deg = keep.level_deg;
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
