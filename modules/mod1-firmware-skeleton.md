---
title: Firmware Skeleton
description: Start the robot's firmware. 80 MHz clock, the 1 kHz tick every later step hangs work on, the LEDs, debounced buttons, and the mode menu.
outline: deep
---

# Firmware Skeleton

This step starts the firmware project the robot will run. It sets the clock to 80 MHz and starts the 1 kHz tick. The encoders, the IMU and the balance loop get added to that tick in later steps. It also sets up the buttons and LED, and the menu you'll use to pick each mode.

**Hardware:** the LaunchPad alone.

## What you add

| File | What it does |
| --- | --- |
| `clock.c` | 80 MHz: crystal, 400 MHz PLL, then `DIV400` with divisor 5 |
| `tick.c` | SysTick interrupt at 1 kHz, plus `millis()` and `delay_ms()` |
| `ui.c` | RGB LED, SW1 and SW2 (unlocking PF0), 20 ms debounce run in the tick, and `ui_menu()` |
| `main.c` | Picks a mode from the menu and runs it |

Clone [tiva-c-bare](/setup/toolchain) as `balance-bot` and put these files in `src/`. The Makefile builds every `.c` file there.

::: code-group
<<< @/snippets/step1/main.c{c} [main.c]
<<< @/snippets/step1/clock.c{c} [clock.c]
<<< @/snippets/step1/clock.h{c} [clock.h]
<<< @/snippets/step1/tick.c{c} [tick.c]
<<< @/snippets/step1/tick.h{c} [tick.h]
<<< @/snippets/step1/ui.c{c} [ui.c]
<<< @/snippets/step1/ui.h{c} [ui.h]
:::

## Notes

- **The clock order is the datasheet's (section 5.3).** Set `BYPASS2` first, power up the PLL, set the divider, wait for `PLLLRIS`, then clear `BYPASS2`. The crystal is off at reset (`MOSCDIS = 1`), so the PLL can't lock until you clear that bit.
- **PF0 is locked**, because it doubles as the NMI pin. Without writing `LOCK` and `CR` first, the `PUR` and `DEN` writes are dropped silently and SW2 does nothing. PD7 is locked the same way and comes back in Step 5 for the left encoder.
- **The tick only sets press flags, and main clears them.** `button_pressed()` clears its flag with interrupts briefly off, so a press the tick records at that moment isn't lost.
- **The modes are `main.c`'s table:** Balance is green, Drive blue, Calibrate yellow, Test magenta. Later steps fill in `run()`.

## Test

1. `make flash`. The LED shows green: the menu, on Balance.
2. SW1 steps through green, blue, yellow and magenta. Each press moves exactly one mode, even if you hold the button.
3. SW2 flashes the colour three times and runs the mode. SW2 again goes back to the menu.
4. Clock check: in `main`, add `while (1) { led_set(millis() / 500 % 2 ? LED_RED : LED_OFF); }` before the loop. Ten blinks should take 10 s. At the starter's 50 MHz they'd take 16 s. Take the line out again.
