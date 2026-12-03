#pragma once
#include <stdint.h>

#define IMU_ADDR        0x68     // AD0 low (the GY-521 pulls it low). 0x69 if AD0 is high

// The ranges imu_init() sets, and what one count is worth in each
#define IMU_ACCEL_LSB_G   8192   // ±4 g
#define IMU_GYRO_LSB_DPS  65.5   // ±500 °/s

struct imu_raw
{
	int16_t ax, ay, az;          // Accelerometer, counts
	int16_t temp;                // Die temperature, counts
	int16_t gx, gy, gz;          // Gyro, counts
};

int imu_init(void);              // 0 = found and set up, -1 = no answer
uint8_t imu_id(void);            // WHO_AM_I as read by imu_init(): 0x68 on a real MPU-6050
int imu_read(struct imu_raw *r); // All seven values in one 14-byte read: 0 = done

// For printing: milli-g, tenths of a degree per second, hundredths of a degree C
static inline int32_t imu_mg(int16_t a)    { return (int32_t)a * 1000 / IMU_ACCEL_LSB_G; }
static inline int32_t imu_ddps(int16_t g)  { return (int32_t)g * 100 / 655; }
static inline int32_t imu_temp_cc(int16_t t) { return (int32_t)t * 100 / 340 + 3653; }
