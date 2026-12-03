#pragma once
#include <stdint.h>

// Measure these on your robot (Step 5's test): counts for one wheel turn, and the tyre's diameter
#define ENC_COUNTS_PER_REV  360          // Encoder CPR × gear ratio, counted on all four edges
#define WHEEL_DIAMETER_MM   70

// Flip one if that wheel counts down when it turns forward (the motors face opposite ways)
#define LEFT_ENC_REVERSED   0
#define RIGHT_ENC_REVERSED  1

#define SPEED_WINDOW_MS     10           // Speed is the count change over the last 10 ticks

enum { WHEEL_L, WHEEL_R };

void encoder_init(void);
void encoder_tick(void);                 // Called every 1 ms from the tick
int32_t encoder_count(int wheel);        // Position in counts, + forward
int32_t encoder_speed(int wheel);        // Counts per second
uint32_t encoder_errors(int wheel);      // Phase errors since boot: should stay 0
int32_t counts_to_mm(int32_t counts);
