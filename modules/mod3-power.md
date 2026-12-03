---
title: Power
description: Run the robot from its own 2S LiPo. Battery, switch and 5 V buck on the carrier board, a divider into ADC1, and a firmware cutoff that refuses to run on a flat battery.
outline: deep
---

# Power

This step takes the robot off the USB cable. The 2S LiPo goes through the power switch to a 5 V buck that feeds the LaunchPad, and a divider lets ADC1 read the battery voltage. The firmware reads it every 10 ms from the tick, filters it, and won't start a run once the battery is flat. A LiPo pulled below 3.3 V per cell is damaged, and a sagging battery leaves the motors less headroom to catch a fall.

**Hardware:** the carrier board (perfboard with female headers for the LaunchPad), a 2S LiPo with a JST-PH lead, the slide switch, the 5 V buck, a Schottky diode (1N5817 or SS14), 10 kΩ and 3.3 kΩ resistors, a 100 nF capacitor. See [Parts](/setup/parts).

## Wire it

| From | To |
| --- | --- |
| Battery + | Switch, middle pin |
| Switch, outer pin (switched battery, `VBAT`) | Buck `VIN`, and the 10 kΩ resistor. In Step 4 the motor driver's `VM` joins here |
| Buck `VOUT` | Diode anode. Cathode to the LaunchPad's +5V pin (J3 pin 21) |
| 10 kΩ / 3.3 kΩ junction | PD3 (J3 pin 26), and the 100 nF to ground |
| Battery −, buck `GND`, 3.3 kΩ, 100 nF | LaunchPad GND (J3 pin 22) |

::: danger Check before you plug in the LaunchPad
A reversed JST lead or a buck set to the wrong voltage destroys the board. With the LaunchPad out of its headers, switch on and measure: +5V pin about 4.7 V (5 V less the diode), PD3 about a quarter of the battery voltage (2.08 V at 8.4 V). Then switch off and plug the board in.
:::

## What you add

| File | What it does |
| --- | --- |
| `battery.c` | ADC1 sequencer 3 on AIN4 (PD3), 64× hardware averaging. The tick reads one result and starts the next every 10 ms, low-pass filters it, and latches the battery dead after 1 s below the cutoff |
| `battery.h` | Divider scale, the warning (7.0 V) and cutoff (6.6 V) thresholds, and the state: `usb`, `ok`, `LOW`, `DEAD` |
| `tick.c` | Changed: calls `battery_tick()` |
| `main.c` | Changed: prints the battery at boot and in Test mode, and refuses every mode but Test on a dead battery |

`clock.c`, `ui.c` and `uart.c` are unchanged from [Step 2](./mod2-logging).

::: code-group
<<< @/snippets/step3/main.c{c} [main.c]
<<< @/snippets/step3/battery.c{c} [battery.c]
<<< @/snippets/step3/battery.h{c} [battery.h]
<<< @/snippets/step3/tick.c{c} [tick.c]
:::

## Notes

- **ADC1, not ADC0.** `SAC` averages every conversion on its ADC, so the battery's 64× averaging would slow down anything else that shared it. ADC1 keeps ADC0 free for later.
- **The divider:** 8.4 V × 3.3 / 13.3 = 2.08 V, well inside the ADC's 3.3 V. Its 2.5 kΩ source impedance is too high for the ADC's sample capacitor on its own; the 100 nF holds the voltage steady while it samples. The divider sits after the switch, so its 0.6 mA doesn't drain a switched-off battery.
- **Calibration:** resistor tolerance puts the reading a few percent off. Set `BATT_FULL_SCALE_MV` to 13300 × (multimeter reading) / (printed reading).
- **The 1 s window:** stalled motors pull the battery down for a moment. The filter (160 ms) and the 1 s wait keep that from tripping the cutoff; a flat battery stays low.
- **On USB alone** the divider reads 0 V, so the state is `usb` and nothing is refused. Switching the battery off (below 1 V) also clears a latched `DEAD`, so a fresh battery works without a reset.
- **The cutoff only refuses to run.** The LaunchPad and the buck still drain the battery while the switch is on, so switch off after every run.

## Test

1. Check the wiring as in the danger box above, then plug the LaunchPad in.
2. No USB cable, switch on: the LED menu comes up. The robot runs from its battery.
3. Connect USB and the terminal (as in Step 2), with the switch still on, and press RESET. The boot line is followed by `bat 7.xx V ok`. Measure the battery with the multimeter and calibrate `BATT_FULL_SCALE_MV` until the two agree within about 50 mV.
4. Start Test. Each line now shows the battery. Switch the battery off: within a second the line says `usb`.
5. Cutoff check, without draining a battery: set `BATT_CUTOFF_MV` to 9000 and flash. With the battery on, Test shows `DEAD` after a second. Leave Test and start Balance: the terminal prints `refused: …` and the LED flashes red for 3 s. Switch the battery off and on: back to `ok`. Put 6600 back.
6. Compare the tick's max cost with your Step 2 baseline. The battery adds a short read every 10th tick.
