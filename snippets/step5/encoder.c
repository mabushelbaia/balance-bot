// The wheel encoders. QEI0 counts the left wheel on PD6/PD7, QEI1 the right on PC5/PC6, on every
// edge of both channels. The tick reads both positions every 1 ms and keeps the last 10 changes,
// so speed is the count change over 10 ms.
#include "TM4C123.h"
#include "encoder.h"

#define PC5 (1U << 5)
#define PC6 (1U << 6)
#define PD6 (1U << 6)
#define PD7 (1U << 7)

#define QEI_ENABLE    (1U << 0)
#define QEI_SWAP      (1U << 1)    // Swap PhA and PhB: counts the other way
#define QEI_CAPMODE   (1U << 3)    // Count edges of both PhA and PhB (×4)
#define QEI_FILTEN    (1U << 13)   // Input filter on
#define QEI_FILTCNT   (0xFU << 16) // A level must hold for 17 clocks (212 ns) to count
#define QEI_ERROR     (1U << 3)    // RIS/ISC: both phases changed at once

static QEI0_Type *const qei[2] = { QEI0, QEI1 };

static volatile int32_t pos[2], speed[2];
static volatile uint32_t errors[2];
static uint32_t last[2];
static int16_t window[2][SPEED_WINDOW_MS];
static int32_t window_sum[2];
static uint32_t slot;

static void qei_setup(QEI0_Type *q, int reversed)
{
	q->CTL = 0;
	q->MAXPOS = 0xFFFFFFFF;          // Wrap at 2^32: differences stay right across the wrap
	q->POS = 0;
	q->CTL = QEI_CAPMODE | QEI_FILTEN | QEI_FILTCNT | (reversed ? QEI_SWAP : 0);
	q->CTL |= QEI_ENABLE;
}

void encoder_init(void)
{
	SYSCTL->RCGCGPIO |= (1U << 2) | (1U << 3);   // Ports C and D
	SYSCTL->RCGCQEI  |= (1U << 0) | (1U << 1);   // QEI0 and QEI1
	while ((SYSCTL->PRGPIO & 0xC) != 0xC) {}
	while ((SYSCTL->PRQEI & 0x3) != 0x3) {}

	// PD7 is locked (it can be NMI), like PF0 in Step 1
	GPIOD->LOCK = 0x4C4F434B;
	GPIOD->CR  |= PD7;
	GPIOD->LOCK = 0;

	// PhA0/PhB0 and PhA1/PhB1 are PCTL function 6. Pull-ups for open-collector encoders.
	GPIOD->AFSEL |= PD6 | PD7;
	GPIOD->PCTL   = (GPIOD->PCTL & ~0xFF000000U) | 0x66000000U;
	GPIOD->PUR   |= PD6 | PD7;
	GPIOD->DEN   |= PD6 | PD7;
	GPIOC->AFSEL |= PC5 | PC6;
	GPIOC->PCTL   = (GPIOC->PCTL & ~0x0FF00000U) | 0x06600000U;
	GPIOC->PUR   |= PC5 | PC6;
	GPIOC->DEN   |= PC5 | PC6;

	qei_setup(QEI0, LEFT_ENC_REVERSED);
	qei_setup(QEI1, RIGHT_ENC_REVERSED);
}

void encoder_tick(void)
{
	for (int w = 0; w < 2; w++)
	{
		uint32_t now = qei[w]->POS;
		int32_t delta = (int32_t)(now - last[w]);
		last[w] = now;
		pos[w] += delta;

		window_sum[w] += delta - window[w][slot];
		window[w][slot] = (int16_t)delta;
		speed[w] = window_sum[w] * (1000 / SPEED_WINDOW_MS);

		if (qei[w]->RIS & QEI_ERROR)
		{
			qei[w]->ISC = QEI_ERROR;
			errors[w]++;
		}
	}
	if (++slot == SPEED_WINDOW_MS) slot = 0;
}

int32_t encoder_count(int wheel)   { return pos[wheel]; }
int32_t encoder_speed(int wheel)   { return speed[wheel]; }
uint32_t encoder_errors(int wheel) { return errors[wheel]; }

// One count is π × diameter / counts per turn. In 64 bits: a few metres of counts × µm overflow 32.
int32_t counts_to_mm(int32_t counts)
{
	const int64_t circ_um = (int64_t)(3.14159265 * WHEEL_DIAMETER_MM * 1000);
	return (int32_t)(counts * circ_um / ENC_COUNTS_PER_REV / 1000);
}
