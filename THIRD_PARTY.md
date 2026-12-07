# Third-party components

What TinyVCMI imports from elsewhere, under what licence, and what is
obliged in return. TinyVCMI itself is GPL-3.0-only (`LICENSE`); components
below keep their own licences, and that is recorded here per PROV-001.

Nothing in this file is copied code unless it says so. Measurements, interfaces
and design lessons taken from sibling projects are recorded in
`.ai/core-reference.md` and carry no licence obligation.

---

## SDL2 2.32.10

- **Use:** the engine's presentation layer. VCMI 1.7.5 draws through SDL2's
  software renderer (VCMI-004), so cycle C of the port plan vendors SDL2
  rather than writing a renderer.
- **Licence:** zlib. SDL2 is not GPL, and linking it does not change this
  project's licence. The files this project adds to SDL's build carry
  `SPDX-License-Identifier: Zlib` in their headers.
- **Not committed:** SDL's source is fetched by `tools/build_sdl2.sh` and
  unpacked under `build/sdl/`, which is ignored. Only this project's own
  additions live in `firmware/sdl/`.
- **Source:** <https://github.com/libsdl-org/SDL>, release
  `release-2.32.10`. The tarball's SHA-256 is pinned in
  `tools/build_sdl2.sh`.
- **Modifications:** four patches, all in `firmware/sdl/`, each carrying a
  TinyVCMI comment at the point of change:
  - `sdl2-riscv-atomics.patch` — `src/atomic/SDL_spinlock.c` gains an RV32A
    branch for `SDL_AtomicTryLock`: an ordinary load of the lock word, then
    `lr.w.aq`/`sc.w`, on every pass, because this A25 completes an atomic
    only on a line already in its D-cache (AE350-011). Entry 37's version, one
    `amoswap.w.aq`, hung on such a miss. The branch is used only by a build
    with the A extension: the default build is `rv32imc`, where
    `SDL_config_tinyvcmi.h` sets `HAVE_GCC_ATOMICS` and SDL's atomics go
    through `firmware/rt/atomic.c`.
  - `sdl2-baremetal-dynapi.patch` — `src/dynapi/SDL_dynapi.h` disables the
    dynamic API for bare-metal RISC-V, as SDL does for PS2, PSP and RISC OS.
  - `sdl2-tinyvcmi-bootstrap.patch` — `src/video/SDL_video.c` declares and
    registers the `tinyvcmi` driver in SDL's bootstrap table.
  - `sdl2-tinyvcmi-zerocopy.patch` — `src/render/software/SDL_render_sw.c`,
    for the `tinyvcmi` driver only, makes a window-sized streaming texture
    over the window surface's own pixels and skips a copy of such a texture
    onto itself, so that VCMI's screen is drawn straight into the shown page.

## GCC 15.2.0 (libgcc, libstdc++) with POSIX threads, on newlib 4.5.0

- **Use:** the C++ runtime of programs built with `RT_THREADS := 1`
  (`firmware/rt/rt.mk`), so that `std::thread`, `std::mutex`,
  `std::condition_variable`, `std::shared_mutex`, `thread_local` and the
  rest exist for VCMI. The xPack toolchain's own libraries were configured
  `--disable-threads` and have none of them.
- **Licence:** libgcc and libstdc++ are GPL-3.0-or-later with the GCC
  Runtime Library Exception 3.1, which lets the programs linked with them be
  distributed under their own terms, as with the xPack toolchain's copies.
  newlib (libc, libm) is under its own permissive licences, unchanged from
  the xPack's build. GMP, MPFR, MPC and ISL are used only by the compiler on
  the host and do not reach the AE350.
- **Not committed:** `tools/build_toolchain_threads.sh` fetches the GCC
  tarball (SHA-256 pinned; its GNU signature by RSA key
  `7F74F97C103468EE5D750B583AB00996FC26A641` verified on 2026-11-28), runs
  GCC's own `contrib/download_prerequisites`, copies the xPack's newlib
  headers and `rv32imc/ilp32` libraries into a private sysroot, and builds
  everything under `build/toolchain/`, which is ignored.
- **Source:** <https://ftp.gnu.org/gnu/gcc/gcc-15.2.0/>, and the newlib
  4.5.0.20241231 the xPack `riscv-none-elf-gcc` 15.2.0-1 ships.
- **Modifications:** two, both made by the build script with a `TinyVCMI`
  marker at the point of change and none to the compiler's or libraries'
  code: the sysroot copy's `sys/features.h` turns on newlib's POSIX thread,
  timeout, reader-writer lock, timer, monotonic clock and clock selection
  options, so that `<pthread.h>` and `<time.h>` declare what
  `firmware/rt/pthread.c` provides; and libstdc++'s generated `configure`
  gains a case for bare-metal `elf` targets that marks `nanosleep`,
  `sched_yield` and the monotonic and real-time clocks present, which it
  cannot test by linking in a cross build.
- **Obligations:** none beyond the exception's, for programs; the
  toolchain itself, if passed on, goes with its source.

## The libraries VCMI links: zlib, minizip-ng, libsquish, Boost, oneTBB

- **Use:** linked into the engine as MiSTer-VCMI links them, at MiSTer's
  versions, built by `tools/build_vcmi_deps.sh` with the threaded toolchain
  through `tools/cmake/ae350-threads.cmake` into `build/deps/prefix`.
  `firmware/apps/deps_test` exercises each on the board.
- **Versions and licences:**
  - zlib 1.3.1 — zlib licence.
  - minizip-ng 4.0.10 — zlib licence.
  - libsquish 1.15 (Debian's `.orig` tarball) — MIT.
  - Boost 1.90.0 — Boost Software License 1.0; compiled are `atomic`,
    `container`, `date_time`, `filesystem` and `program_options`, and every
    library's headers are installed. Boost.Locale is not built (VCMI's one use,
    converting the game's Windows code-page text, is done in the port).
  - oneTBB 2022.3.0 — Apache-2.0.
- **Not committed:** every tarball is fetched by the script with its SHA-256
  pinned; each digest was taken from a fresh upstream download on 2026-11-28
  and found equal to MiSTer-VCMI's independently fetched copy.
- **Modifications:** only oneTBB's, in
  `firmware/deps/onetbb-2022.3.0-ae350.patch`, whose header says what it
  changes: oneTBB names its operating system in four places and is told to
  accept the `TINYVCMI_AE350` target there (the export macro, two library
  names that are never loaded, resumable tasks off, `memalign` in place of
  `posix_memalign`). The other libraries build unmodified; the build sets
  options (Boost.Filesystem's `fdopendir` check, Boost.Container's
  `HAVE_MMAP=0`, oneTBB's IPO and PIC off), and `firmware/rt` supplies the
  POSIX calls newlib lacks.
- **Obligations:** Apache-2.0 asks that a distributed binary carry the
  licence and oneTBB's NOTICE and that modified files say so, which the
  patch does; zlib, MIT and the Boost licence ask only that their notices
  stay with the source.

## SDL2_ttf 2.24.0, with FreeType 2.13.2

- **Use:** VCMI's TrueType fonts (`config/fonts.json`), opened with
  `TTF_OpenFontRW` and drawn solid and blended.
- **Licence:** SDL2_ttf is zlib. FreeType, which the SDL2_ttf release vendors
  under `external/freetype`, is dual-licensed under its FreeType License or
  the GNU GPL version 2 or any later version; TinyVCMI uses it under the
  GPL, which version 3 of satisfies. HarfBuzz, also vendored, is not built.
- **Not committed:** fetched by `tools/build_sdl2_addons.sh` from
  <https://github.com/libsdl-org/SDL_ttf>, release `release-2.24.0`, the
  tarball's SHA-256 pinned in the script, and built under `build/sdl/`.
- **Modifications:** none to either source. FreeType's module list and
  options are TinyVCMI's own headers, `firmware/sdl/freetype/`, selected
  with FreeType's `FT_CONFIG_MODULES_H` and `FT_CONFIG_OPTIONS_H`: the
  TrueType driver, sfnt, psnames, the auto-hinter and the two rasterisers,
  without zlib, bzip2, PNG, Brotli or HarfBuzz.

## SDL2_image 2.8.12

- **Use:** VCMI's `IMG_Load_RW` for every image that is not an H3 PCX, and
  `IMG_SavePNG` for screenshots.
- **Licence:** zlib. Its bundled decoders and encoders keep their own
  licences: `stb_image.h` and `tiny_jpeg.h` public domain, `miniz.h` public
  domain (Unlicense), `nanosvg.h` and `nanosvgrast.h` zlib, `qoi.h` MIT.
- **Not committed:** fetched by `tools/build_sdl2_addons.sh` from
  <https://github.com/libsdl-org/SDL_image>, release `release-2.8.12`, the
  tarball's SHA-256 pinned, and built under `build/sdl/`.
- **Modifications:** none. Built as MiSTer-VCMI builds it: the stb backend
  for PNG and JPEG, CMake's default formats, AVIF, JXL, TIFF and WebP off.

## SDL2_mixer 2.8.1

- **Use:** linked because VCMI's client calls it; audio is deferred, SDL is
  built with its audio subsystem disabled, so `Mix_OpenAudio` fails and VCMI
  runs silent.
- **Licence:** zlib.
- **Not committed:** fetched by `tools/build_sdl2_addons.sh` from
  <https://github.com/libsdl-org/SDL_mixer>, release `release-2.8.1`, the
  tarball's SHA-256 pinned (equal to MiSTer-VCMI's copy), and built under
  `build/sdl/`.
- **Modifications:** none. Built with the WAV, AIFF and VOC loaders and
  `mp3utils.c` for WAV files' ID3 tags; no music decoder is compiled.

## VCMI 1.7.5

- **Use:** the game engine this project ports: its library, client, in-process
  server and AIs (EmptyAI, StupidAI, BattleAI, Nullkiller, Nullkiller2), with
  its FuzzyLite submodule, linked into `firmware/apps/vcmi`.
- **Licence:** VCMI is GPL-2.0-or-later, which this project's GPL-3.0 takes;
  FuzzyLite 7 is GPL-3.0.
- **Not committed:** `tools/build_vcmi.sh` clones
  <https://github.com/vcmi/vcmi> at tag `1.7.5`, commit
  `6901839ae9760dfcd1d5ff2c4aa4ef6968fee752` (checked), with its submodules,
  into `build/vcmi/src`.
- **Modifications:** one patch, `firmware/vcmi/vcmi-1.7.5-ae350.patch`,
  each change in it marked TinyVCMI: the AE350 as a platform (`Global.h`),
  its directories, no server process, no thread names, no Boost.Locale
  (`firmware/vcmi/tinyvcmi_text.h` converts the code pages, with tables
  `tools/gen_codepages.py` generates) and no Boost.Asio
  (`firmware/vcmi/tinyvcmi_network.cpp`, whose internal connection and
  server follow VCMI's `lib/network` code and say so), SDL initialised for
  video alone, and the client's `main` built into a library and renamed so
  `firmware/apps/vcmi` can call it. Its three changes to
  `client/renderSDL/ScreenHandler.cpp`'s screen buffers (drawing straight into
  the software renderer's texture, no per-frame copy or full clear) are
  MiSTer-VCMI's `patches/0003-software-renderer-draw-into-texture.patch`
  (GPL-3.0, the user's own project), applied unchanged and marked as such,
  as are its `0001-spectator-skip-hero-town-list.patch` and
  `0002-spectator-no-player-color-index.patch`, which keep the spectator
  interface from indexing a player it does not have.
- **Obligations:** a distributed image must come with VCMI's source and the
  patch, as the GPL requires; the patch and the files it names are in this
  repository, and the release is public.

## Heroes of Might and Magic III (screenshot only, not distributed)

`docs/images/vcmi-adventure-map-v0.2.0.png` is a screenshot of this port
running, taken by the user from the board's HDMI output on 2026-11-28. The
art it shows is from Heroes of Might and Magic III, whose game data is
copyright New World Computing and Ubisoft and comes from the user's own copy
(GOG); it is shown to document the port and is not covered by this
repository's licence. No game data is in this repository or its releases.

## Noto Sans Medium (test data, not distributed)

`tools/build_sdl2_addons.sh` fetches `NotoSans-Medium.ttf` from VCMI at
commit `6901839`, its SHA-256 pinned, into `build/sdl/fonts/` for
`firmware/apps/ttf_test`, which embeds it in a test program run on the
board. The font is Google's, under the SIL Open Font License 1.1, and is not
committed to this repository.

## SDL2 drivers written for this project

`firmware/sdl/SDL_tinyvcmivideo.c`, `SDL_tinyvcmivideo.h` and
`SDL_systimer_tinyvcmi.c` implement SDL's platform interfaces for the AE350.
`firmware/sdl/SDL_trace_tinyvcmi.c` is a GCC `-finstrument-functions` hook
linked only into the diagnostic build that `SDL_TRACE=1 tools/build_sdl2.sh`
makes.
They are this project's code, written against SDL's driver contract, and are
released under the zlib licence so that they can be compiled as part of SDL;
they are not derived from any SDL driver's source.

`firmware/sdl/SDL_tinyvcmciaudio.c` and
`sdl2-tinyvcmi-audio-bootstrap.patch` are the exception and are attributed
rather than claimed: both were copied from **TinyExult** (commit `5983891`)
and carry its zlib grant, with only this project's name substituted in the
comments and messages. TinyExult's copy is in turn TinyNES's audio work on the
same AE350 base. They implement SDL's audio interface over the AE350's I2S
sample FIFO (`fpga/ae350_ddr3/i2s_out.sv`).

`firmware/sdl/SDL_config_tinyvcmi.h` and `SDL_config.h` configure SDL for
`rv32imac` bare metal. `SDL_config_minimal.h` in SDL's own tree was read as a
starting point for which `HAVE_*` macros matter; the file is otherwise this
project's.

## Prior art consulted, not imported

- **MiSTer-VCMI** (`76e1e1c`, `sdl-driver/mister/SDL_mistervideo.c`) showed
  that the cheap shape is SDL's software renderer plus a window-framebuffer
  driver rather than a hand-written renderer. No code was taken from it; the
  driver here is written against SDL's headers. MiSTer-VCMI is GPL; the
  finding is recorded as a fact in `.ai/core-reference.md` and this log.
- **VCMI 1.7.5** (`6901839`) is read for its interface expectations
  (VCMI-004, VCMI-005) and is not redistributed here.

## hdl-util's HDMI transmitter (`fpga/ae350_ddr3/hdmi`)

- **Source:** hdl-util's <https://github.com/hdl-util/hdmi>, vendored as
  `hdmi_silent.sv` and the ten modules it needs.
- **Licence:** MIT, Copyright (c) 2019 Sameer Puri. The vendored tree carries
  its `LICENSE-MIT` unchanged.
- **Provenance:** copied from TinyExult at commit `5983891` (its v0.1.0),
  `fpga/ae350_ddr3/hdmi/`, where it replaced the DVI-only transmitter on this
  same `video_ddr3.v` lineage and was qualified on the board with HDMI audio
  (TinyExult VIDEO-006). TinyExult in turn copied the tree from TinyNES at
  `7013393` (`fpga/hdmi/`), and `hdmi_silent.sv` there is GPL-3.0-only;
  this repository is GPL-3.0, so the two compose cleanly.
- **Why it is here:** the DVI-only `dvi_tx.v` in this tree sends no data
  islands, so it cannot carry audio. `dvi_tx.v` is kept, uninstantiated, as
  the fallback for an image whose islands need not be trusted.
- **Modified:** not modified. The only local addition is the `read_slang`
  split in `tools/ae350_ddr3_sweep.sh`, because these files take their
  samples as unpacked array ports that Yosys's Verilog front end rejects.

## i2s_out (`fpga/ae350_ddr3/i2s_out.sv`)

- **Source:** TinyNES at commit `7013393` (`fpga/ae350_soc/i2s_out.sv`),
  carried here through TinyExult unchanged.
- **Licence:** GPL-3.0-only, the file's own SPDX header. This repository is
  GPL-3.0, so it composes cleanly.
- **Changed once, upstream of here:** its reset is synchronous, where
  TinyNES's is asynchronous, because nextpnr times an asynchronous reset as a
  path through the register and failed the bus clock on it (TOOL-073); the
  file's own header says so. That change came from TinyExult and is carried
  here as-is.
- **Changed here:** nothing in the file. The FIFO depth is set at the
  instantiation in `ae350_sys.sv` (`DEPTH_BITS 13`, 8192 pairs, 168 ms)
  deliberately, so that this file stays the same as the one TinyExult ran on
  the board.
