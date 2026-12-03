// 80 MHz from the 16 MHz crystal and the 400 MHz PLL (datasheet 5.3, Table 5-6)
#include "TM4C123.h"
#include "clock.h"

#define RCC_MOSCDIS    (1U << 0)
#define RCC_XTAL_M     (0x1FU << 6)
#define RCC_XTAL_16MHZ (0x15U << 6)
#define RCC2_USERCC2   (1U << 31)
#define RCC2_DIV400    (1U << 30)
#define RCC2_SYSDIV_M  (0x7FU << 22)     // SYSDIV2 + SYSDIV2LSB
#define RCC2_SYSDIV_80 (4U << 22)        // 400 MHz / (4 + 1)
#define RCC2_PWRDN2    (1U << 13)
#define RCC2_BYPASS2   (1U << 11)
#define RCC2_OSCSRC2_M (0x7U << 4)       // 0 = main oscillator
#define RIS_PLLLRIS    (1U << 6)

void clock_init(void)
{
	SYSCTL->RCC2 |= RCC2_USERCC2 | RCC2_BYPASS2;                // Run from the raw clock meanwhile
	SYSCTL->RCC &= ~RCC_MOSCDIS;
	SYSCTL->RCC = (SYSCTL->RCC & ~RCC_XTAL_M) | RCC_XTAL_16MHZ;
	SYSCTL->RCC2 &= ~(RCC2_OSCSRC2_M | RCC2_PWRDN2);
	SYSCTL->RCC2 |= RCC2_DIV400;
	SYSCTL->RCC2 = (SYSCTL->RCC2 & ~RCC2_SYSDIV_M) | RCC2_SYSDIV_80;
	while ((SYSCTL->RIS & RIS_PLLLRIS) == 0) {}
	SYSCTL->RCC2 &= ~RCC2_BYPASS2;
}
