/* SPDX-License-Identifier: Zlib
 *
 * SDL video driver for TinyVCMI.  Licensed under the zlib licence, as SDL2
 * is; see THIRD_PARTY.md.
 *
 * 1280x720 ARGB8888 from one 4 MiB page of the DDR3 at 0x7f000000, shown by
 * the video unit at 0xe8010000 (VIDEO-003).  SDL's own software renderer
 * does all the drawing: this driver only reports the display, hands out the
 * page as the window's framebuffer, and turns UpdateWindowFramebuffer into a
 * D-cache write-back.
 *
 * The display is single-buffered on purpose.  VCMI 1.7.5 draws into one
 * screen surface that it keeps for the whole run and redraws only what
 * changed (WindowHandler::simpleRedraw), and that surface aliases a
 * streaming texture which it copies over the whole window every frame; the
 * copy cost 123.9 of a 183.4 ms frame (core-log entry 42).  With
 * sdl2-tinyvcmi-zerocopy.patch the software renderer makes such a texture
 * over this page and skips copying it onto itself, so VCMI draws straight
 * into the picture and presenting costs only the write-back.  The price is
 * that the raster can show an update half drawn; two pages flipped would
 * not, but VCMI's persistent surface cannot alternate between them (entry
 * 42), and the user chose this over a fabric copy engine or dirty-region
 * copies.
 *
 * A present writes the D-cache back and invalidates it, so the pixels are
 * in the DDR3 the video fetch reads (tv_dcache_wbinval, AE350-004).  It does
 * not wait for vertical blank: nothing flips, so there is nothing to wait
 * for, and pacing is the program's.  The first present starts the raster.
 */
#include "SDL_internal.h"

#if SDL_VIDEO_DRIVER_TINYVCMI

#include "SDL_tinyvcmivideo.h"
#include "video/SDL_sysvideo.h"
#include "events/SDL_keyboard_c.h"
#include "events/SDL_mouse_c.h"

#include <tinyvcmi.h>
#include <tv_card.h>

#define TINYVCMIVID_DRIVER_NAME "tinyvcmi"

/* The page the video unit shows (the runtime reserves 16 MiB for frame
   buffers below the block RAM). */
static uint8_t *const page = (uint8_t *)TV_VIDEO_BASE;
static int shown = 0;   /* the raster has been started on the page */

static int TINYVCMI_Available(void)
{
    return 1;
}

/* ------------------------------------------------------------------ input
 *
 * The keyboard and mouse come from TinyTang by asking: its INPUT request
 * (tv_card_input), since the link's input frames cannot reach a program
 * under ae350run.  A request is a round trip on the link, so it is made at
 * most every INPUT_MS however often SDL pumps.  The mouse is relative: the
 * pointer is kept here, clamped to the screen, and given to SDL as a
 * position.  The keyboard is the HID boot report, state and not events, so
 * a press or release is a usage code that came or went between two
 * reports; SDL's scancodes are the HID usage codes.  The keyboard repeats
 * nothing itself, so the newest held key repeats here, after REPEAT_DELAY_MS
 * every REPEAT_MS.  Text input gets a US layout's characters. */
#define INPUT_MS        20u
#define REPEAT_DELAY_MS 400u
#define REPEAT_MS       60u
#define MS_CYCLES(ms)   ((uint64_t)(ms) * (TV_CORE_HZ / 1000u))

static struct tv_card_input held;  /* the last report */
static int pointer_x = TV_VID_WIDTH / 2, pointer_y = TV_VID_HEIGHT / 2;
static int focused;
static uint8_t repeat_code;
static uint64_t next_poll, next_repeat;

/* The character a usage code types with shift held or not, or 0. */
static char typed(uint8_t code, int shift)
{
    static const char plain[] = "1234567890\n\033\b\t -=[]\\#;'`,./";
    static const char shifted[] = "!@#$%^&*()\n\033\b\t _+{}|~:\"~<>?";

    if (code >= 0x04 && code <= 0x1d)
        return (char)((shift ? 'A' : 'a') + code - 0x04);
    if (code >= 0x1e && code <= 0x38) {
        char c = (shift ? shifted : plain)[code - 0x1e];
        return c >= ' ' ? c : 0;  /* Enter, Esc, Backspace and Tab are keys */
    }
    return 0;
}

static void type_key(uint8_t code, uint8_t mods)
{
    char text[2] = { 0, 0 };

    SDL_SendKeyboardKey(SDL_PRESSED, (SDL_Scancode)code);
    if (SDL_IsTextInputActive() && !(mods & 0x55) /* no Ctrl, Alt, GUI */ &&
        (text[0] = typed(code, (mods & 0x22) != 0)) != 0)
        SDL_SendKeyboardText(text);
}

static int has(const uint8_t keys[6], uint8_t code)
{
    for (int i = 0; i < 6; i++)
        if (keys[i] == code)
            return 1;
    return 0;
}

static void TINYVCMI_PumpEvents(_THIS)
{
    SDL_Window *window = _this->windows;
    const uint64_t now = tv_cycles64();
    struct tv_card_input in;

    if (!window)
        return;
    if (!focused) {
        SDL_SetMouseFocus(window);
        SDL_SetKeyboardFocus(window);
        SDL_SendMouseMotion(window, 0, 0, pointer_x, pointer_y);
        focused = 1;
    }
    if (repeat_code && now >= next_repeat) {
        type_key(repeat_code, held.mods);
        next_repeat = now + MS_CYCLES(REPEAT_MS);
    }
    if (now < next_poll)
        return;
    next_poll = now + MS_CYCLES(INPUT_MS);
    if (tv_card_input(&in) != 0)
        return;

    if (in.dx || in.dy) {
        pointer_x += in.dx;
        pointer_y += in.dy;
        pointer_x = pointer_x < 0 ? 0 : pointer_x >= window->w ? window->w - 1 : pointer_x;
        pointer_y = pointer_y < 0 ? 0 : pointer_y >= window->h ? window->h - 1 : pointer_y;
        SDL_SendMouseMotion(window, 0, 0, pointer_x, pointer_y);
    }
    static const Uint8 buttons[3] = { SDL_BUTTON_LEFT, SDL_BUTTON_RIGHT, SDL_BUTTON_MIDDLE };
    for (int b = 0; b < 3; b++) {
        const uint8_t bit = (uint8_t)(1u << b);
        if ((in.buttons ^ held.buttons) & bit)
            SDL_SendMouseButton(window, 0, (in.buttons & bit) ? SDL_PRESSED : SDL_RELEASED,
                                buttons[b]);
    }
    if (in.wheel)
        SDL_SendMouseWheel(window, 0, 0.0f, (float)in.wheel, SDL_MOUSEWHEEL_NORMAL);

    /* Modifiers are bits 0..7 = usage codes 0xe0..0xe7. */
    for (int m = 0; m < 8; m++) {
        const uint8_t bit = (uint8_t)(1u << m);
        if ((in.mods ^ held.mods) & bit)
            SDL_SendKeyboardKey((in.mods & bit) ? SDL_PRESSED : SDL_RELEASED,
                                (SDL_Scancode)(0xe0 + m));
    }
    /* Codes below 4 are the report's error states, not keys. */
    for (int i = 0; i < 6; i++) {
        const uint8_t code = held.keys[i];
        if (code >= 4 && !has(in.keys, code)) {
            SDL_SendKeyboardKey(SDL_RELEASED, (SDL_Scancode)code);
            if (code == repeat_code)
                repeat_code = 0;
        }
    }
    for (int i = 0; i < 6; i++) {
        const uint8_t code = in.keys[i];
        if (code >= 4 && !has(held.keys, code)) {
            type_key(code, in.mods);
            repeat_code = code;
            next_repeat = now + MS_CYCLES(REPEAT_DELAY_MS);
        }
    }
    held = in;
}

static void TINYVCMI_DeleteDevice(SDL_VideoDevice *device)
{
    SDL_free(device);
}

static SDL_VideoDevice *TINYVCMI_CreateDevice(void)
{
    SDL_VideoDevice *device;

    if (!TINYVCMI_Available()) {
        return 0;
    }

    device = (SDL_VideoDevice *)SDL_calloc(1, sizeof(SDL_VideoDevice));
    if (!device) {
        SDL_OutOfMemory();
        return 0;
    }

    device->VideoInit = TINYVCMI_VideoInit;
    device->VideoQuit = TINYVCMI_VideoQuit;
    device->PumpEvents = TINYVCMI_PumpEvents;
    device->CreateWindowFramebuffer = TINYVCMI_CreateWindowFramebuffer;
    device->UpdateWindowFramebuffer = TINYVCMI_UpdateWindowFramebuffer;
    device->DestroyWindowFramebuffer = TINYVCMI_DestroyWindowFramebuffer;
    device->free = TINYVCMI_DeleteDevice;

    return device;
}

VideoBootStrap TINYVCMI_bootstrap = {
    TINYVCMIVID_DRIVER_NAME, "TinyVCMI DDR3 frame buffer",
    TINYVCMI_CreateDevice,
    NULL /* no ShowMessageBox implementation */
};

int TINYVCMI_VideoInit(_THIS)
{
    SDL_DisplayMode mode;

    SDL_Log("tinyvcmi: VideoInit");
    SDL_zero(mode);
    mode.format = SDL_PIXELFORMAT_ARGB8888;
    mode.w = TV_VID_WIDTH;
    mode.h = TV_VID_HEIGHT;
    mode.refresh_rate = 60;
    mode.driverdata = NULL;
    if (SDL_AddBasicVideoDisplay(&mode) < 0) {
        return -1;
    }
    SDL_AddDisplayMode(&_this->displays[0], &mode);

    /* The raster is NOT started here.  Turning it on before a frame has been
       drawn would show whatever the DDR3 happened to hold, and if the program
       then died the junk would stay on screen for good: a program must not be
       able to leave the display showing a half-built frame.  The first
       UpdateWindowFramebuffer enables it, with a finished picture ready. */
    shown = 0;

    return 0;
}

void TINYVCMI_VideoQuit(_THIS)
{
    TV_VID_CTRL = 0;
}

int TINYVCMI_CreateWindowFramebuffer(_THIS, SDL_Window *window, Uint32 *format,
                                     void **pixels, int *pitch)
{
    (void)_this;
    if (window->w != TV_VID_WIDTH || window->h != TV_VID_HEIGHT) {
        return SDL_SetError("TinyVCMI: window must be %dx%d", TV_VID_WIDTH,
                            TV_VID_HEIGHT);
    }
    /* No allocation: the page is the surface's memory, and SDL marks a
       surface over given pixels SDL_PREALLOC, so it never frees them. */
    *format = SDL_PIXELFORMAT_ARGB8888;
    *pixels = (void *)page;
    *pitch = TV_VID_STRIDE;
    return 0;
}

/* Frames presented since start, which the runtime's profiler reports with
   each window (firmware/rt/profile.c). */
volatile unsigned long tv_video_frames;

/* The runtime's cooperative scheduler, when the program has threads
   (firmware/rt/pthread.c); a program without them has no other thread to
   run while this one waits. */
extern int sched_yield(void) __attribute__((weak));
static uint32_t last_vblank;

/* Presents whose wait for a vertical blank gave up after VSYNC_LIMIT_US. */
volatile unsigned long tv_video_vsync_timeouts;
#define VSYNC_LIMIT_US 50000u

int TINYVCMI_UpdateWindowFramebuffer(_THIS, SDL_Window *window,
                                     const SDL_Rect *rects, int numrects)
{
    tv_video_frames++;
    (void)_this;
    (void)rects;
    (void)numrects;
    if (!window->surface || window->surface->pixels != page) {
        return SDL_SetError("TinyVCMI: window surface is not the page");
    }

    /* Vsync: at most one frame a vertical blank.  VCMI's frame limiter
       sleeps only with vsync off, and its default has it on, trusting the
       present to wait; this present returned at once, so its main loop
       presented about 4,200 frames a second and, the threads being
       cooperative, never let the server thread build the game (core-log
       entry 52).  The wait yields, so the other threads run meanwhile. */
    /* Every present yields once, whether or not a vertical blank has
       already passed: a frame that takes longer than one (VCMI's battle
       screen draws in about 60 ms) finds its blank gone and would never
       wait, and the threads, being cooperative, would never run the game's
       server or AI (entry 53). */
    if (sched_yield) {
        sched_yield();
    }
    if (shown) {
        uint64_t give_up = tv_cycles64() + (uint64_t)VSYNC_LIMIT_US * (TV_CORE_HZ / 1000000u);
        while (TV_VID_FRAMES == last_vblank) {
            if (tv_cycles64() > give_up) {
                tv_video_vsync_timeouts++;
                break;
            }
            if (sched_yield) {
                sched_yield();
            }
        }
    }
    last_vblank = TV_VID_FRAMES;

    /* The pixels must be in the DDR3 before the raster reads them. */
    tv_dcache_wbinval();

    if (!shown) {
        TV_VID_BASE = (uint32_t)(uintptr_t)page;
        TV_VID_CTRL = 1;
        shown = 1;
    }
    return 0;
}

void TINYVCMI_DestroyWindowFramebuffer(_THIS, SDL_Window *window)
{
    /* Nothing was allocated: SDL frees its own surface struct and leaves
       the DDR3 page alone. */
    (void)_this;
    (void)window;
}

#endif /* SDL_VIDEO_DRIVER_TINYVCMI */
