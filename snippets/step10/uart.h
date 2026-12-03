#pragma once
#include <stdint.h>

void uart_init(void);                    // UART0 on PA0/PA1, 115200 8N1, through the debug USB port
void uart_putc(char c);
int uart_getc(void);                     // -1 if nothing has arrived
