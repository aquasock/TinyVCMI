/* SPDX-License-Identifier: Zlib
 *
 * SDL video driver for TinyVCMI.  Licensed under the zlib licence, as SDL2
 * is; see THIRD_PARTY.md.
 *
 * 1280x720 ARGB8888 from one 4 MiB page of the DDR3 at 0x7f000000, shown by
 * the video unit at 0xe8010000 (VIDEO-003).  SDL's own software renderer
 * does all the drawing: this driver only reports the display, hands out the
 * page as the window's framebuffer, and turns UpdateWindowFramebuffer into a
 * D-cache write-back and, where it pays, a blit.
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
 * in the DDR3 the video fetch reads (tv_dcache_wbinval, AE350-004), and then
 * carries the changed rectangle to the other page with the DDR3 blitter
 * (blit_copy below), which is what keeps that copy off the A25.  It does
 * not wait for vertical blank as a flip would: it waits for the flip it
 * already made to be taken.  The first present starts the raster.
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

/* Two pages, flipped at vertical blank (the runtime reserves 16 MiB for frame
   buffers below the block RAM).  VCMI always draws into page 0; the raster
   shows page 0 once a frame is drawn and page 1 in between, and page 1 is
   brought level with page 0 by copying only the rectangle SDL says changed,
   which it has time for because it runs while page 1 is off screen.  Drawing
   therefore never happens into the page on screen, so a part-drawn update
   cannot show.  The single buffer before this let the main menu's buttons be
   seen erased and not yet redrawn (core-log entries 42 and 64). */
static uint8_t *const page[2] = {
	(uint8_t *)TV_VIDEO_BASE,
	(uint8_t *)(TV_VIDEO_BASE + (4u << 20)),
};
static int shown = 0;   /* the raster has been started */
static int draw = 0;    /* the page the program draws into */
static int stale[2];    /* the page was not made level with the last frame */
static int last_full;   /* the last frame repainted the whole screen */
#define PAGE_BYTES (TV_VID_STRIDE * TV_VID_HEIGHT)

/* sdl2-tinyvcmi-doublebuffer.patch: the rectangle drawn since the last
   present, or false when nothing was drawn. */
extern SDL_bool SDL_TinyVCMIDirtyRect(SDL_Rect *out);
/* Point every surface made over the page's memory at another page. */
extern void SDL_TinyVCMIRebase(void *from, void *to, int pitch);
/* sdl2-tinyvcmi-dirtyblit.patch: the blit and fill entry points mark the
   window surface's changes, which is how VCMI's drawing is seen at all. */
extern void SDL_TinyVCMIWatchSurface(SDL_Surface *surface);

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
       surface over given pixels SDL_PREALLOC, so it never frees them.  Both
       pages are cleared first so that whatever the second one held before it
       is first shown is never seen. */
    SDL_memset(page[0], 0, PAGE_BYTES);
    SDL_memset(page[1], 0, PAGE_BYTES);
    tv_dcache_wbinval();
    *format = SDL_PIXELFORMAT_ARGB8888;
    *pixels = (void *)page[0];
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

/* Wait for a page flip written to BASE to be taken at a vertical blank, which
   is what makes it safe to write the page that was on screen. */
static void flip_wait(void)
{
    uint64_t give_up = tv_cycles64() + (uint64_t)VSYNC_LIMIT_US * (TV_CORE_HZ / 1000000u);

    while (TV_VID_STATUS & TV_VID_STATUS_PENDING) {
        if (tv_cycles64() > give_up) {
            tv_video_vsync_timeouts++;
            return;
        }
        if (sched_yield) {
            sched_yield();
        }
    }
}

/* ------------------------------------------------------------------ blitting
 *
 * The page-to-page copies below go to the DDR3 blitter
 * (firmware/include/tinyvcmi.h, fpga/ae350_ddr3/blit_stream.v), which moves a
 * contiguous span at 174.6 Mpx/s beside live scanout (core-log entry 72).
 * That is what these copies want: the A25 carrying a 1280x720 page with
 * SDL_memcpy costs 881.8 cycles per 32-byte line, about 135 to 146 ms a screen
 * (AE350-010; firmware/apps/blit_test measures 145.7 ms), and the engine moves
 * the same page in about 20 ms on the board, 45 Mpx/s, which is 7.2 times the
 * A25's copy and a third of the throughput entry 72's bench model predicted.
 * It is used
 * only where the span is contiguous in both pages, 32-byte aligned, which the
 * port's 256-bit word needs, and long enough to pay for four register writes
 * and the wait; a short or unaligned run stays on the A25, where a memcpy of a
 * few lines is cheaper than waking an engine.
 *
 * The cache order is the hazard and it is not optional.  The engine reads and
 * writes the DDR3 and knows nothing of the D-cache, so a dirty source line
 * would leave it reading yesterday's pixels and a valid destination line would
 * later be written back over its work.  A copy therefore starts only with the
 * cache written back and invalidated, and the present below does that before
 * its first copy and leaves it empty until the copies are done.  Nothing here
 * flushes: the callers do, once per present, because a flush per row would
 * cost more than the copy saved.
 */
#define BLIT_MIN_BYTES   2048u               /* 64 words; less and the A25 copies */
/* A whole 1280x720 page takes about 20 ms on the board beside scanout, not
 * the 5.3 ms the bench's model predicted (firmware/apps/blit_test measures 45
 * Mpx/s against entry 72's 174.6), and the first frame after a full repaint
 * also carries a copy_complement of two spans, so the stall limit has to clear
 * a slow frame rather than a fast one.  100 ms is still far short of a hang. */
#define BLIT_WAIT_CYCLES (TV_CORE_HZ / 10u)   /* 100 ms */
#define BLIT_RISE_CYCLES (TV_CORE_HZ / 10000u) /* 100 us for busy to appear */

/* Calls, pixels and failures the engine has taken, reported by the runtime's
   profiler beside the frame count (firmware/rt/profile.c). */
volatile unsigned long tv_video_blit_calls;
volatile unsigned long tv_video_blit_px;
volatile unsigned long tv_video_blit_fail;
/* Which check failed, for a board report: 1 the engine never raised busy, 2 it
   stayed busy past the limit, 3 it finished short of the count asked for. */
volatile unsigned long tv_video_blit_reason;

/* The engine did not answer to one copy: stop asking it, and let the A25 copy
   from then on rather than risk a half-written page every present. */
static int blit_dead;

/* Move one contiguous span with the engine.  Returns 0 when the span is in the
   DDR3 afterwards, 1 when the engine did not finish it and the caller must
   copy it on the A25.  The caller has checked the alignment. */
static int blit_copy(const uint8_t *dst, const uint8_t *src, size_t bytes)
{
    uint32_t give_up;

    TV_BLIT_DST = (uint32_t)(uintptr_t)dst;
    TV_BLIT_SRC = (uint32_t)(uintptr_t)src;
    TV_BLIT_CTRL = TV_BLIT_OP_COPY;
    /* Writing the length starts it.  The engine raises busy a few pixel clocks
       later, so waiting only for busy to fall could read it not yet up and
       return at once, claiming a copy that has not happened: wait for it to
       rise first.  It never rises on an image without the engine, which is
       what the first timeout is for. */
    TV_BLIT_LEN = (uint32_t)(bytes >> 5);

    give_up = tv_cycles() + BLIT_RISE_CYCLES;
    while (!(TV_BLIT_STATUS & TV_BLIT_STATUS_BUSY)) {
        if ((int32_t)(tv_cycles() - give_up) > 0)
            goto failed;
    }
    give_up = tv_cycles() + BLIT_WAIT_CYCLES;
    while (TV_BLIT_STATUS & TV_BLIT_STATUS_BUSY) {
        if ((int32_t)(tv_cycles() - give_up) > 0) {
            tv_video_blit_reason = 2;
            goto failed;
        }
    }
    /* The engine counts the words it wrote, so a short count is it stopping
       early, and the span is then not in the DDR3.  Read after busy falls:
       the count is stable from then until the next start. */
    if (TV_BLIT_COUNT != (uint32_t)(bytes >> 2)) {
        tv_video_blit_reason = 3;
        goto failed;
    }
    tv_video_blit_calls++;
    tv_video_blit_px += (unsigned long)(bytes >> 2);
    return 0;
failed:
    tv_video_blit_fail++;
    blit_dead = 1;
    return 1;
}

/* Copy a span that is contiguous in both pages, with the engine where it pays
   and the A25 otherwise.  The D-cache must already be written back and
   invalidated, and it is left as it was: a memcpy leaves the destination's
   lines dirty, and the caller's write-back after the copies publishes them. */
static void copy_span(uint8_t *dst, const uint8_t *src, size_t bytes)
{
    if (bytes == 0)
        return;
    if (!blit_dead && bytes >= BLIT_MIN_BYTES &&
        (((uintptr_t)dst | (uintptr_t)src | bytes) & 31u) == 0 &&
        blit_copy(dst, src, bytes) == 0)
        return;
    SDL_memcpy(dst, src, bytes);
}

/* Carry a rectangle of the drawn page onto the page held for the raster. */
static void copy_rect(uint8_t *dst, const uint8_t *src, const SDL_Rect *r)
{
    int y;

    /* A rectangle spanning the whole width is one contiguous span in both
       pages, which is where the engine is worth most: a full-screen frame
       becomes a single blit. */
    if (r->x == 0 && r->w == (int)TV_VID_WIDTH) {
        const size_t off = (size_t)r->y * TV_VID_STRIDE;
        copy_span(dst + off, src + off, (size_t)r->h * TV_VID_STRIDE);
        return;
    }
    /* Otherwise each row is contiguous on its own, so the engine takes a row at
       a time when that row's run is word-aligned and wide enough; copy_span
       decides, and a narrow rectangle stays with the A25. */
    for (y = r->y; y < r->y + r->h; y++) {
        const size_t off = (size_t)y * TV_VID_STRIDE + (size_t)r->x * 4u;
        copy_span(dst + off, src + off, (size_t)r->w * 4u);
    }
}

/* Copy everything a rectangle leaves out: what a frame did not redraw still
   has to match the frame before it. */
static void copy_complement(uint8_t *dst, const uint8_t *src, const SDL_Rect *r)
{
    int y;

    /* The rows above and below the rectangle are each one contiguous span, so
       each is one blit rather than one per row. */
    if (r->y > 0)
        copy_span(dst, src, (size_t)r->y * TV_VID_STRIDE);
    if (r->y + r->h < (int)TV_VID_HEIGHT) {
        const size_t off = (size_t)(r->y + r->h) * TV_VID_STRIDE;
        copy_span(dst + off, src + off,
                  ((size_t)TV_VID_HEIGHT - (size_t)(r->y + r->h)) * TV_VID_STRIDE);
    }
    /* Inside the rectangle's rows the margins are what it leaves out; they are
       aligned only when the rectangle is, and copy_span sends the rest to the
       A25. */
    for (y = r->y; y < r->y + r->h; y++) {
        const size_t off = (size_t)y * TV_VID_STRIDE;

        if (r->x > 0)
            copy_span(dst + off, src + off, (size_t)r->x * 4u);
        if (r->x + r->w < (int)TV_VID_WIDTH) {
            const size_t o = (size_t)(r->x + r->w) * 4u;
            copy_span(dst + off + o, src + off + o, TV_VID_STRIDE - o);
        }
    }
}

int TINYVCMI_UpdateWindowFramebuffer(_THIS, SDL_Window *window,
                                     const SDL_Rect *rects, int numrects)
{
    SDL_Rect dirty;
    int full;
    tv_video_frames++;
    (void)_this;
    (void)rects;
    (void)numrects;
    if (!window->surface || window->surface->pixels != page[draw]) {
        return SDL_SetError("TinyVCMI: window surface is not the draw page");
    }
    /* Only drawing into this surface is carried to the other page.  It is
       registered here because SDL creates the surface after the framebuffer
       call that handed out the pixels. */
    SDL_TinyVCMIWatchSurface(window->surface);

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

    /* The pixels must be in the DDR3 before the raster or the engine reads
       them, and the cache must be empty before the engine writes a page it
       knows nothing about.  This is the write-back the copies below rely on;
       they do not flush again until the present is over, since a flush per row
       would cost more than the copy it published. */
    tv_dcache_wbinval();

    if (!shown) {
        /* Both pages start level, so the first interval on page 1 shows the
           first frame rather than what was in that page before.  A whole page
           is one aligned span, so the engine takes it in one blit. */
        copy_span(page[1], page[0], PAGE_BYTES);
        tv_dcache_wbinval();
        TV_VID_BASE = (uint32_t)(uintptr_t)page[0];
        TV_VID_CTRL = 1;
        shown = 1;
        draw = 0;
        stale[0] = stale[1] = 0;
        last_full = 1;      /* the first frame is the whole screen */
        (void)SDL_TinyVCMIDirtyRect(&dirty);   /* the first frame is the whole screen */
        return 0;
    }

    if (!SDL_TinyVCMIDirtyRect(&dirty)) {
        return 0;                        /* nothing was drawn: nothing to show */
    }
    /* Clamp to the page; SDL's rectangles are already within the window, but a
       float rect can round outside it. */
    if (dirty.x < 0) { dirty.w += dirty.x; dirty.x = 0; }
    if (dirty.y < 0) { dirty.h += dirty.y; dirty.y = 0; }
    if (dirty.x + dirty.w > (int)TV_VID_WIDTH)  { dirty.w = (int)TV_VID_WIDTH  - dirty.x; }
    if (dirty.y + dirty.h > (int)TV_VID_HEIGHT) { dirty.h = (int)TV_VID_HEIGHT - dirty.y; }
    if (dirty.w <= 0 || dirty.h <= 0) {
        return 0;
    }

    /* A frame that repainted the whole screen leaves nothing for the other
       page to hold, so the copy below can be skipped for it.  99 per cent
       rather than all of it: a full repaint's dirty rectangle is the window
       minus whatever the window manager clipped. */
    full = ((long)dirty.w * dirty.h) * 100 >= (long)TV_VID_WIDTH * TV_VID_HEIGHT * 99;

    /* If the last frame was drawn over a page that was not level with the one
       before it, and this frame did not repaint everything, the rest of this
       page still shows the older frame: put the untouched pixels right before
       showing it.  This costs a copy, and it happens only on the frame after
       the screen stops repainting in full. */
    if (stale[draw] && !full) {
        copy_complement(page[draw], page[1 - draw], &dirty);
        tv_dcache_wbinval();
    }
    stale[draw] = 0;

    /* Show the page just drawn: it holds the whole frame, so the raster never
       sees an update part drawn.  It stays on screen while the next frame is
       drawn into the other page, because the program is pointed at that one
       below -- which is the saving: nothing is copied when the frame
       repainted everything. */
    TV_VID_BASE = (uint32_t)(uintptr_t)page[draw];
    flip_wait();

    /* Hand the next frame the other page.  Where the frame repainted
       everything, the older content is about to be overwritten anyway and
       copying 3.7 MB (AE350-010: 881.8 cycles a 32-byte line, 135 ms a
       screen) buys nothing; where it did not, the other page is brought level
       with what changed, which is what keeps a partial redraw correct. */
    if (last_full) {
        stale[1 - draw] = 1;
    } else {
        copy_rect(page[1 - draw], page[draw], &dirty);
        tv_dcache_wbinval();
        stale[1 - draw] = 0;
    }
    last_full = full;

    SDL_TinyVCMIRebase(page[draw], page[1 - draw], TV_VID_STRIDE);
    /* SDL's window surface is made by the video core, not by
       SDL_CreateRGBSurfaceFrom, so the rebase above does not reach it. */
    window->surface->pixels = (void *)page[1 - draw];
    window->surface->pitch = TV_VID_STRIDE;
    draw = 1 - draw;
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
