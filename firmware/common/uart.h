/* SPDX-License-Identifier: GPL-3.0-only
 *
 * Polled output on the fabric UART, for the boot ROM and the runtime.
 */
#ifndef TINYVCMI_UART_H
#define TINYVCMI_UART_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Nonzero while the last byte sent did not end a line; kept only in a paced
 * program (TV_UART_PACE_NS), and 0 in any other.  TinyTang knows a file request only at the start of a line, so
 * card.c ends an open one first; it also clears this after a reply, whose
 * acknowledgements are bytes of the load protocol and not of a line. */
extern int tv_uart_line_open;

void tv_put_char(char c);
void tv_put_str(const char *s);
void tv_put_hex(uint32_t value); /* eight digits */
void tv_put_dec(uint32_t value);
void tv_wait_tx_idle(void); /* until the last byte has left the pin */

#ifdef __cplusplus
}
#endif

#endif
