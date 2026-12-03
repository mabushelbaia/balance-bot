---
title: Motors
description: Wire the TB6612 to the motors and the battery, and drive them with 20 kHz PWM from PWM0. Commands in millivolts, capped at the motors' 6 V, with a dead-man stop.
outline: deep
---

# Motors

This step makes the wheels turn. The TB6612 goes on the carrier board between the battery and the two motors. PWM0 drives it at 20 kHz, and four GPIO pins set the directions. The driver takes a command in millivolts, not duty. It divides by the battery voltage from Step 3, so the same command gives the same speed at 8.4 V and at 7.2 V. The wheel speed loop in Step 8 depends on that.

**Hardware:** the TB6612 breakout, both gear motors (on the bench for now: tape them down with the wheels in the air, the frame is Step 9), a 100 µF electrolytic capacitor. Remove R9 and R10 from the LaunchPad first ([Pinout](/setup/pinout)).

## Wire it

| TB6612 | To |
| --- | --- |
| `VM` | `VBAT` (the switched battery from Step 3), with the 100 µF to ground beside the driver |
| `VCC` | LaunchPad 3.3V |
| `GND` (all) | Ground |
| `PWMA`, `AIN1`, `AIN2` | PB6, PA6, PA7 |
| `PWMB`, `BIN1`, `BIN2` | PB7, PC4, PC7 |
| `STBY` | PD2 |
| `AO1`, `AO2` | Left motor `M1`, `M2` |
| `BO1`, `BO2` | Right motor `M1`, `M2` |

The encoder wires on the motors stay loose until Step 5.

## What you add

| File | What it does |
| --- | --- |
| `motor.c` | PWM0 generator 0 at 20 kHz on PB6/PB7, direction pins, STBY. `motor_volts()` turns millivolts into duty, capped at 6 V. A dead-man in the tick stops both motors when commands stop, and a `HardFault_Handler` puts the driver in standby |
| `motor.h` | The cap, the timeout, and which side is mirrored |
| `tick.c` | Changed: calls `motor_tick()` |
| `main.c` | Changed: in Test, SW1 steps through a motor check |

`battery.c`, `clock.c`, `ui.c` and `uart.c` are unchanged from [Step 3](./mod3-power).

::: code-group
<<< @/snippets/step4/main.c{c} [main.c]
<<< @/snippets/step4/motor.c{c} [motor.c]
<<< @/snippets/step4/motor.h{c} [motor.h]
<<< @/snippets/step4/tick.c{c} [tick.c]
:::

## Notes

- **20 kHz** is above hearing and well under the TB6612's 100 kHz. At 80 MHz that's 4000 counts per period, so one count is about 2 mV at 8 V: finer than the speed loop will ever need.
- **Millivolts, capped at 6 V.** The motors are rated 6 V. Full duty on a full battery is 8.4 V, which overspeeds them and wears the brushes. `MOTOR_MAX_MV` makes the cap the motor's rating, whatever the battery reads. With 12 V N20s the battery can never overdrive them, so set it to 8400.
- **Coast and brake.** With both IN pins low the outputs float and the motor coasts. While driving, the PWM's low part shorts the motor through the driver (brake), which keeps speed close to proportional to the voltage command.
- **Masked GPIO writes.** On the TM4C123, address bits 9:2 of a port's data register pick which pins a write touches. `GPIO_BITS()` writes PA6/PA7 without a read-modify-write, so a write from the tick can't be lost to one from `main`.
- **The dead-man.** Whoever drives the motors has to command them at least every 100 ms, or the tick lets them coast. A hung main loop stops the robot. A crash stops the tick too, so `HardFault_Handler` (which replaces the startup file's weak one) pulls STBY low.
- **Mirrored motors.** The two motors face opposite ways, so "forward" spins them in opposite directions. `RIGHT_REVERSED` flips the right side in software. Fix wiring mistakes the same way, rather than by re-soldering.
- **Stalls.** A stalled motor draws more than the TB6612's 1.2 A continuous rating. Don't hold a wheel at full command for long.

## Test

1. With R9 and R10 removed, the multimeter shows no continuity between PB6 and PD0, or between PB7 and PD1.
2. USB only, battery off: start Test and press SW1. The terminal prints each check, but nothing turns: `motor_volts()` refuses without a battery.
3. Battery on, wheels in the air. Step through the checks with SW1. On `left forward` the left wheel turns the way that would drive the robot forward. Same for `right forward`. If a wheel runs backwards, flip its `*_REVERSED` in `motor.h`.
4. Logic analyser on PB6 during `left forward`: 20 kHz, high for 3.0 V / battery voltage of each period (37.5% at 8.0 V). The duty rises as the battery drains.
5. Dead-man check: in `test_status()`, move the `motor_volts()` line inside the `if (button_pressed(BTN_SW1))` block. Now each SW1 press turns the wheels for 100 ms, then they coast. Put the line back.
6. On `both forward`, compare the tick's max cost with Step 3's.
