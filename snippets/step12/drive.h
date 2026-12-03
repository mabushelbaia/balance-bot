#pragma once
#include <stdint.h>

#define DRIVE_HOLD_MS  500       // Each key drives for this long: hold it (or keep tapping)

// Keys from the Bluetooth terminal:
//   w forward   s backward   a turn left   d turn right
//   q forward and left       e forward and right       x or space: stop
void drive_key(char c);
void drive_update(void);         // From main's loop: stops the robot once a key has run out
