#pragma once
#include <stdint.h>
#include "encoder.h"

#define WHEEL_HZ        500      // wheel_tick() rate: the tick's control slot
#define MM_PER_COUNT    (3.14159265f * WHEEL_DIAMETER_MM / ENC_COUNTS_PER_REV)
#define WHEEL_MAX_MMPS  1200.0f  // Targets are clipped to this: keep it below the motors' top speed

// Feed-forward, from the speeds you measured at 3 V and 6 V in Step 5 (see Notes)
#define WHEEL_KV        4.0f     // mV per mm/s
#define WHEEL_KS        300.0f   // mV just to get the wheel turning (friction)
// Feedback
#define WHEEL_KP        2.0f     // mV per mm/s of speed error
#define WHEEL_KI        40.0f    // mV per mm of position error: the integral of the speed error

void wheel_speed(float left_mmps, float right_mmps);   // Target speeds; the loop starts if it was off
void wheel_off(void);            // Loop off, both motors coasting
void wheel_tick(void);           // From the tick's control slot
float wheel_mmps(int wheel);     // Measured speed
float wheel_mm(int wheel);       // Distance since boot
int32_t wheel_mv(int wheel);     // The loop's last command to the motor
