---
title: Holding Position
description: An outer loop on the wheels' speed and position sets the angle the balance loop holds. The robot stays where it was let go and comes back when pushed.
outline: deep
---

# Holding Position

This step stops the drift. The balance loop holds whatever angle it's given; until now that was 0°, and any error in the balance point made the robot roll away. An outer loop now picks the angle from how fast the robot is moving and how far it is from where it started. Moving forward, it leans back to stop. Pushed away, it comes back.

**Hardware:** nothing new.

## What you add

| File | What it does |
| --- | --- |
| `balance.c`, `balance.h` | Changed: home is set when it takes over; target = −(kv × speed + kx × position), clipped to ±8°; the balance loop holds the target instead of 0° |
| `settings.c`, `settings.h` | Changed: `kv` and `kx`, in EEPROM and on the console |
| `main.c` | Changed: the display and the log show the target angle and the distance from home |

::: code-group
<<< @/snippets/step11/balance.c{c} [balance.c]
<<< @/snippets/step11/balance.h{c} [balance.h]
<<< @/snippets/step11/settings.c{c} [settings.c]
<<< @/snippets/step11/settings.h{c} [settings.h]
<<< @/snippets/step11/main.c{c} [main.c]
:::

## Notes

- **Lean back to stop.** To brake, the robot has to lean back first, and to lean back the wheels must first speed up under it. So a robot moving forward is asked for a negative angle, and its first reaction is to accelerate. It looks wrong in the log and it's right.
- **Speed command, not measured speed.** The outer loop uses the speed the balance loop asked for. Once the wheel loop has caught up they're the same, and the command is smooth, where the measured speed moves in 61 mm/s steps. Position comes from the encoders, accurate to a count.
- **The lean limit.** `BALANCE_MAX_LEAN` keeps the outer loop from asking for an angle the robot can't come back from. A hard push saturates it: the robot rolls with the push, then comes back at the limit's pace.
- **The balance point sorts itself out.** If the calibration is a degree off, the robot drifts, the position error grows, and the target settles a degree the other way. The angle in the log shows exactly how far off Calibrate was.
- **Slow outer, fast inner.** The outer loop has to be several times slower than the balance loop, or the two fight. `kv` 0.01 and `kx` 0.005 are gentle: 100 mm/s asks for 1° of lean, 100 mm away for 0.5°.

## Test

1. Balance mode, `log` on. Let it take over and let go: it stays within 20 mm of where it started for a minute.
2. Push it 10 cm by the top plate and hold it there: it leans against your hand. Let go: it rolls back to within 20 mm of home and stops without overshooting by more than about 5 cm.
3. Tune with the log:
   - It comes back but swings past home several times: raise `kv` (more braking).
   - It comes back too slowly, or still drifts: raise `kx`.
   - It rocks back and forth slowly, about once a second, more each time: both are too high; halve them.
   - `save`.
4. Read `target` in the log while it holds still: that steady angle is how far off the balance point from Calibrate was.
5. Push it hard: it rolls, the target sits at ±8°, and it comes back without falling.
6. Put it on a gentle slope: it holds position, leaning slightly uphill.
