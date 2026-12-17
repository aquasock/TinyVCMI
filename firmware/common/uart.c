/* SPDX-License-Identifier: GPL-3.0-only */
#include "uart.h"

#include "tinyvcmi.h"

#ifdef TV_UART_PACE_NS
/* Bytes to the BL616 start at least TV_UART_PACE_NS apart.  Its UART keeps
 * 32 received bytes, which at 5 Mbaud back to back is 64 us: any stall of
 * its receive interrupt longer than that loses bytes and damages a file
 * request (PROT-006).  Spaced out, the FIFO covers 32 * TV_UART_PACE_NS.
 * Bulk data flows the other way, so the program loses no throughput. */
#define PACE_CYCLES ((uint32_t)((uint64_t)TV_CORE_HZ * TV_UART_PACE_NS / 1000000000u))
static uint32_t last_start;
#endif

/* Nonzero while the text sent so far stops short of a line's end (uart.h). */
int tv_uart_line_open;

void tv_put_char(char c)
{
	while (!(TV_UART_STATUS & TV_UART_TX_READY))
		;
#ifdef TV_UART_PACE_NS
	while (tv_cycles() - last_start < PACE_CYCLES)
		;
	last_start = tv_cycles();
	tv_uart_line_open = c != '\n';
#endif
	TV_UART_DATA = (uint8_t)c;
}

void tv_put_str(const char *s)
{
	while (*s)
		tv_put_char(*s++);
}

void tv_put_hex(uint32_t value)
{
	for (int shift = 28; shift >= 0; shift -= 4)
		tv_put_char("0123456789abcdef"[(value >> shift) & 15]);
}

void tv_put_dec(uint32_t value)
{
	char digits[10];
	int count = 0;

	do {
		digits[count++] = (char)('0' + value % 10);
		value /= 10;
	} while (value);
	while (count)
		tv_put_char(digits[--count]);
}

void tv_wait_tx_idle(void)
{
	while (!(TV_UART_STATUS & TV_UART_TX_IDLE))
		;
}
