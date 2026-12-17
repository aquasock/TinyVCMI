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
 *   TVFR <class> n=<frames> tiles=<checked>/<changed>/<kept>/<wrong> <phase>=a/b/c/d ...
 *                                  (where a frame's time goes, below)
 *   TVHF at=<ms> n=<ms> <phase>=a/b/c/d ...   (each heavy frame, when it ended)
 *   TVSP <name> at=<ms> n=<ms> own=<ms> t=<thread>   (each span, below)
 *   TVSA <name> c=<count> n=<ms> own=<ms> max=<ms>   (spans added up by name)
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

/* Where each frame's time goes.  The render thread names its phase in
   tv_prof_phase; every tick is counted under that phase as one of four kinds:
   a, the render thread working; b, the render thread waiting; c, another
   thread working while the render thread waits; d, another thread only polling
   its own wait.  b + d is the time nothing useful ran.  At each present the
   frame's ticks go to the light class (L, under 60 ms since the last) or the
   heavy one (H), and each window prints and clears both as TVFR lines.  Ticks
   are 1 / hz seconds, so at 1,000 Hz a count over n is milliseconds a frame. */
#define TV_PHASE_OTHER       0u
#define TV_PHASE_EVENTS      1u
#define TV_PHASE_TILE_CHECK  2u
#define TV_PHASE_TILE_DRAW   3u
#define TV_PHASE_MAP_COPY    4u
#define TV_PHASE_REDRAW      5u
#define TV_PHASE_SCREEN_COPY 6u
#define TV_PHASE_CACHE       7u	/* the driver's whole D-cache write-back */
#define TV_PHASE_FLOOR       8u	/* from here up the render thread waits */
#define TV_PHASE_FLIP        9u
#define TV_PHASE_ENGINE      10u
#define TV_PHASES            11u
extern volatile uint32_t tv_prof_phase;
/* Nonzero while the event under study runs; PROFILE_PHASE=-2 tags samples with it. */
extern volatile uint32_t tv_prof_event;
extern volatile uint32_t tv_prof_tiles[4];	/* map tiles checked, changed, of
						   those kept ones used, and wrong */
/* With PROFILE_TIMELINE=1: named spans of the program's work, for a timeline of one event: a span of 2 ms
   or more is kept from its start to its end, with the ticks its own thread spent
   working in it, and printed with the window as a TVSP line.  Spans nest and are
   printed in the order they ended.  PROFILE_TIMELINE=2 adds them up by name instead
   and lists singly only those of a second or more.  name must outlive the program's run. */
struct tv_prof_span { uint32_t start, own, thread; };
void tv_prof_span_begin(struct tv_prof_span *s);
void tv_prof_span_end(const struct tv_prof_span *s, const char *name);
/* The driver calls this once a present, with the ms since the last one. */
void tv_prof_frame(uint32_t ms);

#ifdef __cplusplus
}
#endif

#endif
