/* SPDX-License-Identifier: GPL-3.0-only
 *
 * The SDL audio path on the AE350: does SDL_OpenAudioDevice find the
 * tinyvcmi driver, and does its callback reach the audio FIFO?
 *
 * This is the layer between `audio_test`, which writes the FIFO's registers
 * directly (AUDIO-001), and Exult, which goes through SDL.  It plays 1 kHz
 * left and 2 kHz right for TEST_SECONDS through SDL's callback API at the
 * rate SDL negotiates, and reports what SDL gave it, how many callbacks ran,
 * and the FIFO's own underrun and drop counters afterwards.
 *
 *   TinyVCMI SDL AUDIO <driver> <freq> Hz <ch> ch, <n> callbacks
 *   TinyVCMI SDL AUDIO OK UNDER=<n> DROPS=<n>
 * or a line starting BAD.
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <unistd.h>

#include <SDL.h>

#include <tinyvcmi.h>

#ifndef TEST_SECONDS
#define TEST_SECONDS 10u
#endif
#define AMPLITUDE 8192.0f
#define TABLE_BITS 10u

static int16_t sine_tab[1u << TABLE_BITS];
static uint32_t phase_l, phase_r, step_l, step_r;
static volatile uint32_t callbacks;
static int freq_negotiated = 44100;

/* SDL calls this on the driver's own thread, under the device's mixer lock. */
static void audio_cb(void *userdata, Uint8 *stream, int len)
{
	(void)userdata;
	callbacks++;
	Sint16 *out = (Sint16 *)stream;
	const int frames = len / 4;   /* two channels, 16 bits each */

	for (int i = 0; i < frames; i++) {
		out[2 * i + 0] = sine_tab[phase_l >> (32u - TABLE_BITS)];
		out[2 * i + 1] = sine_tab[phase_r >> (32u - TABLE_BITS)];
		phase_l += step_l;
		phase_r += step_r;
	}
}

int main(void)
{
	if (TV_AUDIO_ID != TV_AUDIO_ID_VALUE) {
		printf("BAD SDL AUDIO: no audio unit (ID %08lx)\n",
		       (unsigned long)TV_AUDIO_ID);
		return 1;
	}

	for (unsigned i = 0; i < (1u << TABLE_BITS); i++)
		sine_tab[i] = (int16_t)lrintf(AMPLITUDE *
			sinf(6.2831853f * (float)i / (float)(1u << TABLE_BITS)));

	if (SDL_Init(SDL_INIT_AUDIO) != 0) {
		printf("BAD SDL AUDIO: SDL_Init: %s\n", SDL_GetError());
		return 1;
	}

	SDL_AudioSpec want, have;
	SDL_zero(want);
	want.freq = 22050;
	want.format = AUDIO_S16LSB;
	want.channels = 2;
	want.samples = 1024;
	want.callback = audio_cb;

	/* SDL is asked for 22050 Hz and left free to change it, exactly as
	 * Exult's AudioMixer asks (audio/AudioMixer.cc), so this tests the
	 * resampling path Exult will take. */
	SDL_AudioDeviceID dev = SDL_OpenAudioDevice(
		NULL, 0, &want, &have, SDL_AUDIO_ALLOW_ANY_CHANGE);
	if (dev == 0) {
		printf("BAD SDL AUDIO: SDL_OpenAudioDevice: %s\n", SDL_GetError());
		return 1;
	}

	printf("TinyVCMI SDL AUDIO %s %d Hz %d ch, %d samples\n",
	       SDL_GetCurrentAudioDriver(), have.freq, have.channels, have.samples);
	freq_negotiated = have.freq;

	/* At the device's rate, whatever SDL chose. */
	const uint32_t step = (uint32_t)((1000.0 / (double)freq_negotiated) * 4294967296.0);
	step_l = step;
	step_r = (uint32_t)((2000.0 / (double)freq_negotiated) * 4294967296.0);

	const uint32_t under0 = TV_AUDIO_UNDERRUNS(TV_AUDIO_STATUS);
	const uint32_t drops0 = TV_AUDIO_DROPS;

	SDL_PauseAudioDevice(dev, 0);

	/* The audio callback runs on the driver's pthread, and this port has no
	 * preemption (AE350-005): the thread is only scheduled when this one
	 * waits, so the loop sleeps rather than spinning on the cycle counter.
	 * A spin here leaves the callback at zero and makes the fabric's stall
	 * watchdog fire, since it looks for AHB traffic. */
	const uint64_t c0 = tv_cycles64();
	while (tv_cycles64() - c0 < (uint64_t)TV_CORE_HZ * TEST_SECONDS)
		usleep(2000);
	const uint32_t cbs = callbacks;
	SDL_PauseAudioDevice(dev, 1);

	/* Let the FIFO drain so the counters are final. */
	for (int i = 0; i < 200000 && TV_AUDIO_LEVEL(TV_AUDIO_STATUS) != 0; i++)
		;

	const uint32_t under = TV_AUDIO_UNDERRUNS(TV_AUDIO_STATUS) - under0;
	const uint32_t drops = TV_AUDIO_DROPS - drops0;

	SDL_CloseAudioDevice(dev);
	SDL_Quit();

	printf("TinyVCMI SDL AUDIO callbacks=%lu\n", (unsigned long)cbs);
	if (cbs == 0) {
		printf("BAD SDL AUDIO: the callback never ran\n");
		return 1;
	}
	printf("TinyVCMI SDL AUDIO %s UNDER=%lu DROPS=%lu\n",
	       (drops == 0 && under <= 2) ? "OK" : "BAD",
	       (unsigned long)under, (unsigned long)drops);
	return (drops == 0 && under <= 2) ? 0 : 1;
}
