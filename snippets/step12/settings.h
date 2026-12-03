#pragma once
#include <stdint.h>

// Everything the robot measures once and keeps: saved in the chip's EEPROM, loaded at boot.
// Change SETTINGS_VERSION whenever the struct changes: a stored copy with another version is
// ignored and the defaults are used instead, except for the calibration: add new fields at the end,
// so the first four never move.
#define SETTINGS_VERSION 12

struct settings
{
	uint32_t version;
	int16_t gyro_bias[3];        // Gyro reading at rest, counts, x y z
	int16_t calibrated;          // 1 once Calibrate has run
	float level_deg;             // Accelerometer angle at the balance point
	float kp;                    // Balance: mm/s² of wheel acceleration per degree of tilt
	float kd;                    // Balance: mm/s² per degree per second
	float kv;                    // Position: degrees of lean per mm/s of speed
	float kx;                    // Position: degrees of lean per mm away from home
	float ky;                    // Steering: mm/s of wheel speed difference per deg/s of turn error
	float vmax;                  // Driving speed, mm/s
	float wmax;                  // Turning speed, deg/s
};

extern struct settings cfg;

// The settings the console can show and change, by name
struct param
{
	const char *name;
	float *value;
	const char *unit;
};
extern const struct param params[];
extern const uint32_t n_params;

void settings_load(void);        // The stored copy, or the defaults
void settings_defaults(void);    // Back to the defaults, keeping the calibration
int settings_save(void);         // 0 = written
