/* SPDX-License-Identifier: GPL-3.0-only
 *
 * A sampling profiler for runtime programs (firmware/rt/profile.c).  The
 * AE350's machine timer (the PLMT at 0xE6000000, 75 MHz) interrupts at hz;
 * each interrupt counts the interrupted pc with the ra it held, which names
 * the caller when the pc is in a leaf such as a soft-float routine.  Every
 * dump_ms the counts are written to the UART and cleared, as
 *
 *   TinyVCMI PROF BEGIN w=<window> ...
 *   TVP <pc>:<ra>:<count> ...      (hex, up to ten pairs a line)
 *   TVPH p=<buckets> mean=.. max=.. in=.. inmax=..   (present cadence)
 *   TVAUF min=<level> now=<level> under=<n> frames=<n> drops=<n>
 *                                  (the audio FIFO, when the image has one:
 *                                  lowest level a tick saw, the level now,
 *                                  underruns and frames of this window)
 *   TinyVCMI PROF END w=<window>
 *
 * Lines are paced (a gap after each) because TinyTang, forwarding the
 * A25's output to its console, lost bytes from a burst of a few hundred
 * lines at 2 Mbaud (core-log entry 52).
 *
 * so a program's own log falls between windows; tools/profile_report.py
 * reads them against the ELF.  A dump waits while the card layer has a
 * request open (tv_rt_quiet) and pauses the program while it is written,
 * time the samples do not count.
 */
#ifndef TV_PROFILE_H
#define TV_PROFILE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Starts sampling; 0 on success.  Allocates its table from the heap. */
int tv_profile_start(uint32_t hz, uint32_t dump_ms);
/* Writes the last window and stops. */
void tv_profile_stop(void);

/* Nonzero while the UART must not be written by anything but its owner:
 * the card layer's request and reply. */
extern volatile int tv_rt_quiet;

#ifdef __cplusplus
}
#endif

#endif
