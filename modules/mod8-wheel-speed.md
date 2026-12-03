---
title: Wheel Speed
description: Make each wheel turn at the speed it's told, in mm/s. Feed-forward from the motor's measured voltage per speed, plus a PI loop on the encoder, at 500 Hz in the tick.
outline: deep
---

# Wheel Speed

This step makes the wheels go at a commanded speed instead of a commanded voltage. Two motors on the same voltage never turn at the same speed, and a motor slows down under load and as the battery drains. A loop per wheel fixes that: a feed-forward voltage from the speed you ask for, plus a PI correction from the encoder. The balance loop in Step 10 then gives wheel speeds and can count on getting them.

**Hardware:** nothing new. Wheels in the air for the tests.

## Fill in the feed-forward

From Step 5's Test, step 4, you have each wheel's speed in counts per second at 3 V and at 6 V. Turn them into mm/s (multiply by π × diameter / counts per turn, or read them off this step's Test), average the two wheels, then:

| Define | Value |
| --- | --- |
| `WHEEL_KV` | (6000 − 3000) / (speed at 6 V − speed at 3 V), in mV per mm/s |
| `WHEEL_KS` | 3000 − `WHEEL_KV` × speed at 3 V, in mV: the voltage it takes before the wheel moves at all |
| `WHEEL_MAX_MMPS` | About 80% of the speed at 6 V, so the loop always has some voltage left |

## What you add

| File | What it does |
| --- | --- |
| `wheel.c`, `wheel.h` | The speed loop: feed-forward, P on the speed error, I on the position error, anti-windup, and the measured speed and distance in mm |
| `tick.c` | Changed: the control slot runs `wheel_tick()` after the angle |
| `main.c` | Changed: the motor check gets speed lines, and Test shows each wheel's mm/s and the loop's mV |

::: code-group
<<< @/snippets/step8/wheel.c{c} [wheel.c]
<<< @/snippets/step8/wheel.h{c} [wheel.h]
<<< @/snippets/step8/tick.c{c} [tick.c]
<<< @/snippets/step8/main.c{c} [main.c]
:::

## Notes

- **Feed-forward does most of the work.** A DC motor's speed is close to proportional to its voltage minus a friction offset. With `WHEEL_KV` and `WHEEL_KS` right, the feed-forward alone gets within 10% of the target, at once and with no delay. The PI only has to fix the rest, so it can stay gentle.
- **I on position, not on speed.** The speed estimate moves in steps of one count per 10 ms: 61 mm/s with 360 counts per turn and 70 mm wheels. Integrating that speed error is the same as comparing where the wheel is with where it should be, so the I term uses the encoder count directly, accurate to one count (0.6 mm).
- **The P term is small on purpose.** It works on the stepped speed estimate, so a big `WHEEL_KP` turns those steps into motor noise. Raise it until the wheel hums under load, then halve it.
- **Anti-windup.** If a wheel is held, the position error would grow without limit and the wheel would jump when let go. The error is clipped at the size where the I term alone gives full voltage, and the target position is pulled along with it.
- **The friction term fades in.** `WHEEL_KS` is applied in full from 50 mm/s up and scaled down below, so a target near 0 doesn't flip the motor between +300 and −300 mV. That matters in Step 10, where the target crosses zero all the time.

## Test

1. Fill in `WHEEL_KV` and `WHEEL_KS`. Battery on, wheels in the air, Test mode.
2. Step to `speed 300 mm/s`: both wheels settle within ±30 mm/s of 300 in under half a second, and the two mV readings differ: that's the loop making up for the weaker motor.
3. Hold one wheel with your fingers, gently: its mV goes up and the speed stays near 300. Let go: no jump.
4. `speed 800 mm/s` and `speed -800 mm/s`: the same, in both directions. `spin 300/-300`: one each way.
5. Leave it on `speed 300 mm/s` for 10 seconds: the two `mm` counts in the serial log grow by 3000 and stay within a few mm of each other.
6. Back at `speed 0`: the wheels hold still and resist being turned by hand, then creep back to where they were.
