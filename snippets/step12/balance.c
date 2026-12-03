// The balance loop. The robot is an inverted pendulum on wheels: to stop it falling forward, the
// wheels must accelerate forward, under it. The loop sets a wheel acceleration from the tilt and
// how fast it's changing,
//   acceleration = kp × angle + kd × rate
// and integrates it into the speed target for Step 8's wheel loop. The wheel loop makes the motors
// follow that speed whatever the battery voltage and friction, so kp and kd only have to deal with
// the pendulum.
#include "balance.h"
#include "battery.h"
#include "settings.h"
#include "tilt.h"
#include "wheel.h"

#define DT  (1.0f / BALANCE_HZ)

static volatile int state;
static volatile float speed, target, position;
static float home;
static volatile float drive_target, yaw_target;
static float drive;                  // The drive speed, ramped toward drive_target
static volatile uint32_t falls;
static uint32_t upright_ticks;

static float clip(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }

void balance_drive(float mmps, float yaw_dps)
{
	drive_target = mmps;
	yaw_target = yaw_dps;
}

void balance_start(void)
{
	drive_target = yaw_target = 0.0f;
	upright_ticks = 0;
	falls = 0;
	state = BAL_WAIT;
}

void balance_stop(void)
{
	state = BAL_OFF;
	wheel_off();
}

static void give_up(void)
{
	wheel_off();
	upright_ticks = 0;
	state = BAL_WAIT;                // Pick it up again and it starts over
}

void balance_tick(void)
{
	if (state == BAL_OFF) return;
	float angle = tilt_angle();

	if (!tilt_ok() || battery_state() == BATT_DEAD)
	{
		if (state == BAL_RUN) give_up();
		return;
	}

	if (state == BAL_WAIT)
	{
		float a = angle < 0 ? -angle : angle;
		upright_ticks = a < BALANCE_START_DEG ? upright_ticks + 1 : 0;
		if (upright_ticks < BALANCE_START_MS * BALANCE_HZ / 1000) return;
		speed = drive = 0.0f;
		home = (wheel_mm(WHEEL_L) + wheel_mm(WHEEL_R)) / 2;   // Where it's held up is home
		state = BAL_RUN;
	}

	if (angle > TILT_FALLEN || angle < -TILT_FALLEN)
	{
		falls++;
		give_up();
		return;
	}

	// The outer loop uses the speed command, not the measured speed: they're the same once the wheel
	// loop has caught up, and the command has none of the encoder's 10 ms steps.
	float step = DRIVE_ACCEL * DT;
	drive = clip(drive_target, drive - step, drive + step);
	home += drive * DT;
	position = (wheel_mm(WHEEL_L) + wheel_mm(WHEEL_R)) / 2 - home;
	if (position > BALANCE_MAX_AWAY)  { home += position - BALANCE_MAX_AWAY;  position = BALANCE_MAX_AWAY; }
	if (position < -BALANCE_MAX_AWAY) { home += position + BALANCE_MAX_AWAY;  position = -BALANCE_MAX_AWAY; }
	target = clip(-(cfg.kv * (speed - drive) + cfg.kx * position), -BALANCE_MAX_LEAN, BALANCE_MAX_LEAN);

	float accel = cfg.kp * (angle - target) + cfg.kd * tilt_rate();
	speed = clip(speed + accel * DT, -WHEEL_MAX_MMPS, WHEEL_MAX_MMPS);
	// Turning left at w deg/s, each wheel travels w × π × track / 360 mm/s off the middle speed
	float yaw = yaw_target;
	float diff = yaw * 3.14159265f * TRACK_MM / 360.0f + cfg.ky * (yaw - tilt_yaw_rate());
	wheel_speed(speed - diff, speed + diff);
}

int balance_state(void)       { return state; }
float balance_speed(void)     { return speed; }
float balance_target(void)    { return target; }
float balance_position(void)  { return position; }
uint32_t balance_falls(void)  { return falls; }
