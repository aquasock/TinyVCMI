/* SPDX-License-Identifier: GPL-3.0-only
 *
 * The DDR3 blitter's first caller: does a program driving TV_BLIT_* get the
 * frame it asked for, and what does it cost against the A25 copying it?
 *
 * Nothing in firmware drove this engine before, so every figure it has is a
 * bench's (core-log entries 70 to 72, 174.6 Mpx/s beside a modelled scanout),
 * and the register protocol a program must use has never been exercised at
 * all.  This program is that exercise, and it is the gate the SDL driver's
 * copy_rect and copy_complement are wired against (entry 86).
 *
 * What it checks, on the board, comparing whole spans word for word:
 *
 *   full      one 1280x720 page onto the other, the copy the driver makes
 *             when a frame repaints everything
 *   span      an interior span at a word offset, with the bytes before and
 *             after it left holding what they held: an engine that overruns
 *             its length fails here and not on the full page
 *   min       the shortest span the driver will send (64 words)
 *   align     a byte address the engine must round down to its 256-bit word,
 *             since BASE and the driver's pages are aligned but a rectangle is
 *             not always
 *   count     TV_BLIT_COUNT is the pixels the engine wrote, which is how the
 *             driver knows a copy finished rather than stalled
 *
 * The D-cache is the hazard and the program shows it rather than assuming it:
 * the source is written by the A25, so it must be written back before the
 * engine reads it, and the destination must be invalidated before the A25
 * judges it, or the comparison below reads its own stale lines and passes.
 *
 * Run it with tools/load_ae350.py after the hand-over, or under ae350run.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "tinyvcmi.h"

#define WORD_BYTES 32u
#define FRAME_WORDS (TV_VID_FRAME_BYTES / WORD_BYTES)   /* 115,200 */
#define PAGE_BYTES  TV_VID_FRAME_BYTES                  /* 3,686,400 */

static uint8_t *const page0 = (uint8_t *)TV_VIDEO_BASE;
static uint8_t *const page1 = (uint8_t *)(TV_VIDEO_BASE + (4u << 20));

static double ms(uint64_t c) { return (double)c / (TV_CORE_HZ / 1000.0); }

/* A pattern linear in the word index, as the memory test's gen() is: two
   neighbouring words never hold the same value, so a copy off by one word, or
   one that repeats or drops a word, cannot pass.  The low word is also spread
   across every byte, so a partial write is visible. */
static uint32_t pattern(uint32_t word)
{
	return (word * 0x9e3779b1u) ^ 0xa5c30000u;
}

static void fill_pattern(uint8_t *p, uint32_t words, uint32_t seed)
{
	uint32_t *w = (uint32_t *)p;

	for (uint32_t i = 0; i < words * 8u; i++)
		w[i] = pattern(i + seed);
}

/* The engine's busy flag rises a few pixel clocks after the length is written
   and is one bit in a register at the bus clock, so waiting for it to fall
   without first seeing it rise can return before the copy has started.  Both
   waits are bounded: an image without the engine never raises busy, and a
   stalled engine must be reported rather than hang the program. */
#define RISE_CYCLES (TV_CORE_HZ / 10000u)   /* 100 us */
#define RUN_CYCLES  (TV_CORE_HZ / 20u)      /* 50 ms, ten times a whole frame */

static int blit(uint32_t dst, uint32_t src, uint32_t words)
{
	uint32_t give_up;

	TV_BLIT_DST = dst;
	TV_BLIT_SRC = src;
	TV_BLIT_CTRL = TV_BLIT_OP_COPY;
	TV_BLIT_LEN = words;          /* the write starts it */

	give_up = tv_cycles() + RISE_CYCLES;
	while (!(TV_BLIT_STATUS & TV_BLIT_STATUS_BUSY)) {
		if ((int32_t)(tv_cycles() - give_up) > 0)
			break;
	}
	give_up = tv_cycles() + RUN_CYCLES;
	while (TV_BLIT_STATUS & TV_BLIT_STATUS_BUSY) {
		if ((int32_t)(tv_cycles() - give_up) > 0)
			return -1;   /* still busy: stalled */
	}
	return 0;
}

/* Words that differ between two spans, on the CPU, with the cache emptied
   first so the comparison reads the DDR3 and not its own lines. */
static uint32_t diff_words(const uint8_t *a, const uint8_t *b, uint32_t words,
                           uint32_t *first)
{
	const uint32_t *wa = (const uint32_t *)a, *wb = (const uint32_t *)b;
	uint32_t bad = 0;

	for (uint32_t i = 0; i < words * 8u; i += 8) {
		if (memcmp(wa + i, wb + i, WORD_BYTES) != 0) {
			if (bad == 0 && first)
				*first = i / 8u;
			bad++;
		}
	}
	return bad;
}

int main(void)
{
	uint32_t first = 0, bad;
	uint64_t t;
	int failures = 0;

	printf("TinyVCMI BLIT test: %lu words a page, status %08lx, count %lu\n",
	       (unsigned long)FRAME_WORDS, (unsigned long)TV_BLIT_STATUS,
	       (unsigned long)TV_BLIT_COUNT);

	/* ---------------------------------------------------------- full page
	 * The driver's whole-screen copy: both pages are level only if this lands
	 * every word. */
	fill_pattern(page0, FRAME_WORDS, 0u);
	memset(page1, 0, PAGE_BYTES);    /* so a short copy cannot pass by luck */
	tv_dcache_wbinval();

	t = tv_cycles64();
	if (blit((uint32_t)(uintptr_t)page1, (uint32_t)(uintptr_t)page0,
	         FRAME_WORDS) != 0) {
		printf("BAD full: still busy after the limit\n");
		failures++;
	}
	{
		const uint64_t blit_cycles = tv_cycles64() - t;
		uint32_t counted = TV_BLIT_COUNT;

		tv_dcache_wbinval();     /* judge the DDR3, not the cache */
		bad = diff_words(page0, page1, FRAME_WORDS, &first);
		printf("full: %lu us, %lu bad of %lu words, count %lu (want %lu)%s\n",
		       (unsigned long)(blit_cycles * 1000u / (TV_CORE_HZ / 1000u)),
		       (unsigned long)bad, (unsigned long)FRAME_WORDS, (unsigned long)counted,
		       (unsigned long)(FRAME_WORDS * 8u), bad ? " BAD" : "");
		if (bad) {
			printf("BAD full: first differs at word %lu\n", (unsigned long)first);
			failures++;
		}
		if (counted != FRAME_WORDS * 8u) {
			printf("BAD count: engine says %lu pixels, asked for %lu\n",
			       (unsigned long)counted, (unsigned long)(FRAME_WORDS * 8u));
			failures++;
		}
		if (bad) {
			/* A wrong copy makes every later case ambiguous. */
			printf("TinyVCMI BLIT test: STOP after a bad full page\n");
			return 1;
		}
	}

	/* ------------------------------------------------------------ interior
	 * A span in the middle, with both sides holding a different pattern: the
	 * engine must write its 4,096 words and touch nothing else. */
	{
		const uint32_t at = 33, words = 4096;
		fill_pattern(page0 + (size_t)at * WORD_BYTES, words, 0x10000u);
		fill_pattern(page1, FRAME_WORDS, 0x70000u);
		tv_dcache_wbinval();

		if (blit((uint32_t)(uintptr_t)(page1 + (size_t)at * WORD_BYTES),
		         (uint32_t)(uintptr_t)(page0 + (size_t)at * WORD_BYTES),
		         words) != 0) {
			printf("BAD span: still busy\n");
			failures++;
		}
		tv_dcache_wbinval();
		bad = diff_words(page0 + (size_t)at * WORD_BYTES,
		                 page1 + (size_t)at * WORD_BYTES, words, &first);
		printf("span: %lu bad of %lu at word %lu%s\n", (unsigned long)bad,
		       (unsigned long)words, (unsigned long)at,
		       bad ? " BAD" : "");
		if (bad) {
			printf("BAD span: first differs at word %lu of the span\n",
			       (unsigned long)first);
			failures++;
		}
		/* Before and after the span, page1 must still hold its own pattern:
		   the case a full-page copy cannot catch, an engine that overruns. */
		bad = 0;
		for (uint32_t i = 0; i < at; i++)
			if (((uint32_t *)(page1))[i * 8] != pattern(i * 8 + 0x70000u))
				bad++;
		printf("span: %lu words before the span disturbed%s\n", (unsigned long)bad,
		       bad ? " BAD" : "");
		failures += bad ? 1 : 0;
		bad = 0;
		for (uint32_t i = at + words; i < FRAME_WORDS; i++)
			if (((uint32_t *)(page1))[i * 8] != pattern(i * 8 + 0x70000u))
				bad++;
		printf("span: %lu words after the span disturbed%s\n", (unsigned long)bad,
		       bad ? " BAD" : "");
		failures += bad ? 1 : 0;
	}

	/* ---------------------------------------------------------------- min
	 * The shortest span the driver sends. */
	{
		const uint32_t at = 7, words = 64;
		fill_pattern(page0 + (size_t)at * WORD_BYTES, words, 0x20000u);
		memset(page1 + (size_t)at * WORD_BYTES, 0, words * WORD_BYTES);
		tv_dcache_wbinval();

		if (blit((uint32_t)(uintptr_t)(page1 + (size_t)at * WORD_BYTES),
		         (uint32_t)(uintptr_t)(page0 + (size_t)at * WORD_BYTES),
		         words) != 0) {
			printf("BAD min: still busy\n");
			failures++;
		}
		tv_dcache_wbinval();
		bad = diff_words(page0 + (size_t)at * WORD_BYTES,
		                 page1 + (size_t)at * WORD_BYTES, words, &first);
		printf("min: %lu bad of %lu words%s\n", (unsigned long)bad,
		       (unsigned long)words, bad ? " BAD" : "");
		failures += bad ? 1 : 0;
	}

	/* -------------------------------------------------------------- align
	 * BLIT_DST and BLIT_SRC take byte addresses and the fabric drops the low
	 * five bits, so an address 4 bytes into a word must round down to that
	 * word; the driver relies on this when a rectangle's x is not a multiple
	 * of eight pixels. */
	{
		const uint32_t at = 11, words = 256;
		fill_pattern(page0 + (size_t)at * WORD_BYTES, words, 0x30000u);
		memset(page1 + (size_t)at * WORD_BYTES, 0, words * WORD_BYTES);
		tv_dcache_wbinval();

		if (blit((uint32_t)(uintptr_t)(page1 + (size_t)at * WORD_BYTES + 4u),
		         (uint32_t)(uintptr_t)(page0 + (size_t)at * WORD_BYTES + 4u),
		         words) != 0) {
			printf("BAD align: still busy\n");
			failures++;
		}
		tv_dcache_wbinval();
		bad = diff_words(page0 + (size_t)at * WORD_BYTES,
		                 page1 + (size_t)at * WORD_BYTES, words, &first);
		printf("align: %lu bad of %lu words from a +4 address%s\n", (unsigned long)bad,
		       (unsigned long)words,
		       bad ? " BAD" : "");
		failures += bad ? 1 : 0;
	}

	/* ------------------------------------------- blitter beside live scanout
	 * Everything above ran with the raster off.  The driver only ever blits
	 * with it on, and that is the case no bench here can answer: the video
	 * fetch, the CPU and the engine share ddr3_arb, and entry 72's 174.6 Mpx/s
	 * came from a model of that contention, not the arbiter itself.  The same
	 * full-page copy, timed again with the raster scanning page 0 and the
	 * engine writing page 1. */
	{
		int pass;

		TV_VID_BASE = (uint32_t)(uintptr_t)page0;
		TV_VID_CTRL = TV_VID_CTRL_ENABLE;
		for (pass = 0; pass < 3; pass++) {   /* let the fetch really be running */
			const uint32_t f = TV_VID_FRAMES;
			uint32_t spin = 0;

			while (TV_VID_FRAMES == f && spin < 5000000u)
				spin++;
		}
		fill_pattern(page0, FRAME_WORDS, 0x40000u);
		memset(page1, 0, PAGE_BYTES);
		tv_dcache_wbinval();
		t = tv_cycles64();
		if (blit((uint32_t)(uintptr_t)page1, (uint32_t)(uintptr_t)page0,
		         FRAME_WORDS) != 0) {
			printf("BAD video: the copy did not finish with the raster on "
			       "(status %08lx, count %lu)\n",
			       (unsigned long)TV_BLIT_STATUS, (unsigned long)TV_BLIT_COUNT);
			failures++;
		} else {
			const uint64_t c = tv_cycles64() - t;

			tv_dcache_wbinval();
			bad = diff_words(page0, page1, FRAME_WORDS, &first);
			printf("video: %lu us with the raster on, %lu bad of %lu words%s\n",
			       (unsigned long)(c * 1000u / (TV_CORE_HZ / 1000u)),
			       (unsigned long)bad, (unsigned long)FRAME_WORDS,
			       bad ? " BAD" : "");
			failures += bad ? 1 : 0;
		}
	}

	/* --------------------------------------------------------------- cost
	 * The same page copy on the A25, for the comparison that decides whether
	 * wiring the engine in is worth it.  Warmed once so the first pass's
	 * fills do not flatter or penalise either side. */
	{
		uint64_t best_memcpy = ~0ull, best_blit = ~0ull;
		const int rounds = 5;

		for (int r = 0; r < rounds; r++) {
			uint64_t c;

			tv_dcache_wbinval();
			c = tv_cycles64();
			memcpy(page1, page0, PAGE_BYTES);
			c = tv_cycles64() - c;
			if (c < best_memcpy)
				best_memcpy = c;

			tv_dcache_wbinval();
			c = tv_cycles64();
			if (blit((uint32_t)(uintptr_t)page1,
			         (uint32_t)(uintptr_t)page0, FRAME_WORDS) == 0)
				c = tv_cycles64() - c;
			else
				c = ~0ull;
			if (c < best_blit)
				best_blit = c;
		}
		tv_dcache_wbinval();
		bad = diff_words(page0, page1, FRAME_WORDS, &first);
		printf("cost: memcpy %.2f ms, blit %.2f ms, %lu bad after the rounds%s\n",
		       ms(best_memcpy), ms(best_blit), (unsigned long)bad,
		       bad ? " BAD" : "");
		failures += bad ? 1 : 0;
		if (best_blit != ~0ull && best_memcpy)
			printf("cost: %.1fx the A25's copy\n",
			       (double)best_memcpy / (double)best_blit);
	}

	if (failures) {
		printf("TinyVCMI BLIT FAIL: %d checks\n", failures);
		return 1;
	}
	printf("TinyVCMI BLIT OK\n");
	return 0;
}
