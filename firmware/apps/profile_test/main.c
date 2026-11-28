// SPDX-License-Identifier: GPL-3.0-only
#include <stdint.h>
#include <stdio.h>

#include "tinyvcmi.h"
#include "tv_profile.h"

static volatile uint32_t sink;
static volatile double dsink;

__attribute__((noinline)) static void hot_a(uint64_t cycles)
{
	uint64_t end = tv_cycles64() + cycles;
	uint32_t x = 1;
	while (tv_cycles64() < end)
		for (int i = 0; i < 64; i++)
			x = x * 1103515245u + 12345u;
	sink = x;
}

__attribute__((noinline)) static void hot_b(uint64_t cycles)
{
	uint64_t end = tv_cycles64() + cycles;
	double d = 1.0;
	while (tv_cycles64() < end)
		for (int i = 0; i < 16; i++)
			d = d * 1.0000001 + 0.5 / (d + 1.0);
	dsink = d;
}

int main(void)
{
	printf("TinyVCMI PROFILE test\n");
	if (tv_profile_start(1000, 1000)) {
		printf("profiler did not start\n");
		return 1;
	}
	char buf[4096];
	for (int round = 0; round < 6; round++) {
		hot_a(TV_CORE_HZ / 1000 * 700);
		hot_b(TV_CORE_HZ / 1000 * 300);
		FILE *f = fopen("/card/data/Data/H3bitmap.lod", "rb");
		size_t n = f ? fread(buf, 1, sizeof buf, f) : 0;
		if (f)
			fclose(f);
		printf("round %d: card read %u bytes\n", round, (unsigned)n);
	}
	tv_profile_stop();
	printf("TinyVCMI PROFILE test done\n");
	return 0;
}
