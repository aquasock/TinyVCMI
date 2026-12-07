#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Build VCMI 1.7.5's libraries for the AE350: the engine (libvcmi), the
# client and server code, and the AIs, as static archives that
# firmware/apps/vcmi links into one program with the runtime.
#
#   build_vcmi.sh              fetch, patch, configure, build
#   build_vcmi.sh save-patch   write the source tree's changes to the patch
#
# VCMI is cloned at its 1.7.5 tag, commit 6901839 (the release MiSTer-VCMI
# runs), with its submodules, into build/vcmi/src.  TinyVCMI's changes to it
# are one patch, firmware/vcmi/vcmi-1.7.5-ae350.patch: the AE350 as a
# platform (Global.h), its directories (/card/data to read, /ram to write),
# no server process, no Boost.Locale (firmware/vcmi/tinyvcmi_text.h converts
# the H3 code pages) and no Boost.Asio (firmware/vcmi/tinyvcmi_network.cpp
# is the event loop).  Each build resets the tree to the release and applies
# the patch, unless the tree already holds exactly the patch's changes.
# save-patch is how a change made in build/vcmi/src is kept.
#
# The options are MiSTer-VCMI's scripts/build-vcmi.sh's, with static
# libraries and the TinyVCMI switch; the libraries are
# tools/build_vcmi_deps.sh's and the SDL ones tools/build_sdl2.sh's and
# tools/build_sdl2_addons.sh's.  Nothing is written outside build/vcmi.
#
# The SDL tree is build/sdl-fpu: SDL and its add-ons built with the F
# extension and, for the mixer, MUSIC_MP3=1 (core-log entries 19 and 24).
# That is the same archive firmware/apps/vcmi links, so the headers the
# client compiles against are the ones it runs with; build/sdl is the
# soft-float, WAV-only tree and no longer supplies this build.
set -uo pipefail
root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
out=$root/build/vcmi
src=$out/src
bld=$out/build
patch=$root/firmware/vcmi/vcmi-1.7.5-ae350.patch
tag=1.7.5
commit=6901839ae9760dfcd1d5ff2c4aa4ef6968fee752
prefix=$root/build/deps/prefix
sdl=$root/build/sdl-fpu
jobs=${JOBS:-16}

if [[ ${1:-} == save-patch ]]; then
    git -C "$src" diff > "$patch" || exit 1
    echo "wrote $patch ($(grep -c '^diff --git' "$patch") files)"
    exit 0
fi

for f in "$root/build/toolchain/gcc-posix/bin/riscv-none-elf-g++" "$prefix/lib/libtbb.a" \
         "$sdl/libSDL2.a" "$sdl/libSDL2_mixer.a"; do
    [[ -e $f ]] || { echo "missing $f: build the toolchain, deps and SDL first" >&2; exit 2; }
done

# --- the source ------------------------------------------------------------
if [[ ! -d $src/.git ]]; then
    git clone -q --depth 1 --branch "$tag" --recurse-submodules --shallow-submodules \
        https://github.com/vcmi/vcmi.git "$src" || exit 1
fi
got=$(git -C "$src" rev-parse HEAD)
[[ $got == "$commit" ]] || { echo "VCMI at $got, expected $commit" >&2; exit 1; }
if ! cmp -s <(git -C "$src" diff) "$patch"; then
    git -C "$src" checkout -q -- . && git -C "$src" apply "$patch" || exit 1
    echo "applied $(basename "$patch")"
fi

# --- configure and build ---------------------------------------------------
# firmware/sdl's SDL_config.h stands in front of SDL's own; firmware/vcmi
# holds the converter header.  Boost.Stacktrace has no unwinder to walk
# here and prints nothing.  They go in through CXXFLAGS, which CMake adds to
# the toolchain file's flags when it first configures a build tree (a
# CMAKE_CXX_FLAGS given here would replace them), so a change to them
# starts the tree afresh.
flags="-I$root/firmware/vcmi -isystem $root/firmware/sdl -DBOOST_STACKTRACE_USE_NOOP"
[[ -f $bld/tinyvcmi-flags && $(cat "$bld/tinyvcmi-flags") == "$flags" ]] || rm -rf "$bld"
mkdir -p "$bld" && echo "$flags" > "$bld/tinyvcmi-flags"
CXXFLAGS="$flags" cmake -S "$src" -B "$bld" -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE="$root/tools/cmake/ae350-threads.cmake" \
    -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
    -DCMAKE_PREFIX_PATH="$prefix" \
    -DTINYVCMI=ON -DTINYVCMI_DIR="$root" -DENABLE_STATIC_LIBS=ON \
    -DENABLE_CLIENT=ON -DENABLE_SERVER=ON \
    -DENABLE_LAUNCHER=OFF -DENABLE_EDITOR=OFF -DENABLE_LOBBY=OFF -DENABLE_TEST=OFF \
    -DENABLE_VIDEO=OFF -DENABLE_TRANSLATIONS=OFF -DENABLE_MMAI=OFF -DENABLE_DISCORD=OFF \
    -DENABLE_INNOEXTRACT=OFF -DENABLE_GITVERSION=OFF -DENABLE_PCH=OFF \
    -DENABLE_LUA=OFF -DENABLE_ERM=OFF -DENABLE_MONOLITHIC_INSTALL=ON \
    -DCOPY_CONFIG_ON_BUILD=OFF -DFL_BACKTRACE=OFF \
    -DLIBSQUISH_INCLUDE_DIR="$prefix/include" -DLIBSQUISH_LIBRARY="$prefix/lib/libsquish.a" \
    -DSDL2_INCLUDE_DIR="$sdl/SDL2-2.32.10/include" -DSDL2_LIBRARY="$sdl/libSDL2.a" \
    -DSDL2_IMAGE_INCLUDE_DIR="$sdl/SDL2_image-2.8.12/include" -DSDL2_IMAGE_LIBRARY="$sdl/libSDL2_image.a" \
    -DSDL2_MIXER_INCLUDE_DIR="$sdl/SDL2_mixer-2.8.1/include" -DSDL2_MIXER_LIBRARY="$sdl/libSDL2_mixer.a" \
    -DSDL2_TTF_INCLUDE_DIR="$sdl/SDL2_ttf-2.24.0" -DSDL2_TTF_LIBRARY="$sdl/libSDL2_ttf.a" \
    > "$out/configure.log" 2>&1 || { tail -30 "$out/configure.log" >&2; exit 1; }
targets=(vcmi vcmiclient vcmiclientcommon vcmiservercommon EmptyAI StupidAI BattleAI Nullkiller Nullkiller2)
ninja -C "$bld" -j"$jobs" "${targets[@]}" > "$out/build.log" 2>&1 ||
    { grep -E -m 20 'error|FAILED' "$out/build.log" >&2; echo "see $out/build.log" >&2; exit 1; }
find "$bld" -name '*.a' -printf '%s %P\n' | sort -k2
