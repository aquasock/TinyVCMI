// SPDX-License-Identifier: GPL-3.0-only
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "tinyvcmi.h"
#include "tv_card.h"

#define MS(c) ((double)(c) / (TV_CORE_HZ / 1000.0))

int main(void)
{
	struct tv_card_input in, last;
	uint64_t worst = 0, total = 0;
	int failed = 0;

	for (int i = 0; i < 100; i++) {
		uint64_t t = tv_cycles64();
		if (tv_card_input(&in) != 0)
			failed++;
		t = tv_cycles64() - t;
		total += t;
		if (t > worst)
			worst = t;
	}
	printf("INPUT: 100 requests, %d failed, mean %.2f ms, worst %.2f ms\n",
	       failed, MS(total) / 100, MS(worst));

	memset(&last, 0, sizeof last);
	int changes = 0;
	const uint64_t end = tv_cycles64() + 30ull * TV_CORE_HZ;
	while (tv_cycles64() < end) {
		uint64_t t = tv_cycles64() + (uint64_t)TV_CORE_HZ / 50;
		if (tv_card_input(&in) != 0)
			continue;
		if (in.dx || in.dy || in.wheel || in.buttons != last.buttons ||
		    in.mods != last.mods || memcmp(in.keys, last.keys, 6)) {
			if (changes++ < 60)
				printf("in: d %d,%d w %d b %u m %02x k %02x %02x %02x\n", in.dx, in.dy,
				       in.wheel, in.buttons, in.mods, in.keys[0], in.keys[1], in.keys[2]);
			last = in;
		}
		while (tv_cycles64() < t)
			;
	}
	printf("TinyVCMI INPUT probe done, %d changes\n", changes);
	return 0;
}
