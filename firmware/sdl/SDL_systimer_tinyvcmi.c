/* SPDX-License-Identifier: Zlib
 *
 * SDL timer driver for TinyVCMI.  Licensed under the zlib licence, as SDL2
 * is; see THIRD_PARTY.md.
 *
 * The clock is the A25's mcycle counter at TV_CORE_HZ, which `rd_lat` and the
 * bench apps independently put at 750 MHz (a millisecond is 750,000 cycles).
 * There are no interrupts on this core in the current image (ae350_sys drives
 * GP_INT low and decodes no PLIC, AE350-005), so SDL_Delay waits on the counter
 * and SDL's own timer callbacks cannot fire: a program that waits must poll
 * SDL_GetTicks.  That is the cooperative model the port plan assumes for the
 * engine's threads.
 *
 * Ticks are MILLISECONDS, as SDL documents.  They were microseconds until
 * core-log entry 18, by dividing by TV_CORE_HZ/1000000; SDL compares ticks
 * against millisecond constants, so its 500 ms double-click window saw every
 * press as far too late and no double click ever registered, which killed
 * every double-click affordance in VCMI (TOOL-081).
 */
#include "SDL_internal.h"

#if defined(SDL_TIMER_TINYVCMI) || defined(SDL_TIMERS_DISABLED)

#include "SDL_timer.h"

#include <tinyvcmi.h>

static SDL_bool ticks_started = SDL_FALSE;

void SDL_TicksInit(void)
{
    ticks_started = SDL_TRUE;
}

void SDL_TicksQuit(void)
{
    ticks_started = SDL_FALSE;
}

/* Milliseconds, which is what SDL's contract and every caller mean.  A 60 Hz
   frame is 16 ms, so the resolution is coarser than it was in microseconds;
   SDL_GetPerformanceCounter and SDL_GetPerformanceFrequency are the pair for
   anything needing finer granularity, and they stay in cycles and Hz. */
Uint64 SDL_GetTicks64(void)
{
    if (!ticks_started) {
        SDL_TicksInit();
    }
    return tv_cycles64() / (TV_CORE_HZ / 1000u);
}

Uint64 SDL_GetPerformanceCounter(void)
{
    return tv_cycles64();
}

Uint64 SDL_GetPerformanceFrequency(void)
{
    return (Uint64)TV_CORE_HZ;
}

/* The runtime's cooperative scheduler, when the program has threads
   (firmware/rt/pthread.c).  Weak, so a program without them links and simply
   spins: nothing else could run on the ring anyway. */
extern int sched_yield(void) __attribute__((weak));

void SDL_Delay(Uint32 ms)
{
    const uint64_t until = tv_cycles64() + (uint64_t)ms * (TV_CORE_HZ / 1000u);

    if (!ticks_started) {
        SDL_TicksInit();
    }
    /* On the cycle counter, not on ticks: with milliseconds a loop on
       SDL_GetTicks64 could not wait less than a millisecond and would round
       every short delay up to the next one. */
    while (tv_cycles64() < until) {
        /* No interrupt to sleep on, and nothing preempts the A25 (AE350-005),
           so a bare spin here starves every other thread for the whole delay.
           Exult's silence was exactly this: its frame limiter called
           SDL_Delay while the audio thread waited to be scheduled at all
           (TinyExult AUDIO-003). */
        if (sched_yield) {
            sched_yield();
        }
    }
}

#endif /* SDL_TIMER_TINYVCMI */
