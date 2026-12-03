---
title: Tilt Angle
description: Turn the MPU-6050's readings into one number, the robot's tilt, with a complementary filter at 500 Hz in the tick. Calibrate the gyro offsets and the balance point, and keep them in EEPROM.
outline: deep
---

# Tilt Angle

This step gives the robot its most important number: how far it leans, in degrees, 500 times a second. The tick takes over the I2C bus, so the IMU is read at a fixed rate and the display and IMU never cut into each other's transfers. A complementary filter mixes the gyro and the accelerometer into the angle. Calibrate mode measures the gyro's offsets and the angle of the balance point and saves them in the chip's EEPROM.

**Hardware:** nothing new.

## Set the axes

Fill in `tilt.h` from what you wrote down in Step 6's Test, step 4:

| Define | What it is |
| --- | --- |
| `FWD_AXIS`, `FWD_SIGN` | The accelerometer axis that changed when you tipped the robot forward, and +1 if it went up, −1 if it went down |
| `UP_AXIS`, `UP_SIGN` | The axis that read ±1000 mg flat, and +1 if it read +1000 with the robot upright |
| `PITCH_AXIS`, `PITCH_SIGN` | The gyro axis that turned as you tipped it, and +1 if it read + while tipping forward |

## What you add

| File | What it does |
| --- | --- |
| `tilt.c`, `tilt.h` | The complementary filter, the accelerometer angle (atan2 without libm), the IMU health check, and the averaging Calibrate uses |
| `settings.c`, `settings.h` | The calibration in the first block of the EEPROM: loaded at boot, saved by Calibrate, ignored if its version doesn't match |
| `oled.c`, `oled.h` | Changed: a second frame buffer, sent 16 bytes at a time from the tick |
| `tick.c`, `tick.h` | Changed: once the tick owns the bus, odd ticks read the IMU and update the angle, even ticks send a piece of the display |
| `main.c` | Changed: Calibrate mode, the angle in Test, the display only redrawn when the last frame has gone |

`imu.c`, `i2c.c` and the rest are unchanged from [Step 6](./mod6-imu-and-display).

::: code-group
<<< @/snippets/step7/tilt.c{c} [tilt.c]
<<< @/snippets/step7/tilt.h{c} [tilt.h]
<<< @/snippets/step7/settings.c{c} [settings.c]
<<< @/snippets/step7/settings.h{c} [settings.h]
<<< @/snippets/step7/oled.c{c} [oled.c]
<<< @/snippets/step7/oled.h{c} [oled.h]
<<< @/snippets/step7/tick.c{c} [tick.c]
<<< @/snippets/step7/tick.h{c} [tick.h]
<<< @/snippets/step7/main.c{c} [main.c]
:::

## Notes

- **Why two sensors.** Integrating the gyro gives a smooth angle that drifts a little every second, and more as the chip warms up. The accelerometer gives an angle that never drifts but jumps with every bump and every wheel acceleration. The filter trusts the gyro over a fraction of a second and the accelerometer over seconds.
- **The time constant.** `TILT_TAU_S` 0.5 s means k = 0.996: each update takes 0.4% of the accelerometer's angle. Shorter and wheel accelerations start to tilt the angle; longer and gyro drift takes longer to wash out.
- **Who owns the bus.** After `tick_bus_start()`, only the tick touches I2C. The IMU read takes about 0.4 ms in odd ticks; a 16-byte display piece takes about 0.5 ms in even ones. A full frame takes 128 ms, about 8 frames a second, and main() only draws when `oled_busy()` says the last one has gone.
- **Floats in the tick.** The TM4C123 has a single-precision FPU, and the Cortex-M4 saves its registers on interrupt entry only if the interrupt uses them (lazy stacking). `float` in the handler is cheap; `double` is done in software and isn't.
- **The balance point isn't 0°.** The IMU is never mounted perfectly square, and the centre of mass is never exactly over the axle. Calibrate measures the accelerometer angle while you hold the robot where it feels weightless, and subtracts it. A degree off there and the robot leans and rolls away; Step 11 takes care of what's left.
- **EEPROM, not flash.** The TM4C123 has 2 KB of EEPROM with its own controller, so saving doesn't mean erasing a 1 KB flash page from inside the program. Each word takes about 0.1 ms.

## Test

1. Build with the axes filled in. Test mode, USB only. Tip the board forward by hand: `angle` goes positive, the bar on the display moves right. Backward: negative. If not, fix the signs in `tilt.h`.
2. Calibrate: lay the board flat and still, SW1, then hold it upright the way it will sit in the robot, SW1. The log prints the gyro readings at rest (close to what you wrote down in Step 6) and `saved`. Reset: the boot line no longer says `not calibrated`. You'll do this again once the board is in the frame (Step 9).
3. Board still on the bench: `angle` holds within ±0.1° and `rate` within ±0.2°/s for a minute.
4. Tilt it to about 30° and hold it there: the angle reads 30 ± 1°. Shake it gently while holding the angle: the angle moves less than 2°.
5. Unplug the IMU's SDA: the display shows `IMU not answering` within a few ms, and `imu err` counts up. Plug it back in: the angle comes back.
6. Compare the tick's cost with Step 6's: odd ticks now carry the IMU read, about 50% of a tick at worst.
