// Wheel speed control. Each wheel gets a feed-forward voltage from its target speed (what the
// motor needs at that speed with no load) plus a PI correction for what the feed-forward misses:
// load, friction, a weaker motor. The I term integrates the speed error, which is the same as the
// distance the wheel is behind where it should be. So it uses the encoder count itself, which has
// none of the 10 ms speed estimate's coarse steps.
#include "TM4C123.h"
#include "motor.h"
#include "wheel.h"

#define DT          (1.0f / WHEEL_HZ)
#define ERR_MAX_MM  (MOTOR_MAX_MV / WHEEL_KI)   // Anti-windup: the I term alone can't pass full voltage

struct wheel
{
	volatile float target;       // mm/s
	float target_mm;             // Where the wheel should be by now
	int32_t mv;
};

static struct wheel w[2];
static volatile int on, starting;

static float clip(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }

void wheel_speed(float left_mmps, float right_mmps)
{
	w[WHEEL_L].target = clip(left_mmps, -WHEEL_MAX_MMPS, WHEEL_MAX_MMPS);
	w[WHEEL_R].target = clip(right_mmps, -WHEEL_MAX_MMPS, WHEEL_MAX_MMPS);
	if (!on)
	{
		starting = 1;            // The tick zeroes the integrators before the first step
		on = 1;
	}
}

void wheel_off(void)
{
	__disable_irq();             // So a tick half way through wheel_tick() can't start the motors again
	on = 0;
	__enable_irq();
	motor_stop();
	w[WHEEL_L].mv = w[WHEEL_R].mv = 0;
}

float wheel_mmps(int wheel) { return encoder_speed(wheel) * MM_PER_COUNT; }
float wheel_mm(int wheel)   { return encoder_count(wheel) * MM_PER_COUNT; }
int32_t wheel_mv(int wheel) { return w[wheel].mv; }

static int32_t step(int i)
{
	struct wheel *s = &w[i];
	float target = s->target, pos = wheel_mm(i);
	if (starting) s->target_mm = pos;

	s->target_mm += target * DT;
	float err_mm = s->target_mm - pos;
	if (err_mm > ERR_MAX_MM)  { err_mm = ERR_MAX_MM;  s->target_mm = pos + err_mm; }
	if (err_mm < -ERR_MAX_MM) { err_mm = -ERR_MAX_MM; s->target_mm = pos + err_mm; }

	float u = WHEEL_KV * target
	        + WHEEL_KS * clip(target / 50.0f, -1.0f, 1.0f)   // Full friction push from 50 mm/s up
	        + WHEEL_KP * (target - wheel_mmps(i))
	        + WHEEL_KI * err_mm;
	s->mv = (int32_t)clip(u, -MOTOR_MAX_MV, MOTOR_MAX_MV);
	return s->mv;
}

void wheel_tick(void)
{
	if (!on) return;
	int32_t left = step(WHEEL_L), right = step(WHEEL_R);
	starting = 0;
	motor_volts(left, right);    // Also keeps the dead-man happy
}
