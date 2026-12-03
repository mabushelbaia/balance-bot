#pragma once
#include <stdint.h>

// The divider: 10 k from the battery, 3.3 k to ground. A full-scale reading (3.3 V at PD3)
// is 3.3 V × 13.3 / 3.3 = 13.3 V at the battery. Calibrate it against a multimeter.
#define BATT_FULL_SCALE_MV 13300U

#define BATT_WARN_MV       7000U   // 3.5 V per cell: finish the run, then charge
#define BATT_CUTOFF_MV     6600U   // 3.3 V per cell: stop, or the cells are damaged
#define BATT_USB_MV        1000U   // Below this there is no battery: running from USB

enum batt_state { BATT_NONE, BATT_OK, BATT_LOW, BATT_DEAD };

void battery_init(void);
void battery_tick(void);                  // Called every 1 ms from the tick
uint32_t battery_mv(void);                // Filtered battery voltage, in mV
enum batt_state battery_state(void);
