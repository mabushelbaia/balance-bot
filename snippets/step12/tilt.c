// The tilt angle, from the MPU-6050. The gyro is accurate over short times but its integral drifts;
// the accelerometer knows where down is but also feels every bump. A complementary filter takes the
// gyro's changes and the accelerometer's long-term average:
//   angle = k × (angle + rate × dt) + (1 − k) × accelerometer angle
#include "settings.h"
#include "tilt.h"

#define DT          (1.0f / TILT_HZ)
#define K           (TILT_TAU_S / (TILT_TAU_S + DT))   // 0.996 at 500 Hz
#define RAD_TO_DEG  57.29578f

static volatile float angle, rate, yaw_rate;
static volatile int started, ok, fails;
static volatile uint32_t errors;

static volatile uint32_t avg_left, avg_n;
static int32_t avg_gyro[3];
static float avg_accel;

// atan2 in degrees, without libm: a polynomial for atan on [0, 1], then the octants.
// Error under 0.001°, and about 1 µs with the FPU.
static float atan2_deg(float y, float x)
{
	float ax = x < 0 ? -x : x, ay = y < 0 ? -y : y;
	if (ax == 0.0f && ay == 0.0f) return 0.0f;
	float z = ax > ay ? ay / ax : ax / ay;
	float z2 = z * z;
	float a = z * (0.99997726f + z2 * (-0.33262347f + z2 * (0.19354346f +
	          z2 * (-0.11643287f + z2 * (0.05265332f + z2 * -0.01172120f)))));
	if (ay > ax) a = 1.57079633f - a;
	if (x < 0) a = 3.14159265f - a;
	if (y < 0) a = -a;
	return a * RAD_TO_DEG;
}

static float accel_angle(const int16_t a[3])
{
	return atan2_deg(FWD_SIGN * (float)a[FWD_AXIS], UP_SIGN * (float)a[UP_AXIS]);
}

void tilt_update(const struct imu_raw *r)
{
	const int16_t a[3] = { r->ax, r->ay, r->az };
	const int16_t g[3] = { r->gx, r->gy, r->gz };
	float acc = accel_angle(a);

	if (avg_left)
	{
		for (int i = 0; i < 3; i++) avg_gyro[i] += g[i];
		avg_accel += acc;
		avg_left--;
	}

	acc -= cfg.level_deg;
	float w = PITCH_SIGN * (g[PITCH_AXIS] - cfg.gyro_bias[PITCH_AXIS]) / (float)IMU_GYRO_LSB_DPS;
	if (!started)
	{
		angle = acc;                     // The first reading: start from the accelerometer
		started = 1;
	}
	else
		angle = K * (angle + w * DT) + (1.0f - K) * acc;
	rate = w;
	yaw_rate = YAW_SIGN * (g[YAW_AXIS] - cfg.gyro_bias[YAW_AXIS]) / (float)IMU_GYRO_LSB_DPS;
	ok = 1;
	fails = 0;
}

// One failed read can be noise on the bus. Five in a row (10 ms): the IMU is gone.
void tilt_read_failed(void)
{
	errors++;
	if (++fails >= 5) ok = 0;
}

float tilt_angle(void)     { return angle; }
float tilt_rate(void)      { return rate; }
float tilt_yaw_rate(void)  { return yaw_rate; }
int tilt_ok(void)          { return ok; }
uint32_t tilt_errors(void) { return errors; }

void tilt_average_start(uint32_t n)
{
	avg_left = 0;                        // Stop the tick adding while the sums are cleared
	for (int i = 0; i < 3; i++) avg_gyro[i] = 0;
	avg_accel = 0;
	avg_n = n;
	avg_left = n;
}

int tilt_average_done(void) { return avg_left == 0; }

void tilt_average_result(int16_t gyro[3], float *accel_deg)
{
	for (int i = 0; i < 3; i++) gyro[i] = (int16_t)(avg_gyro[i] / (int32_t)avg_n);
	*accel_deg = avg_accel / avg_n;
}
