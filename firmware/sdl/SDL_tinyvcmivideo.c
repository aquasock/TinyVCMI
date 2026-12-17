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
 * (blit_rect below), which is what keeps that copy off the A25.  It does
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
#include <tv_profile.h>  /* tv_prof_phase: what a frame's time goes on */
#include <stdio.h>   /* printf for the diagnostics: SDL_Log does not reach the UART here */

#define TINYVCMIVID_DRIVER_NAME "tinyvcmi"

/* Two pages, flipped at vertical blank (the runtime reserves 16 MiB for frame
   buffers below the block RAM).  VCMI always draws into page 0; the raster
   shows page 0 once a frame is drawn and page 1 in between, and page 1 is
   brought level with page 0 by copying only the rectangles SDL says changed,
   which it has time for because it runs while page 1 is off screen.  Drawing
   therefore never happens into the page on screen, so a part-drawn update
   cannot show.  The single buffer before this let the main menu's buttons be
   seen erased and not yet redrawn (core-log entries 42 and 64).

   Page 1 is 4 MiB + 4 KiB on, not 4 MiB: ddr3_ctl maps {row, bank, column}
   with 4 KiB a bank, so pages 4 MiB apart put every source word and its
   destination word in one bank 128 rows apart, and the blitter's
   alternating read and write opened a row on almost every request.  The
   extra 4 KiB moves page 1 into the next bank (core-reference VIDEO-006:
   a page copy 23.55 against 12.73 ms in simulation). */
static uint8_t *const page[2] = {
	(uint8_t *)TV_VIDEO_BASE,
	(uint8_t *)(TV_VIDEO_BASE + (4u << 20) + (4u << 10)),
};
static int shown = 0;   /* the raster has been started */
static int draw = 0;    /* the page the program draws into */
#define PAGE_BYTES (TV_VID_STRIDE * TV_VID_HEIGHT)

/* The window is a sub-rectangle of the page (core-log entry 13).  The raster
   still scans out TV_VID_WIDTH x TV_VID_HEIGHT and the pages are still that
   big, but SDL -- and therefore VCMI -- sees only WIN_W x WIN_H at (WIN_X,
   WIN_Y), centred in the page, and every present copies only that rectangle.
   The rest of the page is cleared to black once at start and never written
   again, so the border costs nothing per frame and cannot show a stale frame.

   800x600 is Heroes III's native resolution (VIDEO-002) and 0.52 of the
   pixels of 1280x720, so every whole-frame cost scales with it.

   The origin keeps the DDR3 blitter's 32-byte word alignment: WIN_Y * stride
   is 60 * 5120 = 307,200 and WIN_X * 4 is 960, both multiples of 32, and a
   window-relative x of 0 is therefore word-aligned exactly as the page's is.
   blit_rect's word-count check counts from the window's first pixel, so it
   stays valid unchanged. */
#define WIN_X 240
#define WIN_Y 60
#define WIN_W 800
#define WIN_H 600
#define WIN_OFF (WIN_Y * TV_VID_STRIDE + WIN_X * 4u)

/* The window's first pixel in a page.  Every routine below works in window
   coordinates off this pointer; the page stride is unchanged, so a row offset
   is still `y * TV_VID_STRIDE` and only the base moves. */
static uint8_t *win_page(int i)
{
    return page[i] + WIN_OFF;
}

/* sdl2-tinyvcmi-doublebuffer.patch: up to max rectangles drawn since the last
   present, cleared; returns how many, 0 when nothing was drawn. */
#define DIRTY_MAX 8
extern int SDL_TinyVCMIDirtyRects(SDL_Rect *out, int max);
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
static int pointer_x = WIN_W / 2, pointer_y = WIN_H / 2;
/* the same two, readable from firmware/rt/profile.c, so a scripted run can be
   aimed at where the pointer actually is instead of a guess */
volatile unsigned long tv_input_pointer_x = WIN_W / 2;
volatile unsigned long tv_input_pointer_y = WIN_H / 2;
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

/* ------------------------------------------------------- scripted input
 *
 * A list of movements applied in order, one step per poll, so that an
 * interactive test can be driven without a hand on the mouse and without a
 * byte crossing the console.  Built with TV_INPUT_SCRIPT; every entry is
 * dx, dy and how many polls to hold it.  The default is a 20 pixel move to the
 * right, which is the test the operator asked for, then the device is left
 * alone.
 *
 * tv_input_script_fired counts steps taken, so a run can be checked from the
 * log rather than assumed; the profiler's summary carries it.
 */
#ifndef TV_INPUT_SCRIPT
#define TV_INPUT_SCRIPT 0
#endif

volatile unsigned long tv_input_script_fired;

#if TV_INPUT_SCRIPT
struct script_step_t {
	int16_t dx, dy;		/* applied once, when the step begins */
	uint8_t buttons;	/* held for the whole step; bit 0 left */
	uint32_t ms;		/* how long to hold it; 0 ends the script */
};
/* The route to a scenario, as the operator gives it: wait for the menu, move
   the pointer onto New Game, click, wait five seconds for the menu to advance,
   click again in the same place.  The pointer starts at the centre of the
   window (640,360) and nothing moves it before the script runs, so the first
   step is a relative move of +231,-228 to reach 871,132.  Timing is wall
   clock, not polls, so the waits are what they say whatever the frame rate
   does.  The map's last steps are the operator's 2026-12-06 request: the
   pointer is left where the animation click put it, 647,475 -- the position
   the previous run's PROF line recorded as `ptr=647,475` -- the map is given
   thirty seconds to settle, and the hero is then sent there by a double click
   in the same place, which is the state the misplaced map content appears in.
   Ten seconds proved too short on 2026-12-06: the scenario was still drawing
   when the click landed, so the operator raised it. */
static const struct script_step_t input_script[] = {
	{ 0, 0, 0, 20000 },	/* let the game reach its main menu */
	{ 231, -228, 0, 100 },	/* move onto New Game at 871,132 */
	{ 0, 0, 1, 100 },	/* left button down */
	{ 0, 0, 0, 5000 },	/* up, then wait five seconds */
	{ 0, 0, 1, 100 },	/* second click, same place */
	{ 0, 0, 0, 60000 },	/* the scenario editor takes about a minute */
	{ -138, 483, 0, 100 },	/* move onto its button at 733,615 */
	{ 0, 0, 1, 100 },	/* third click, which starts the scenario */
	{ 0, 0, 0, 60000 },	/* and give the map a minute to come up */
#if TV_INPUT_SCRIPT != 2	/* 2 stops here: --autoSkip ends the player's turns,
				   so the computer players' are what runs */
	{ -86, -140, 0, 100 },	/* onto the map's own button at 647,475 */
	{ 0, 0, 1, 100 },	/* click: this is what starts the animations */
	{ 0, 0, 0, 30000 },	/* let the map settle before touching it */
	{ 0, 0, 1, 80 },		/* double click, first press */
	{ 0, 0, 0, 80 },		/* release */
	{ 0, 0, 1, 80 },		/* second press, 160 ms later: inside SDL's 500 ms
				   window in milliseconds, but this port's
				   SDL_GetTicks64 counts microseconds, so it still
				   arrives as clicks==1 (TOOL-081, entry 12) */
	{ 0, 0, 0, 80 },		/* release: meant to send the hero to 647,475 */
	{ 0, 0, 0, 30000 },	/* a still map, long enough to measure */
	{ -7, -145, 0, 1000 },	/* onto the road beside the hero at 400,270 */
	{ 0, 0, 1, 100 },	/* a click sets the path ... */
	{ 0, 0, 0, 3000 },
	{ 0, 0, 1, 100 },	/* ... and a second one walks it */
	{ 0, 0, 0, 10000 },
	/* The view follows the hero, so the same point is three tiles further on. */
#define WALK(dx) { dx, 0, 0, 1000 }, { 0, 0, 1, 100 }, { 0, 0, 0, 2000 }, \
	{ 0, 0, 1, 100 }, { 0, 0, 0, 6000 }
	WALK(0), WALK(-192), WALK(192), WALK(-192), WALK(192),
	{ 800, 0, 0, 12000 },	/* the right edge, which pans the map */
	{ -800, 0, 0, 12000 },	/* back along it from the left edge */
	{ 400, 0, 0, 30000 },	/* and a still map again */
#endif
	{ 0, 0, 0, 0 },		/* script over */
};
static int script_at;
static int script_started;
static int script_applied;
static uint64_t script_until;
static int script_active = 1;

static void script_step(struct tv_card_input *in)
{
	const struct script_step_t *st = &input_script[script_at];
	const uint64_t now = tv_cycles64();

	if (st->ms == 0) {
		script_active = 0;
		return;
	}
	if (!script_started) {
		script_started = 1;
		script_until = now + MS_CYCLES(st->ms);
	}
	memset(in, 0, sizeof *in);
	in->buttons = st->buttons;
	if (!script_applied) {
		/* a movement is a delta, so it is sent once and not repeated for
		   every poll of the hold */
		in->dx = st->dx;
		in->dy = st->dy;
		script_applied = 1;
		tv_input_script_fired++;
	}
	if (now >= script_until) {
		script_at++;
		script_started = 0;
		script_applied = 0;
	}
}
#else
static int script_active;
static void script_step(struct tv_card_input *in) { (void)in; }
#endif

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

    /* Scripted input (TV_INPUT_SCRIPT builds only; see the table below).  The
       program runs on the Tang and polls this driver, so a movement script
       here drives the game with no host traffic and no USB round trip --
       which is what makes an unattended test of an interactive game possible
       at all.  The real report is replaced, not merged, so a scripted run is
       not disturbed by whatever the paired mouse happens to be doing; a
       script that has finished leaves the device alone again. */
    if (script_active)
        script_step(&in);

    if (in.dx || in.dy) {
        pointer_x += in.dx;
        pointer_y += in.dy;
        pointer_x = pointer_x < 0 ? 0 : pointer_x >= window->w ? window->w - 1 : pointer_x;
        pointer_y = pointer_y < 0 ? 0 : pointer_y >= window->h ? window->h - 1 : pointer_y;
        tv_input_pointer_x = (unsigned long)pointer_x;
        tv_input_pointer_y = (unsigned long)pointer_y;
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
    mode.w = WIN_W;
    mode.h = WIN_H;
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
    if (window->w != WIN_W || window->h != WIN_H) {
        return SDL_SetError("TinyVCMI: window must be %dx%d", WIN_W, WIN_H);
    }
    /* No allocation: the page is the surface's memory, and SDL marks a
       surface over given pixels SDL_PREALLOC, so it never frees them.  Both
       pages are cleared first so that whatever the second one held before it
       is first shown is never seen. */
    SDL_memset(page[0], 0, PAGE_BYTES);
    SDL_memset(page[1], 0, PAGE_BYTES);
    tv_dcache_wbinval();
    *format = SDL_PIXELFORMAT_ARGB8888;
    /* The window's first pixel inside page 0.  The pitch stays the page's, so
       SDL sees a window narrower than its stride, which it supports. */
    *pixels = (void *)win_page(0);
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
/* How many vertical blanks a present waits for: two, which is 30 frames a
 * second on the 60 Hz raster (core-log entry 96).  The game targets 30 fps, so
 * sixty was twice the work for pictures the source never produces, and the
 * frame budget that decides whether the full-page copy fits is 33.3 ms rather
 * than 16.7.  A present whose frame overruns still finds its blank gone and
 * returns at once, so this is a floor on the period, not a guarantee.
 *
 * Do not raise this past VSYNC_LIMIT_US without raising that too: six blanks is
 * 100 ms of waiting against a 50 ms give-up, so every present timed out
 * immediately and the period followed the workload instead of the raster.  An
 * idle map then looped faster than a busy one, and because the animation steps
 * a fixed amount per loop, it ran visibly fast while nothing was drawn. */
#define PRESENT_BLANKS 2u

static uint32_t last_vblank;

/* Presents whose wait for a vertical blank gave up after VSYNC_LIMIT_US. */
volatile unsigned long tv_video_vsync_timeouts;
#define VSYNC_LIMIT_US 50000u

/* Wait for a page flip written to BASE to be taken at a vertical blank, which
   is what makes it safe to write the page that was on screen. */
static void flip_wait(void)
{
    uint64_t give_up = tv_cycles64() + (uint64_t)VSYNC_LIMIT_US * (TV_CORE_HZ / 1000000u);
    const uint32_t phase = tv_prof_phase;

    tv_prof_phase = TV_PHASE_FLIP;
    while (TV_VID_STATUS & TV_VID_STATUS_PENDING) {
        if (tv_cycles64() > give_up) {
            tv_video_vsync_timeouts++;
            break;
        }
        if (sched_yield) {
            sched_yield();
        }
    }
    tv_prof_phase = phase;
}

/* ------------------------------------------------------------------ blitting
 *
 * The page-to-page copies below go to the DDR3 rectangle blitter
 * (firmware/include/tinyvcmi.h, fpga/ae350_ddr3/blit_stream.v, core-log entry
 * 90): one start moves a whole rectangle, row by row at the 5120-byte stride,
 * and masks the bytes of the words at its left and right edges, so any
 * rectangle is one call.  Both pages share the stride and the rectangle's x,
 * so source and destination always sit at the same pixel of their words,
 * which is the one thing the engine asks.  The A25 carrying a 1280x720 page
 * with SDL_memcpy costs 881.8 cycles per 32-byte line, about 135 to 146 ms a
 * screen (AE350-010); firmware/apps/blit_test measures the engine against it.
 *
 * Every copy goes to the engine while it answers, however small.  The engine
 * writes the edge words of a rectangle byte-masked, so a neighbouring span
 * copied by the A25 could share a 32-byte line with it, and that line written
 * back later would put the A25's stale view of the engine's pixels over them.
 * Only an engine that has failed hands the copies to the A25, all of them.
 *
 * The cache order is the hazard and it is not optional.  The engine reads and
 * writes the DDR3 and knows nothing of the D-cache, so a dirty source line
 * would leave it reading yesterday's pixels and a valid destination line would
 * later be written back over its work.  A copy therefore starts only with the
 * cache written back and invalidated, and the present below does that before
 * its first copy and leaves it empty until the copies are done.
 */
/* A whole 1280x720 page with the raster on is about 27 ms: 100 ms is far past
   a slow copy and still far short of a hang. */
#define BLIT_WAIT_CYCLES (TV_CORE_HZ / 10u)   /* 100 ms */

/* Calls, pixels and failures the engine has taken, reported by the runtime's
   profiler beside the frame count (firmware/rt/profile.c). */
volatile unsigned long tv_video_blit_calls;
volatile unsigned long tv_video_blit_px;
volatile unsigned long tv_video_blit_fail;
/* Which check failed, for a board report: 1 the image has no rectangle
   blitter or it refused the start, 2 it stayed busy past the limit, 3 it
   finished with a word count other than the rectangle's. */
volatile unsigned long tv_video_blit_reason;

/* A line of its own that engine_sync dirties and reads back. */
static volatile uint32_t sync_line[8] __attribute__((aligned(32)));

/* Make the DDR3 hold what the A25 wrote before the engine reads it.  The
 * write-back alone is not enough: the bridge posts the A25's writes into its
 * queue (AE350-009, docs/ahb-bridge-design.md section 3.2) and answers at once,
 * and the engine reads the DDR3 through its own port, so a copy started right
 * after the write-back read the source as it was before it -- a battlefield
 * with its creatures missing, every other frame (core-log entry 91).  The
 * queue keeps program order, and a write drops the bridge's copy of its line,
 * so reading back a line just written back is a read that queues behind every
 * write-back before it; the fence holds the engine's start until it returns. */
static void engine_sync(void)
{
    const uint32_t phase = tv_prof_phase;

    tv_prof_phase = TV_PHASE_CACHE;
    sync_line[0]++;
    tv_dcache_wbinval();
    __asm__ volatile("fence" ::: "memory");
    (void)sync_line[0];
    __asm__ volatile("fence" ::: "memory");
    tv_prof_phase = phase;
}

/* The engine answered to a start with something other than a finished copy of
   the right size: a wrong ID, an ERR bit, or a word count that does not match
   the rectangle.  Those are engine faults, and nothing is asked of it again.

   A copy that is merely *slow* is not one of these.  The DDR3 arbiter gives
   the blitter only what the video slot and the A25 leave it
   (fpga/ae350_ddr3/ddr3_arb.v: `b_grant = b_valid_q && !c_valid && !v_slot`),
   so a page copy that collides with a burst of A25 misses takes far longer
   than its usual 23.5 ms.  Latching on that turned one slow copy into a
   permanent 6 fps: every later present copied the whole page with
   SDL_memcpy on the A25, about 140 ms, and nothing ever cleared the latch.
   A slow copy is now paid for once, on the A25, and the engine is asked again
   at the next present. */
static int blit_dead;

/* Copies the engine was not asked to make because it was still busy, and
   copies it started but did not finish before the wait ran out.  Both are
   recoverable: the copy goes to the A25 and the engine is asked again next
   time.  Kept apart from tv_video_blit_fail, which counts the engine faults
   above. */
volatile unsigned long tv_video_blit_busy_skips;
volatile unsigned long tv_video_blit_slow;

/* Set when a copy was left running past its budget: the engine still owns the
   page it is writing, so the next page copy must wait for it to retire before
   that page is drawn into again. */
static int engine_pending;

/* The total a page copy gives an outstanding operation before concluding the
   engine is not merely starved.  Twelve times the 100 ms this port used to
   wait: a copy slowed by arbitration is expected, one that has not retired in
   1.2 s is not. */
#define ENGINE_STALL_CYCLES ((TV_CORE_HZ / 10u) * 12u)        /* 1.2 s */

/* The RTL takes a start only when it is idle -- `go = !busy && (req_s[1] !=
   ack_tog)` in fpga/ae350_ddr3/blit_stream.v -- so an operation offered while
   BUSY is dropped, not queued.  Every caller therefore waits for idle before
   starting.  Two spare frames' worth is enough for a copy already in flight
   to retire. */
#define ENGINE_IDLE_WAIT_CYCLES ((TV_CORE_HZ / 10u) * 2u)   /* 200 ms */

/* How long a whole-page copy may take before the A25 makes that copy instead.
   Four times the 23.5 ms an unobstructed copy costs, so a copy that is only
   slowed by arbitration still finishes here and the present stays on the
   engine. */
#define PAGE_COPY_WAIT_CYCLES ((TV_CORE_HZ / 10u) * 4u)     /* 400 ms */

/* Wait for the engine to report idle.  Returns 1 when it is, 0 when the budget
   ran out and the caller must not start anything. */
static int engine_wait_idle(uint32_t cycles)
{
    uint32_t give_up = tv_cycles() + cycles;
    uint32_t status;

    while ((status = TV_BLIT_STATUS) & TV_BLIT_STATUS_BUSY) {
        if ((int32_t)(tv_cycles() - give_up) > 0)
            return 0;
        if (sched_yield)
            sched_yield();
    }
    return 1;
}

/* ------------------------------------------------------- the cursor overlay
 *
 * VCMI draws its cursor into the screen surface, which with zero-copy is the
 * frame page itself, so the arrow becomes part of the page's content and only
 * an explicit erase can remove it.  The erase used to happen on the page a
 * present handed back, which left the page that had just been *shown* holding
 * an arrow at an old position forever -- one more each frame, which is the
 * trail, and two pages carrying different numbers of arrows is the flicker.
 *
 * MiSTer-VCMI never meets this because its present copies the whole screen
 * over the whole window every frame, so the cursor is wiped by construction;
 * that costs a full 3.7 MB page copy here (27 ms), which is the trade this
 * port declined.  The invariant is worth keeping though: no page may persist
 * the cursor.  So the pixels under the arrow are saved from the draw page just
 * before VCMI draws it, and written back to *both* pages at every present.
 * That is 6 KiB a page for a 40x40 arrow, and after it neither page holds the
 * arrow, so no page can carry a ghost into a later frame. */
#define CURSOR_MAX_PX 96
static uint8_t cursor_clean[CURSOR_MAX_PX * CURSOR_MAX_PX * 4];
static SDL_Rect cursor_rect;      /* where the arrow is this frame */
static int cursor_valid;          /* cursor_clean holds this rect's content */
/* The arrow baked into each page, and where.  A page cannot simply be cleaned
   while it is the one on screen -- the raster reads that memory continuously,
   so erasing the arrow there removes the visible cursor, which is exactly what
   a first version of this did.  Instead each page keeps the arrow it is shown
   with, and is cleaned at this rect the next time it becomes the draw page,
   before anything is drawn into it. */
static SDL_Rect page_arrow[2];
static int page_arrow_valid[2];

/* Called by CursorSoftware::saveUnderlay before it draws the arrow, while the
   draw page still holds the content there.  Out-of-range or oversized rects
   disable the overlay rather than clamp, since a partial save would leave part
   of the arrow behind. */
void SDL_TinyVCMISaveCursorRect(int x, int y, int w, int h)
{
    int row;

    cursor_valid = 0;
    if (w <= 0 || h <= 0 || w > CURSOR_MAX_PX || h > CURSOR_MAX_PX) {
        return;
    }
    if (x < 0 || y < 0 || x + w > WIN_W || y + h > WIN_H) {
        return;
    }
    for (row = 0; row < h; row++) {
        const size_t off = (size_t)(y + row) * TV_VID_STRIDE + (size_t)x * 4u;
        SDL_memcpy(cursor_clean + (size_t)row * (size_t)w * 4u, win_page(draw) + off,
                   (size_t)w * 4u);
    }
    cursor_rect.x = x;
    cursor_rect.y = y;
    cursor_rect.w = w;
    cursor_rect.h = h;
    cursor_valid = 1;
}

/* Copy a rectangle of clean pixels from `src` into `dst`. */
static void copy_back(uint8_t *dst, const uint8_t *src, const SDL_Rect *r)
{
    int row;

    for (row = 0; row < r->h; row++) {
        const size_t off = (size_t)(r->y + row) * TV_VID_STRIDE + (size_t)r->x * 4u;
        SDL_memcpy(dst + off, src + off, (size_t)r->w * 4u);
    }
}

/* Move one rectangle with the engine.  Returns 0 when it is in the DDR3
   afterwards, 1 when the engine did not take it and the caller must copy it on
   the A25. */
static int blit_rect(uint8_t *dst, const uint8_t *src, int x, int y, int w, int h)
{
    const size_t off = (size_t)y * TV_VID_STRIDE + (size_t)x * 4u;
    uint32_t give_up, status, want;

    if (blit_dead || TV_VID_ID != TV_VID_ID_VALUE) {
        tv_video_blit_reason = 1;
        goto not_taken;
    }
    /* A start offered while the engine is busy is dropped by the RTL, and a
       copy left running past its budget still owns the page it is writing --
       which is this present's draw page, since a present's copy writes into
       the page the program is pointed at next.  So an outstanding copy is
       waited for, generously: a starved one is slow, not lost. */
    if (engine_pending || (TV_BLIT_STATUS & TV_BLIT_STATUS_BUSY)) {
        if (!engine_wait_idle(ENGINE_STALL_CYCLES)) {
            /* It has now had 1.2 s and has not retired.  That is not
               arbitration any more, so stop asking rather than freeze every
               present behind a wait. */
            tv_video_blit_reason = 5;
            printf("TVBLITSTUCK engine busy after %lu ms; giving up on it, frame=%lu\n",
                   (unsigned long)(ENGINE_STALL_CYCLES / (TV_CORE_HZ / 1000u)),
                   tv_video_frames);
            goto fault;
        }
        engine_pending = 0;
    }
    /* The start is taken, or refused, on the write: STATUS shows busy or ERR
       from the next read, so there is no waiting for busy to rise. */
    tv_blit_start(TV_BLIT_OP_COPY, (uint32_t)(uintptr_t)(dst + off), TV_VID_STRIDE,
                  (uint32_t)(uintptr_t)(src + off), TV_VID_STRIDE,
                  (uint32_t)w, (uint32_t)h);
    give_up = tv_cycles() + PAGE_COPY_WAIT_CYCLES;
    while ((status = TV_BLIT_STATUS) & TV_BLIT_STATUS_BUSY) {
        if ((int32_t)(tv_cycles() - give_up) > 0) {
            tv_video_blit_reason = 2;
            goto slow;
        }
        /* Let the other threads run while the engine works (entry 96).  A page
           copy takes 23.5 ms and the scheduler is cooperative, so a bare spin
           starves every other thread for that long.  The destination's cached
           lines are invalidated after the wait anyway. */
        if (sched_yield) {
            sched_yield();
        }
    }
    if ((status & (TV_BLIT_STATUS_DONE | TV_BLIT_STATUS_ERR)) != TV_BLIT_STATUS_DONE) {
        tv_video_blit_reason = 1;
        goto fault;
    }
    /* The engine counts the words it wrote, so any other count is a rectangle
       not wholly in the DDR3.  Each row covers the words from its first pixel's
       to its last's. */
    want = (((uint32_t)x & 7u) + (uint32_t)w - 1u) / 8u + 1u;
    if (TV_BLIT_COUNT != want * (uint32_t)h) {
        tv_video_blit_reason = 3;
        goto fault;
    }
    tv_video_blit_calls++;
    tv_video_blit_px += (unsigned long)w * (unsigned long)h;
    return 0;

fault:
    /* A wrong ID, an ERR bit or a bad word count: the engine is not doing what
       it is told, so it is not asked again.  Say so once. */
    if (!blit_dead) {
        printf("TVBLITFAIL reason=%lu status=%08lx rect=%d,%d,%dx%d dstpage=%d frame=%lu\n",
               (unsigned long)tv_video_blit_reason, (unsigned long)status,
               x, y, w, h, dst == win_page(0) ? 0 : 1, tv_video_frames);
    }
    blit_dead = 1;
    /* fall through */
not_taken:
    tv_video_blit_fail++;
    return 1;

slow:
    /* The engine took it but did not finish inside the budget.  It is not
       dead: leave it alone to retire and copy this rectangle on the A25.  The
       bytes are the same as the copy the engine is making, so the two cannot
       disagree about this rectangle; what the copy must not do is land in the
       page afterwards, which is what engine_pending guards. */
    engine_pending = 1;
    tv_video_blit_slow++;
    if (tv_video_blit_slow == 1) {
        printf("TVBLITSLOW first overrun: rect=%d,%d,%dx%d frame=%lu\n",
               x, y, w, h, tv_video_frames);
    }
    tv_video_blit_fail++;
    return 1;
}

/* Copy a rectangle, the same in both pages, with the engine and the A25 only
   once the engine has failed.  The D-cache must already be written back and
   invalidated, and it is left as it was: a memcpy leaves the destination's
   lines dirty, and the caller's write-back after the copies publishes them. */
/* A page copy below this many pixels stays on the A25.  The engine reports the
   words it started, not what they hold, so a page copy it makes has no check of
   its own; the verifier above (tv_video_check) has twice now caught it writing
   the wrong bytes into a small rectangle, which leaves a mark on one page that
   the other does not have -- the pointer's ghost, and a button that shimmers
   while the two pages disagree.  A rectangle this small costs almost nothing to
   copy on the A25: the pointer's 40x40 is 6 KiB against the engine's per-copy
   setup.  Large rectangles, where the engine earns its place, are unchanged. */
#define PAGE_COPY_MIN_PX 65536u   /* 256x256 */

static void copy_area(uint8_t *dst, const uint8_t *src, int x, int y, int w, int h)
{
    int row;

    if (w <= 0 || h <= 0)
        return;
    if ((long)w * (long)h >= (long)PAGE_COPY_MIN_PX &&
        blit_rect(dst, src, x, y, w, h) == 0)
        return;
    for (row = y; row < y + h; row++) {
        const size_t off = (size_t)row * TV_VID_STRIDE + (size_t)x * 4u;
        SDL_memcpy(dst + off, src + off, (size_t)w * 4u);
    }
}

/* Carry a rectangle of the drawn page onto the page held for the raster. */
static void copy_rect(uint8_t *dst, const uint8_t *src, const SDL_Rect *r)
{
    copy_area(dst, src, r->x, r->y, r->w, r->h);
}

/* Diagnostic (tv_video_check): did the rectangle the copy just made land in the
   destination page?  The engine reports the number of words it started, not
   what they hold, so nothing so far has checked the pixels a page copy
   produced; entry 88 of the core log found the engine completing a fetch and
   writing a wrong word, and a page copy is what carries the pointer's erase to
   the page the next frame is drawn into.  Compared bytewise, since a wrong
   word need not be wrong in every byte. */
static void verify_rect(const uint8_t *dst, const uint8_t *src, const SDL_Rect *r)
{
    long bad = 0, first_x = -1, first_y = -1;
    int row, col;

    for (row = r->y; row < r->y + r->h; row++) {
        const size_t off = (size_t)row * TV_VID_STRIDE + (size_t)r->x * 4u;
        for (col = 0; col < r->w * 4; col++) {
            if (dst[off + col] != src[off + col]) {
                if (first_x < 0) {
                    first_x = r->x + col / 4;
                    first_y = row;
                }
                bad++;
            }
        }
    }
    if (bad) {
        printf("TVCP copy bad=%ld rect=%d,%d,%dx%d first=%ld,%ld frame=%lu\n",
               bad, r->x, r->y, r->w, r->h, first_x, first_y, tv_video_frames);
    }
}

/* ---------------------------------------------------------- surface copies
 *
 * SDL_BlitCopy -- the program's opaque copies between 32-bit surfaces, which
 * is how VCMI puts its battlefield, its map and its windows on the screen --
 * hands its copies here first (sdl2-tinyvcmi-engineblit.patch).  In a battle
 * they were 36 per cent of the A25's time, all of it SDL_memcpy (core-log
 * entry 91).  The engine takes a copy when both sides are in the DDR3, sit at
 * the same pixel of their 32-byte words and have strides equal in their low
 * five bits; SDL's surfaces are 32-byte aligned for it (the same patch).
 * BlitNtoNKey's keyed blits between 32-bit pixels come here the same way
 * for the engine's COLORKEY op (sdl2-tinyvcmi-enginekey.patch): they drew
 * VCMI's 24-bit pictures, once converted at load, a byte at a time.
 *
 * The D-cache is written back and invalidated before every start, for the
 * same reasons as the page copies above, and it is a whole-cache operation, so
 * a copy below SBLIT_MIN_PX stays on the A25, where it is cheaper. */
#define SBLIT_MIN_PX 4096u
/* A palette blit's floor.  At 1,024 the adventure map's 32x32 terrain tiles
   went to the engine, about 55 a frame while panning, and panning was no
   faster (105 to 110 frames in 10 s against 107 to 135 at 4,096): each blit's
   whole-cache write-back and its wait cost what converting the tile on the A25
   does (core-log entry 47).  A lower floor needs those made per blit first. */
#define PAL8_MIN_PX SBLIT_MIN_PX

/* Set by the program to keep its surface copies on the A25 (an A/B switch). */
int tv_video_sblit_off;
/* Set by the program to keep only its 8-bit palette blits on the A25: ops 3
   and 4 need the palette-reload fix (entry 43), which a bitstream without it
   answers with a wrong word count, and that one fault turns the engine off for
   the page copies too. */
int tv_video_pal8_off;
volatile unsigned long tv_video_sblit_calls;
volatile unsigned long tv_video_sblit_px;
volatile unsigned long tv_video_sblit_small_px;
volatile unsigned long tv_video_sblit_align_px;
/* The same refusals split by cause, for the profiler's TVBLT line: 32-bit
   copies whose source and destination sit at different pixels of their 32-byte
   words (lane), whose pitches do (stride), or that fail another check (other);
   and the palette blits left to the A25 as too small or refused.  On an image
   that realigns (R32) lane and stride stay 0. */
volatile unsigned long tv_video_ref_lane_px;
volatile unsigned long tv_video_ref_stride_px;
volatile unsigned long tv_video_ref_other_px;
volatile unsigned long tv_video_pal8_small_px;
volatile unsigned long tv_video_pal8_align_px;
volatile unsigned long tv_video_skey_px;

/* Which surfaces the lane and stride refusals come from, for the profiler's
   TVREF lines: one entry a cause and pitch pair, since a surface's pitch names
   it, with the widest rectangle seen.  The last entry takes whatever no longer
   finds a free one, with its pitches left 0. */
#define REF_ENTRIES 16
static struct ref_entry {
    uint32_t calls, px, w, h;
    uint16_t dst_pitch, src_pitch;
    char cause;                           /* 'l' lane, 's' stride, '+' the rest */
} ref_table[REF_ENTRIES];

static void ref_note(char cause, uint32_t w, uint32_t h, uint32_t dst_pitch,
                     uint32_t src_pitch)
{
    struct ref_entry *e = ref_table;
    int i;

    for (i = 0; i < REF_ENTRIES - 1; i++, e++) {
        if (e->calls == 0) {
            e->cause = cause;
            e->dst_pitch = (uint16_t)dst_pitch;
            e->src_pitch = (uint16_t)src_pitch;
            break;
        }
        if (e->cause == cause && e->dst_pitch == dst_pitch && e->src_pitch == src_pitch) {
            break;
        }
    }
    if (i == REF_ENTRIES - 1) {
        e->cause = '+';
    }
    e->calls++;
    e->px += w * h;
    if (w * h > e->w * e->h) {
        e->w = w;
        e->h = h;
    }
}

/* Entry i as cause, calls, pixels, width, height, destination and source pitch;
   0 when there is no such entry. */
int tv_video_ref_entry(int i, uint32_t out[7])
{
    const struct ref_entry *e;

    if (i < 0 || i >= REF_ENTRIES || ref_table[i].calls == 0) {
        return 0;
    }
    e = &ref_table[i];
    out[0] = (uint32_t)e->cause;
    out[1] = e->calls;
    out[2] = e->px;
    out[3] = e->w;
    out[4] = e->h;
    out[5] = e->dst_pitch;
    out[6] = e->src_pitch;
    return 1;
}

/* The words the engine writes for a w x h rectangle of 32-bit destination
   pixels starting at byte address d with a pitch of `pitch` bytes: each row
   covers the 32-byte words from its first pixel's to its last's.  A row's
   offset inside its word moves by the pitch, so the rows only all cost the same
   when the pitch is a multiple of 32 bytes; a packed 575-pixel surface (pitch
   2,300) puts 73 words in six rows of every eight and 72 in the other two, and
   counting every row as the first one wrongly called the engine's 42,558 words
   for 575x585 a fault against 42,120 and turned it off (core-log entry 47). */
/* Whether the engine realigns misaligned 32-bit blits itself: -1 until the
   first surface blit reads BLIT_CTRL bit 8. */
static int engine_r32 = -1;

static uint32_t rect_words(uint32_t d, uint32_t pitch, uint32_t w, uint32_t h)
{
    const uint32_t step = (pitch >> 2) & 7u;
    uint32_t o = (d >> 2) & 7u, total = 0, row;

    for (row = 0; row < h; row++) {
        total += (o + w - 1u) / 8u + 1u;
        o = (o + step) & 7u;
    }
    return total;
}

/* Wait for a surface blit just started, letting the other threads run as
   blit_rect does.  Returns 1 with the final STATUS, 0 when the budget ran out. */
static int engine_finish(uint32_t *status)
{
    const uint32_t give_up = tv_cycles() + BLIT_WAIT_CYCLES;
    const uint32_t phase = tv_prof_phase;
    int ok = 1;

    tv_prof_phase = TV_PHASE_ENGINE;
    while ((*status = TV_BLIT_STATUS) & TV_BLIT_STATUS_BUSY) {
        if ((int32_t)(tv_cycles() - give_up) > 0) {
            ok = 0;
            break;
        }
        if (sched_yield) {
            sched_yield();
        }
    }
    tv_prof_phase = phase;
    return ok;
}

/* Blit w x h 32-bit pixels with the engine, COPY or COLORKEY.  Returns 0
   when the blit is in the DDR3, nonzero when the caller must make it. */
static int engine_rect(uint32_t op, uint32_t key, void *dst, int dst_pitch,
                       const void *src, int src_pitch, int w, int h)
{
    const uint32_t d = (uint32_t)(uintptr_t)dst, s = (uint32_t)(uintptr_t)src;
    const unsigned long px = (unsigned long)w * (unsigned long)h;
    uint32_t status = 0, want;

    if (blit_dead || tv_video_sblit_off || w <= 0 || h <= 0) {
        return 1;
    }
    if (px < SBLIT_MIN_PX) {
        tv_video_sblit_small_px += px;
        return 1;
    }
    if ((d & 0xc0000003u) != 0x40000000u || (s & 0xc0000003u) != 0x40000000u ||
        w > 0xffff || h > 0xffff ||
        dst_pitch <= 0 || src_pitch <= 0 || dst_pitch > 0xfffc || src_pitch > 0xfffc ||
        ((dst_pitch | src_pitch) & 3) != 0 ||
        TV_VID_ID != TV_VID_ID_VALUE) {
        tv_video_sblit_align_px += px;
        tv_video_ref_other_px += px;
        return 1;
    }
    if (engine_r32 < 0) {
        engine_r32 = (TV_BLIT_CTRL & TV_BLIT_CTRL_R32) != 0;
    }
    if (!engine_r32 && ((d ^ s) & 0x1cu) != 0) {
        tv_video_sblit_align_px += px;
        tv_video_ref_lane_px += px;
        ref_note('l', (uint32_t)w, (uint32_t)h, (uint32_t)dst_pitch, (uint32_t)src_pitch);
        return 1;
    }
    if (!engine_r32 && h > 1 && ((dst_pitch ^ src_pitch) & 0x1c) != 0) {
        tv_video_sblit_align_px += px;
        tv_video_ref_stride_px += px;
        ref_note('s', (uint32_t)w, (uint32_t)h, (uint32_t)dst_pitch, (uint32_t)src_pitch);
        return 1;
    }
    /* The engine takes a start only when idle, so a surface blit that finds it
       busy is made on the A25 instead.  These are small and frequent, and
       waiting here would stall the caller behind a whole-page copy; the page
       copy is what waits its turn (blit_rect), because a present needs it. */
    if (!engine_wait_idle(ENGINE_IDLE_WAIT_CYCLES)) {
        tv_video_blit_busy_skips++;
        return 1;
    }
    /* The source's newest pixels are in the cache, and the destination's
       cached lines would be written back over the copy later. */
    engine_sync();
    TV_BLIT_KEY = key;
    tv_blit_start(op, d, (uint32_t)dst_pitch, s, (uint32_t)src_pitch,
                  (uint32_t)w, (uint32_t)h);
    if (!engine_finish(&status)) {
        /* Slow, not dead: the engine gets this one eventually and the A25
           makes it now.  Same bytes either way. */
        tv_video_blit_slow++;
        tv_video_blit_fail++;
        return 1;
    }
    if ((status & (TV_BLIT_STATUS_DONE | TV_BLIT_STATUS_ERR)) != TV_BLIT_STATUS_DONE) {
        tv_video_blit_reason = 1;
        goto failed;
    }
    want = rect_words(d, (uint32_t)dst_pitch, (uint32_t)w, (uint32_t)h);
    if (TV_BLIT_COUNT != want) {
        tv_video_blit_reason = 3;
        goto failed;
    }
    /* Anything that ran during the wait (a thread switch, the profiler) may
       have brought the destination's old lines back into the cache. */
    tv_dcache_wbinval();
    tv_video_sblit_calls++;
    tv_video_sblit_px += px;
    if (op == TV_BLIT_OP_COLORKEY) {
        tv_video_skey_px += px;
    }
    return 0;
failed:
    /* An ERR bit or a bad word count: the engine is not doing what it is told,
       so nothing more is asked of it.  A copy it did not finish is made whole
       by the caller on the A25. */
    tv_video_blit_fail++;
    if (!blit_dead) {
        printf("TVBLITFAIL surface reason=%lu status=%08lx rect=%dx%d dstpage=%d frame=%lu\n",
               (unsigned long)tv_video_blit_reason, (unsigned long)status,
               w, h, (d >= (uint32_t)(uintptr_t)page[0] &&
                      d < (uint32_t)(uintptr_t)(page[1] + PAGE_BYTES)) ? 1 : -1,
               tv_video_frames);
    }
    blit_dead = 1;
    return 1;
}

int SDL_TinyVCMIEngineCopy(void *dst, int dst_pitch, const void *src, int src_pitch,
                           int w, int h)
{
    return engine_rect(TV_BLIT_OP_COPY, 0, dst, dst_pitch, src, src_pitch, w, h);
}

/* SDL's BlitNtoNKey hands its keyed blits between 32-bit pixels here
   (sdl2-tinyvcmi-enginekey.patch): source pixels equal to key in bits 23:0
   are left out, as SDL leaves them. */
int SDL_TinyVCMIEngineKey(void *dst, int dst_pitch, const void *src, int src_pitch,
                          int w, int h, uint32_t key)
{
    return engine_rect(TV_BLIT_OP_COLORKEY, key, dst, dst_pitch, src, src_pitch, w, h);
}

/* ---- an 8-bit source through a palette, the engine's ops 3 and 4 ----

   SDL's Blit1to4 and Blit1to4Key look each source byte up in a 256-entry
   table of destination-format colours (Blit1to4Info's info->table), which
   is exactly the shape the engine's palette wants: 256 entries of 32-bit
   ARGB, the first 256-bit word named by BLIT_PAL.  The table is therefore
   copied into a DDR3 buffer and handed over, not converted.

   The engine keys on an entry's alpha being 0, which is how it expresses
   both SDL's colour key and VCMI's transparent palette entries in one
   mechanism, so the copy forces every alpha to 255 and then, for a keyed
   blit, clears the key entry's.  That reproduces SDL, which compares the
   source *index* with the key rather than the looked-up colour: Heroes 3
   palettes repeat colours, and a colour compare would also drop entries
   that merely share the key's.

   One deliberate difference from SDL: every entry's alpha is written as
   255.  SDL would copy a partially transparent palette entry's alpha
   through, but the engine keys on alpha 0, so a palette entry with alpha 0
   would be silently skipped by a non-keyed blit where SDL writes it.  The
   destination here is the opaque frame buffer, so writing 255 is both what
   the blit meant and what keeps the two in step. */

#define PAL8_ENTRIES 256u
/* A key no source index can equal, so the caller means Blit1to4. */
#define PAL8_NO_KEY  0xffffffffu
#define PAL8_BYTES   (PAL8_ENTRIES * 4u)

static uint32_t pal8_table[PAL8_ENTRIES] __attribute__((aligned(32)));
static uint32_t pal8_owner;      /* whose table is loaded, or 0 for none */
static uint32_t pal8_key;
static int      pal8_valid;

volatile unsigned long tv_video_pal8_calls;
volatile unsigned long tv_video_pal8_px;

/* A comparison rather than a version counter: SDL has no version, and the
   1 KiB is cheap next to the blit it serves.  Returns 1 when the table has
   to be re-read by the engine. */
static int pal8_load(const uint32_t *table, uint32_t key, int keyed)
{
    uint32_t i, v;
    int changed = 0;

    for (i = 0; i < PAL8_ENTRIES; i++) {
        v = table[i] | 0xff000000u;         /* every entry opaque ... */
        if (changed == 0 && pal8_table[i] != v) {
            changed = 1;
        }
        pal8_table[i] = v;
    }
    if (keyed && key < PAL8_ENTRIES) {
        /* ... except the key's, which the engine leaves alone. */
        v = pal8_table[key] & 0x00ffffffu;
        if (pal8_table[key] != v) {
            changed = 1;
        }
        pal8_table[key] = v;
    }
    if (!pal8_valid || changed || pal8_key != (keyed ? (key | 0x80000000u) : 0u)) {
        /* A table the engine has not read, or a different one at the same
           address: bit 0 asks it to read the 1 KiB again.
           BLIT_PAL takes the table's BYTE address: exts_video extracts
           hwdata[29:5] to form the 256-bit word address itself.  Pre-shifting
           it here made the register shift a second time and the engine read a
           palette from unrelated memory, which drew the menu's buttons as
           rainbow garbage on green (core-log entry 43).  The low five bits are
           the reload flag and an address's, so writing `byte | 1` is safe:
           they are discarded for the address. */
        TV_BLIT_PAL = (uint32_t)(uintptr_t)pal8_table | 1u;
    }
    pal8_valid = 1;
    pal8_key = keyed ? (key | 0x80000000u) : 0u;
    return 0;
}

/* Blit w x h from an 8-bit source through `table` to 32-bit pixels.
   Returns 0 when the engine drew it, nonzero when the A25 must. */
int SDL_TinyVCMIEnginePal8(void *dst, int dst_pitch, const void *src, int src_pitch,
                           int w, int h, const uint32_t *table, uint32_t key)
{
    const uint32_t d = (uint32_t)(uintptr_t)dst, s = (uint32_t)(uintptr_t)src;
    const unsigned long px = (unsigned long)w * (unsigned long)h;
    const uint32_t op = (key == PAL8_NO_KEY) ? TV_BLIT_OP_PAL8 : TV_BLIT_OP_PAL8KEY;
    uint32_t status = 0, want = 0;

    if (blit_dead || tv_video_sblit_off || tv_video_pal8_off ||
        w <= 0 || h <= 0 || table == 0) {
        return 1;
    }
    if (px < PAL8_MIN_PX) {
        tv_video_sblit_small_px += px;
        tv_video_pal8_small_px += px;
        return 1;
    }
    /* The destination is 32-bit pixels, so its address and stride keep the
	   32-bit ops' alignment; the source is one byte a pixel in its own
	   buffer, so neither its address nor its pitch need be a multiple of
	   four -- an 8-bit pitch usually is not.  The engine anchors it. */
    if ((d & 0xc0000003u) != 0x40000000u || (s & 0xc0000000u) != 0x40000000u ||
        w > 0xffff || h > 0xffff ||
        dst_pitch <= 0 || src_pitch <= 0 ||
        dst_pitch > 0xfffc || src_pitch > 0xfffc ||
        (dst_pitch & 3) != 0 ||
        TV_VID_ID != TV_VID_ID_VALUE) {
        tv_video_sblit_align_px += px;
        tv_video_pal8_align_px += px;
        return 1;
    }
    if (!engine_wait_idle(ENGINE_IDLE_WAIT_CYCLES)) {
        tv_video_blit_busy_skips++;
        return 1;
    }
    /* The table is written first: engine_sync writes the cache back, and a
       table written after it would be read by the engine as stale bytes. */
    pal8_load(table, key, key == PAL8_NO_KEY ? 0 : 1);
    engine_sync();
    tv_blit_start(op, d, (uint32_t)dst_pitch, s, (uint32_t)src_pitch,
                  (uint32_t)w, (uint32_t)h);
    if (!engine_finish(&status)) {
        tv_video_blit_slow++;
        tv_video_blit_fail++;
        return 1;
    }
    if ((status & (TV_BLIT_STATUS_DONE | TV_BLIT_STATUS_ERR)) != TV_BLIT_STATUS_DONE) {
        tv_video_blit_reason = 1;
        goto failed;
    }
    want = rect_words(d, (uint32_t)dst_pitch, (uint32_t)w, (uint32_t)h);
    if (TV_BLIT_COUNT != want) {
        tv_video_blit_reason = 3;
        goto failed;
    }
    tv_dcache_wbinval();
    tv_video_sblit_calls++;
    tv_video_sblit_px += px;
    tv_video_pal8_calls++;
    tv_video_pal8_px += px;
    return 0;
failed:
    tv_video_blit_fail++;
    if (!blit_dead) {
        printf("TVBLITFAIL pal8 reason=%lu status=%08lx rect=%dx%d frame=%lu "
               "count=%lu want=%lu dst=%08lx dpitch=%d src=%08lx spitch=%d key=%lx\n",
               (unsigned long)tv_video_blit_reason, (unsigned long)status,
               w, h, tv_video_frames, (unsigned long)TV_BLIT_COUNT,
               (unsigned long)want, (unsigned long)d, dst_pitch,
               (unsigned long)s, src_pitch, (unsigned long)key);
    }
    blit_dead = 1;
    return 1;
}

/* Diagnostic, off unless the program sets it before its first present: the
   page copies are verified byte for byte (verify_rect) and a bounded dirty box
   is compared after them (TVPG).  Whole-page comparisons were removed in entry
   92: they printed through SDL_Log, which does not reach this board's UART, so
   they reported nothing while costing two 3.7 MB reads a present. */
int tv_video_check;

/* One present in this many gets its marks checked against the pages
   (mark_census, TVMARK), which reads both pages whole. */
#define MARK_EVERY 30u

/* How many pixels differ between the pages inside `in`, leaving out those
   inside `out` (NULL for none), and their bounding box. */
static unsigned long page_diff(const SDL_Rect *in, const SDL_Rect *out, SDL_Rect *box)
{
    unsigned long n = 0;
    int x0 = (int)WIN_W, y0 = (int)WIN_H, x1 = -1, y1 = -1;
    int x, y;

    for (y = in->y; y < in->y + in->h; y++) {
        const uint32_t *a = (const uint32_t *)(win_page(0) + (size_t)y * TV_VID_STRIDE);
        const uint32_t *b = (const uint32_t *)(win_page(1) + (size_t)y * TV_VID_STRIDE);
        const int skip = out && y >= out->y && y < out->y + out->h;

        for (x = in->x; x < in->x + in->w; x++) {
            if (skip && x >= out->x && x < out->x + out->w) {
                x = out->x + out->w - 1;
                continue;
            }
            if (a[x] != b[x]) {
                n++;
                if (x < x0) x0 = x;
                if (x > x1) x1 = x;
                if (y < y0) y0 = y;
                if (y > y1) y1 = y;
            }
        }
    }
    box->x = x0;
    box->y = y0;
    box->w = x1 - x0 + 1;
    box->h = y1 - y0 + 1;
    /* The reads left clean lines of both pages in the D-cache, and the engine
       may write either page next. */
    tv_dcache_wbinval();
    return n;
}


/* Diagnostic (tv_video_check, printed as TVMARK): are the frame's marks the
   whole of what the frame changed?  A rectangle copy is only safe if every
   pixel that differs between the two pages lies inside a marked rectangle;
   that is exactly what entry 96 gave up on, and the counters in TVDIRTY
   cannot answer it, since they report what the marks claim and not what the
   pages hold.  Counted before the copy, so a disagreement is the marking's
   and not the copy's: `all` is every differing pixel, `in` those inside a
   mark, `out` those outside every mark, and `outbox` their box.  out=0 means
   a rectangle copy carries the frame; out>0 says by how much the marks miss. */
static void mark_census(const SDL_Rect *r, int n, unsigned long *all,
                        unsigned long *in, unsigned long *out, SDL_Rect *outbox)
{
    unsigned long a = 0, o = 0;
    int x0 = (int)WIN_W, y0 = (int)WIN_H, x1 = -1, y1 = -1;
    int x, y, k;

    for (y = 0; y < (int)WIN_H; y++) {
        const uint32_t *pa = (const uint32_t *)(win_page(0) + (size_t)y * TV_VID_STRIDE);
        const uint32_t *pb = (const uint32_t *)(win_page(1) + (size_t)y * TV_VID_STRIDE);

        for (x = 0; x < (int)WIN_W; x++) {
            if (pa[x] == pb[x]) {
                continue;
            }
            a++;
            for (k = 0; k < n; k++) {
                if (x >= r[k].x && x < r[k].x + r[k].w &&
                    y >= r[k].y && y < r[k].y + r[k].h) {
                    break;
                }
            }
            if (k < n) {
                continue;
            }
            o++;
            if (x < x0) x0 = x;
            if (x > x1) x1 = x;
            if (y < y0) y0 = y;
            if (y > y1) y1 = y;
        }
    }
    /* The reads left clean lines of both pages in the D-cache. */
    tv_dcache_wbinval();
    *all = a;
    *in = a - o;
    *out = o;
    outbox->x = x1 < 0 ? 0 : x0;
    outbox->y = x1 < 0 ? 0 : y0;
    outbox->w = x1 < 0 ? 0 : x1 - x0 + 1;
    outbox->h = x1 < 0 ? 0 : y1 - y0 + 1;
}

/* Clamp rectangles to the page, dropping empty ones, and give their bounding
   box.  SDL's rectangles are already within the window, but a float rect can
   round outside it.  Returns how many are left. */
static int clamp_rects(SDL_Rect *r, int n, SDL_Rect *box)
{
    int i, k = 0, x1 = 0, y1 = 0;

    box->x = (int)WIN_W;
    box->y = (int)WIN_H;
    for (i = 0; i < n; i++) {
        SDL_Rect c = r[i];
        if (c.x < 0) { c.w += c.x; c.x = 0; }
        if (c.y < 0) { c.h += c.y; c.y = 0; }
        if (c.x + c.w > WIN_W) { c.w = WIN_W - c.x; }
        if (c.y + c.h > WIN_H) { c.h = WIN_H - c.y; }
        if (c.w <= 0 || c.h <= 0) {
            continue;
        }
        r[k++] = c;
        if (c.x < box->x) box->x = c.x;
        if (c.y < box->y) box->y = c.y;
        if (c.x + c.w > x1) x1 = c.x + c.w;
        if (c.y + c.h > y1) y1 = c.y + c.h;
    }
    box->w = k ? x1 - box->x : 0;
    box->h = k ? y1 - box->y : 0;
    return k;
}

/* Diagnostic: the interval between successive presents, in 1 ms buckets, and
   the time each present itself takes.  The adventure map's animation advances
   on 180 ms steps and can only be sampled at a present, so what the eye sees is
   decided by how evenly presents fall -- not by the mean rate.  Equal buckets
   mean a steady cadence; a spread across two adjacent buckets is the beat that
   reads as stutter.  Printed on its own line by firmware/rt/profile.c. */
/* Diagnostic: what a dirty-rectangle copy would have carried, against the
   whole-page copy the present actually makes.  The present already has the
   frame's rectangle list and its bounding box; this records how many pixels
   those rectangles cover, so the cost of going back to dirty rectangles can be
   judged instead of guessed.  `box_px` is the bounding box and `rect_px` the
   rectangles themselves: a copy can only be made a rectangle at a time, so the
   box is what a naive version would cost and `rect_px` the best case. */
volatile unsigned long tv_video_dirty_presents;
volatile unsigned long tv_video_dirty_rect_px;
volatile unsigned long tv_video_dirty_box_px;
volatile unsigned long tv_video_dirty_nrects;
volatile unsigned long tv_video_whole_px;

volatile unsigned long tv_video_period_bucket[9];
volatile unsigned long tv_video_period_sum;
volatile unsigned long tv_video_period_n;
volatile unsigned long tv_video_period_max;
volatile unsigned long tv_video_present_sum;
volatile unsigned long tv_video_present_max;
static uint32_t tv_video_period_last;

static void present_sample(uint32_t start)
{
    const uint32_t now = tv_cycles();
    const uint32_t ms = (now - tv_video_period_last) / (TV_CORE_HZ / 1000u);
    const uint32_t in = (now - start) / (TV_CORE_HZ / 1000u);
    int b;

    if (tv_video_period_last) {
        if (ms < 40) b = 0;
        else if (ms < 60) b = 1;
        else if (ms < 80) b = 2;
        else if (ms < 90) b = 3;
        else if (ms < 100) b = 4;
        else if (ms < 120) b = 5;
        else if (ms < 160) b = 6;
        else if (ms < 250) b = 7;
        else b = 8;
        tv_video_period_bucket[b]++;
        tv_video_period_sum += ms;
        tv_video_period_n++;
        if (ms > tv_video_period_max)
            tv_video_period_max = ms;
    }
    tv_video_present_sum += in;
    if (in > tv_video_present_max)
        tv_video_present_max = in;
    tv_video_period_last = now;
    tv_prof_frame(ms);
}

static int present_impl(_THIS, SDL_Window *window,
                        const SDL_Rect *rects, int numrects);

int TINYVCMI_UpdateWindowFramebuffer(_THIS, SDL_Window *window,
                                     const SDL_Rect *rects, int numrects)
{
    const uint32_t start = tv_cycles();
    const int rc = present_impl(_this, window, rects, numrects);

    present_sample(start);
    return rc;
}

static int present_impl(_THIS, SDL_Window *window, const SDL_Rect *rects,
                        int numrects)
{
    SDL_Rect drawn[2 * DIRTY_MAX], box, late_box;
    int n, late, i;
    int mark_sampled = 0;

    tv_video_frames++;
    (void)_this;
    (void)rects;   /* SDL's are the whole window; the patch keeps its own */
    (void)numrects;
    if (!window->surface || window->surface->pixels != win_page(draw)) {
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
        const uint32_t phase = tv_prof_phase;

        tv_prof_phase = TV_PHASE_FLOOR;
        while ((uint32_t)(TV_VID_FRAMES - last_vblank) < PRESENT_BLANKS) {
            if (tv_cycles64() > give_up) {
                tv_video_vsync_timeouts++;
                break;
            }
            if (sched_yield) {
                sched_yield();
            }
        }
        tv_prof_phase = phase;
    }
    last_vblank = TV_VID_FRAMES;

    /* The pixels must be in the DDR3 before the raster or the engine reads
       them, and the cache must be empty before the engine writes a page it
       knows nothing about.  This is the write-back the copies below rely on;
       they do not flush again until the present is over, since a flush per row
       would cost more than the copy it published. */
    engine_sync();

    if (!shown) {
        /* The renderer copied the first frame into page 0's window already, so
           starting the raster here shows a finished picture; the other page is
           black and is overwritten before it is ever shown. */
        TV_VID_BASE = (uint32_t)(uintptr_t)page[0];
        TV_VID_CTRL = 1;
        shown = 1;
        draw = 0;
        (void)SDL_TinyVCMIDirtyRects(drawn, DIRTY_MAX);   /* the first frame is the whole screen */
        return 0;
    }

    n = clamp_rects(drawn, SDL_TinyVCMIDirtyRects(drawn, DIRTY_MAX), &box);
    if (n == 0) {
        return 0;                        /* nothing was drawn: nothing to show */
    }

    /* Redraws made by other threads while this frame waited belong to this
       frame now: VCMI holds its interface mutex across the copy, so they have
       already landed in the private screen the renderer copied from.  They are
       still collected so the TVMARK census reports the whole frame. */
    late = clamp_rects(drawn + n, SDL_TinyVCMIDirtyRects(drawn + n, DIRTY_MAX), &late_box);
    if (late) {
        n += late;
    }

    /* Bring the other page level with this one: the whole page, every frame
       (core-log entry 96).

       This replaces the dirty-rectangle copies that entries 91 to 95 iterated
       on, and with them the whole class of fault those entries were chasing.
       The marking was never complete: the adventure map's 27,258 tile blits
       land on the frame buffer's own address while the driver alternates
       which page is current, so 83 per cent of them were rejected, and the
       rectangles that did get through covered 29,378 pixels inside a 740,288
       pixel box.  A frame whose marks are guesses cannot be copied correctly,
       and the two pages then hold different pictures -- which the raster shows
       as flicker on everything inside the map viewport.

       Copying the whole page removes the guess.  It costs 23.5 ms of engine
       time per present (firmware/apps/blit_test), which is why this port
       avoided it; the arithmetic that makes it acceptable is that the game
       targets 30 fps, so the frame is 33.3 ms, and the copy happens while the
       raster shows the frame just flipped to.  The correctness is worth more
       than the milliseconds: an unusable picture is not a fast one.

       Nothing is drawn on a frame that marks no rectangle (a still menu), and
       the pages are already level from the last copy, so that present costs
       nothing. */
    if (n > 0) {
        unsigned long rect_px = 0;
        int k;

        for (k = 0; k < n; k++)
            rect_px += (unsigned long)drawn[k].w * (unsigned long)drawn[k].h;
        tv_video_dirty_presents++;
        tv_video_dirty_rect_px += rect_px;
        tv_video_dirty_box_px += (unsigned long)box.w * (unsigned long)box.h;
        tv_video_dirty_nrects += (unsigned long)n;
        tv_video_whole_px += (unsigned long)WIN_W * (unsigned long)WIN_H;
    }
    /* Are the marks the whole of what changed?  A whole-page read of both
       pages costs more than the copy does, so it is not done on every present:
       one present in MARK_EVERY is sampled, and so is every present that
       carries more than one mark, since those are the frames whose marking is
       in question and a fixed stride would miss them. */
    if (tv_video_check) {
        static unsigned long mark_presents;

        if ((++mark_presents % MARK_EVERY) == 0 || n > 1) {
            unsigned long all, in, out;
            SDL_Rect outbox;

            mark_census(drawn, n, &all, &in, &out, &outbox);
            mark_sampled = 1;
            printf("TVMARK f=%lu n=%d all=%lu in=%lu out=%lu outside=%d,%d,%dx%d box=%d,%d,%dx%d\n",
                   tv_video_frames, n, all, in, out, outbox.x, outbox.y,
                   outbox.w, outbox.h, box.x, box.y, box.w, box.h);
        }
    }
    /* The frame is already in this page.

       SDL_RenderCopy from VCMI's screen texture into this window surface is a
       real copy now that the texture has memory of its own
       (sdl2-tinyvcmi-privatescreen.patch), and sdl2-tinyvcmi-engineblit.patch
       hands that copy to the DDR3 blitter.  So the present has nothing to
       copy: it publishes the page the renderer filled and points the program
       at the other one (core-log entry 16).

       What this replaces was a whole-window copy every present, and before
       that dirty-rectangle copies whose marks described only a fraction of
       what changed.  Both existed to bring one page level with the other
       because VCMI drew into whichever page it had been handed; with a private
       screen there is nothing to bring level, and the map's stale-view fault
       goes with it. */
    if (tv_video_check) {
        unsigned long all, in, out;
        SDL_Rect outbox;

        mark_census(drawn, n, &all, &in, &out, &outbox);
        printf("TVMARK f=%lu n=%d all=%lu in=%lu out=%lu outside=%d,%d,%dx%d box=%d,%d,%dx%d\n",
               tv_video_frames, n, all, in, out, outbox.x, outbox.y,
               outbox.w, outbox.h, box.x, box.y, box.w, box.h);
    }

    /* Publish this page and point the program at the other one.  SDL's window
       surface is made by the video core, so it is moved here rather than by
       SDL_TinyVCMIRebase; VCMI's own screen no longer aliases either page, so
       nothing else needs rebasing. */
    /* The raster scans a whole TV_VID_WIDTH x TV_VID_HEIGHT page from BASE, so
       BASE is the page's first pixel, not the window's: the window lives at
       (WIN_X, WIN_Y) inside it.  Handing it win_page() started the scan at the
       window origin and ran off the end of the page into whatever followed
       (core-log entry 16). */
    TV_VID_BASE = (uint32_t)(uintptr_t)page[draw];
    flip_wait();
    window->surface->pixels = (void *)win_page(1 - draw);
    window->surface->pitch = TV_VID_STRIDE;
    draw = 1 - draw;
    (void)i;
    (void)late_box;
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
