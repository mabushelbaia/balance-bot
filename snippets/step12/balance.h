#pragma once
#include <stdint.h>

#define BALANCE_HZ        500        // balance_tick() rate: the tick's control slot
#define BALANCE_START_DEG 3.0f       // Held this close to upright...
#define BALANCE_START_MS  300        // ...for this long, and it takes over
#define BALANCE_MAX_LEAN  8.0f       // The position loop never asks for more lean than this
#define BALANCE_MAX_AWAY  300.0f     // mm: pushed further than this, home moves along with it
#define DRIVE_ACCEL       400.0f     // mm/s²: how fast the drive speed ramps up and down
#define TRACK_MM          100.0f     // Between the middles of the two tyres: measure yours

enum { BAL_OFF, BAL_WAIT, BAL_RUN };

void balance_start(void);        // Waits until the robot is held upright, then balances
void balance_stop(void);         // Motors off
void balance_drive(float mmps, float yaw_dps);   // Drive at this speed and turn rate (+ left)
void balance_tick(void);         // From the tick: after the angle, before the wheel loop
int balance_state(void);
float balance_speed(void);       // The wheel speed command, mm/s
float balance_target(void);      // The lean the position loop asks for, degrees
float balance_position(void);    // mm from where it started balancing, + forward
uint32_t balance_falls(void);    // Times it went past TILT_FALLEN since balance_start()
