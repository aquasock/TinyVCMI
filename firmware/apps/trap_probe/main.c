// SPDX-License-Identifier: GPL-3.0-only
#include <stdio.h>

int main(void)
{
	printf("TinyVCMI TRAP probe: ebreak next\n");
	fflush(stdout);
	__asm__ volatile("ebreak");
	printf("TinyVCMI TRAP probe: ebreak returned\n");
	return 0;
}
