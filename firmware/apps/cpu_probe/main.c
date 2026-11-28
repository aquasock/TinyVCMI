// SPDX-License-Identifier: GPL-3.0-only
//
// cpu_probe: the A25's FPU, machine timer interrupt and performance
// counters, measured on the board.  See the Makefile for what each part
// asks.  Ends with "TinyVCMI CPU probe done".
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "tinyvcmi.h"

#define PLMT_BASE 0xe6000000u
#define MTIME_LO  (*(volatile uint32_t *)(PLMT_BASE + 0x0))
#define MTIME_HI  (*(volatile uint32_t *)(PLMT_BASE + 0x4))
#define MCMP_LO   (*(volatile uint32_t *)(PLMT_BASE + 0x8))
#define MCMP_HI   (*(volatile uint32_t *)(PLMT_BASE + 0xc))

#define CSRR(name) ({ uint32_t v_; __asm__ volatile("csrr %0, " #name : "=r"(v_)); v_; })
#define CSRW(name, v) __asm__ volatile("csrw " #name ", %0" :: "r"(v) : "memory")
#define CSRS(name, v) __asm__ volatile("csrs " #name ", %0" :: "r"(v) : "memory")
#define CSRC(name, v) __asm__ volatile("csrc " #name ", %0" :: "r"(v) : "memory")

double k_axpy_soft(const double *, double *, int, double), k_axpy_hw(const double *, double *, int, double);
double k_div_soft(int), k_div_hw(int);
float k_float_soft(int), k_float_hw(int);
double k_conv_soft(int), k_conv_hw(int);
double k_sqrt_soft(int), k_sqrt_hw(int);

void probe_trap(void);
extern volatile uint32_t probe_ticks, probe_nrecorded, probe_nsamples, probe_period;
uint32_t probe_samples[4096];

static uint64_t mtime(void)
{
	uint32_t hi, lo;
	do {
		hi = MTIME_HI;
		lo = MTIME_LO;
	} while (hi != MTIME_HI);
	return ((uint64_t)hi << 32) | lo;
}

static void wait_cycles(uint64_t n)
{
	uint64_t end = tv_cycles64() + n;
	while (tv_cycles64() < end)
		;
}

static int same(double a, double b)
{
	return memcmp(&a, &b, sizeof a) == 0;
}

/* ---------------------------------------------------------------- FPU */

static double xs[4096], ys_soft[4096], ys_hw[4096];

static void fpu(void)
{
	uint32_t misa = CSRR(misa);
	printf("misa %08lx: F %d D %d\n", (unsigned long)misa, (int)(misa >> 5) & 1, (int)(misa >> 3) & 1);
	CSRS(mstatus, 1u << 13);	/* FS = Initial: FP instructions allowed */
	printf("mstatus %08lx after FS=1, FS reads %lu\n", (unsigned long)CSRR(mstatus),
	       (unsigned long)((CSRR(mstatus) >> 13) & 3));
	for (int i = 0; i < 4096; i++) {
		xs[i] = (double)(i % 97) * 0.37 - 11.0;
		ys_soft[i] = ys_hw[i] = (double)(i % 13) * 1.1;
	}
	struct { const char *name; double soft, hw; uint64_t cs, ch; } r[5];
	uint64_t t;
#define RUN(idx, nm, call_soft, call_hw) do { \
		r[idx].name = nm; \
		t = tv_cycles64(); r[idx].soft = (call_soft); r[idx].cs = tv_cycles64() - t; \
		t = tv_cycles64(); r[idx].hw = (call_hw); r[idx].ch = tv_cycles64() - t; } while (0)
	RUN(0, "axpy  4096x16", ({ double s = 0; for (int k = 0; k < 16; k++) s += k_axpy_soft(xs, ys_soft, 4096, 1.0001); s; }),
	    ({ double s = 0; for (int k = 0; k < 16; k++) s += k_axpy_hw(xs, ys_hw, 4096, 1.0001); s; }));
	RUN(1, "div   65536", k_div_soft(65536), k_div_hw(65536));
	RUN(2, "float 65536", (double)k_float_soft(65536), (double)k_float_hw(65536));
	RUN(3, "conv  65536", k_conv_soft(65536), k_conv_hw(65536));
	RUN(4, "sqrt  65536", k_sqrt_soft(65536), k_sqrt_hw(65536));
	int wrong = 0;
	for (int i = 0; i < 5; i++) {
		int ok = same(r[i].soft, r[i].hw);
		wrong += !ok;
		printf("  %s: soft %10llu cycles, hw %9llu cycles, %5.1fx, results %s\n", r[i].name,
		       (unsigned long long)r[i].cs, (unsigned long long)r[i].ch,
		       (double)r[i].cs / (double)r[i].ch, ok ? "equal" : "DIFFERENT");
	}
	printf("FPU: %s\n", wrong ? "RESULTS DIFFER" : "hardware results equal soft-float's");
}

/* --------------------------------------------------------- machine timer */

static volatile uint32_t sink;

__attribute__((noinline, aligned(64))) static void spin_work(uint64_t cycles)
{
	uint64_t end = tv_cycles64() + cycles;
	uint32_t x = 1;
	while (tv_cycles64() < end)
		for (int i = 0; i < 64; i++)
			x = x * 1103515245u + 12345u;
	sink = x;
}
__attribute__((noinline)) static void spin_work_end(void) { sink = 0; }

static void timer(void)
{
	uint64_t t0 = mtime(), c0 = tv_cycles64();
	wait_cycles(TV_CORE_HZ / 10);
	uint64_t t1 = mtime(), c1 = tv_cycles64();
	double hz = (double)(t1 - t0) * (double)TV_CORE_HZ / (double)(c1 - c0);
	printf("PLMT mtime %llu -> %llu over %llu cycles: %.0f Hz\n", (unsigned long long)t0,
	       (unsigned long long)t1, (unsigned long long)(c1 - c0), hz);
	if (t1 == t0) {
		printf("PLMT: mtime does not count; no timer interrupt\n");
		return;
	}
	uint32_t rate = (uint32_t)(hz / 1000.0 + 0.5);	/* 1 kHz */
	uint32_t old_mtvec = CSRR(mtvec);
	probe_period = rate;
	probe_nsamples = 4096;
	probe_ticks = probe_nrecorded = 0;

	uint64_t base_c = tv_cycles64();
	spin_work(TV_CORE_HZ / 2);
	uint64_t base = tv_cycles64() - base_c;

	CSRW(mtvec, (uint32_t)(uintptr_t)probe_trap);
	uint64_t first = mtime() + rate;
	MCMP_HI = 0xffffffffu;
	MCMP_LO = (uint32_t)first;
	MCMP_HI = (uint32_t)(first >> 32);
	CSRS(mie, 1u << 7);		/* MTIE */
	CSRS(mstatus, 1u << 3);		/* MIE */
	uint64_t c = tv_cycles64();
	spin_work(TV_CORE_HZ / 2);
	uint64_t with = tv_cycles64() - c;
	CSRC(mstatus, 1u << 3);
	CSRC(mie, 1u << 7);
	MCMP_HI = 0xffffffffu;
	CSRW(mtvec, old_mtvec);

	uint32_t inside = 0, lo = 0xffffffffu, hi = 0;
	uintptr_t a = (uintptr_t)spin_work, b = (uintptr_t)spin_work_end;
	for (uint32_t i = 0; i < probe_nrecorded; i++) {
		uint32_t p = probe_samples[i];
		inside += p >= a && p < b;
		lo = p < lo ? p : lo;
		hi = p > hi ? p : hi;
	}
	printf("timer interrupt at 1 kHz for 0.5 s: %lu ticks (expect about 500), %lu samples, %lu inside spin_work [%08lx,%08lx), mepc %08lx..%08lx\n",
	       (unsigned long)probe_ticks, (unsigned long)probe_nrecorded, (unsigned long)inside,
	       (unsigned long)a, (unsigned long)b, (unsigned long)lo, (unsigned long)hi);
	if (probe_ticks)
		printf("interrupt cost: %llu cycles with, %llu without: %.0f cycles a tick\n",
		       (unsigned long long)with, (unsigned long long)base,
		       ((double)with - (double)base) / (double)probe_ticks);
	printf("TIMER: %s\n", probe_ticks > 400 && probe_ticks < 600 && inside == probe_nrecorded
	       ? "interrupts taken at the set rate, samples in the interrupted code" : "NOT AS EXPECTED");
}

/* --------------------------------------------------- performance counters */

static uint8_t stream[4u << 20];

static void w_stream(void)
{
	uint32_t s = 0;
	for (uint32_t i = 0; i < sizeof stream; i += 32)
		s += stream[i];
	sink = s;
}

static void w_alu(void)
{
	uint32_t x = 7;
	for (int i = 0; i < 1 << 20; i++)
		x = x * 3 + (x >> 7);
	sink = x;
}

#define HPM3_EVENT 0x323
#define HPM3_COUNT 0xb03

static uint32_t count_event(uint32_t code, void (*w)(void))
{
	__asm__ volatile("csrw 0x323, %0" :: "r"(code));
	__asm__ volatile("csrw 0xb03, zero");
	w();
	uint32_t v;
	__asm__ volatile("csrr %0, 0xb03" : "=r"(v));
	__asm__ volatile("csrw 0x323, zero");
	return v;
}

static void hpm(void)
{
	printf("mcountinhibit %08lx\n", (unsigned long)CSRR(0x320));
	uint32_t i0 = CSRR(minstret), c0 = CSRR(mcycle);
	w_alu();
	uint32_t i1 = CSRR(minstret), c1 = CSRR(mcycle);
	printf("minstret: ALU loop %lu instructions in %lu cycles\n", (unsigned long)(i1 - i0),
	       (unsigned long)(c1 - c0));
	printf("mhpmevent3 sweep (code: streaming read 131072 lines / ALU loop):\n");
	int shown = 0;
	for (uint32_t type = 0; type < 4; type++)
		for (uint32_t sel = 0; sel < 32; sel++) {
			uint32_t code = (sel << 4) | type;
			uint32_t s = count_event(code, w_stream), a = count_event(code, w_alu);
			if (s || a) {
				printf("  %03lx: %10lu %10lu\n", (unsigned long)code, (unsigned long)s, (unsigned long)a);
				shown++;
			}
		}
	printf("HPM: %d codes count something\n", shown);
}

/* ---------------------------------------------------- load-to-CSR pairs */

uint32_t pair_lw_fscsr(const uint32_t *), pair_lw_nop_fscsr(const uint32_t *);
uint32_t pair_lw_fsrm(const uint32_t *), pair_lw_fsflags(const uint32_t *);
uint32_t pair_lw_mscratch(const uint32_t *);
static uint32_t words[64] __attribute__((aligned(64)));

static void pairs(void)
{
	static const struct { const char *name; uint32_t (*fn)(const uint32_t *); uint32_t mask; } p[] = {
		{"lw; fscsr", pair_lw_fscsr, 0xff},
		{"lw; nop; fscsr", pair_lw_nop_fscsr, 0xff},
		{"lw; fsrm", pair_lw_fsrm, 0x7},
		{"lw; fsflags", pair_lw_fsflags, 0x1f},
		{"lw; csrw mscratch", pair_lw_mscratch, 0xffffffff},
	};
	for (unsigned k = 0; k < sizeof p / sizeof p[0]; k++) {
		int wrong_hot = 0, wrong_cold = 0;
		uint32_t first_bad = 0, first_want = 0;
		for (int i = 0; i < 1000; i++) {
			uint32_t want = (uint32_t)(i * 37 + 1) & p[k].mask;
			if (p[k].mask == 0x7)
				want = (uint32_t)i % 5;	/* valid rounding modes only */
			if (p[k].mask == 0xff)
				want = ((uint32_t)i % 5) << 5 | ((uint32_t)i & 0x1f);
			uint32_t *w = &words[(i * 8) % 64];
			*w = want;
			int cold = i & 1;
			if (cold)
				w_stream();	/* evicts the line */
			uint32_t got = p[k].fn(w) & p[k].mask;
			if (got != want) {
				if (!wrong_hot && !wrong_cold) {
					first_bad = got;
					first_want = want;
				}
				*(cold ? &wrong_cold : &wrong_hot) += 1;
			}
		}
		printf("  %-22s wrong %3d of 500 hot, %3d of 500 cold%s", p[k].name, wrong_hot, wrong_cold,
		       wrong_hot || wrong_cold ? "" : "\n");
		if (wrong_hot || wrong_cold)
			printf(", first %08lx for %08lx\n", (unsigned long)first_bad, (unsigned long)first_want);
	}
	__asm__ volatile(".option push\n.option arch, +f\nfscsr zero\n.option pop");
}

uint32_t wr_plain(const uint32_t *), wr_after_read(const uint32_t *), wr_after_fmv(const uint32_t *);
uint32_t wr_after_fadd(const uint32_t *), wr_after_fence(const uint32_t *);

static void writes(void)
{
	static const struct { const char *name; uint32_t (*fn)(const uint32_t *); } w[] = {
		{"fscsr", wr_plain},
		{"frcsr; fscsr", wr_after_read},
		{"fmv.w.x; fscsr", wr_after_fmv},
		{"fadd; fscsr", wr_after_fadd},
		{"fence; fscsr", wr_after_fence},
	};
	for (unsigned k = 0; k < sizeof w / sizeof w[0]; k++) {
		int bad_now = 0, bad_later = 0;
		for (int i = 0; i < 1000; i++) {
			uint32_t want = ((uint32_t)i % 5) << 5 | ((uint32_t)(i * 7) & 0x1f);
			words[0] = want;
			uint32_t r = w[k].fn(words);
			bad_now += (r & 0xff) != want;
			bad_later += ((r >> 8) & 0xff) != want;
		}
		printf("  %-16s read at once wrong %4d of 1000, read later wrong %4d of 1000\n", w[k].name,
		       bad_now, bad_later);
	}
	__asm__ volatile(".option push\n.option arch, +f\nfscsr zero\n.option pop");
}

/* --------------------------------- load-to-FP-CSR variants, by effect */

uint32_t lsv0(const uint32_t *, uint32_t, const float *);
uint32_t lsv1(const uint32_t *, uint32_t, const float *);
uint32_t lsv2(const uint32_t *, uint32_t, const float *);
uint32_t lsv3(const uint32_t *, uint32_t, const float *);
uint32_t lsv4(const uint32_t *, uint32_t, const float *);
uint32_t lsv5(const uint32_t *, uint32_t, const float *);
uint32_t lsv6(const uint32_t *, uint32_t, const float *);
uint32_t lsv7(const uint32_t *, uint32_t, const float *);
uint32_t lsv8(const uint32_t *, uint32_t, const float *);
uint32_t lsv9(const uint32_t *, uint32_t, const float *);

static void variants(void)
{
	static const float half5 = 2.5f;
	static const struct { const char *name; uint32_t (*fn)(const uint32_t *, uint32_t, const float *); } v[] = {
		{"lw; fscsr", lsv0},
		{"lw; nop; fscsr", lsv1},
		{"lw; 4 nops; fscsr", lsv2},
		{"lw; 12 nops; fscsr", lsv3},
		{"lw; addi; fscsr", lsv4},
		{"lw; mv t1; fscsr t1", lsv5},
		{"lw; fsrm", lsv6},
		{"lw; fsflags", lsv7},
		{"arg; fscsr", lsv8},
		{"lw; fld; fscsr", lsv9},
	};
	for (unsigned k = 0; k < sizeof v / sizeof v[0]; k++) {
		int bad_read = 0, bad_round = 0, flags_only = v[k].fn == lsv7;
		for (int i = 0; i < 1000; i++) {
			uint32_t mode = (i & 1) ? 3u : 0u;
			uint32_t want = mode << 5 | ((uint32_t)i & 0x1f);
			uint32_t *w = &words[(i * 8) % 56];
			*w = want;
			if (flags_only) /* fsflags keeps frm: start it at RNE */
				__asm__ volatile(".option push\n.option arch, +f\nfsrmi 0\n.option pop");
			uint32_t r = v[k].fn(w, want, &half5);
			uint32_t expect = flags_only ? (want & 0x1f) : want;
			if (v[k].fn == lsv6) expect = (r & 0x1f) | mode << 5;	/* fsrm: frm only */
			bad_read += (r & 0xff) != expect;
			int round_mode = flags_only ? 0 : (int)mode;
			bad_round += (int)(r >> 8) != (round_mode == 3 ? 3 : 2);
		}
		printf("  %-20s fcsr wrong %4d of 1000, rounding wrong %4d of 1000\n", v[k].name, bad_read, bad_round);
	}
	__asm__ volatile(".option push\n.option arch, +f\nfscsr zero\n.option pop");
}

int main(void)
{
	printf("TinyVCMI CPU probe\n");
	fflush(stdout);
	fpu();
	timer();
	hpm();
	printf("load-to-CSR pairs:\n");
	pairs();
	printf("fcsr writes, at once and later:\n");
	writes();
	printf("load-to-FP-CSR variants, by effect:\n");
	variants();
	printf("TinyVCMI CPU probe done\n");
	return 0;
}
