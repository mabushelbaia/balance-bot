#pragma once
#include <stdint.h>

// Everything the robot measures once and keeps: saved in the chip's EEPROM, loaded at boot.
// Change SETTINGS_VERSION whenever the struct changes: a stored copy with another version is
// ignored and the defaults are used instead.
#define SETTINGS_VERSION 7

struct settings
{
	uint32_t version;
	int16_t gyro_bias[3];        // Gyro reading at rest, counts, x y z
	int16_t calibrated;          // 1 once Calibrate has run
	float level_deg;             // Accelerometer angle at the balance point
};

extern struct settings cfg;

void settings_load(void);        // The stored copy, or the defaults
int settings_save(void);         // 0 = written
