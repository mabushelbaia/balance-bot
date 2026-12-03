#pragma once
#include <stdint.h>

#define BALANCE_HZ        500        // balance_tick() rate: the tick's control slot
#define BALANCE_START_DEG 3.0f       // Held this close to upright...
#define BALANCE_START_MS  300        // ...for this long, and it takes over

enum { BAL_OFF, BAL_WAIT, BAL_RUN };

void balance_start(void);        // Waits until the robot is held upright, then balances
void balance_stop(void);         // Motors off
void balance_tick(void);         // From the tick: after the angle, before the wheel loop
int balance_state(void);
float balance_speed(void);       // The wheel speed command, mm/s
uint32_t balance_falls(void);    // Times it went past TILT_FALLEN since balance_start()
