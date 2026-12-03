// The I2C bus: I2C0 as master on PB2 (SCL) and PB3 (SDA), 400 kHz. The IMU and the display share it,
// each at its own address. Each transfer is a sequence of MCS commands; after each one the code
// waits for the master's interrupt flag and then checks the error bits.
#include "TM4C123.h"
#include "i2c.h"

#define PB2 (1U << 2)
#define PB3 (1U << 3)

// MCS, written: what to do next
#define MCS_RUN     (1U << 0)    // Send or receive one byte
#define MCS_START   (1U << 1)    // A START (or repeated START) first, then the address
#define MCS_STOP    (1U << 2)    // A STOP after the byte
#define MCS_ACK     (1U << 3)    // When receiving: ACK the byte (more to come)
// MCS, read: what happened
#define MCS_ERROR   (1U << 1)    // ADRACK, DATACK or ARBLST below
#define MCS_ARBLST  (1U << 4)    // Another master won the bus

#define MCR_MFE     (1U << 4)    // Master function on
#define MRIS_RIS    (1U << 0)    // The master finished a command
#define TIMEOUT     20000U       // Polls before giving up: a few ms, against 23 µs per byte

static uint32_t errors;

// Fast mode clock: SCL period = 2 × (1 + TPR) × (6 low + 4 high) system clocks
#define MTPR_VALUE  (80000000U / (2U * 10U * I2C_HZ) - 1U)

// A device reset in the middle of a read can still be holding SDA low, waiting for the rest of its
// clock pulses. Up to nine SCL pulses by hand let it finish its byte and let go.
static void bus_recover(void)
{
	GPIOB->AFSEL &= ~(PB2 | PB3);
	GPIOB->DIR   |= PB2;                     // SCL: output, open drain, high
	GPIOB->DIR   &= ~PB3;                    // SDA: input
	GPIOB->ODR   |= PB2 | PB3;
	GPIOB->DEN   |= PB2 | PB3;
	GPIOB->DATA  |= PB2;

	for (int i = 0; i < 9 && !(GPIOB->DATA & PB3); i++)
	{
		GPIOB->DATA &= ~PB2;
		for (volatile int d = 0; d < 100; d++) {}   // About 5 µs: slower than 100 kHz
		GPIOB->DATA |= PB2;
		for (volatile int d = 0; d < 100; d++) {}
	}
}

void i2c_init(void)
{
	SYSCTL->RCGCGPIO |= (1U << 1);     // Port B
	SYSCTL->RCGCI2C  |= (1U << 0);     // I2C0
	while (!(SYSCTL->PRGPIO & (1U << 1))) {}
	while (!(SYSCTL->PRI2C & (1U << 0))) {}

	bus_recover();

	// I2C0SCL and I2C0SDA are PCTL function 3. Only SDA is open drain: the I2C block drives SCL
	// itself. The pull-ups are on the modules.
	GPIOB->PCTL   = (GPIOB->PCTL & ~0x0000FF00U) | 0x00003300U;
	GPIOB->ODR    = (GPIOB->ODR & ~PB2) | PB3;
	GPIOB->AFSEL |= PB2 | PB3;

	I2C0->MCR  = MCR_MFE;
	I2C0->MTPR = MTPR_VALUE;
}

// Start one command and wait for it. The interrupt flag, not BUSY: at 80 MHz BUSY can still read 0
// for a few cycles after the write to MCS.
static int command(uint32_t mcs)
{
	I2C0->MICR = MRIS_RIS;
	I2C0->MCS = mcs;
	for (uint32_t t = 0; !(I2C0->MRIS & MRIS_RIS); t++)
		if (t == TIMEOUT) return -1;

	uint32_t status = I2C0->MCS;
	if (!(status & MCS_ERROR)) return 0;
	if (!(status & MCS_ARBLST)) command(MCS_STOP);   // No ACK: end the transfer and free the bus
	return -1;
}

static int fail(void)
{
	errors++;
	return -1;
}

int i2c_write(uint8_t addr, const uint8_t *buf, uint32_t n)
{
	I2C0->MSA = (uint32_t)addr << 1;            // R/S = 0: write
	for (uint32_t i = 0; i < n; i++)
	{
		I2C0->MDR = buf[i];
		uint32_t mcs = MCS_RUN | (i == 0 ? MCS_START : 0) | (i == n - 1 ? MCS_STOP : 0);
		if (command(mcs)) return fail();
	}
	return 0;
}

// Write the register number, then a repeated START and read n bytes from there on. The device
// moves to the next register by itself after each byte.
int i2c_read_reg(uint8_t addr, uint8_t reg, uint8_t *buf, uint32_t n)
{
	I2C0->MSA = (uint32_t)addr << 1;
	I2C0->MDR = reg;
	if (command(MCS_START | MCS_RUN)) return fail();

	I2C0->MSA = ((uint32_t)addr << 1) | 1U;     // R/S = 1: read
	for (uint32_t i = 0; i < n; i++)
	{
		// ACK every byte but the last; the NACK on the last one tells the device to stop sending
		uint32_t mcs = MCS_RUN | (i == 0 ? MCS_START : 0) | (i == n - 1 ? MCS_STOP : MCS_ACK);
		if (command(mcs)) return fail();
		buf[i] = (uint8_t)I2C0->MDR;
	}
	return 0;
}

// Read one byte: a device that's there ACKs its address. Reading changes nothing in it.
int i2c_probe(uint8_t addr)
{
	I2C0->MSA = ((uint32_t)addr << 1) | 1U;
	if (command(MCS_START | MCS_RUN | MCS_STOP)) return -1;
	(void)I2C0->MDR;
	return 0;
}

uint32_t i2c_errors(void) { return errors; }
