// SPDX-License-Identifier: GPL-3.0-only
//
// What one second of music costs the A25, through the two pieces that use the
// FPU: the bundled minimp3 decoder and SDL's resampler, which converts the
// track's rate to the device's (core-log entry 19).
//
// Mixing is not measured here: SDL_mixer mixes at the output rate with integer
// code and its cost is per output sample, not per decoded sample, so a music
// path's cost is dominated by these two.  If those fit, the mixer does.
//
// Run under ae350run, which answers card reads:
//   tools/tang_ae350run.py build/firmware/apps/mp3_bench/mp3_bench.elf
// Path defaults to /card/data/Mp3/AITheme0.mp3; MP3_PATH=... overrides.
//
// The FPU control-register check of AE350-013 is run here too: SDL's maths
// wrappers (SDL_fabs and friends) save and restore the flag register around a
// comparison, which is the shape AE350-013 warns about, so their results are
// verified rather than assumed.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "SDL.h"
#include <tinyvcmi.h>

// The decoder, exactly as SDL_mixer compiles it: one object with the
// implementation in it, integer output.
#define MINIMP3_IMPLEMENTATION
#define MINIMP3_NO_STDIO
#include "minimp3/minimp3_ex.h"

#ifndef MP3_PATH
#define MP3_PATH "/card/data/Mp3/AITheme0.mp3"
#endif

/* The rate SDL_mixer negotiates with the tinyvcmi device (48,828.125 Hz,
   the HDMI audio clock), so the resampler sees the ratio the game will. */
#define DEVICE_HZ 48828

static uint8_t *slurp(const char *path, size_t *len)
{
    FILE *f = fopen(path, "rb");
    uint8_t *buf;
    long n;

    if (!f) {
        printf("mp3_bench: cannot open %s\n", path);
        return NULL;
    }
    if (fseek(f, 0, SEEK_END) != 0 || (n = ftell(f)) <= 0 ||
        fseek(f, 0, SEEK_SET) != 0) {
        printf("mp3_bench: cannot size %s\n", path);
        fclose(f);
        return NULL;
    }
    buf = malloc((size_t)n);
    if (!buf) {
        printf("mp3_bench: no room for %ld bytes\n", n);
        fclose(f);
        return NULL;
    }
    if (fread(buf, 1, (size_t)n, f) != (size_t)n) {
        printf("mp3_bench: short read on %s\n", path);
        free(buf);
        fclose(f);
        return NULL;
    }
    fclose(f);
    *len = (size_t)n;
    return buf;
}

/* AE350-013's hazard: an fscsr, fsrm or fsflags fed by a register the compiler
   loaded just before writes the load's address.  SDL's maths wrappers compile
   to frflags/compare/fsflags, which is the same shape, so check that they
   still compute. */
static void check_sdl_maths(void)
{
    const double neg = -3.5, pos = 2.25;
    int bad = 0;

    if (SDL_fabs(neg) != 3.5) bad++;
    if (SDL_fabs(pos) != 2.25) bad++;
    if (SDL_copysign(1.0, neg) != -1.0) bad++;
    if (SDL_copysign(-1.0, pos) != 1.0) bad++;
    if (SDL_ceil(1.2) != 2.0) bad++;
    if (SDL_floor(1.8) != 1.0) bad++;
    if (SDL_sqrt(9.0) != 3.0) bad++;
    printf("mp3_bench: SDL maths %s (fabs, copysign, ceil, floor, sqrt)\n",
           bad ? "WRONG -- fp control register hazard" : "correct");
}

int main(void)
{
    size_t file_len = 0;
    uint8_t *file;
    mp3dec_t dec;
    mp3dec_file_info_t info;
    SDL_AudioStream *stream;
    uint8_t *out = NULL;
    int out_len = 0;
    uint64_t t0, t_dec, t_conv;
    double audio_s, dec_ms, conv_ms;

    check_sdl_maths();

    file = slurp(MP3_PATH, &file_len);
    if (!file)
        return 1;
    printf("mp3_bench: %s, %lu bytes\n", MP3_PATH, (unsigned long)file_len);

    memset(&info, 0, sizeof info);
    mp3dec_init(&dec);
    t0 = tv_cycles64();
    if (mp3dec_load_buf(&dec, file, file_len, &info, NULL, NULL) != 0) {
        printf("mp3_bench: minimp3 refused the file\n");
        return 1;
    }
    t_dec = tv_cycles64() - t0;
    free(file);

    if (!info.buffer || !info.samples || !info.hz || !info.channels) {
        printf("mp3_bench: decoded nothing (%lu samples, %d Hz, %d ch)\n",
               (unsigned long)info.samples, info.hz, info.channels);
        return 1;
    }
    audio_s = (double)info.samples /
              ((double)info.hz * (double)info.channels);
    dec_ms = (double)t_dec / ((double)TV_CORE_HZ / 1000.0);

    printf("mp3_bench: decoded %lu samples, %d Hz, %d ch = %.2f s of audio "
           "in %.1f ms (%.1f%% of one second of audio)\n",
           (unsigned long)info.samples, info.hz, info.channels, audio_s,
           dec_ms, 100.0 * dec_ms / (audio_s * 1000.0));

    /* The resampler, at the ratio the game uses.  SDL_NewAudioStream is the
       pre-device API and needs no audio device, which this build has none of
       (SDL_config_tinyvcmi.h sets SDL_AUDIO_DISABLED). */
    stream = SDL_NewAudioStream(AUDIO_S16SYS, (Uint8)info.channels, info.hz,
                                AUDIO_S16SYS, (Uint8)info.channels, DEVICE_HZ);
    if (!stream) {
        printf("mp3_bench: no audio stream: %s\n", SDL_GetError());
        return 1;
    }
    t0 = tv_cycles64();
    if (SDL_AudioStreamPut(stream, info.buffer,
                           (int)(info.samples * sizeof(mp3d_sample_t))) != 0) {
        printf("mp3_bench: put failed: %s\n", SDL_GetError());
        return 1;
    }
    SDL_AudioStreamFlush(stream);
    out_len = SDL_AudioStreamAvailable(stream);
    if (out_len > 0) {
        out = malloc((size_t)out_len);
        if (out)
            SDL_AudioStreamGet(stream, out, out_len);
    }
    t_conv = tv_cycles64() - t0;
    conv_ms = (double)t_conv / ((double)TV_CORE_HZ / 1000.0);

    printf("mp3_bench: resampled %d Hz -> %d Hz, %d bytes out in %.1f ms "
           "(%.1f%% of one second of audio)\n",
           info.hz, DEVICE_HZ, out_len, conv_ms,
           100.0 * conv_ms / (audio_s * 1000.0));
    printf("mp3_bench: TOTAL %.1f ms per second of music (%.1f%% of the A25), "
           "decode %.1f + resample %.1f\n",
           (dec_ms + conv_ms) / audio_s, 100.0 * (dec_ms + conv_ms) / (audio_s * 1000.0),
           dec_ms / audio_s, conv_ms / audio_s);

    free(out);
    SDL_FreeAudioStream(stream);
    free(info.buffer);
    return 0;
}
