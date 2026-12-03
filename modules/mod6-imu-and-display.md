---
title: IMU and Display
description: An I2C0 driver on PB2/PB3, the MPU-6050 gyro and accelerometer, and the SSD1306 OLED on the same bus. Test mode shows the encoders, battery and IMU on the robot itself.
outline: deep
---

# IMU and Display

This step gives the robot a sense of balance and a screen. The MPU-6050 measures how fast the robot tilts (the gyro) and which way is down (the accelerometer). Step 7 turns the two into a tilt angle, which the balance loop runs on. The OLED shows what the robot sees, without a laptop on the end of a cable. Both modules sit on one I2C bus, I2C0 on PB2 and PB3, at their own addresses.

**Hardware:** the GY-521 MPU-6050 module, the SSD1306 OLED, four wires to each from the carrier board.

## Wire it

| Module pin | To |
| --- | --- |
| `VCC` (both) | LaunchPad 3.3V. The pull-ups on each module go to its `VCC`, so the bus stays at 3.3 V |
| `GND` (both) | Ground |
| `SCL` (both) | PB2 |
| `SDA` (both) | PB3 |
| GY-521 `AD0`, `INT`, `XDA`, `XCL` | Not connected. `AD0` is pulled low on the module: address 0x68 |

Both modules already have pull-up resistors on SCL and SDA, so don't add more. Mount the GY-521 flat on the carrier board, near the axle, with its edges lined up with the robot: Step 7 assumes one of its axes points forward.

## What you add

| File | What it does |
| --- | --- |
| `i2c.c`, `i2c.h` | I2C0 as master at 400 kHz. Frees a stuck bus at power-up, then blocking writes, register reads with a repeated START, a probe, and an error count |
| `imu.c`, `imu.h` | Resets the MPU-6050 and wakes it up, sets ±500 °/s, ±4 g and its 44 Hz low-pass filter, and reads all seven measurements in one 14-byte burst |
| `oled.c`, `oled.h` | A 1 KB picture of the screen in RAM, lines of text and a centre bar, sent to the display page by page |
| `font5x7.h` | The characters, five columns each |
| `main.c` | Changed: scans the bus at boot and shows the mode on the display. Test adds the IMU to the serial log and draws everything on the display ten times a second |

`tick.c`, `battery.c`, `motor.c`, `encoder.c`, `clock.c`, `ui.c` and `uart.c` are unchanged from [Step 5](./mod5-encoders).

::: code-group
<<< @/snippets/step6/i2c.c{c} [i2c.c]
<<< @/snippets/step6/i2c.h{c} [i2c.h]
<<< @/snippets/step6/imu.c{c} [imu.c]
<<< @/snippets/step6/imu.h{c} [imu.h]
<<< @/snippets/step6/oled.c{c} [oled.c]
<<< @/snippets/step6/oled.h{c} [oled.h]
<<< @/snippets/step6/font5x7.h{c} [font5x7.h]
<<< @/snippets/step6/main.c{c} [main.c]
:::

## Notes

- **One transfer is several commands.** The master sends one byte per write to `MCS`, and the bits in that write say whether a START goes before it and a STOP after it. A register read is a write of the register number, then a repeated START with the read bit set, then one command per byte, with ACK on every byte except the last.
- **Wait on `MRIS`, not on `BUSY`.** At 80 MHz the `BUSY` bit in `MCS` can still read 0 for a few cycles after the write that starts a command, so a loop on it can fall straight through. The master's raw interrupt flag only sets when the command has finished.
- **Every wait has a timeout.** A missing module, a loose wire or a device holding the bus would otherwise hang the robot inside an I2C call, motors included. On a timeout or a missing ACK the driver sends a STOP, counts an error and returns -1.
- **A stuck bus.** If the LaunchPad resets in the middle of a read, the MPU-6050 is still in the middle of sending a byte and holds SDA low. Nothing on the bus works until it finishes. `i2c_init()` clocks SCL by hand, up to nine times, until SDA goes high.
- **Why ±500 °/s and ±4 g.** A falling robot turns at a few hundred degrees a second, more than ±250 covers. A bump in the wheels can go over 2 g. Each range is the smallest one that doesn't clip, so it keeps the most resolution.
- **The low-pass filter** at 44 Hz removes most of the motors' vibration from the accelerometer, at the cost of about 5 ms of delay. Step 7 trusts the gyro for fast changes, so that delay matters less than the noise.
- **Not every board says 0x68.** Clones with an MPU-6500 or similar chip answer `WHO_AM_I` with 0x70 or 0x98. The registers this step uses are the same on those, so the boot line only warns.
- **The display is slow.** A full screen is 1 KB, about 25 ms at 400 kHz. That's fine for ten frames a second from `main()`, but the tick can't wait that long.
- **One bus, one user at a time.** In this step only `main()` uses the bus. In Step 7 the tick reads the IMU, and a tick that interrupts a display transfer would mix its bytes into it. Step 7 deals with that.

## Test

1. USB only. The boot log shows `i2c: 3c 68` (or `3d` for the display), `display: ok` and `imu: WHO_AM_I 68`. The display shows `balance-bot` and `imu ok`. If a module is missing from the scan, check its four wires before the code.
2. Unplug the IMU's `SDA` and reset: the boot line says `imu: not found` and the menu still works, nothing hangs. Plug it back in.
3. Test mode, board flat and still. The accelerometer reads about 0, 0 and 1000 mg (or −1000, depending on which way up the module is), and the gyro within a few tenths of a degree per second of 0 on all three axes. Write down the gyro readings: Step 7 subtracts them.
4. Tilt the board forward by hand. Write down which accelerometer axis changes and with which sign, and which gyro axis turns: those are the forward axis and the tilt axis for Step 7. The bar on the display follows `ax`.
5. Note the `read` time on the display. A 14-byte read should take about 0.4 ms. Step 7 has to fit it into the tick.
6. Battery on, wheels in the air, `both forward` in the motor check. The `i2c err` count stays at 0 for a minute, and the gyro still reads near 0 with the board held still, apart from the vibration.
