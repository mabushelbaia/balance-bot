// The Bluetooth link: an HC-05 module on UART1, PB0 (U1RX) and PB1 (U1TX), 9600 8N1. The module
// turns the phone's Bluetooth serial connection into plain UART bytes, so this is the same UART
// setup as Step 2's, on another port.
#include "TM4C123.h"
#include "bt.h"
#include "clock.h"

#define RCGC_UART1   (1U << 1)
#define RCGC_GPIOB   (1U << 1)
#define U1RX         (1U << 0)           // PB0
#define U1TX         (1U << 1)           // PB1
#define PCTL_PB01_M  0xFFU
#define PCTL_PB01_U1 0x11U               // Function 1 on PB0 and PB1: U1RX, U1TX

#define BRD_X64      ((CPU_HZ * 4U + BT_BAUD / 2) / BT_BAUD)
#define CTL_UARTEN   (1U << 0)
#define CTL_TXE      (1U << 8)
#define CTL_RXE      (1U << 9)
#define LCRH_FEN     (1U << 4)
#define LCRH_WLEN_8  (0x3U << 5)
#define FR_RXFE      (1U << 4)
#define FR_TXFF      (1U << 5)

void bt_init(void)
{
	SYSCTL->RCGCUART |= RCGC_UART1;
	SYSCTL->RCGCGPIO |= RCGC_GPIOB;
	while ((SYSCTL->PRGPIO & RCGC_GPIOB) == 0) {}
	while ((SYSCTL->PRUART & RCGC_UART1) == 0) {}

	GPIOB->AFSEL |= U1RX | U1TX;
	GPIOB->PCTL = (GPIOB->PCTL & ~PCTL_PB01_M) | PCTL_PB01_U1;
	GPIOB->DEN |= U1RX | U1TX;

	UART1->CTL = 0;
	UART1->IBRD = BRD_X64 / 64;          // 80 MHz, 9600: 520
	UART1->FBRD = BRD_X64 % 64;          //               53
	UART1->LCRH = LCRH_WLEN_8 | LCRH_FEN;
	UART1->CC = 0;
	UART1->CTL = CTL_UARTEN | CTL_TXE | CTL_RXE;
}

int bt_getc(void)
{
	if (UART1->FR & FR_RXFE) return -1;
	return (int)(UART1->DR & 0xFF);
}

void bt_puts(const char *s)
{
	for (; *s; s++)
	{
		while (UART1->FR & FR_TXFF) {}
		UART1->DR = *s;
	}
}
