/* SPDX-License-Identifier: GPL-3.0-only
 *
 * Focused request-loss probe: VCMI's STAT -> READ -> INPUT -> READ pattern,
 * with the FILE INPUT polling its SDL event pump performs between them.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "tinyvcmi.h"
#include "tv_card.h"

int main(void)
{
	uint8_t data[64];
	struct tv_card_stats before, after;
	tv_card_get_stats(&before);
	printf("TinyVCMI transport probe\n");

	for (int round = 0; round < 200; round++) {
		uint32_t size = 0;
		int kind = 0;
		if (tv_card_stat("data", &size, &kind) != 0 || kind != TV_CARD_KIND_DIR) {
			printf("STAT failed at round %d\n", round);
			return 1;
		}
		static const char *const paths[] = {
			"data/config/filesystem.json",
			"data/config/schemas/settings.json",
			"data/config/ambientSounds.json",
			"data/config/NEUTRAL.PAL",
		};
		int got = tv_card_read(paths[round & 3], 0, data, sizeof data);
		if (got < 0) {
			printf("READ failed at round %d\n", round);
			return 1;
		}
		struct tv_card_input in;
		if (tv_card_input(&in) != 0) {
			printf("INPUT failed at round %d\n", round);
			return 1;
		}
		got = tv_card_read("data/Data/H3bitmap.lod", (uint32_t)round * 64,
				   data, sizeof data);
		if (got != (int)sizeof data) {
			printf("archive READ failed at round %d\n", round);
			return 1;
		}
	}
	tv_card_get_stats(&after);
	printf("TinyVCMI transport OK: %lu requests, %lu retries\n",
	       (unsigned long)(after.requests - before.requests),
	       (unsigned long)(after.retries - before.retries));
	return 0;
}
