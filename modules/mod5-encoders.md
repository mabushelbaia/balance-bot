---
title: Encoders
description: Count both wheels in hardware with QEI0 and QEI1. Position in counts and millimetres, speed over a 10 ms window, and a phase-error count that shows noisy wiring.
outline: deep
---

# Encoders

This step lets the robot measure its wheels. The QEI peripherals count every edge of both encoder channels in hardware, so the CPU only reads a register. The tick turns the two positions into speed every 1 ms. The speed loop in Step 8 is built on it, and Step 11 uses it to keep the balancing robot from drifting away.

**Hardware:** the encoder wires on both motors, the 4-pin XH cables from the motors to the carrier board.

## Wire it

| Encoder | To |
| --- | --- |
| `VCC` | LaunchPad 3.3V. At 3.3 V the outputs can't exceed what the pins take |
| `GND` | Ground |
| Left `A`, `B` | PD6, PD7 |
| Right `A`, `B` | PC5, PC6 |

Keep the encoder cable apart from the motor's two power wires, and twist each motor's power pair: the motor's switching noise shows up as phase errors otherwise.

## What you add

| File | What it does |
| --- | --- |
| `encoder.c` | QEI0 on PD6/PD7 (unlocking PD7) and QEI1 on PC5/PC6, counting on all four edges with the input filter on. The tick reads both, keeps a running position, and works out speed over the last 10 ms |
| `encoder.h` | Counts per wheel turn, wheel diameter, which side counts backwards, `counts_to_mm()` |
| `tick.c` | Changed: calls `encoder_tick()` |
| `main.c` | Changed: Test prints both wheels' count, distance, speed and phase errors twice a second |

`battery.c`, `motor.c`, `clock.c`, `ui.c` and `uart.c` are unchanged from [Step 4](./mod4-motors).

::: code-group
<<< @/snippets/step5/encoder.c{c} [encoder.c]
<<< @/snippets/step5/encoder.h{c} [encoder.h]
<<< @/snippets/step5/main.c{c} [main.c]
<<< @/snippets/step5/tick.c{c} [tick.c]
:::

## Notes

- **×4 counting.** `CAPMODE` counts every rising and falling edge of A and B, four counts per encoder line. A 12 CPR motor encoder (the Pololu one, already ×4) on a 30:1 gearbox gives 360 counts per wheel turn; a 7-line N20 hall encoder on 30:1 gives 840. Gear ratios are rarely whole numbers, so measure instead of multiplying.
- **The position wraps, and that's fine.** `MAXPOS` is 2^32 − 1. The tick subtracts readings as `uint32_t` and casts to `int32_t`, which is right across the wrap, and keeps its own signed position.
- **Why a 10 ms window.** At 1 ms, a wheel at a few turns a second moves only a handful of counts per tick, so speed would jump in steps of 1000 counts/s. Summing the last 10 changes gives steps of 100 counts/s, at the cost of 5 ms of delay. Step 8 revisits this trade-off.
- **The input filter** ignores any pulse shorter than 17 clocks (212 ns). Real edges are tens of microseconds apart even at full speed, so it only removes noise.
- **Phase errors** mean A and B changed at the same moment, which a real encoder never does. A count that climbs while the motors run means noise from the motor wiring.
- **Mirrored again.** Like the motors, the right encoder counts down for forward. `RIGHT_ENC_REVERSED` sets the QEI's `SWAP` bit so both wheels count up going forward.

## Test

1. Battery off, USB on, Test mode. Turn the left wheel forward by hand: `L:` counts up. Backward: it counts down. Same for `R:`. If a wheel counts the wrong way, flip its `*_ENC_REVERSED`.
2. Counts per turn: mark the tyre and the frame, reset, and turn the wheel exactly 10 times. Set `ENC_COUNTS_PER_REV` to the count / 10. Measure the tyre with calipers for `WHEEL_DIAMETER_MM`.
3. Roll the robot (or the wheel against a ruler) 500 mm: `mm` should read 500 ± 5.
4. Battery on, wheels in the air. Step the motor check with SW1: on `left forward` the left speed is positive and the right stays at 0. Write down both wheels' speed at 3 V and on `both forward` at 6 V. The two motors won't match exactly; the difference is what the speed loop will remove.
5. Run `both forward` for a minute: `err` stays at 0 on both wheels.
6. Compare the tick's cost with Step 4's.
