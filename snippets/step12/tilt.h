#pragma once
#include <stdint.h>
#include "imu.h"

#define TILT_HZ       500        // How often the tick reads the IMU and updates the angle
#define TILT_TAU_S    0.5f       // Complementary filter time constant
#define TILT_FALLEN   45.0f      // Past this, the robot is lying down

// How the IMU sits in the robot, from Step 6's Test: 0 = x, 1 = y, 2 = z. Each sign is +1 if that
// reading goes up when the robot tips forward (UP: when it stands upright), -1 if it goes down.
#define FWD_AXIS      0          // Accelerometer axis that points forward
#define FWD_SIGN      (-1)
#define UP_AXIS       2          // Accelerometer axis that points up
#define UP_SIGN       1
#define PITCH_AXIS    1          // Gyro axis the robot tips about
#define PITCH_SIGN    1
#define YAW_AXIS      2          // Gyro axis that points up: the robot turns about it
#define YAW_SIGN      1          // +1 if it reads + when the robot turns left

void tilt_update(const struct imu_raw *r);   // From the tick, with each new IMU reading
void tilt_read_failed(void);                 // From the tick, when the IMU didn't answer
float tilt_angle(void);          // Degrees, + forward, 0 at the balance point
float tilt_rate(void);           // Degrees per second, + tipping forward
float tilt_yaw_rate(void);       // Degrees per second, + turning left
int tilt_ok(void);               // 1 while the IMU answers
uint32_t tilt_errors(void);      // Failed IMU reads since boot

// Calibrate: average n readings in the tick, then the results
void tilt_average_start(uint32_t n);
int tilt_average_done(void);
void tilt_average_result(int16_t gyro[3], float *accel_deg);
