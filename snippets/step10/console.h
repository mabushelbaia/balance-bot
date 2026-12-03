#pragma once
#include <stdint.h>

// Commands typed into the serial terminal, one per line:
//   list            every setting and its value
//   kp 650          change a setting (it takes effect at once)
//   save            write the settings to EEPROM
//   defaults        every setting back to its default, calibration kept
//   log             start or stop the 50 Hz CSV log
void console_poll(void);         // Reads what has arrived; runs a command when a line is complete
int console_logging(void);       // 1 while the log is on
void print_fixed(float x, int decimals);
