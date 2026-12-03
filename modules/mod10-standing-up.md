---
title: Standing Up
description: The balance loop. Tilt and tilt rate set a wheel acceleration, integrated into a speed for the wheel loop. Starts when held upright, cuts out past 45°, and a serial console tunes the gains live.
outline: deep
---

# Standing Up

This step makes the robot stand. The balance loop runs in the tick at 500 Hz, right after the angle: if the robot leans forward, the wheels accelerate forward to get back under it. The output is a wheel speed for Step 8's loop, so the gains don't change with the battery or the motors. A serial console sets the gains while the robot balances and saves them to EEPROM. The robot will stand but wander: holding its position is Step 11.

**Hardware:** nothing new. A soft floor or a rug for the first tries.

## What you add

| File | What it does |
| --- | --- |
| `balance.c`, `balance.h` | The balance loop: waits until the robot is held upright, then wheel acceleration = kp × angle + kd × rate, integrated into a speed; gives up past 45°, on a dead battery or a silent IMU |
| `console.c`, `console.h` | Commands from the serial terminal: `list`, `kp 650`, `save`, `defaults`, `log` |
| `settings.c`, `settings.h` | Changed: `kp` and `kd` join the calibration in EEPROM, with a table of names for the console |
| `uart.c`, `uart.h` | Changed: `uart_getc()`, without waiting |
| `tick.c` | Changed: `balance_tick()` between the angle and the wheel loop |
| `main.c` | Changed: Balance mode, with the display, the LED and a 50 Hz CSV log |

::: code-group
<<< @/snippets/step10/balance.c{c} [balance.c]
<<< @/snippets/step10/balance.h{c} [balance.h]
<<< @/snippets/step10/console.c{c} [console.c]
<<< @/snippets/step10/console.h{c} [console.h]
<<< @/snippets/step10/settings.c{c} [settings.c]
<<< @/snippets/step10/settings.h{c} [settings.h]
<<< @/snippets/step10/uart.c{c} [uart.c]
<<< @/snippets/step10/uart.h{c} [uart.h]
<<< @/snippets/step10/tick.c{c} [tick.c]
<<< @/snippets/step10/main.c{c} [main.c]
:::

## Notes

- **Why acceleration.** A pendulum on a cart is steered by the cart's acceleration: leaning at angle θ, it needs the wheels to accelerate at about g × tan θ just to stop tipping further. g is 9810 mm/s², 171 mm/s² per degree, so `kp` has to be well above 171 or the robot can't catch any fall. `kd` damps it: without it the robot overshoots and swings around upright faster and faster.
- **The starting gains** (`kp` 600, `kd` 60) balanced a simulated robot with L from 50 to 180 mm and a wheel loop that settles in 20 ms. Your robot will differ; they're a place to start, not an answer.
- **Starting and stopping.** Balance mode waits until the angle has stayed within 3° of upright for 300 ms, so you lift the robot off its kickstand, hold it upright and feel it take over. Past 45° it cuts the motors and waits to be picked up again. It also stops on a dead battery or an IMU that has stopped answering.
- **Live tuning.** A gain changes in one 32-bit store, so the tick sees the old value or the new one, never half of each. Type `kp 700` while it balances and see the difference at once; `save` when you like it.
- **The log.** `log` prints a CSV line every 20 ms: time, angle, rate, speed command and both wheel speeds. Paste it into a spreadsheet or a serial plotter to see an oscillation's frequency instead of guessing.

## Test

1. Battery on, robot on its kickstand, Balance mode. The LED blinks green, the display says `WAIT: hold upright`.
2. Lift it upright by the top plate: the LED goes solid and the wheels move under it. Hold it loosely and let it push against your fingers before you let go.
3. Tune, in this order, with `log` on:
   - It falls over slowly, the wheels too lazy to catch it: raise `kp` by 100.
   - It shakes fast (10 Hz or more), wheels buzzing back and forth: lower `kd`, or the wheel loop's `WHEEL_KP`.
   - It swings back and forth a few times a second, more each time: raise `kd` by 10.
   - It stands, rocking gently: done. `save`.
4. It stands for 30 seconds, drifting slowly in one direction. Note which way: that's the balance point being slightly off, and Step 11 removes it.
5. Push it gently at the top: it rolls a little, catches itself and stays up.
6. Tip it past 45°: the motors stop at once and the display counts a fall. Pick it up again: it takes over again.
