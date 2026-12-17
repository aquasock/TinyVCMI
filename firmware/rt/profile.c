/* SPDX-License-Identifier: GPL-3.0-only
 *
 * The sampling profiler (tv_profile.h).  The PLMT's mtimecmp0 raises the
 * machine timer interrupt hz times a second (core-log entry 52 measured the
 * PLMT at 75 MHz and the A25 taking the interrupt); tv_profile_isr counts the
 * pair (mepc, ra) in an open-addressed table, and every dump_ms, when the
 * card layer is not mid-request, writes the table to the UART and clears it.
 * The interrupt is off while it runs, so it never nests, and it uses no
 * floating-point register, so it needs no FP state saved.  atomic.c's
 * read-modify-writes mask interrupts as before, which is what keeps them
 * atomic with this interrupt on.
 */
#include <stdint.h>
#include <stdlib.h>

#include "tinyvcmi.h"
#include "tv_card.h"
#include "tv_profile.h"
#include "uart.h"

#define PLMT_BASE 0xe6000000u
#define MTIME_LO  (*(volatile uint32_t *)(PLMT_BASE + 0x0))
#define MTIME_HI  (*(volatile uint32_t *)(PLMT_BASE + 0x4))
#define MCMP_LO   (*(volatile uint32_t *)(PLMT_BASE + 0x8))
#define MCMP_HI   (*(volatile uint32_t *)(PLMT_BASE + 0xc))
#define MTIME_HZ  75000000u	/* bus_clk, the SoC's RTC_CLK */

#define TABLE_BITS 17
#define TABLE_SIZE (1u << TABLE_BITS)
#define PROBES     32
#define PAIRS_PER_LINE  10

/* 1 dumps the sampled hotspot table every window; 0 skips it, which is 97 per
   cent of a window's bytes.  The app's makefile sets it. */
#ifndef PROFILE_HOTSPOTS
#define PROFILE_HOTSPOTS 1
#endif
/* The one phase the hotspot table samples (TV_PHASE_*, tv_profile.h), or -1 for
   all of them.  Samples in other phases are left out, not counted as dropped.
   -2 takes all of them and puts a tag in each count's top byte: the phase, 16 for
   a thread other than the render thread, 32 while tv_prof_event is set. */
#ifndef PROFILE_PHASE
#define PROFILE_PHASE -1
#endif
/* 1 keeps the heavy frames and named spans and prints them with each window
   (tv_profile.h); printing them stops the program for up to 0.2 s, so the audio
   underruns of such a run are its own.  2 instead adds the spans up by name, as
   TVSA lines, and lists singly only those of SPAN_LONG_MS.  The app's makefile
   sets it. */
#ifndef PROFILE_TIMELINE
#define PROFILE_TIMELINE 0
#endif
#define LINE_GAP_CYCLES (TV_CORE_HZ / 2000u)	/* 0.5 ms */

struct entry {
	uint32_t pc, ra, count;	/* tag in the top byte */
};

volatile int tv_rt_quiet;
extern volatile unsigned long tv_video_frames __attribute__((weak));
extern volatile unsigned long tv_video_vsync_timeouts __attribute__((weak));
extern volatile unsigned long tv_video_blit_calls __attribute__((weak));
extern volatile unsigned long tv_video_blit_px __attribute__((weak));
extern volatile unsigned long tv_video_blit_fail __attribute__((weak));
extern volatile unsigned long tv_video_blit_slow __attribute__((weak));
extern volatile unsigned long tv_video_blit_busy_skips __attribute__((weak));
extern volatile unsigned long tv_video_pal8_calls __attribute__((weak));
extern volatile unsigned long tv_video_pal8_px __attribute__((weak));
extern volatile unsigned long tv_video_ref_lane_px __attribute__((weak));
extern volatile unsigned long tv_video_ref_stride_px __attribute__((weak));
extern volatile unsigned long tv_video_ref_other_px __attribute__((weak));
extern volatile unsigned long tv_video_pal8_small_px __attribute__((weak));
extern volatile unsigned long tv_video_pal8_align_px __attribute__((weak));
extern int tv_video_ref_entry(int i, uint32_t out[7]) __attribute__((weak));
extern volatile unsigned long tinyvcmi_marks_seen __attribute__((weak));
extern volatile unsigned long tinyvcmi_marks_ok __attribute__((weak));
extern volatile unsigned long tinyvcmi_marks_bad __attribute__((weak));
extern volatile unsigned long tinyvcmi_mark_watched __attribute__((weak));
extern volatile unsigned long tinyvcmi_mark_last_pixels __attribute__((weak));
extern volatile unsigned long tv_video_dirty_presents __attribute__((weak));
extern volatile unsigned long tv_video_dirty_rect_px __attribute__((weak));
extern volatile unsigned long tv_video_dirty_box_px __attribute__((weak));
extern volatile unsigned long tv_video_dirty_nrects __attribute__((weak));
extern volatile unsigned long tv_video_whole_px __attribute__((weak));
extern volatile unsigned long tv_video_period_bucket[] __attribute__((weak));
extern volatile unsigned long tv_input_script_fired __attribute__((weak));
extern volatile unsigned long tv_input_pointer_x __attribute__((weak));
extern volatile unsigned long tv_input_pointer_y __attribute__((weak));
extern volatile unsigned long tv_video_period_sum __attribute__((weak));
extern volatile unsigned long tv_video_period_n __attribute__((weak));
extern volatile unsigned long tv_video_period_max __attribute__((weak));
extern volatile unsigned long tv_video_present_sum __attribute__((weak));
extern volatile unsigned long tv_video_present_max __attribute__((weak));
extern volatile unsigned long tv_video_sblit_calls __attribute__((weak));
extern volatile unsigned long tv_video_sblit_px __attribute__((weak));
extern volatile unsigned long tv_video_sblit_small_px __attribute__((weak));
extern volatile unsigned long tv_video_sblit_align_px __attribute__((weak));
extern volatile unsigned long tv_video_skey_px __attribute__((weak));
uint32_t tv_prof_ra;

void tv_profile_vector(void);
/* firmware/rt/pthread.c: one line per thread, when the program has threads */
extern void tv_thread_report(void) __attribute__((weak));
#define tv_thread_report_weak tv_thread_report
void tv_rt_trap_entry(void);
void tv_profile_isr(void) __attribute__((interrupt("machine")));

static struct entry *table;
static uint32_t period, ticks_per_dump, ticks, window, samples, dropped;
static uint64_t start_mtime, next_cmp;

/* The audio FIFO, so a drain is seen rather than inferred.  The level falls at
 * 48,828 pairs a second, so a sample every tick (at 1 kHz, about 49 pairs of
 * resolution) catches the moment the unit runs dry; the underrun count is the
 * unit's own, 16 bits wide in STATUS, and a window reports what it grew by.
 * frames=F is the unit's own frame counter, which advances only while
 * it is enabled and draining, so it also says whether music was even playing
 * during the window.  Only the level is sampled in the interrupt: the rest is
 * read once, inside the dump, where the UART is already the dump's. */
static int au_present;
static uint32_t au_level_min, au_under_last, au_frames_last;

/* Where each frame's time goes (tv_profile.h). */
#define KINDS 4u
volatile uint32_t tv_prof_phase, tv_prof_event;
#define TILE_COUNTS 4u
volatile uint32_t tv_prof_tiles[TILE_COUNTS];
static uint32_t frame_ticks[TV_PHASES][KINDS];
static uint32_t class_ticks[2][TV_PHASES][KINDS];
static uint32_t class_frames[2], class_tiles[2][TILE_COUNTS];
static uint32_t render_thread;
/* firmware/rt/pthread.c: the running thread's serial * 2, plus 1 if parked */
extern uint32_t tv_thread_sample(void) __attribute__((weak));

/* The heavy frames and spans of this window (tv_profile.h). */
#define HEAVY_KEPT 96u
#define SPANS_KEPT 1024u
#define OWN_THREADS 64u
static uint16_t heavy_ticks[HEAVY_KEPT][TV_PHASES][KINDS];
static uint32_t heavy_at[HEAVY_KEPT], heavy_ms[HEAVY_KEPT], heavy_n;
static struct { const char *name; uint32_t start, ms, own, thread; } spans[SPANS_KEPT];
static volatile uint32_t spans_n, spans_lost;
/* PROFILE_TIMELINE=2: the window's spans added up by name (the same pointer). */
#define SPAN_LONG_MS 1000u
#define SUMS_KEPT 192u
static struct { const char *name; uint32_t count, ms, own, max; } sums[SUMS_KEPT];
static uint32_t sums_n;
static volatile uint32_t own_ticks[OWN_THREADS];

static void count_phase(void)
{
	uint32_t phase = tv_prof_phase;
	uint32_t who = tv_thread_sample ? tv_thread_sample() : 0;
	uint32_t other = (who >> 1) != render_thread;

	if (phase >= TV_PHASES)
		phase = TV_PHASE_OTHER;
	uint32_t waits = (who & 1u) || (!other && phase >= TV_PHASE_FLOOR);
	frame_ticks[phase][other * 2u + waits]++;
	if (!(who & 1u))
		own_ticks[(who >> 1) % OWN_THREADS]++;
}

static uint64_t mtime(void);
static uint32_t now_ms(void)
{
	return (uint32_t)((mtime() - start_mtime) / (MTIME_HZ / 1000u));
}

void tv_prof_span_begin(struct tv_prof_span *s)
{
	if (!PROFILE_TIMELINE || !table)
		return;
	s->thread = tv_thread_sample ? tv_thread_sample() >> 1 : 0;
	s->own = own_ticks[s->thread % OWN_THREADS];
	s->start = now_ms();
}

void tv_prof_span_end(const struct tv_prof_span *s, const char *name)
{
	if (!PROFILE_TIMELINE || !table)
		return;
	uint32_t ms = now_ms() - s->start;
	if (PROFILE_TIMELINE < 2 && ms < 2u)
		return;
	/* the dump, which reads and empties the list, runs in the interrupt */
	uint32_t was;
	__asm__ volatile("csrrci %0, mstatus, 8" : "=r"(was));
	if (PROFILE_TIMELINE > 1) {
		uint32_t i = 0;

		while (i < sums_n && sums[i].name != name)
			i++;
		if (i < SUMS_KEPT) {
			if (i == sums_n)
				sums[sums_n++].name = name;
			sums[i].count++;
			sums[i].ms += ms;
			sums[i].own += own_ticks[s->thread % OWN_THREADS] - s->own;
			if (ms > sums[i].max)
				sums[i].max = ms;
		}
	}
	if (PROFILE_TIMELINE > 1 && ms < SPAN_LONG_MS) {
		;	/* only added up */
	} else if (spans_n < SPANS_KEPT) {
		spans[spans_n].name = name;
		spans[spans_n].start = s->start;
		spans[spans_n].ms = ms;
		spans[spans_n].own = own_ticks[s->thread % OWN_THREADS] - s->own;
		spans[spans_n].thread = s->thread;
		spans_n++;
	} else {
		spans_lost++;
	}
	if (was & 8u)
		__asm__ volatile("csrsi mstatus, 8");
}

void tv_prof_frame(uint32_t ms)
{
	uint32_t c = ms >= 60u;

	render_thread = tv_thread_sample ? tv_thread_sample() >> 1 : 0;
	if (PROFILE_TIMELINE == 1 && c && table && heavy_n < HEAVY_KEPT) {
		for (uint32_t p = 0; p < TV_PHASES; p++)
			for (uint32_t k = 0; k < KINDS; k++)
				heavy_ticks[heavy_n][p][k] = (uint16_t)frame_ticks[p][k];
		heavy_at[heavy_n] = now_ms();
		heavy_ms[heavy_n++] = ms;
	}
	for (uint32_t p = 0; p < TV_PHASES; p++)
		for (uint32_t k = 0; k < KINDS; k++) {
			class_ticks[c][p][k] += frame_ticks[p][k];
			frame_ticks[p][k] = 0;
		}
	for (uint32_t i = 0; i < TILE_COUNTS; i++) {
		class_tiles[c][i] += tv_prof_tiles[i];
		tv_prof_tiles[i] = 0;
	}
	class_frames[c]++;
}

static uint64_t mtime(void)
{
	uint32_t hi, lo;
	do {
		hi = MTIME_HI;
		lo = MTIME_LO;
	} while (hi != MTIME_HI);
	return ((uint64_t)hi << 32) | lo;
}

static void set_cmp(uint64_t at)
{
	MCMP_HI = 0xffffffffu;	/* never fires while half-written */
	MCMP_LO = (uint32_t)at;
	MCMP_HI = (uint32_t)(at >> 32);
}

#if PROFILE_HOTSPOTS
static void count(uint32_t pc, uint32_t ra, uint32_t tag)
{
	uint32_t h = ((pc >> 1) * 0x9e3779b1u ^ ra * 0x85ebca6bu ^ tag * 0xc2b2ae35u) >> (32 - TABLE_BITS);
	for (int i = 0; i < PROBES; i++, h = (h + 1) & (TABLE_SIZE - 1)) {
		struct entry *e = &table[h];
		if (e->count && (e->pc != pc || e->ra != ra || (e->count >> 24) != tag))
			continue;
		e->pc = pc;
		e->ra = ra;
		e->count = (e->count | tag << 24) + 1u;
		samples++;
		return;
	}
	dropped++;
}
#endif

/* Ends a dump line and leaves TinyTang time to forward it. */
static void end_line(void)
{
	tv_put_str("\r\n");
	tv_wait_tx_idle();
	uint64_t until = tv_cycles64() + LINE_GAP_CYCLES;
	while (tv_cycles64() < until)
		;
}

static const char *const names[TV_PHASES] = {
	"other", "events", "tcheck", "tdraw", "mapcopy", "redraw",
	"scrcopy", "cache", "floor", "flip", "engine"
};

static void dump_timeline(void)
{
	for (uint32_t i = 0; i < heavy_n; i++) {
		tv_put_str("TVHF at=");
		tv_put_dec(heavy_at[i]);
		tv_put_str(" n=");
		tv_put_dec(heavy_ms[i]);
		for (uint32_t p = 0; p < TV_PHASES; p++) {
			const uint16_t *t = heavy_ticks[i][p];

			if (!(t[0] | t[1] | t[2] | t[3]))
				continue;
			tv_put_char(' ');
			tv_put_str(names[p]);
			for (uint32_t k = 0; k < KINDS; k++) {
				tv_put_char(k ? '/' : '=');
				tv_put_dec(t[k]);
			}
		}
		end_line();
	}
	heavy_n = 0;
	for (uint32_t i = 0; i < spans_n; i++) {
		tv_put_str("TVSP ");
		tv_put_str(spans[i].name);
		tv_put_str(" at=");
		tv_put_dec(spans[i].start);
		tv_put_str(" n=");
		tv_put_dec(spans[i].ms);
		tv_put_str(" own=");
		tv_put_dec(spans[i].own);
		tv_put_str(" t=");
		tv_put_dec(spans[i].thread);
		end_line();
	}
	for (uint32_t i = 0; i < sums_n; i++) {
		tv_put_str("TVSA ");
		tv_put_str(sums[i].name);
		tv_put_str(" c=");
		tv_put_dec(sums[i].count);
		tv_put_str(" n=");
		tv_put_dec(sums[i].ms);
		tv_put_str(" own=");
		tv_put_dec(sums[i].own);
		tv_put_str(" max=");
		tv_put_dec(sums[i].max);
		end_line();
		sums[i].count = sums[i].ms = sums[i].own = sums[i].max = 0;
	}
	sums_n = 0;
	if (spans_lost) {
		tv_put_str("TVSP lost=");
		tv_put_dec(spans_lost);
		end_line();
	}
	spans_n = spans_lost = 0;
}

static void dump_phases(void)
{

	for (uint32_t c = 0; c < 2; c++) {
		if (!class_frames[c])
			continue;
		tv_put_str(c ? "TVFR H n=" : "TVFR L n=");
		tv_put_dec(class_frames[c]);
		for (uint32_t i = 0; i < TILE_COUNTS; i++) {
			tv_put_str(i ? "/" : " tiles=");
			tv_put_dec(class_tiles[c][i]);
			class_tiles[c][i] = 0;
		}
		for (uint32_t p = 0; p < TV_PHASES; p++) {
			tv_put_char(' ');
			tv_put_str(names[p]);
			for (uint32_t k = 0; k < KINDS; k++) {
				tv_put_char(k ? '/' : '=');
				tv_put_dec(class_ticks[c][p][k]);
				class_ticks[c][p][k] = 0;
			}
		}
		end_line();
		class_frames[c] = 0;
	}
}

static void dump(void)
{
	uint32_t ms = (uint32_t)((mtime() - start_mtime) / (MTIME_HZ / 1000u));
	tv_put_str("\r\nTinyVCMI PROF BEGIN w=");
	tv_put_dec(window);
	tv_put_str(" ms=");
	tv_put_dec(ms);
	tv_put_str(" samples=");
	tv_put_dec(samples);
	tv_put_str(" dropped=");
	tv_put_dec(dropped);
	tv_put_str(" hz=");
	tv_put_dec(MTIME_HZ / period);
	/* the card layer's totals so far, per operation: count/ms/bytes */
	struct tv_card_stats cs;
	tv_card_get_stats(&cs);
	static const char *const ops[3] = { " stat=", " read=", " list=" };
	for (int k = 0; k < 3; k++) {
		tv_put_str(ops[k]);
		tv_put_dec(cs.op_count[k]);
		tv_put_char('/');
		tv_put_dec((uint32_t)(cs.op_cycles[k] / (TV_CORE_HZ / 1000u)));
		tv_put_char('/');
		tv_put_dec(cs.op_bytes[k]);
	}
	tv_put_str(" retries=");
	tv_put_dec(cs.retries);
	/* frames the SDL driver has presented, when it is linked */
	tv_put_str(" frames=");
	tv_put_dec(&tv_video_frames ? (uint32_t)tv_video_frames : 0);
	/* the keyboard and mouse requests, count/ms/bytes.  Placed early in the
	   line because the console truncates a line at 319 characters, and at
	   the end this field was the first thing lost -- exactly the counter
	   that says whether input is still being serviced while a run is stuck. */
	tv_put_str(" ptr=");
	tv_put_dec(&tv_input_pointer_x ? (uint32_t)tv_input_pointer_x : 0);
	tv_put_char(',');
	tv_put_dec(&tv_input_pointer_y ? (uint32_t)tv_input_pointer_y : 0);
	tv_put_str(" script=");
	tv_put_dec(&tv_input_script_fired ? (uint32_t)tv_input_script_fired : 0);
	tv_put_str(" input=");
	tv_put_dec(cs.op_count[TV_CARD_OP_INPUT]);
	tv_put_char('/');
	tv_put_dec((uint32_t)(cs.op_cycles[TV_CARD_OP_INPUT] / (TV_CORE_HZ / 1000u)));
	tv_put_char('/');
	tv_put_dec(cs.op_bytes[TV_CARD_OP_INPUT]);
	tv_put_str(" vsync_timeouts=");
	tv_put_dec(&tv_video_vsync_timeouts ? (uint32_t)tv_video_vsync_timeouts : 0);
	/* the blitter's share of the presents: calls, pixels it moved and calls it
	   failed to finish, which the driver stops asking after (entry 86) */
	tv_put_str(" blit=");
	tv_put_dec(&tv_video_blit_calls ? (uint32_t)tv_video_blit_calls : 0);
	tv_put_char('/');
	tv_put_dec(&tv_video_blit_px ? (uint32_t)tv_video_blit_px : 0);
	tv_put_char('/');
	tv_put_dec(&tv_video_blit_fail ? (uint32_t)tv_video_blit_fail : 0);
	/* copies the engine took but did not finish in time, and surface blits it
	   was too busy to take: both are recoverable and the engine is asked again
	   (core-log: option A after the blitter starvation) */
	tv_put_str(" blitslow=");
	tv_put_dec(&tv_video_blit_slow ? (uint32_t)tv_video_blit_slow : 0);
	tv_put_char('/');
	tv_put_dec(&tv_video_blit_busy_skips ? (uint32_t)tv_video_blit_busy_skips : 0);
	/* the marks VCMI's drawing offers the driver: seen, taken, and rejected
	   because the surface was not the watched one.  A saw/marks pair that
	   stops growing while frames still climb means VCMI stopped drawing. */
	tv_put_str(" marks=");
	tv_put_dec(&tinyvcmi_marks_seen ? (uint32_t)tinyvcmi_marks_seen : 0);
	tv_put_char('/');
	tv_put_dec(&tinyvcmi_marks_ok ? (uint32_t)tinyvcmi_marks_ok : 0);
	tv_put_char('/');
	tv_put_dec(&tinyvcmi_marks_bad ? (uint32_t)tinyvcmi_marks_bad : 0);
	tv_put_str(" ptr=");
	tv_put_hex(&tinyvcmi_mark_last_pixels ? (uint32_t)tinyvcmi_mark_last_pixels : 0);
	tv_put_char('/');
	tv_put_hex(&tinyvcmi_mark_watched ? (uint32_t)tinyvcmi_mark_watched : 0);
	/* the program's own surface copies (SDL_BlitCopy) and keyed blits
	   (BlitNtoNKey): calls and pixels the blitter moved, and pixels left to
	   the A25 as too small to be worth it or at alignments the engine cannot
	   take; skey= is the keyed share of the pixels moved */
	tv_put_str(" sblit=");
	tv_put_dec(&tv_video_sblit_calls ? (uint32_t)tv_video_sblit_calls : 0);
	tv_put_char('/');
	tv_put_dec(&tv_video_sblit_px ? (uint32_t)tv_video_sblit_px : 0);
	tv_put_char('/');
	tv_put_dec(&tv_video_sblit_small_px ? (uint32_t)tv_video_sblit_small_px : 0);
	tv_put_char('/');
	tv_put_dec(&tv_video_sblit_align_px ? (uint32_t)tv_video_sblit_align_px : 0);
	tv_put_str(" skey=");
	tv_put_dec(&tv_video_skey_px ? (uint32_t)tv_video_skey_px : 0);
	/* the card cache: blocks held, block hits and misses, STATs kept */
	tv_put_str(" cache=");
	tv_put_dec(cs.cache_blocks);
	tv_put_char('/');
	tv_put_dec(cs.cache_hits);
	tv_put_char('/');
	tv_put_dec(cs.cache_misses);
	tv_put_str(" stat_hits=");
	tv_put_dec(cs.stat_hits);
	tv_put_str("\r\n");
	/* The audio FIFO on its own line, so it cannot be pushed off the end of
	   the summary by the console's 319-character truncation: the lowest level
	   any tick saw, the level now, the underruns the unit counted in this
	   window, the frames it sent, and any write it refused.  A window whose
	   min is near zero and whose under count is up is a main-thread stall
	   longer than the FIFO's reserve, and the card counters on the line above
	   say whether a request was open across it. */
	if (au_present) {
		uint32_t status = TV_AUDIO_STATUS;
		uint32_t under = TV_AUDIO_UNDERRUNS(status);
		uint32_t frames = TV_AUDIO_FRAMES;
		/* the unit's field is 16 bits, so the growth wraps there */
		uint32_t under_window = (under - au_under_last) & 0xffffu;

		au_under_last = under;
		tv_put_str("TVAUF min=");
		tv_put_dec(au_level_min);
		tv_put_str(" now=");
		tv_put_dec(TV_AUDIO_LEVEL(status));
		tv_put_str(" under=");
		tv_put_dec(under_window);
		tv_put_str(" frames=");
		tv_put_dec(frames - au_frames_last);
		tv_put_str(" drops=");
		tv_put_dec(TV_AUDIO_DROPS);
		end_line();
		au_frames_last = frames;
		au_level_min = TV_AUDIO_DEPTH;
	}
	/* The blitter's surface work on its own line, since the line above is past
	   the 320 characters TinyTang's ae350run keeps of a line: palette blits
	   drawn (calls/px), left small and refused, then the 32-bit refusals by
	   cause -- source and destination at different pixels of their 32-byte
	   words, pitches that differ there, or any other check. */
	if (&tv_video_pal8_calls) {
		tv_put_str("TVBLT pal8=");
		tv_put_dec((uint32_t)tv_video_pal8_calls);
		tv_put_char('/');
		tv_put_dec((uint32_t)tv_video_pal8_px);
		tv_put_str(" p8small=");
		tv_put_dec((uint32_t)tv_video_pal8_small_px);
		tv_put_str(" p8ref=");
		tv_put_dec((uint32_t)tv_video_pal8_align_px);
		tv_put_str(" lane=");
		tv_put_dec((uint32_t)tv_video_ref_lane_px);
		tv_put_str(" stride=");
		tv_put_dec((uint32_t)tv_video_ref_stride_px);
		tv_put_str(" other=");
		tv_put_dec((uint32_t)tv_video_ref_other_px);
		end_line();
	}
	/* Where the lane and stride refusals come from, a line a pitch pair:
	   cause (l, s, or + for the overflow entry), calls/pixels since the start,
	   the largest rectangle, and the destination and source pitches. */
	if (tv_video_ref_entry) {
		uint32_t ref[7];

		for (int i = 0; tv_video_ref_entry(i, ref); i++) {
			tv_put_str("TVREF ");
			tv_put_char((char)ref[0]);
			tv_put_char(' ');
			tv_put_dec(ref[1]);
			tv_put_char('/');
			tv_put_dec(ref[2]);
			tv_put_char(' ');
			tv_put_dec(ref[3]);
			tv_put_char('x');
			tv_put_dec(ref[4]);
			tv_put_str(" dp=");
			tv_put_dec(ref[5]);
			tv_put_str(" sp=");
			tv_put_dec(ref[6]);
			end_line();
		}
	}
	/* Present cadence on its own line: the interval buckets in ms
	   (<40,40-59,60-79,80-89,90-99,100-119,120-159,160-249,250+), the mean,
	   the worst, and how long a present itself takes. */
	if (&tv_video_period_n && tv_video_period_n) {
		tv_put_str("TVPH p=");
		for (int b = 0; b < 9; b++) {
			/* the array's address is never NULL, so tv_video_period_n
			   above is the guard that this driver provides it */
			tv_put_dec((uint32_t)tv_video_period_bucket[b]);
			if (b < 8)
				tv_put_char(',');
		}
		tv_put_str(" mean=");
		tv_put_dec((uint32_t)(tv_video_period_sum / tv_video_period_n));
		tv_put_str(" max=");
		tv_put_dec((uint32_t)tv_video_period_max);
		tv_put_str(" in=");
		tv_put_dec((uint32_t)(&tv_video_present_sum && tv_video_period_n
				      ? tv_video_present_sum / tv_video_period_n : 0));
		tv_put_str(" inmax=");
		tv_put_dec((uint32_t)(tv_video_present_max ? tv_video_present_max : 0));
		end_line();
	}
	dump_phases();
	dump_timeline();
	/* The hotspot table is 34,438 of a window's 35,333 bytes, and at the
	   UART's 10 microseconds a character that is 344 ms of transmit time every
	   window -- a stall the game shows as a visible hitch once per window, on
	   top of whatever the run is being measured for.  Skipping it leaves the
	   summary, the per-thread report and the present histogram at 895 bytes,
	   8.9 ms.  It is not the byte count that matters though: the sampling in
	   tv_profile_isr is gated on the same switch, because walking the table at
	   a kilohertz evicts the D-cache the page copy depends on -- see there. */
	/* what a dirty-rectangle copy would have carried against the whole page:
	   presents, rectangles, their pixels, their bounding box, and the whole
	   page's pixels.  Ratios of rect/both say what a rect copy would save. */
	if (&tv_video_dirty_presents && tv_video_dirty_presents) {
		tv_put_str("TVDIRTY n=");
		tv_put_dec((uint32_t)tv_video_dirty_presents);
		tv_put_str(" rects=");
		tv_put_dec((uint32_t)tv_video_dirty_nrects);
		tv_put_str(" rect_px=");
		tv_put_dec((uint32_t)tv_video_dirty_rect_px);
		tv_put_str(" box_px=");
		tv_put_dec((uint32_t)tv_video_dirty_box_px);
		tv_put_str(" whole_px=");
		tv_put_dec((uint32_t)tv_video_whole_px);
		end_line();
	}
#if PROFILE_HOTSPOTS
	int on_line = 0;
	for (uint32_t i = 0; i < TABLE_SIZE; i++) {
		struct entry *e = &table[i];
		if (!e->count)
			continue;
		tv_put_str(on_line ? " " : "TVP ");
		tv_put_hex(e->pc);
		tv_put_char(':');
		tv_put_hex(e->ra);
		tv_put_char(':');
		tv_put_hex(e->count);
		e->count = 0;
		if (++on_line == PAIRS_PER_LINE) {
			end_line();
			on_line = 0;
		}
	}
	if (on_line)
		end_line();
#else
	for (uint32_t i = 0; i < TABLE_SIZE; i++)
		table[i].count = 0;
#endif
	/* files whose card counts changed in this window */
	tv_card_report_files(end_line);
	/* where every thread is parked, one line each: the profiler samples only
	   the running thread, which cannot show a thread blocked on a lock */
	if (tv_thread_report_weak)
		tv_thread_report_weak();
	tv_put_str("TinyVCMI PROF END w=");
	tv_put_dec(window);
	tv_put_str("\r\n");
	/* the line has left, so whatever the program was sending goes out
	   whole */
	tv_wait_tx_idle();
	window++;
	samples = dropped = 0;
	ticks = 0;
}

void tv_profile_isr(void)
{
	uint32_t pc;
	__asm__ volatile("csrr %0, mepc" : "=r"(pc));
	/* Only sample when the table is wanted.  Keeping the sampling on with the
	   printing off was not enough: count() hashes into a 1.5 MB table in the
	   DDR3 and probes up to 32 entries of it, so a kilohertz of samples walks
	   a table far larger than the D-cache and evicts the working set the
	   driver's page copy runs on.  That cost showed up as the adventure map's
	   presents varying from 50 to 159 ms and the animation hitching, and it
	   disappeared entirely with the profiler off. */
#if PROFILE_HOTSPOTS
	if (PROFILE_PHASE < 0 || tv_prof_phase == (uint32_t)PROFILE_PHASE) {
		uint32_t tag = 0;

		if (PROFILE_PHASE == -2) {
			uint32_t who = tv_thread_sample ? tv_thread_sample() : 0;

			tag = (tv_prof_phase & 15u) | ((who >> 1) != render_thread ? 16u : 0u) |
			      (tv_prof_event ? 32u : 0u);
		}
		count(pc, tv_prof_ra, tag);
	}
#else
	(void)pc;
#endif
	count_phase();
	if (au_present) {
		uint32_t level = TV_AUDIO_LEVEL(TV_AUDIO_STATUS);
		if (level < au_level_min)
			au_level_min = level;
	}
	ticks++;
	if (ticks >= ticks_per_dump && !tv_rt_quiet) {
		dump();
		next_cmp = mtime();	/* the dump's time is not sampled */
	}
	next_cmp += period;
	set_cmp(next_cmp);
}

int tv_profile_start(uint32_t hz, uint32_t dump_ms)
{
	if (!hz || hz > 10000)
		return -1;
	table = calloc(TABLE_SIZE, sizeof *table);
	if (!table)
		return -1;
	period = MTIME_HZ / hz;
	ticks_per_dump = (uint32_t)((uint64_t)hz * dump_ms / 1000u);
	if (!ticks_per_dump)
		ticks_per_dump = 1;
	start_mtime = mtime();
	/* The audio unit, if this image has one: its FIFO is then sampled every
	   tick and reported with each window. */
	au_present = TV_AUDIO_ID == TV_AUDIO_ID_VALUE;
	if (au_present) {
		au_level_min = TV_AUDIO_DEPTH;
		au_under_last = TV_AUDIO_UNDERRUNS(TV_AUDIO_STATUS);
		au_frames_last = TV_AUDIO_FRAMES;
	}
	next_cmp = start_mtime + period;
	set_cmp(next_cmp);
	__asm__ volatile("csrw mtvec, %0" :: "r"(tv_profile_vector));
	__asm__ volatile("csrs mie, %0" :: "r"(1u << 7));	/* MTIE */
	__asm__ volatile("csrs mstatus, %0" :: "r"(1u << 3));	/* MIE */
	return 0;
}

void tv_profile_stop(void)
{
	if (!table)
		return;
	__asm__ volatile("csrc mstatus, %0" :: "r"(1u << 3));
	__asm__ volatile("csrc mie, %0" :: "r"(1u << 7));
	MCMP_HI = 0xffffffffu;
	__asm__ volatile("csrw mtvec, %0" :: "r"(tv_rt_trap_entry));
	dump();
	free(table);
	table = NULL;
}
