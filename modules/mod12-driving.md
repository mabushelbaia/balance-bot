---
title: Driving
description: Steering from the gyro's yaw rate, a moving home for the position loop, and a Bluetooth remote over an HC-05 on UART1. Each key drives for half a second, so a dropped link stops the robot.
outline: deep
---

# Driving

This step lets you drive the robot. The position loop from Step 11 already holds the robot to a point; driving moves that point along at the drive speed, ramped so the robot leans into the start and out of the stop. A steering loop splits the wheel speeds to turn at the rate you ask for, checked against the gyro. Keys come in from a phone or laptop over an HC-05 Bluetooth module on UART1.

**Hardware:** the HC-05 module, four wires from the carrier board.

## Wire it

| HC-05 | To |
| --- | --- |
| `VCC` | 5 V from the buck (the module has its own 3.3 V regulator) |
| `GND` | Ground |
| `TXD` | PB0 (U1RX). Its output is 3.3 V |
| `RXD` | PB1 (U1TX) |
| `EN`, `STATE` | Not connected |

Pair your phone or laptop with it (PIN 1234 on most modules) and open a Bluetooth serial terminal. On a phone, give the app's buttons the keys below. iPhones don't support the HC-05's classic Bluetooth: use a laptop, or an Android phone.

## What you add

| File | What it does |
| --- | --- |
| `bt.c`, `bt.h` | UART1 on PB0/PB1 at 9600 baud, the HC-05's default |
| `drive.c`, `drive.h` | Keys to drive speed and turn rate: w a s d, q e, x stops. Each lasts 500 ms |
| `balance.c`, `balance.h` | Changed: `balance_drive()`, a ramped drive speed that moves home along, a limit on how far home can be left behind, and steering |
| `tilt.c`, `tilt.h` | Changed: the yaw rate from the gyro's vertical axis |
| `settings.c`, `settings.h` | Changed: `ky`, `vmax` and `wmax` |
| `main.c` | Changed: Drive mode, which is Balance mode plus the Bluetooth keys; the LED blinks blue |

::: code-group
<<< @/snippets/step12/balance.c{c} [balance.c]
<<< @/snippets/step12/balance.h{c} [balance.h]
<<< @/snippets/step12/drive.c{c} [drive.c]
<<< @/snippets/step12/drive.h{c} [drive.h]
<<< @/snippets/step12/bt.c{c} [bt.c]
<<< @/snippets/step12/bt.h{c} [bt.h]
<<< @/snippets/step12/tilt.c{c} [tilt.c]
<<< @/snippets/step12/tilt.h{c} [tilt.h]
<<< @/snippets/step12/settings.c{c} [settings.c]
<<< @/snippets/step12/settings.h{c} [settings.h]
<<< @/snippets/step12/main.c{c} [main.c]
:::

## Notes

- **Driving is a moving home.** The outer loop compares the speed with the drive speed and the position with a home that moves at the drive speed. Holding still and driving are the same loop; Step 11's gains carry over.
- **The ramp.** A jump from 0 to 300 mm/s would ask for a sudden lean and could tip the robot. `DRIVE_ACCEL` ramps the drive speed at 400 mm/s², so it takes 0.75 s to get to speed.
- **Steering.** Turning at w degrees per second, each wheel runs w × π × track / 360 mm/s faster or slower than the middle. That's the feed-forward, from `TRACK_MM`. `ky` corrects it with the gyro: tyres slip, and one motor lags the other.
- **No stop button to lose.** Every key lasts 500 ms. Holding a key on a keyboard repeats it about 30 times a second, so the robot drives while it's held and stops half a second after it's let go. If the link drops, the keys stop and so does the robot.
- **Pushed too far.** If the robot is held back, home keeps moving and the position error would grow without limit. `BALANCE_MAX_AWAY` moves home along once it's 300 mm ahead, so letting go doesn't fire the robot forward.

## Test

1. Fill in `YAW_AXIS` and `YAW_SIGN` in `tilt.h` (turn the robot left on the bench: the axis that reads + is the one, sign +1) and `TRACK_MM` from Step 9. Pair the HC-05 and open the terminal.
2. Drive mode: the terminal shows `balance-bot: w a s d, q e, x stops`. Let the robot take over.
3. Hold `w`: it leans forward, speeds up smoothly to 300 mm/s and drives straight. Let go: it stops within about 20 cm and holds position.
4. Hold `a`: it turns on the spot to the left at about 120°/s; `d` to the right. Time four full turns: about 12 seconds. If it turns slower, raise `ky`.
5. Drive forward and turn off the phone's Bluetooth: the robot stops within half a second and keeps balancing.
6. Raise `vmax` 100 at a time until it gets hard to stop, then go back one step and `save`. That's the robot's top speed with these gains.
