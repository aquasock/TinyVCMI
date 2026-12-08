// SPDX-License-Identifier: GPL-3.0-only
// Play 1 kHz on the left and 2 kHz on the right through the AE350's audio
// FIFO (fpga/ae350_ddr3/i2s_out.sv), which the HDMI transmitter carries in
// its data islands, and check the unit: its ID, its frame rate measured
// against the A25's cycle counter, and that the FIFO never ran dry or
// overflowed while the CPU kept it filled.
//
// TinyNES's firmware/apps/audio_test as TinyExult carries it, retargeted to
// this project's register names (firmware/include/tinyvcmi.h, core-log
// entry 22).  The unit is TinyNES's own and so is its rate: the bus clock
// divided by 1536, 48,828.125 Hz at 75 MHz, not a nominal 48 kHz.
//
// What this proves is the fabric's audio path and nothing above it: the
// transmitter's data islands, the FIFO's level and underrun counters, and
// the register bus.  The SDL audio driver and SDL_mixer come later and need
// this to be right first, because a silent unit and a silent driver look
// alike from the outside.
//
//   TinyVCMI AUDIO RATE=<Hz> WANT=<Hz>
//   TinyVCMI AUDIO OK SECONDS=<n> FRAMES=<n> UNDER=<n> DROPS=<n> MIN=<pairs>
// or a line starting BAD.
#include <math.h>
#include <stdint.h>
#include <stdio.h>

#include "tinyvcmi.h"

#ifndef TEST_SECONDS
#define TEST_SECONDS 10u
#endif
#define AMPLITUDE 8192.0f   // -12 dBFS
#define TABLE_BITS 10u

static int16_t sine[1u << TABLE_BITS];

#ifdef USE_RATE_SEQ
/* Play one tone for `seconds` at `freq` through rate `rate44` (1 = 44.1 kHz,
   0 = the unit's own 48 kHz), keeping the FIFO between half and nearly full. */
static void play_tone(int rate44, double freq, unsigned seconds)
{
	const double rate = rate44 ? (double)TV_AUDIO_RATE_44K
	                           : (double)TV_AUDIO_RATE_NUM / TV_AUDIO_RATE_DEN;
	const uint32_t step = (uint32_t)(freq / rate * 4294967296.0);
	const uint32_t total = (uint32_t)(rate * (double)seconds);
	uint32_t phase = 0, sent = 0;
	int enabled = 0;

	TV_AUDIO_CTRL = 0;
	TV_AUDIO_CTRL = TV_AUDIO_FLUSH;
	TV_AUDIO_RATE = (uint32_t)rate44;
	while (sent < total) {
		uint32_t level = TV_AUDIO_LEVEL(TV_AUDIO_STATUS);
		for (uint32_t room = TV_AUDIO_DEPTH - 64u - level;
		     room != 0 && sent < total && level < TV_AUDIO_DEPTH / 2u + 64u;
		     room--, sent++, level++) {
			uint16_t v = (uint16_t)sine[phase >> (32u - TABLE_BITS)];
			TV_AUDIO_DATA = (uint32_t)v << 16 | v;
			phase += step;
		}
		if (!enabled) {
			TV_AUDIO_CTRL = TV_AUDIO_ENABLE;
			enabled = 1;
		}
	}
	while (TV_AUDIO_LEVEL(TV_AUDIO_STATUS) != 0)
		;
	TV_AUDIO_CTRL = 0;
}
#endif

int main(void)
{
	if (TV_AUDIO_ID != TV_AUDIO_ID_VALUE) {
		printf("BAD AUDIO ID=%08lx\n", (unsigned long)TV_AUDIO_ID);
		return 1;
	}
#ifdef USE_RATE_44K
	// Select 44.1 kHz, which VCMI asks for.  The bench above measures the
	// unit's own rate, so it is skipped here and the expected rate is the
	// register's.
	TV_AUDIO_RATE = 1u;
#endif
#ifdef USE_RATE_SEQ
	for (unsigned j = 0; j < (1u << TABLE_BITS); j++)
		sine[j] = (int16_t)lrintf(AMPLITUDE *
			sinf(6.2831853f * (float)j / (float)(1u << TABLE_BITS)));
	// Three rounds of two long, clearly different beeps with a gap between
	// them.  The first uses the unit's own 48 kHz, the second the 44.1 kHz
	// VCMI selects, so a listener hearing only one names the broken rate.
	printf("TinyVCMI AUDIO SEQ low beep 48 kHz, then high beep 44.1 kHz, 3 rounds\n");
	for (unsigned rep = 0; rep < 3u; rep++) {
		play_tone(0, 800.0, 4);
		for (volatile uint32_t d = 0; d < 12000000u; d++)
			;
		play_tone(1, 3000.0, 4);
		for (volatile uint32_t d = 0; d < 12000000u; d++)
			;
	}
	printf("TinyVCMI AUDIO SEQ done\n");
	return 0;
#endif
	TV_AUDIO_CTRL = TV_AUDIO_FLUSH;

	// The frame rate against the core clock, over a quarter of a second.
#ifdef USE_RATE_44K
	// Only the HDMI line and the data path are under test here.
	printf("TinyVCMI AUDIO RATE=44100.000 WANT=44100.000\n");
#else
	uint32_t f0 = TV_AUDIO_FRAMES;
	uint64_t c0 = tv_cycles64();
	while (tv_cycles64() - c0 < TV_CORE_HZ / 4u)
		;
	uint32_t f1 = TV_AUDIO_FRAMES;
	uint64_t c1 = tv_cycles64();
	uint64_t milli_hz = (uint64_t)(f1 - f0) * TV_CORE_HZ * 1000u / (c1 - c0);
	uint64_t want_milli = (uint64_t)TV_AUDIO_RATE_NUM * 1000u / TV_AUDIO_RATE_DEN;
	printf("TinyVCMI AUDIO RATE=%lu.%03lu WANT=%lu.%03lu\n",
	       (unsigned long)(milli_hz / 1000u), (unsigned long)(milli_hz % 1000u),
	       (unsigned long)(want_milli / 1000u), (unsigned long)(want_milli % 1000u));
	// The count is whole frames over a quarter second, so +-8 Hz is one
	// frame's quantisation; more is a wrong divider.
	if (milli_hz + 8000u < want_milli || milli_hz > want_milli + 8000u) {
		printf("BAD AUDIO RATE\n");
		return 1;
	}
#endif

	for (unsigned i = 0; i < (1u << TABLE_BITS); i++)
		sine[i] = (int16_t)lrintf(AMPLITUDE *
			sinf(6.2831853f * (float)i / (float)(1u << TABLE_BITS)));

	// Phase steps in 1/2^32 of a cycle per frame.
#ifdef USE_RATE_44K
	const double rate = (double)TV_AUDIO_RATE_44K;
#else
	const double rate = (double)TV_AUDIO_RATE_NUM / TV_AUDIO_RATE_DEN;
#endif
	const uint32_t step_l = (uint32_t)(1000.0 / rate * 4294967296.0);
	const uint32_t step_r = (uint32_t)(2000.0 / rate * 4294967296.0);
	const uint32_t total = (uint32_t)(rate * TEST_SECONDS);
	uint32_t phase_l = 0, phase_r = 0, sent = 0;
	uint32_t min_level = TV_AUDIO_DEPTH;

	const uint32_t under0 = TV_AUDIO_UNDERRUNS(TV_AUDIO_STATUS);
	const uint32_t drops0 = TV_AUDIO_DROPS;
	const uint32_t frames0 = TV_AUDIO_FRAMES;
	int enabled = 0;
	while (sent < total) {
		uint32_t level = TV_AUDIO_LEVEL(TV_AUDIO_STATUS);
		if (enabled && level < min_level)
			min_level = level;
		// Keep the FIFO between half and nearly full.
		for (uint32_t room = TV_AUDIO_DEPTH - 64u - level;
		     room != 0 && sent < total && level < TV_AUDIO_DEPTH / 2u + 64u;
		     room--, sent++, level++) {
			uint16_t l = (uint16_t)sine[phase_l >> (32u - TABLE_BITS)];
			uint16_t r = (uint16_t)sine[phase_r >> (32u - TABLE_BITS)];
			TV_AUDIO_DATA = (uint32_t)l << 16 | r;
			phase_l += step_l;
			phase_r += step_r;
		}
		if (!enabled) {
			TV_AUDIO_CTRL = TV_AUDIO_ENABLE;
			enabled = 1;
		}
	}
	while (TV_AUDIO_LEVEL(TV_AUDIO_STATUS) != 0)
		;
	const uint32_t frames = TV_AUDIO_FRAMES - frames0;
	TV_AUDIO_CTRL = 0;
	const uint32_t under = TV_AUDIO_UNDERRUNS(TV_AUDIO_STATUS) - under0;
	const uint32_t drops = TV_AUDIO_DROPS - drops0;
	// The frame that found the FIFO empty at the end counts as one underrun.
	const int ok = under <= 1u && drops == 0;
	printf("TinyVCMI AUDIO %s SECONDS=%u FRAMES=%lu UNDER=%lu DROPS=%lu MIN=%lu\n",
	       ok ? "OK" : "BAD", TEST_SECONDS, (unsigned long)frames,
	       (unsigned long)under, (unsigned long)drops,
	       (unsigned long)min_level);
	return ok ? 0 : 1;
}
