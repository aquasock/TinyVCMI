#!/usr/bin/env bash

# Shared paths for the local GW5AST open-flow forks. Source this file.

tinyvcmi_root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
# Toolchains live in Tang-Build's checkout beside this one, not in a home
# directory, so every build runs from the same synced tree; TANG_TOOLS moves the
# whole set.  Tang-Build/toolchain is gitignored: it holds oss-cad-suite, the
# Gowin IDE, the nextpnr builds and the cross toolchains, which are large and
# machine-local.  Each path keeps its own override.
tang_tools=$(cd "$(dirname "$tinyvcmi_root")/Tang-Build/toolchain" 2>/dev/null && pwd)
tang_tools=${TANG_TOOLS:-${tang_tools:-$(dirname "$tinyvcmi_root")/Tang-Build/toolchain}}
oss_suite=${OSS_CAD_SUITE:-$tang_tools/oss-cad-suite}
# nextpnr-reuse is the default because it is the only build that carries both
# things an image here needs: the chipdb of tools/nextpnr_arcs.sh (TOOL-065's
# LUT1 to LUT3 arcs and TOOL-070's LUT RAM data-input arc, so its timing covers
# every path) and tools/nextpnr_reuse.patch (TOOL-082's placement reuse).  The
# nextpnr-mathieufro build is the fork's stock binary and has neither, so a
# sweep refuses it rather than quietly accepting a seed whose timing is
# incomplete; it stays on disk as the upstream reference.
nextpnr_himbaechel=${NEXTPNR_HIMBAECHEL:-$tang_tools/nextpnr-reuse/nextpnr-himbaechel}
apicula_fork=${APICULA_FORK:-$(dirname "$tinyvcmi_root")/apicula-mathieufro}
python_deps=${PYDEPS:-$tang_tools/pydeps}
# Gowin's IDE is only an oracle here, but the simulations and the vendor traces
# read its primitive models; exported so the Python tools that never source
# this file still find it.
gowin_home=${GOWINHOME:-$tang_tools/gowin-1.9.11.03}
gowin_device=GW5AST-LV138PG484AC1/I0
gowin_family=GW5AST-138C

[[ -f "$oss_suite/environment" ]] || {
    echo "missing OSS CAD Suite environment: $oss_suite/environment" >&2
    return 2
}

# shellcheck disable=SC1090
source "$oss_suite/environment"
export PYTHONHOME="$oss_suite"
export PYTHONPATH="$apicula_fork:$python_deps:${PYTHONPATH:-}"
# for the Python tools that run the flow themselves
export OSS_CAD_SUITE="$oss_suite" NEXTPNR_HIMBAECHEL="$nextpnr_himbaechel" GOWIN_DEVICE="$gowin_device"
export TANG_TOOLS="$tang_tools" GOWINHOME="$gowin_home"

[[ -x "$nextpnr_himbaechel" ]] || {
    echo "missing nextpnr-himbaechel: $nextpnr_himbaechel" >&2
    return 2
}
# A nextpnr built in another tree keeps that tree's RUNPATH, and the suite's
# environment script does not export LD_LIBRARY_PATH, so after a move it
# fails on libpython3.11.so.1.0 although the library is in the suite (TOOL-082,
# core-log entries 30 to 43).  Exporting the suite's lib/ is not the fix: it
# carries its own libc, libssl and libstdc++, which would then load into git,
# the compilers and everything else this shell runs.  Refuse instead and name
# the repair, which survives the next move because it is relative.
if missing=$(ldd "$nextpnr_himbaechel" 2>/dev/null | grep "not found"); then
    echo "nextpnr-himbaechel cannot load its libraries: $nextpnr_himbaechel" >&2
    echo "$missing" >&2
    echo "  repair: patchelf --set-rpath '\$ORIGIN/../oss-cad-suite/lib' $nextpnr_himbaechel" >&2
    return 2
fi
[[ -f "$apicula_fork/apycula/$gowin_family.msgpack.xz" ]] || {
    echo "missing Apicula database: $apicula_fork/apycula/$gowin_family.msgpack.xz" >&2
    return 2
}
