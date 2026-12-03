// UART0 to the LaunchPad's USB serial port, printf on top of it, and the console's input
#include <stdio.h>
#include <sys/stat.h>
#include "TM4C123.h"
#include "clock.h"
#include "uart.h"

#define RCGC_UART0   (1U << 0)
#define RCGC_GPIOA   (1U << 0)
#define U0RX         (1U << 0)           // PA0
#define U0TX         (1U << 1)           // PA1
#define PCTL_PA01_M  0xFFU
#define PCTL_PA01_U0 0x11U               // Function 1 on PA0 and PA1: U0RX, U0TX

#define BAUD         115200U
#define BRD_X64      ((CPU_HZ * 4U + BAUD / 2) / BAUD)   // 64 * CPU_HZ / (16 * BAUD), rounded
#define CTL_UARTEN   (1U << 0)
#define CTL_TXE      (1U << 8)
#define CTL_RXE      (1U << 9)
#define LCRH_FEN     (1U << 4)
#define LCRH_WLEN_8  (0x3U << 5)
#define FR_RXFE      (1U << 4)
#define FR_TXFF      (1U << 5)

void uart_init(void)
{
	SYSCTL->RCGCUART |= RCGC_UART0;
	SYSCTL->RCGCGPIO |= RCGC_GPIOA;
	while ((SYSCTL->PRGPIO & RCGC_GPIOA) == 0) {}
	while ((SYSCTL->PRUART & RCGC_UART0) == 0) {}

	GPIOA->AFSEL |= U0RX | U0TX;
	GPIOA->PCTL = (GPIOA->PCTL & ~PCTL_PA01_M) | PCTL_PA01_U0;
	GPIOA->DEN |= U0RX | U0TX;

	UART0->CTL = 0;                      // Off while it's set up
	UART0->IBRD = BRD_X64 / 64;          // 80 MHz: 43
	UART0->FBRD = BRD_X64 % 64;          //         26  (43.406 vs 43.403: 0.008% off)
	UART0->LCRH = LCRH_WLEN_8 | LCRH_FEN;   // Writing LCRH latches the divisor
	UART0->CC = 0;                       // Clocked from the system clock
	UART0->CTL = CTL_UARTEN | CTL_TXE | CTL_RXE;

	setvbuf(stdout, NULL, _IONBF, 0);    // printf sends at once, no buffer to flush
}

void uart_putc(char c)
{
	while (UART0->FR & FR_TXFF) {}       // 16-byte FIFO: waits only when it's full
	UART0->DR = c;
}

// The next received character, or -1 if none has come in. The 16-byte FIFO holds a line typed
// between two calls; main() calls this every pass.
int uart_getc(void)
{
	if (UART0->FR & FR_RXFE) return -1;
	return (int)(UART0->DR & 0xFF);
}

// newlib calls this for printf and puts. "\n" goes out as "\r\n" for terminals.
int _write(int fd, const char *buf, int len)
{
	(void)fd;
	for (int i = 0; i < len; i++)
	{
		if (buf[i] == '\n') uart_putc('\r');
		uart_putc(buf[i]);
	}
	return len;
}

// The rest of the calls newlib's stdio makes. There is no file system: only stdout.
int _close(int fd) { (void)fd; return -1; }
int _read(int fd, char *buf, int len) { (void)fd; (void)buf; (void)len; return 0; }
int _lseek(int fd, int off, int whence) { (void)fd; (void)off; (void)whence; return 0; }
int _isatty(int fd) { (void)fd; return 1; }
int _fstat(int fd, struct stat *st) { (void)fd; st->st_mode = S_IFCHR; return 0; }
