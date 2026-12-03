// The TB6612 motor driver. PWM0 generator 0 makes 20 kHz on PB6 (left, PWMA) and PB7 (right, PWMB);
// PA6/PA7 and PC4/PC7 set each motor's direction, and PD2 is STBY. The command is in millivolts:
// the duty is worked out from the battery voltage, so a command means the same speed on a full
// battery as on a tired one.
#include "TM4C123.h"
#include "battery.h"
#include "motor.h"

#define PWM_HZ     20000U                  // Above hearing
#define PWM_LOAD   (80000000U / PWM_HZ)    // 4000 counts per period at 80 MHz

#define PA6 (1U << 6)
#define PA7 (1U << 7)
#define PB6 (1U << 6)
#define PB7 (1U << 7)
#define PC4 (1U << 4)
#define PC7 (1U << 7)
#define PD2 (1U << 2)

// Masked GPIO data: address bits 9:2 select which pins a read or write touches. Only those pins
// change, with no read-modify-write, so the tick and main can't undo each other's writes.
#define GPIO_BITS(base, mask) (*(volatile uint32_t *)((base) + ((mask) << 2)))

struct side
{
	volatile uint32_t *dir;     // The side's IN1/IN2 pins, masked
	uint32_t in1, in2;
	volatile uint32_t *cmp;     // Its PWM compare register
	int reversed;
};

static const struct side LEFT  = { &GPIO_BITS(GPIOA_BASE, PA6 | PA7), PA6, PA7, &PWM0->_0_CMPA, LEFT_REVERSED };
static const struct side RIGHT = { &GPIO_BITS(GPIOC_BASE, PC4 | PC7), PC4, PC7, &PWM0->_0_CMPB, RIGHT_REVERSED };

static volatile uint32_t idle_ms;

static void side_set(const struct side *s, int32_t mv, uint32_t bat_mv)
{
	if (s->reversed) mv = -mv;
	if (mv >  MOTOR_MAX_MV) mv =  MOTOR_MAX_MV;
	if (mv < -MOTOR_MAX_MV) mv = -MOTOR_MAX_MV;

	uint32_t counts = (uint32_t)(mv < 0 ? -mv : mv) * PWM_LOAD / bat_mv;
	if (counts > PWM_LOAD - 1) counts = PWM_LOAD - 1;

	// The output goes high at LOAD and low when the count falls to CMP: high for (LOAD - 1 - CMP)
	*s->cmp = PWM_LOAD - 1 - counts;
	if (mv > 0)      *s->dir = s->in1;     // IN1 high, IN2 low: forward
	else if (mv < 0) *s->dir = s->in2;     // IN1 low, IN2 high: backward
	else             *s->dir = 0;          // Both low: coast, whatever the PWM does
}

void motor_init(void)
{
	SYSCTL->RCGCGPIO |= (1U << 0) | (1U << 1) | (1U << 2) | (1U << 3);   // Ports A to D
	SYSCTL->RCGCPWM  |= (1U << 0);                                       // PWM0
	while ((SYSCTL->PRGPIO & 0xF) != 0xF) {}
	while (!(SYSCTL->PRPWM & (1U << 0))) {}

	// Direction pins and STBY: outputs, low (both motors coasting, driver in standby)
	GPIOA->DIR |= PA6 | PA7;  GPIOA->DEN |= PA6 | PA7;
	GPIOC->DIR |= PC4 | PC7;  GPIOC->DEN |= PC4 | PC7;   // PC0-3 are JTAG: leave them alone
	GPIOD->DIR |= PD2;        GPIOD->DEN |= PD2;
	GPIO_BITS(GPIOA_BASE, PA6 | PA7) = 0;
	GPIO_BITS(GPIOC_BASE, PC4 | PC7) = 0;
	GPIO_BITS(GPIOD_BASE, PD2) = 0;

	// PB6 and PB7 to M0PWM0 and M0PWM1 (PCTL function 4)
	GPIOB->AFSEL |= PB6 | PB7;
	GPIOB->PCTL   = (GPIOB->PCTL & ~0xFF000000U) | 0x44000000U;
	GPIOB->DEN   |= PB6 | PB7;

	SYSCTL->RCC &= ~(1U << 20);       // USEPWMDIV off: the PWM counts at the 80 MHz system clock

	PWM0->_0_CTL  = 0;                // Generator off, count down
	PWM0->_0_GENA = (3U << 2) | (2U << 6);    // A: high at LOAD, low at CMPA going down
	PWM0->_0_GENB = (3U << 2) | (2U << 10);   // B: high at LOAD, low at CMPB going down
	PWM0->_0_LOAD = PWM_LOAD - 1;
	PWM0->_0_CMPA = PWM_LOAD - 1;
	PWM0->_0_CMPB = PWM_LOAD - 1;
	PWM0->_0_CTL  = 1;                // Generator on
	PWM0->ENABLE |= (1U << 0) | (1U << 1);

	GPIO_BITS(GPIOD_BASE, PD2) = PD2; // Out of standby
}

void motor_volts(int32_t left_mv, int32_t right_mv)
{
	uint32_t bat = battery_mv();
	if (bat < BATT_USB_MV || battery_state() == BATT_DEAD)
		left_mv = right_mv = 0;       // No battery, or a flat one: nothing moves
	if (bat < BATT_USB_MV) bat = BATT_USB_MV;   // No divide by 0

	side_set(&LEFT, left_mv, bat);
	side_set(&RIGHT, right_mv, bat);
	idle_ms = 0;
}

void motor_stop(void) { motor_volts(0, 0); }

// The dead-man: whoever drives the motors must keep commanding them
void motor_tick(void)
{
	if (idle_ms < MOTOR_TIMEOUT_MS)
	{
		if (++idle_ms == MOTOR_TIMEOUT_MS)
		{
			GPIO_BITS(GPIOA_BASE, PA6 | PA7) = 0;
			GPIO_BITS(GPIOC_BASE, PC4 | PC7) = 0;
		}
	}
}

// Replaces the startup file's endless loop: a crash stops the tick, so cut the motors here
void HardFault_Handler(void)
{
	GPIO_BITS(GPIOD_BASE, PD2) = 0;   // Standby: both outputs off
	PWM0->ENABLE = 0;
	while (1) {}
}
