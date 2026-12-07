/* SPDX-License-Identifier: Zlib
 *
 * SDL audio driver for TinyVCMI.  Licensed under the zlib licence, as SDL2
 * is; see THIRD_PARTY.md.
 *
 * Stereo 16-bit PCM into the AE350's audio FIFO at 0xe8030000
 * (fpga/ae350_ddr3/i2s_out.sv), which the HDMI transmitter carries in its
 * data islands (AUDIO-001).  The unit takes one pair every 1536 bus clocks,
 * 75 MHz / 1536 = 48,828.125 Hz, so that is the device rate and SDL's own
 * resampler converts whatever rate the program asked for.
 *
 * This port has no preemption (AE350-005) and SDL's thread layer is
 * disabled, so the driver runs its own thread on the runtime's cooperative
 * pthreads and takes over the job SDL_RunAudio does for a normal backend:
 * call the program's callback under the mixer lock, push the result through
 * the device's AudioStream, and hand each device-sized buffer to the FIFO.
 * The loop is SDL's, kept close to src/audio/SDL_audio.c so its behaviour
 * matches a normal backend; what it does not do is CreateThread, which is
 * why impl.ProvidesOwnCallbackThread is set.
 *
 * Pacing is the hardware's.  The unit drains the FIFO at exactly the sample
 * rate, so WaitDevice blocks until the FIFO has room for one buffer and the
 * loop then runs at the device's rate.  Blocking there is a poll and a
 * yield, never a spin, so a program that is drawing a frame or reading the
 * card gets the A25 back between polls; that is also why the FIFO is only
 * half full in steady state and why UNDER in STATUS is the number to watch
 * if the picture stutters.
 *
 * Samples are written as {left, right} 32-bit words, two's complement, which
 * is the register the unit expects.
 */
#include "SDL_internal.h"

#ifdef SDL_AUDIO_DRIVER_TINYVCMI

/* newlib declares the pthread functions only when _POSIX_THREADS is set
 * (tools/build_toolchain_threads.sh puts these in the threaded sysroot for
 * the runtime and for programs built through rt.mk, but SDL is built against
 * the plain xPack toolchain).  firmware/rt/pthread.c implements them on the
 * AE350, cooperatively, so the declarations match the implementation here. */
#ifndef _POSIX_THREADS
#define _POSIX_THREADS 1
#endif
#ifndef _UNIX98_THREAD_MUTEX_ATTRIBUTES
#define _UNIX98_THREAD_MUTEX_ATTRIBUTES 1
#endif

#include "SDL_audio.h"
#include "audio/SDL_audio_c.h"
#include "audio/SDL_sysaudio.h"
#include "timer/SDL_timer_c.h"

#include <tinyvcmi.h>

#include <errno.h>
#include <pthread.h>
#include <string.h>
#include <unistd.h>

/* The runtime's cooperative threads (firmware/rt/pthread.c) are linked only
 * by a program built with RT_THREADS=1.  The driver needs them -- it runs
 * SDL's callback on a thread of its own -- but it must not force every
 * SDL-linking program to carry them, so each reference is weak and OpenDevice
 * fails cleanly when they are absent. */
extern int pthread_create(pthread_t *, const pthread_attr_t *,
                          void *(*)(void *), void *) __attribute__((weak));
extern int pthread_join(pthread_t, void **) __attribute__((weak));
extern int pthread_attr_init(pthread_attr_t *) __attribute__((weak));
extern int pthread_attr_destroy(pthread_attr_t *) __attribute__((weak));
extern int pthread_attr_setstacksize(pthread_attr_t *, size_t) __attribute__((weak));
extern int usleep(useconds_t) __attribute__((weak));

/* One buffer's worth of frames the unit is asked to hold; at 48,828 Hz this
 * is about 21 ms, and the FIFO holds 2048 pairs, so a few buffers are in
 * flight at once. */
#define TINYVCMI_AUDIO_SAMPLES 1024

/* How long WaitDevice sleeps between polls of the FIFO level.  The unit's
 * FIFO drains in real time, so this bounds how finely the thread notices
 * room; it is also the longest the thread holds the CPU during a wait.  The
 * runtime's usleep yields between polls (firmware/rt/pthread.c), so a short
 * poll costs the other threads nothing, and it has to be short: at 48,828 Hz
 * one frame is 20.5 us, so 1000 us of slop is 49 frames, which is most of
 * the room a 1024-frame buffer leaves.  A first build at 1000 us underran
 * seven times in ten seconds. */
#define TINYVCMI_AUDIO_POLL_US 100

struct SDL_PrivateAudioData
{
    Uint8 *buf;             /* the device's buffer, spec.size bytes */
    pthread_t thread;
    int thread_started;
    int started;            /* the unit is enabled; set on the first buffer */
    volatile int shutdown;  /* set by CloseDevice */
    Uint32 underruns;       /* last value read, for the diagnostic line */
};

/* Frames the FIFO holds, as STATUS reports it. */
static Uint32 tinyvcmi_level(void)
{
    return TV_AUDIO_LEVEL(TV_AUDIO_STATUS);
}

/* Wait until the FIFO has room for one more buffer, or the device is
 * shutting down.  Polls and yields; never spins. */
static void tinyvcmi_wait_for_room(SDL_AudioDevice *device)
{
    const Uint32 need = device->spec.size / 4u;   /* frames in one buffer */
    while (!device->hidden->shutdown) {
        if (TV_AUDIO_DEPTH - tinyvcmi_level() >= need) {
            return;
        }
        usleep(TINYVCMI_AUDIO_POLL_US);
    }
}

/* The device's play half: hand one buffer of S16 stereo pairs to the FIFO.
 * A pair whose write the FIFO refuses would be lost, which is what WaitDevice
 * exists to prevent. */
static void TINYVCMIAUDIO_PlayDevice(SDL_AudioDevice *device)
{
    const Uint8 *p = device->hidden->buf;
    const Uint32 pairs = device->spec.size / 4u;
    Uint32 i;

    for (i = 0; i < pairs; i++) {
        /* little-endian S16 stereo, as SDL's AUDIO_S16LSB: left then right */
        Uint16 l = (Uint16)(p[4 * i + 0] | (p[4 * i + 1] << 8));
        Uint16 r = (Uint16)(p[4 * i + 2] | (p[4 * i + 3] << 8));
        TV_AUDIO_DATA = ((Uint32)l << 16) | r;
    }

    /* First buffer written: now let the unit drain it.  From here WaitDevice
     * keeps the FIFO fed, so a frame due with it empty is a real underrun. */
    if (!device->hidden->started) {
        device->hidden->started = 1;
        TV_AUDIO_CTRL = TV_AUDIO_ENABLE;
    }
}

static Uint8 *TINYVCMIAUDIO_GetDeviceBuf(SDL_AudioDevice *device)
{
    return device->hidden->buf;
}

static void TINYVCMIAUDIO_WaitDevice(SDL_AudioDevice *device)
{
    tinyvcmi_wait_for_room(device);
}

/* The thread, modelled on SDL_RunAudio in src/audio/SDL_audio.c. */
static void *tinyvcmi_audio_thread(void *arg)
{
    SDL_AudioDevice *device = (SDL_AudioDevice *)arg;
    void *udata = device->callbackspec.userdata;
    SDL_AudioCallback callback = device->callbackspec.callback;
    const Uint32 delay = ((Uint32)device->spec.samples * 1000u) /
                         (Uint32)device->spec.freq;

    while (!device->hidden->shutdown && !SDL_AtomicGet(&device->shutdown)) {
        Uint8 *data;
        int data_len;

        if (!device->stream && SDL_AtomicGet(&device->enabled)) {
            data = TINYVCMIAUDIO_GetDeviceBuf(device);
        } else {
            data = NULL;
        }
        if (data == NULL) {
            data = device->work_buffer;
        }

        data_len = device->callbackspec.size;

        SDL_LockMutex(device->mixer_lock);
        if (SDL_AtomicGet(&device->paused)) {
            SDL_memset(data, device->callbackspec.silence, data_len);
        } else {
            callback(udata, data, data_len);
        }
        SDL_UnlockMutex(device->mixer_lock);

        if (device->stream) {
            /* Convert and resample to the device's format and rate. */
            SDL_AudioStreamPut(device->stream, data, data_len);
            while (SDL_AudioStreamAvailable(device->stream) >= (int)device->spec.size) {
                Uint8 *out = NULL;
                int got;

                if (SDL_AtomicGet(&device->enabled)) {
                    out = TINYVCMIAUDIO_GetDeviceBuf(device);
                }
                got = SDL_AudioStreamGet(device->stream,
                                         out ? out : device->work_buffer,
                                         device->spec.size);
                if (out == NULL) {
                    SDL_Delay(delay);   /* device is not enabled: play nothing */
                } else {
                    if (got != (int)device->spec.size) {
                        SDL_memset(out, device->spec.silence, device->spec.size);
                    }
                    TINYVCMIAUDIO_PlayDevice(device);
                    TINYVCMIAUDIO_WaitDevice(device);
                }
            }
        } else if (data == device->work_buffer) {
            SDL_Delay(delay);           /* paused or disabled: keep the callback's rhythm */
        } else {
            TINYVCMIAUDIO_PlayDevice(device);
            TINYVCMIAUDIO_WaitDevice(device);
        }
    }

    return NULL;
}

static int TINYVCMIAUDIO_OpenDevice(SDL_AudioDevice *device, const char *devname)
{
    (void)devname;

    struct SDL_PrivateAudioData *hidden;
    pthread_attr_t attr;
    int rc;

    if (TV_AUDIO_ID != TV_AUDIO_ID_VALUE) {
        return SDL_SetError("TinyVCMI: no audio unit (ID %08lx)", (unsigned long)TV_AUDIO_ID);
    }
    if (!pthread_create || !pthread_join || !pthread_attr_init ||
        !pthread_attr_destroy || !pthread_attr_setstacksize) {
        return SDL_SetError("TinyVCMI: no thread layer linked (build with RT_THREADS=1)");
    }
    if (!usleep) {
        return SDL_SetError("TinyVCMI: no usleep (build with RT_THREADS=1)");
    }

    /* The rate: honour the program's request exactly when the unit can make
     * it, so SDL does no resampling at all.  The unit can run 44,100 Hz (a
     * phase accumulator, core-log entry 30) or its own 48,828.125 Hz (an
     * exact division of the bus clock).  Anything else falls back to the
     * unit's rate and SDL converts, as it did before entry 30. */
    const int wanted = device->spec.freq;
    const int rate = (wanted == (int)TV_AUDIO_RATE_44K) ? (int)TV_AUDIO_RATE_44K
                                                        : (int)TV_AUDIO_RATE_HZ;

    /* The device runs at the unit's own rate; SDL resamples for a program
     * that asked for another one.  The unit's FIFO is a stereo pair FIFO, so
     * the device is stereo S16 and nothing else. */
    device->spec.format = AUDIO_S16LSB;
    device->spec.freq = rate;
    device->spec.channels = 2;
    device->spec.samples = TINYVCMI_AUDIO_SAMPLES;
    device->spec.silence = 0;

    SDL_CalculateAudioSpec(&device->spec);

    hidden = (struct SDL_PrivateAudioData *)SDL_calloc(1, sizeof(*hidden));
    if (hidden == NULL) {
        return SDL_OutOfMemory();
    }
    device->hidden = hidden;

    hidden->buf = (Uint8 *)SDL_calloc(1, device->spec.size);
    if (hidden->buf == NULL) {
        return SDL_OutOfMemory();
    }

    /* The unit is flushed here but NOT enabled: enabling it starts the
     * 48,828 Hz drain immediately, and until the thread below has produced a
     * first buffer every frame that finds the FIFO empty counts an underrun.
     * It is enabled in PlayDevice, with the first buffer already written. */
    TV_AUDIO_RATE = (rate == (int)TV_AUDIO_RATE_44K) ? 1u : 0u;
    TV_AUDIO_CTRL = TV_AUDIO_FLUSH;

    /* A modest stack: the thread calls the program's mixing callback, which
     * is small, and the runtime's default is 8 MiB of DDR3 per thread. */
    pthread_attr_init(&attr);
    pthread_attr_setstacksize(&attr, 256u * 1024u);
    rc = pthread_create(&hidden->thread, &attr, tinyvcmi_audio_thread, device);
    pthread_attr_destroy(&attr);
    if (rc != 0) {
        TV_AUDIO_CTRL = 0;
        return SDL_SetError("TinyVCMI: audio thread: %s", strerror(rc));
    }
    hidden->thread_started = 1;

    return 0;
}

static void TINYVCMIAUDIO_CloseDevice(SDL_AudioDevice *device)
{
    if (device->hidden) {
        device->hidden->shutdown = 1;
        if (device->hidden->thread_started && pthread_join) {
            pthread_join(device->hidden->thread, NULL);
            device->hidden->thread_started = 0;
        }
        TV_AUDIO_CTRL = 0;
        SDL_free(device->hidden->buf);
        device->hidden->buf = NULL;
    }
}

static void TINYVCMIAUDIO_ThreadInit(SDL_AudioDevice *device)
{
    (void)device;
}

static SDL_bool TINYVCMIAUDIO_Init(SDL_AudioDriverImpl *impl)
{
    impl->OpenDevice = TINYVCMIAUDIO_OpenDevice;
    impl->CloseDevice = TINYVCMIAUDIO_CloseDevice;
    impl->ThreadInit = TINYVCMIAUDIO_ThreadInit;
    impl->WaitDevice = TINYVCMIAUDIO_WaitDevice;
    impl->GetDeviceBuf = TINYVCMIAUDIO_GetDeviceBuf;
    impl->PlayDevice = TINYVCMIAUDIO_PlayDevice;

    /* The driver runs the callback on its own thread; see the file header. */
    impl->ProvidesOwnCallbackThread = SDL_TRUE;

    impl->OnlyHasDefaultOutputDevice = SDL_TRUE;
    impl->OnlyHasDefaultCaptureDevice = SDL_TRUE;
    impl->HasCaptureSupport = SDL_FALSE;

    return SDL_TRUE;
}

/* demand_only is SDL_FALSE: this is the only backend, so SDL_Init(SDL_INIT_AUDIO)
 * must select it without the program naming it.  (SDL_TRUE would mean "only
 * when asked for by name", and Exult, like every normal program, does not.) */
AudioBootStrap TINYVCMI_audio_bootstrap = {
    "tinyvcmi", "TinyVCMI AE350 audio FIFO", TINYVCMIAUDIO_Init, SDL_FALSE
};

#endif /* SDL_AUDIO_DRIVER_TINYVCMI */
