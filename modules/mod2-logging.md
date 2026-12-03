---
title: Logging
description: printf over the LaunchPad's USB serial port, and a cycle counter that measures how much of each 1 ms tick the tick handler uses.
outline: deep
---

# Logging

From now on, each test prints its numbers. This step routes `printf` to UART0, which reaches the laptop through the debug USB cable. It also uses the cycle counter to time the 1 kHz tick handler. That handler is about to take on the encoders, the IMU and the balance loop, and it must always finish well inside its 1 ms (80,000 cycles).

**Hardware:** the LaunchPad alone.

## What you add

| File | What it does |
| --- | --- |
| `uart.c` | UART0 at 115200 8N1 on PA0/PA1. `_write()` sends `printf` output there, and stubs cover newlib's other calls |
| `cycles.h` | DWT `CYCCNT`, a cycle counter running at 80 MHz (12.5 ns per count) |
| `tick.c` | Changed: the handler times itself and keeps its last and worst cost |
| `main.c` | Changed: prints a boot line and the selected mode. Test mode prints the tick's cost once a second |

`clock.c` and `ui.c` are unchanged from [Step 1](./mod1-firmware-skeleton).

::: code-group
<<< @/snippets/step2/main.c{c} [main.c]
<<< @/snippets/step2/uart.c{c} [uart.c]
<<< @/snippets/step2/uart.h{c} [uart.h]
<<< @/snippets/step2/cycles.h{c} [cycles.h]
<<< @/snippets/step2/tick.c{c} [tick.c]
<<< @/snippets/step2/tick.h{c} [tick.h]
:::

## Notes

- **Baud divisor:** 80 MHz / (16 × 115200) = 43.403. That's `IBRD` = 43, and `FBRD` = 0.403 × 64 ≈ 26. `BRD_X64` works both out from `CPU_HZ`. The divisor only takes effect when `LCRH` is written, so write `LCRH` after `IBRD` and `FBRD`.
- **printf costs about 5 KB of flash** (newlib-nano), out of 256 KB. It blocks only when the 16-byte FIFO is full. A full status line takes about 6 ms at 115200 baud, so never call it from the tick. Printing floats would need `-u _printf_float` in `LDFLAGS`. The code prints integers instead.
- **Stdout is unbuffered** (`setvbuf`), so a line goes out as it's printed, even without a `\n`.
- **The tick's cost** is measured from inside the handler, so it leaves out the roughly 12 cycles of interrupt entry and exit. `tick_cycles_max()` resets the worst case each time it's read, so each status line shows the worst tick of the last second.

## Test

1. Open a terminal on the LaunchPad's serial port at 115200 baud: `screen /dev/tty.usbmodem* 115200` on macOS, or `picocom -b 115200 /dev/ttyACM0` on Linux.
2. Press the board's RESET button. You should see `balance-bot: 80 MHz, built …`.
3. Pick a mode with SW1 and start it with SW2. The terminal prints `mode: …`, and `menu` when SW2 takes you back.
4. Start Test (magenta). Every second it prints `t=… s  tick: last … cyc, max … cyc (…% of 1 ms)`. The handler only debounces the buttons so far, so expect well under 1%. Write the max down: it's the baseline that each later step adds to.
