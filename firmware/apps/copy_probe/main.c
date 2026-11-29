// SPDX-License-Identifier: GPL-3.0-only
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tinyvcmi.h"

#define FRAME (TV_VID_FRAME_BYTES)

static double ms(uint64_t c) { return (double)c / (TV_CORE_HZ / 1000.0); }

int main(void)
{
	uint8_t *heap = malloc(FRAME);
	uint8_t *page0 = (uint8_t *)TV_VIDEO_BASE, *page1 = page0 + (4u << 20);
	if (!heap) {
		printf("no heap\n");
		return 1;
	}
	memset(heap, 0x5a, FRAME);
	for (int round = 0; round < 3; round++) {
		uint64_t t = tv_cycles64();
		memset(page0, round, FRAME);
		uint64_t fill = tv_cycles64() - t;
		t = tv_cycles64();
		memcpy(page1, heap, FRAME);
		uint64_t from_heap = tv_cycles64() - t;
		t = tv_cycles64();
		memcpy(page0, page1, FRAME);
		uint64_t page_to_page = tv_cycles64() - t;
		t = tv_cycles64();
		tv_dcache_wbinval();
		uint64_t wb = tv_cycles64() - t;
		printf("round %d: fill %.1f ms, copy heap->page %.1f ms, page->page %.1f ms, write-back %.2f ms\n",
		       round, ms(fill), ms(from_heap), ms(page_to_page), ms(wb));
	}
	printf("TinyVCMI COPY probe done\n");
	return 0;
}
