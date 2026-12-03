#pragma once
#include <stdint.h>

#define MOTOR_MAX_MV      6000     // The motors' rated voltage: the duty cap (8400 for 12 V N20s)
#define MOTOR_TIMEOUT_MS  100U     // No command for this long: both motors stop

// Flip one if that wheel turns backwards on "forward" (the motors face opposite ways)
#define LEFT_REVERSED     0
#define RIGHT_REVERSED    1

void motor_init(void);
void motor_tick(void);                          // Called every 1 ms from the tick
void motor_volts(int32_t left_mv, int32_t right_mv);   // + forward, - backward, 0 coast
void motor_stop(void);
