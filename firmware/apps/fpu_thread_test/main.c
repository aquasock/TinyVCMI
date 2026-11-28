// SPDX-License-Identifier: GPL-3.0-only
#include <pthread.h>
#include <sched.h>
#include <stdint.h>
#include <stdio.h>

#include "tinyvcmi.h"
#include "tv_profile.h"

#define THREADS 4
#define ROUNDS 20000

static volatile int bad;

static uint32_t frcsr(void)
{
	uint32_t v;
	__asm__ volatile("frcsr %0" : "=r"(v));
	return v;
}

static void *worker(void *arg)
{
	int id = (int)(intptr_t)arg;
	uint32_t mode = (uint32_t)id;		/* RNE, RTZ, RDN, RUP */
	__asm__ volatile("fsrm %0" :: "r"(mode));
	uint32_t after_fsrm = frcsr();
	register double keep __asm__("fs3") = 1.0 + id;	/* a callee-saved FP register */
	double acc = 0.0;
	for (int r = 0; r < ROUNDS && !bad; r++) {
		for (int i = 0; i < 50; i++)
			acc = acc * 0.999999 + (double)i / (keep + 3.0);
		uint32_t before = frcsr();
		uint32_t *ctx = (uint32_t *)(uintptr_t)pthread_self();
		sched_yield();
		uint32_t f = frcsr();
		if (r == 0)
			printf("thread %d: after fsrm %08lx, before yield %08lx, after %08lx, saved ctx[38] %08lx, ctx %p\n",
			       id, (unsigned long)after_fsrm, (unsigned long)before, (unsigned long)f,
			       (unsigned long)ctx[38], (void *)ctx);
		if (((f >> 5) & 7) != mode) {
			printf("thread %d round %d: fcsr %08lx, rounding mode %lu, expected %lu\n", id, r,
			       (unsigned long)f, (unsigned long)((f >> 5) & 7), (unsigned long)mode);
			bad = 1;
		}
		if (keep != 1.0 + id) {
			printf("thread %d round %d: fs3 changed\n", id, r);
			bad = 1;
		}
		__asm__ volatile("" : "+f"(keep));
	}
	return (void *)(intptr_t)(acc > 0);
}

int main(void)
{
	printf("TinyVCMI FPU thread test\n");
#ifndef NO_PROFILE
#define NO_PROFILE 0
#endif
	if (!NO_PROFILE && tv_profile_start(10000, 200)) {
		printf("profiler did not start\n");
		return 1;
	}
	pthread_t t[THREADS];
	for (int i = 0; i < THREADS; i++)
		pthread_create(&t[i], NULL, worker, (void *)(intptr_t)i);
	for (int i = 0; i < THREADS; i++)
		pthread_join(t[i], NULL);
	if (!NO_PROFILE)
		tv_profile_stop();
	printf("TinyVCMI FPU THREADS %s\n", bad ? "BAD" : "OK");
	return bad;
}
