/* SPDX-License-Identifier: GPL-3.0-only
 *
 * The board gate for the DDR3 rectangle blitter (fpga/ae350_ddr3/blit_stream.v,
 * core-log entry 90): does a program driving TV_BLIT_* get exactly the
 * rectangle it asked for, by every op, and what does it cost against the A25?
 *
 * Every case is judged against a reference the A25 works out itself: the
 * destination's rows, with a guard row above and below, are copied to a third
 * page, the op is applied there pixel by pixel, and the whole band is compared
 * word for word with what the engine left.  So a pixel written outside the
 * rectangle -- an edge mask missing, a row too long, a stride wrong -- fails
 * as surely as a wrong pixel inside it.
 *
 *   page      one 1280x720 page onto the other, and a page fill
 *   rect      random rectangles of COPY, FILL and COLORKEY at every pixel
 *             offset, widths from 1 to 1280, one to 64 rows, the source's
 *             stride differing from the destination's
 *   refuse    the starts the engine must refuse: source and destination at
 *             different pixels of their words, one size zero, a start while
 *             busy -- each must set ERR and write nothing
 *   video     the page copy with the raster scanning the source
 *   cost      the page copy and fill against the A25's memcpy and memset
 *
 * The D-cache is the hazard: the A25 writes the source and the reference, so
 * they are written back before the engine reads, and the destination is
 * invalidated before the A25 judges it, or the comparison reads its own stale
 * lines and passes.
 *
 * Run it with tools/load_ae350.py after the hand-over, or under ae350run.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "tinyvcmi.h"

#define W      TV_VID_WIDTH                 /* 1280 */
#define H      TV_VID_HEIGHT                /* 720 */
#define STRIDE TV_VID_STRIDE                /* 5120 bytes */
#define PAGE_BYTES  TV_VID_FRAME_BYTES      /* 3,686,400 */
#define FRAME_WORDS (PAGE_BYTES / 32u)      /* 115,200 */

static uint32_t *const page0 = (uint32_t *)TV_VIDEO_BASE;               /* source */
static uint32_t *const page1 = (uint32_t *)(TV_VIDEO_BASE + (4u << 20)); /* destination */
static uint32_t *const page2 = (uint32_t *)(TV_VIDEO_BASE + (8u << 20)); /* reference */

#define KEY 0x00123456u

static double ms(uint64_t c) { return (double)c / (TV_CORE_HZ / 1000.0); }

static uint32_t rng = 0x2545f491u;
static uint32_t rnd(uint32_t n)
{
	rng ^= rng << 13;
	rng ^= rng >> 17;
	rng ^= rng << 5;
	return rng % n;
}

/* Two neighbouring pixels never hold the same value, so a copy off by a
   pixel, or one that repeats or drops one, cannot pass. */
static uint32_t pattern(uint32_t i)
{
	return (i * 0x9e3779b1u) ^ 0xa5c30000u;
}

static void fill_pattern(uint32_t *p, uint32_t pixels, uint32_t seed)
{
	for (uint32_t i = 0; i < pixels; i++)
		p[i] = pattern(i + seed);
}

/* Both waits are bounded: an engine that stalls must be reported rather than
   hang the program. */
#define RUN_CYCLES (TV_CORE_HZ / 20u)       /* 50 ms, several whole pages */

static uint32_t wait_blit(void)
{
	const uint32_t give_up = tv_cycles() + RUN_CYCLES;
	uint32_t status;

	while ((status = TV_BLIT_STATUS) & TV_BLIT_STATUS_BUSY)
		if ((int32_t)(tv_cycles() - give_up) > 0)
			return status;
	return status;
}

static int status_ok(uint32_t status)
{
	return (status & (TV_BLIT_STATUS_BUSY | TV_BLIT_STATUS_DONE | TV_BLIT_STATUS_ERR))
	       == TV_BLIT_STATUS_DONE;
}

/* 256-bit words the engine writes for a rectangle whose rows start at pixel
   offset off within their words. */
static uint32_t words_for(uint32_t off, uint32_t w, uint32_t h)
{
	return ((off + w - 1u) / 8u + 1u) * h;
}

/* The reference: the op applied on the A25, pixel by pixel. */
static void ref_apply(uint32_t op, uint32_t *d, uint32_t ds, const uint32_t *s,
                      uint32_t ss, uint32_t w, uint32_t h, uint32_t fill)
{
	for (uint32_t y = 0; y < h; y++)
		for (uint32_t x = 0; x < w; x++) {
			if (op == TV_BLIT_OP_FILL)
				d[y * ds + x] = fill;
			else if (op == TV_BLIT_OP_COPY || (s[y * ss + x] & 0xffffffu) != (KEY & 0xffffffu))
				d[y * ds + x] = s[y * ss + x];
		}
}

/* Pixels that differ between two bands of rows, first one reported. */
static uint32_t diff_px(const uint32_t *a, const uint32_t *b, uint32_t pixels,
                        uint32_t *first)
{
	uint32_t bad = 0;

	for (uint32_t i = 0; i < pixels; i++)
		if (a[i] != b[i]) {
			if (bad == 0 && first)
				*first = i;
			bad++;
		}
	return bad;
}

/* ------------------------------------------------------------- one rectangle
 * The destination is rows 1..64 of page1 under a guard row each side (rows 0
 * and 65 hold the background and must keep it); the source is page0 at its
 * own stride. */
#define BAND_ROWS 66u
static int rect_case(uint32_t op, uint32_t dx, uint32_t dy, uint32_t sx, uint32_t sy,
                     uint32_t sstride_px, uint32_t w, uint32_t h, uint32_t fill,
                     int verbose)
{
	uint32_t *dst = page1 + (dy + 1u) * W + dx;
	uint32_t *ref = page2 + (dy + 1u) * W + dx;
	const uint32_t *src = page0 + sy * sstride_px + sx;
	uint32_t status, counted, want, bad, first = 0;

	fill_pattern(page1, BAND_ROWS * W, rnd(1u << 20));
	memcpy(page2, page1, BAND_ROWS * W * 4u);
	ref_apply(op, ref, W, src, sstride_px, w, h, fill);
	TV_BLIT_PIX = fill;
	TV_BLIT_KEY = KEY;
	tv_dcache_wbinval();

	tv_blit_start(op, (uint32_t)(uintptr_t)dst, STRIDE,
	              (uint32_t)(uintptr_t)src, sstride_px * 4u, w, h);
	status = wait_blit();
	counted = TV_BLIT_COUNT;
	want = words_for(dx & 7u, w, h);
	tv_dcache_wbinval();
	bad = diff_px(page1, page2, BAND_ROWS * W, &first);
	if (bad || !status_ok(status) || counted != want || verbose) {
		printf("%s op %lu dst (%lu,%lu) src (%lu,%lu) sstride %lu %lux%lu: "
		       "status %lx, %lu words (want %lu), %lu bad px",
		       (bad || !status_ok(status) || counted != want) ? "BAD rect:" : "rect:",
		       (unsigned long)op, (unsigned long)dx, (unsigned long)dy,
		       (unsigned long)sx, (unsigned long)sy, (unsigned long)sstride_px,
		       (unsigned long)w, (unsigned long)h, (unsigned long)status,
		       (unsigned long)counted, (unsigned long)want, (unsigned long)bad);
		if (bad)
			printf(", first row %lu col %lu got %08lx want %08lx",
			       (unsigned long)(first / W), (unsigned long)(first % W),
			       (unsigned long)page1[first], (unsigned long)page2[first]);
		printf("\n");
	}
	return (bad || !status_ok(status) || counted != want) ? 1 : 0;
}

/* The source band, rows of up to 1280 + 64 pixels: a pattern with one pixel
   in about four the key, under a varying X byte so only an RGB match is right. */
#define SRC_MAX_STRIDE (W + 64u)
static void fill_source(void)
{
	const uint32_t n = 64u * SRC_MAX_STRIDE + W;

	fill_pattern(page0, n, 0x55000u);
	for (uint32_t i = 0; i < n; i++)
		if (rnd(4) == 0)
			page0[i] = (KEY & 0xffffffu) | (rnd(256) << 24);
}

int main(void)
{
	uint32_t first = 0, bad, status;
	uint64_t t;
	int failures = 0;

	printf("TinyVCMI BLIT test: video ID %08lx, status %08lx\n",
	       (unsigned long)TV_VID_ID, (unsigned long)TV_BLIT_STATUS);
	if (TV_VID_ID != TV_VID_ID_VALUE) {
		printf("TinyVCMI BLIT FAIL: not the rectangle blitter's image (want ID %08lx)\n",
		       (unsigned long)TV_VID_ID_VALUE);
		return 1;
	}
	TV_VID_CTRL = 0;                 /* the raster off until the video case */
	/* R32 (core-log entry 48): the engine realigns misaligned 32-bit blits,
	   so the random rectangles draw their source lanes and strides freely
	   and the two lane refusals become copies that must be right. */
	const int r32 = (TV_BLIT_CTRL & TV_BLIT_CTRL_R32) != 0;
	printf("realignment (R32): %s\n", r32 ? "yes" : "no");

	/* ---------------------------------------------------------- page copy */
	fill_pattern(page0, W * H, 0u);
	memset(page1, 0, PAGE_BYTES);    /* so a short copy cannot pass by luck */
	tv_dcache_wbinval();
	t = tv_cycles64();
	tv_blit_start(TV_BLIT_OP_COPY, (uint32_t)(uintptr_t)page1, STRIDE,
	              (uint32_t)(uintptr_t)page0, STRIDE, W, H);
	status = wait_blit();
	t = tv_cycles64() - t;
	tv_dcache_wbinval();
	bad = diff_px(page0, page1, W * H, &first);
	printf("page copy: %lu us, status %lx, %lu words (want %lu), %lu bad px%s\n",
	       (unsigned long)(t * 1000u / (TV_CORE_HZ / 1000u)), (unsigned long)status,
	       (unsigned long)TV_BLIT_COUNT, (unsigned long)FRAME_WORDS, (unsigned long)bad,
	       (bad || !status_ok(status) || TV_BLIT_COUNT != FRAME_WORDS) ? " BAD" : "");
	if (bad || !status_ok(status) || TV_BLIT_COUNT != FRAME_WORDS) {
		if (bad)
			printf("BAD page copy: first differs at row %lu col %lu\n",
			       (unsigned long)(first / W), (unsigned long)(first % W));
		/* a wrong page copy makes every later case ambiguous */
		printf("TinyVCMI BLIT FAIL: STOP after a bad page copy\n");
		return 1;
	}

	/* ---------------------------------------------------------- page fill */
	TV_BLIT_PIX = 0xff3c5a78u;
	tv_dcache_wbinval();
	t = tv_cycles64();
	tv_blit_start(TV_BLIT_OP_FILL, (uint32_t)(uintptr_t)page1, STRIDE, 0, 0, W, H);
	status = wait_blit();
	t = tv_cycles64() - t;
	tv_dcache_wbinval();
	bad = 0;
	for (uint32_t i = 0; i < W * H; i++)
		if (page1[i] != 0xff3c5a78u)
			bad++;
	printf("page fill: %lu us, status %lx, %lu bad px%s\n",
	       (unsigned long)(t * 1000u / (TV_CORE_HZ / 1000u)), (unsigned long)status,
	       (unsigned long)bad, (bad || !status_ok(status)) ? " BAD" : "");
	failures += (bad || !status_ok(status)) ? 1 : 0;

	/* ---------------------------------------------------------- rectangles
	 * The edges first, every offset and every short width that can share a
	 * word, then random ones. */
	fill_source();
	{
		int rect_bad = 0, n = 0;

		for (uint32_t op = 0; op < 3; op++)
			for (uint32_t off = 0; off < 8; off++)
				for (uint32_t w = 1; w <= 17; w += (w < 9 ? 1 : 8)) {
					rect_bad += rect_case(op, 64u + off, 3, 128u + off, 5, W,
					                      w, 3, 0xff000000u | rnd(1u << 24), 0);
					n++;
				}
		/* R32: every destination lane against every source lane, over rows
		   whose source stride's lane differs from the destination's */
		for (uint32_t op = 0; r32 && op < 3; op += 2)
			for (uint32_t off = 0; off < 64; off++)
				for (uint32_t w = 1; w <= 17; w += 8) {
					rect_bad += rect_case(op, 64u + (off & 7u), 3, 128u + (off >> 3), 5,
					                      W + 3u, w, 3, 0, 0);
					n++;
				}
		for (int i = 0; i < 300; i++) {
			const uint32_t op = rnd(3);
			const uint32_t dx = rnd(W);
			const uint32_t r = rnd(4);
			uint32_t w = r == 0 ? 1u + rnd(16) : r == 1 ? 1u + rnd(80)
			           : r == 2 ? 1u + rnd(400) : 1u + rnd(W);
			uint32_t h = rnd(4) == 0 ? 1u : 1u + rnd(64);
			const uint32_t sstride = r32 ? W + rnd(65) : W + 8u * rnd(9);
			uint32_t sx, span;

			if (dx + w > W)
				w = W - dx;
			if (r32) {
				/* any pixel inside the row, a word in: the engine reads
				   from up to seven pixels before the source */
				sx = 8u + rnd(sstride - 8u - w + 1u);
			} else {
				/* the source at the same pixel of its words, inside its row */
				span = (sstride - w - (dx & 7u)) / 8u + 1u;
				sx = 8u * rnd(span) + (dx & 7u);
			}
			rect_bad += rect_case(op, dx, rnd(65u - h), sx, rnd(65u - h), sstride,
			                      w, h, 0xff000000u | rnd(1u << 24), i < 3);
			n++;
			if (rect_bad >= 8)
				break;
		}
		printf("rect: %d of %d rectangles wrong%s\n", rect_bad, n, rect_bad ? " BAD" : "");
		failures += rect_bad ? 1 : 0;
	}

	/* ------------------------------------------------------------- refusals
	 * Each must set ERR, leave DONE clear and write nothing. */
	{
		struct { const char *name; uint32_t dx, sx, ss, w, h; } c[] = {
			{ "offsets differ",  5, 6, STRIDE,       40, 4 },
			{ "strides differ",  5, 5, STRIDE + 4u,  40, 4 },
			{ "width zero",      5, 5, STRIDE,        0, 4 },
			{ "height zero",     5, 5, STRIDE,       40, 0 },
		};

		for (unsigned i = r32 ? 2u : 0u; i < sizeof c / sizeof c[0]; i++) {
			fill_pattern(page1, BAND_ROWS * W, 0x99000u + i);
			memcpy(page2, page1, BAND_ROWS * W * 4u);
			tv_dcache_wbinval();
			TV_BLIT_SIZE = 0;    /* clear DONE and ERR */
			tv_blit_start(TV_BLIT_OP_COPY, (uint32_t)(uintptr_t)(page1 + W + c[i].dx), STRIDE,
			              (uint32_t)(uintptr_t)(page0 + c[i].sx), c[i].ss, c[i].w, c[i].h);
			status = wait_blit();
			tv_dcache_wbinval();
			bad = diff_px(page1, page2, BAND_ROWS * W, &first);
			printf("refuse %s: status %lx, %lu px written%s\n", c[i].name,
			       (unsigned long)status, (unsigned long)bad,
			       (status != TV_BLIT_STATUS_ERR || bad) ? " BAD" : "");
			failures += (status != TV_BLIT_STATUS_ERR || bad) ? 1 : 0;
		}

		/* a start while busy: the first copy completes, the second is refused */
		memset(page1, 0, PAGE_BYTES);
		fill_pattern(page0, W * H, 0x77000u);
		tv_dcache_wbinval();
		tv_blit_start(TV_BLIT_OP_COPY, (uint32_t)(uintptr_t)page1, STRIDE,
		              (uint32_t)(uintptr_t)page0, STRIDE, W, H);
		TV_BLIT_SIZE = (4u << 16) | 4u;
		status = wait_blit();
		tv_dcache_wbinval();
		bad = diff_px(page0, page1, W * H, &first);
		printf("refuse while busy: status %lx, %lu bad px%s\n", (unsigned long)status,
		       (unsigned long)bad,
		       (status != (TV_BLIT_STATUS_DONE | TV_BLIT_STATUS_ERR) || bad) ? " BAD" : "");
		failures += (status != (TV_BLIT_STATUS_DONE | TV_BLIT_STATUS_ERR) || bad) ? 1 : 0;
		TV_BLIT_SIZE = 0;
	}

	/* ------------------------------------------- the copy beside live scanout
	 * The driver only ever blits with the raster on: the video fetch, the CPU
	 * and the engine share ddr3_arb. */
	{
		TV_VID_BASE = (uint32_t)(uintptr_t)page0;
		TV_VID_CTRL = TV_VID_CTRL_ENABLE;
		for (int pass = 0; pass < 3; pass++) {   /* let the fetch really be running */
			const uint32_t f = TV_VID_FRAMES;
			uint32_t spin = 0;

			while (TV_VID_FRAMES == f && spin < 5000000u)
				spin++;
		}
		fill_pattern(page0, W * H, 0x40000u);
		memset(page1, 0, PAGE_BYTES);
		tv_dcache_wbinval();
		t = tv_cycles64();
		tv_blit_start(TV_BLIT_OP_COPY, (uint32_t)(uintptr_t)page1, STRIDE,
		              (uint32_t)(uintptr_t)page0, STRIDE, W, H);
		status = wait_blit();
		t = tv_cycles64() - t;
		tv_dcache_wbinval();
		bad = diff_px(page0, page1, W * H, &first);
		printf("video: %lu us with the raster on, status %lx, %lu bad px%s\n",
		       (unsigned long)(t * 1000u / (TV_CORE_HZ / 1000u)),
		       (unsigned long)status, (unsigned long)bad,
		       (bad || !status_ok(status)) ? " BAD" : "");
		failures += (bad || !status_ok(status)) ? 1 : 0;
	}

	/* --------------------------------------------------------------- cost
	 * The page copy and fill on the A25 and on the engine, best of five. */
	{
		uint64_t best[4] = { ~0ull, ~0ull, ~0ull, ~0ull };

		for (int r = 0; r < 5; r++) {
			uint64_t c;

			tv_dcache_wbinval();
			c = tv_cycles64();
			memcpy(page1, page0, PAGE_BYTES);
			c = tv_cycles64() - c;
			if (c < best[0]) best[0] = c;

			tv_dcache_wbinval();
			c = tv_cycles64();
			tv_blit_start(TV_BLIT_OP_COPY, (uint32_t)(uintptr_t)page1, STRIDE,
			              (uint32_t)(uintptr_t)page0, STRIDE, W, H);
			c = status_ok(wait_blit()) ? tv_cycles64() - c : ~0ull;
			if (c < best[1]) best[1] = c;

			tv_dcache_wbinval();
			c = tv_cycles64();
			memset(page1, 0x5a, PAGE_BYTES);
			c = tv_cycles64() - c;
			if (c < best[2]) best[2] = c;

			tv_dcache_wbinval();
			TV_BLIT_PIX = 0x005a5a5au;
			c = tv_cycles64();
			tv_blit_start(TV_BLIT_OP_FILL, (uint32_t)(uintptr_t)page1, STRIDE, 0, 0, W, H);
			c = status_ok(wait_blit()) ? tv_cycles64() - c : ~0ull;
			if (c < best[3]) best[3] = c;
		}
		printf("cost: copy memcpy %.2f ms, blit %.2f ms (%.1fx, %.1f Mpx/s)\n",
		       ms(best[0]), ms(best[1]), (double)best[0] / (double)best[1],
		       W * H / (ms(best[1]) * 1000.0));
		printf("cost: fill memset %.2f ms, blit %.2f ms (%.1fx, %.1f Mpx/s)\n",
		       ms(best[2]), ms(best[3]), (double)best[2] / (double)best[3],
		       W * H / (ms(best[3]) * 1000.0));
	}

	/* ------------------------------------------------------------- layout
	 * The page copy and VCMI's 800x600 window at (240, 60), with the
	 * destination 4 MiB after page0 -- 128 rows on in the same bank, as the
	 * SDL driver's pages were -- and 4 KiB further, in the next bank
	 * (core-reference VIDEO-006: 23.55 against 12.73 ms a page in
	 * simulation).  The raster scans page0 as the driver's copies run, best
	 * of five, and every copy's rectangle is checked. */
	{
		static const struct { const char *name; uint32_t x, y, w, h; } sz[2] = {
			{ "page", 0, 0, W, H }, { "window", 240, 60, 800, 600 },
		};

		for (int l = 0; l < 2; l++)
			for (int s = 0; s < 2; s++) {
				uint32_t *const dst = (uint32_t *)((uint8_t *)page1 + (l ? 4096u : 0u));
				const uint32_t off = sz[s].y * W + sz[s].x;
				uint64_t best = ~0ull, c;
				uint32_t nbad = 0;

				for (int r = 0; r < 5; r++) {
					memset(dst, 0, PAGE_BYTES);
					tv_dcache_wbinval();
					c = tv_cycles64();
					tv_blit_start(TV_BLIT_OP_COPY, (uint32_t)(uintptr_t)(dst + off), STRIDE,
					              (uint32_t)(uintptr_t)(page0 + off), STRIDE,
					              sz[s].w, sz[s].h);
					status = wait_blit();
					c = status_ok(status) ? tv_cycles64() - c : ~0ull;
					if (c < best)
						best = c;
					tv_dcache_wbinval();
					for (uint32_t y = 0; y < sz[s].h; y++)
						nbad += diff_px(page0 + off + y * W, dst + off + y * W,
						                sz[s].w, NULL);
				}
				printf("layout: %s %lux%lu, page 1 at +4 MiB%s: %.2f ms, %lu bad px%s\n",
				       sz[s].name, (unsigned long)sz[s].w, (unsigned long)sz[s].h,
				       l ? " + 4 KiB" : "        ", best == ~0ull ? -1.0 : ms(best),
				       (unsigned long)nbad, (nbad || best == ~0ull) ? " BAD" : "");
				failures += (nbad || best == ~0ull) ? 1 : 0;
			}
	}
	TV_VID_CTRL = 0;

	if (failures) {
		printf("TinyVCMI BLIT FAIL: %d checks\n", failures);
		return 1;
	}
	printf("TinyVCMI BLIT OK\n");
	return 0;
}
