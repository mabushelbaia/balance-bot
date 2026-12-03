// The MPU-6050 gyro and accelerometer, on the I2C bus at 0x68. imu_init() wakes it from sleep and
// sets its ranges and filter; imu_read() fetches all seven measurements in one burst, starting at
// ACCEL_XOUT_H, so they all come from the same sample.
#include "i2c.h"
#include "imu.h"
#include "tick.h"

// Register numbers, from the MPU-6050 register map
#define SMPLRT_DIV    0x19
#define CONFIG        0x1A
#define GYRO_CONFIG   0x1B
#define ACCEL_CONFIG  0x1C
#define ACCEL_XOUT_H  0x3B   // Then ACCEL_Y, ACCEL_Z, TEMP, GYRO_X, GYRO_Y, GYRO_Z: 14 bytes
#define PWR_MGMT_1    0x6B
#define WHO_AM_I      0x75

static uint8_t id;

static int write_reg(uint8_t reg, uint8_t value)
{
	uint8_t buf[2] = { reg, value };
	return i2c_write(IMU_ADDR, buf, 2);
}

int imu_init(void)
{
	if (i2c_read_reg(IMU_ADDR, WHO_AM_I, &id, 1)) return -1;

	if (write_reg(PWR_MGMT_1, 0x80)) return -1;   // DEVICE_RESET: every register to its default
	delay_ms(100);
	// Wake it first, then set it up
	if (write_reg(PWR_MGMT_1, 0x01)) return -1;   // Out of sleep, clocked from the X gyro (steadier than its RC)
	if (write_reg(CONFIG, 0x03)) return -1;       // Low-pass at 44 Hz (accel) / 42 Hz (gyro), about 5 ms delay
	if (write_reg(SMPLRT_DIV, 0x00)) return -1;   // A new sample every 1 ms
	if (write_reg(GYRO_CONFIG, 0x08)) return -1;  // ±500 °/s
	if (write_reg(ACCEL_CONFIG, 0x08)) return -1; // ±4 g
	return 0;
}

uint8_t imu_id(void) { return id; }

int imu_read(struct imu_raw *r)
{
	uint8_t b[14];
	if (i2c_read_reg(IMU_ADDR, ACCEL_XOUT_H, b, sizeof b)) return -1;

	// Big-endian: the high byte comes first
	int16_t v[7];
	for (int i = 0; i < 7; i++) v[i] = (int16_t)((b[2 * i] << 8) | b[2 * i + 1]);
	r->ax = v[0]; r->ay = v[1]; r->az = v[2];
	r->temp = v[3];
	r->gx = v[4]; r->gy = v[5]; r->gz = v[6];
	return 0;
}
