// The battery voltage, on PD3 (AIN4) through a 10 k / 3.3 k divider. It's read by ADC1, which
// leaves ADC0 free for later. The tick starts one conversion every 10 ms.
#include "TM4C123.h"
#include "battery.h"

#define PERIOD_MS   10U         // One reading every 10 ms
#define DEAD_MS     1000U       // Below the cutoff this long: dead. Motor current dips are shorter.

#define PD3         (1U << 3)
#define ADC_SS3     (1U << 3)
#define SSCTL_END0  (1U << 1)   // Sequence ends after step 0
#define SSCTL_IE0   (1U << 2)   // Step 0 sets RIS when done
#define SAC_64X     6U          // Hardware averages 64 conversions into one result

static volatile uint32_t mv_x16;   // Filtered voltage × 16
static volatile uint32_t dead;     // Latched until the battery is unplugged
static uint32_t count, below_ms;

static uint32_t raw_to_mv(uint32_t raw) { return raw * BATT_FULL_SCALE_MV / 4096; }

void battery_init(void)
{
	SYSCTL->RCGCGPIO |= (1U << 3);       // Port D
	SYSCTL->RCGCADC  |= (1U << 1);       // ADC1
	while (!(SYSCTL->PRGPIO & (1U << 3))) {}
	while (!(SYSCTL->PRADC & (1U << 1))) {}

	GPIOD->DIR   &= ~PD3;
	GPIOD->DEN   &= ~PD3;
	GPIOD->AFSEL |=  PD3;
	GPIOD->AMSEL |=  PD3;                // PD3 is AIN4

	ADC1->ACTSS &= ~ADC_SS3;             // Sequencer 3 off while it's set up
	ADC1->EMUX  &= ~(0xFU << 12);        // Started by software (PSSI)
	ADC1->SSMUX3 = 4;                    // AIN4
	ADC1->SSCTL3 = SSCTL_IE0 | SSCTL_END0;
	ADC1->SAC    = SAC_64X;
	ADC1->ACTSS |= ADC_SS3;

	// One reading now, so the filter starts at the battery's voltage instead of 0
	ADC1->PSSI = ADC_SS3;
	while (!(ADC1->RIS & ADC_SS3)) {}
	mv_x16 = raw_to_mv(ADC1->SSFIFO3 & 0xFFF) * 16;
	ADC1->ISC  = ADC_SS3;
	ADC1->PSSI = ADC_SS3;                // The tick reads this one
}

void battery_tick(void)
{
	if (++count < PERIOD_MS) return;
	count = 0;
	if (!(ADC1->RIS & ADC_SS3)) return;  // 64 conversions take 64 µs, so this is always done

	uint32_t mv = raw_to_mv(ADC1->SSFIFO3 & 0xFFF);
	ADC1->ISC  = ADC_SS3;
	ADC1->PSSI = ADC_SS3;                // Start the next; it's read 10 ms from now

	mv_x16 = mv_x16 - mv_x16 / 16 + mv;  // Low-pass: 16 readings, a 160 ms time constant
	uint32_t avg = mv_x16 / 16;

	if (avg < BATT_USB_MV)
	{
		dead = 0;                        // Battery unplugged or switched off: start over
		below_ms = 0;
	}
	else if (avg < BATT_CUTOFF_MV)
	{
		below_ms += PERIOD_MS;
		if (below_ms >= DEAD_MS) dead = 1;
	}
	else
		below_ms = 0;
}

uint32_t battery_mv(void) { return mv_x16 / 16; }

enum batt_state battery_state(void)
{
	uint32_t mv = battery_mv();
	if (dead)                return BATT_DEAD;
	if (mv < BATT_USB_MV)    return BATT_NONE;
	if (mv < BATT_WARN_MV)   return BATT_LOW;
	return BATT_OK;
}
