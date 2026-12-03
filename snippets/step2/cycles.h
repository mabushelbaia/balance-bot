#pragma once
#include "TM4C123.h"

// The Cortex-M4 cycle counter (DWT CYCCNT): 12.5 ns per count at 80 MHz, wraps every 53 s.
// Subtracting two readings as uint32_t is right across one wrap.
static inline void cycles_init(void)
{
	CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;   // Turn the trace blocks on
	DWT->CYCCNT = 0;
	DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

static inline uint32_t cycles(void) { return DWT->CYCCNT; }
