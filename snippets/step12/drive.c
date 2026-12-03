// The remote. A key sets a drive speed and turn rate for DRIVE_HOLD_MS; after that the robot stops
// by itself. Holding a key on a keyboard repeats it, so the robot drives while the key is down. If
// the Bluetooth link drops, the keys stop coming and the robot stops: there's no "stop" to lose.
#include "balance.h"
#include "drive.h"
#include "settings.h"
#include "tick.h"

static uint32_t until;
static int moving;

void drive_key(char c)
{
	float v = 0.0f, w = 0.0f;
	switch (c)
	{
	case 'w': v =  cfg.vmax; break;
	case 's': v = -cfg.vmax; break;
	case 'a': w =  cfg.wmax; break;
	case 'd': w = -cfg.wmax; break;
	case 'q': v =  cfg.vmax; w =  cfg.wmax / 2; break;
	case 'e': v =  cfg.vmax; w = -cfg.wmax / 2; break;
	case 'x': case ' ': break;
	default: return;                 // Anything else (the end of a line, say) changes nothing
	}
	balance_drive(v, w);
	moving = v != 0.0f || w != 0.0f;
	until = millis() + DRIVE_HOLD_MS;
}

void drive_update(void)
{
	if (moving && (int32_t)(millis() - until) >= 0)
	{
		balance_drive(0.0f, 0.0f);
		moving = 0;
	}
}
