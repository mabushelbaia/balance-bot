#pragma once
#include <stdint.h>

#define BT_BAUD 9600U            // The HC-05's default

void bt_init(void);              // UART1 on PB0 (RX) / PB1 (TX), to the HC-05
int bt_getc(void);               // -1 if nothing has arrived
void bt_puts(const char *s);
