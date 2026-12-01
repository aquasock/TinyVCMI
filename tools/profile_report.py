#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Turn a TinyVCMI sampling profile into a report.

firmware/rt/profile.c writes windows of (pc, ra, count) samples into a
program's UART output (tv_profile.h).  This reads them from a run's log,
names each pc's function from the ELF's symbols (nm), names the archive or
object it was linked from (the link map rt.mk writes beside the ELF), and
prints, in Markdown:

  - the run's totals by category (soft-float, card wait, thread waits,
    memory routines, allocation, SDL drawing, and the rest by library);
  - the top functions by samples, with, for each, the functions its samples'
    ra fell in: for a leaf such as a soft-float routine those are its callers,
    for anything else ra may be stale;
  - with --windows, each window's top functions beside the lines the program
    logged during it.

    tools/profile_report.py build/runs/vcmi-run.log build/firmware/apps/vcmi/vcmi.elf
"""
import argparse
import bisect
import collections
import os
from pathlib import Path
import re
import subprocess
import sys

NM = os.environ.get("RISCV_NM") or str(
    Path(__file__).resolve().parent.parent / ".." / "Tang-Build" / "toolchain"
    / "xpack-riscv-none-elf-gcc-15.2.0-1" / "bin" / "riscv-none-elf-nm")

BEGIN = re.compile(r"TinyVCMI PROF BEGIN w=(\d+) ms=(\d+) samples=(\d+) dropped=(\d+) hz=(\d+)")
CARD = re.compile(r"stat=(\d+)/(\d+)/(\d+) read=(\d+)/(\d+)/(\d+) list=(\d+)/(\d+)/(\d+) retries=(\d+)(?: frames=(\d+))?")
END = re.compile(r"TinyVCMI PROF END w=(\d+)")
SAMPLE = re.compile(r"(?<![0-9a-f:])([0-9a-f]{8}):([0-9a-f]{8}):([0-9a-f]{1,8})(?![0-9a-f:])")
ANSI = re.compile(r"\x1b\[[0-9;]*m")
TVF = re.compile(r"TVF (\d+) (\d+) (\d+) (\d+) (\S*)$")
CACHE = re.compile(r"cache=(\d+)/(\d+)/(\d+) stat_hits=(\d+)")

SOFT_FLOAT = re.compile(
    r"^__(add|sub|mul|div|neg|fix|fixuns|float|floatun|extend|trunc|eq|ne|lt|le|gt|ge|un|cmp|pow|powi)"
    r"[sdt]f\d?(i|si|di)?\d*$|^__(fixuns|fix|float|floatun)\w*$")
CATEGORIES = [
    ("soft-float", lambda f, lib: bool(SOFT_FLOAT.match(f.split("(")[0]))),
    ("card wait", lambda f, lib: lib.endswith("card.c.o") or f.startswith("tv_card")),
    ("thread waits and switches", lambda f, lib: lib.endswith("pthread.c.o") or
     lib.endswith("thread_switch.S.o")),
    ("memory routines", lambda f, lib: f.split("(")[0] in
     ("memcpy", "memmove", "memset", "memcmp", "strlen", "strcmp", "strncmp")),
    ("allocation", lambda f, lib: re.match(r"^_?(malloc|free|realloc|calloc|_malloc_r|_free_r|"
                                           r"_realloc_r|_calloc_r|_malloc_trim_r|"
                                           r"__malloc_lock|__malloc_unlock)", f) is not None or
     f.startswith("operator new") or f.startswith("operator delete")),
    ("SDL drawing", lambda f, lib: "libSDL2" in lib),
]


def symbols(elf):
    """Sorted function starts, names and sizes from nm."""
    out = subprocess.run([NM, "-n", "-S", "-C", "--defined-only", elf],
                         capture_output=True, text=True, check=True).stdout
    starts, names, sizes = [], [], []
    for line in out.splitlines():
        parts = line.split(None, 3)
        if len(parts) == 4 and parts[2] in "TtWw":
            starts.append(int(parts[0], 16))
            sizes.append(int(parts[1], 16))
            names.append(parts[3])
        elif len(parts) == 3 and parts[1] in "TtWw":
            starts.append(int(parts[0], 16))
            sizes.append(0)
            names.append(parts[2])
    return starts, names, sizes


def archives(mapfile):
    """Sorted (start, end, source) ranges of the input sections linked into
    the .text output section, from a GNU ld map: an input section is
    ' .text.x  0xADDR 0xSIZE file', or ' .text.x' with the rest on the next
    line when the name is long."""
    ranges = []
    if not mapfile or not os.path.exists(mapfile):
        return ranges
    one = re.compile(r"^ \.text\S*\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+(\S.*)$")
    name_only = re.compile(r"^ \.text\S*$")
    rest = re.compile(r"^\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+(\S.*)$")
    in_text = pending = False
    with open(mapfile, errors="replace") as f:
        for line in f:
            line = line.rstrip("\n")
            if line and not line[0].isspace():
                in_text = line.startswith(".text ")
                pending = False
                continue
            if not in_text:
                continue
            m = one.match(line)
            if not m and pending:
                m = rest.match(line)
            pending = bool(name_only.match(line))
            if m:
                start, size = int(m.group(1), 16), int(m.group(2), 16)
                if size:
                    ranges.append((start, start + size, m.group(3)))
    ranges.sort()
    return ranges


def short_source(path):
    """libvcmi.a(CGameState.cpp.obj) -> libvcmi.a; obj/card.c.o -> card.c.o."""
    m = re.match(r".*/([^/()]+\.a)\(", path)
    if m:
        return m.group(1)
    return os.path.basename(path)


class Namer:
    def __init__(self, elf, mapfile):
        self.starts, self.names, self.sizes = symbols(elf)
        self.ranges = archives(mapfile)
        self.range_starts = [r[0] for r in self.ranges]

    def function(self, pc):
        i = bisect.bisect_right(self.starts, pc) - 1
        if i < 0:
            return "?"
        if self.sizes[i] and pc >= self.starts[i] + self.sizes[i]:
            return f"?{pc:08x}"
        return self.names[i]

    def library(self, pc):
        i = bisect.bisect_right(self.range_starts, pc) - 1
        if i < 0 or pc >= self.ranges[i][1]:
            return "?"
        return short_source(self.ranges[i][2])


def read_windows(log):
    """[(window, ms, samples, dropped, hz, {(pc, ra): count}, [log lines],
    card totals or None, complete)]: a window whose END line was lost is kept,
    marked incomplete.  Card totals are the card layer's running counts at
    the window's end: stat, read and list, each count, ms and bytes, then
    retries."""
    windows, lines_between, cur = [], [], None
    with open(log, errors="replace") as f:
        for raw in f:
            line = ANSI.sub("", raw).rstrip("\r\n")
            m = BEGIN.search(line)
            if m:
                if cur is not None:
                    windows.append(tuple(cur + [False]))
                c = CARD.search(line)
                card = [int(x) if x is not None else None for x in c.groups()] if c else None
                cur = [int(m.group(i)) for i in range(1, 6)] + [collections.Counter(), lines_between, card]
                lines_between = []
                continue
            if cur is not None:
                if "TVP " in line:
                    for s in SAMPLE.finditer(line[line.index("TVP "):]):
                        cur[5][(int(s.group(1), 16), int(s.group(2), 16))] += int(s.group(3), 16)
                    continue
                if END.search(line):
                    windows.append(tuple(cur + [True]))
                    cur = None
                    continue
            if line.strip() and not line.startswith("TinyVCMI FILE"):
                lines_between.append(line.strip())
    if cur is not None:
        windows.append(tuple(cur + [False]))
    return windows


def read_files(log):
    """{path: (opens, block hits, block misses, bytes fetched)}, the last
    counts the card layer reported for each (they are totals since start),
    and the last cache summary (blocks, hits, misses, STATs kept)."""
    files, cache = {}, None
    with open(log, errors="replace") as f:
        for raw in f:
            line = ANSI.sub("", raw).rstrip("\r\n")
            m = TVF.search(line)
            if m:
                files[m.group(5)] = tuple(int(m.group(i)) for i in range(1, 5))
            c = CACHE.search(line)
            if c:
                cache = tuple(int(x) for x in c.groups())
    return files, cache


def categorise(func, lib):
    for name, test in CATEGORIES:
        if test(func, lib):
            return name
    return lib


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("log")
    ap.add_argument("elf")
    ap.add_argument("--map", help="link map (default: the ELF's .map beside it)")
    ap.add_argument("--top", type=int, default=40)
    ap.add_argument("--windows", action="store_true", help="per-window top functions")
    args = ap.parse_args()
    mapfile = args.map or os.path.splitext(args.elf)[0] + ".map"
    namer = Namer(args.elf, mapfile)
    windows = read_windows(args.log)
    if not windows:
        print("no profile windows in the log", file=sys.stderr)
        return 1

    total = collections.Counter()
    for w in windows:
        total.update(w[5])
    n = sum(total.values())
    dropped = sum(w[3] for w in windows)
    damaged = sum(1 for w in windows if not w[8])
    expected = sum(w[2] for w in windows)
    hz = windows[0][4]
    func_of, lib_of = {}, {}
    for pc, ra in total:
        for a in (pc, ra):
            if a not in func_of:
                func_of[a] = namer.function(a)
                lib_of[a] = namer.library(a)

    by_func = collections.Counter()
    callers = collections.defaultdict(collections.Counter)
    by_cat = collections.Counter()
    for (pc, ra), c in total.items():
        f = func_of[pc]
        by_func[f] += c
        callers[f][func_of[ra]] += c
        by_cat[categorise(f, lib_of[pc])] += c
    func_lib = {}
    for (pc, _), _c in total.items():
        func_lib.setdefault(func_of[pc], lib_of[pc])

    print(f"# Profile of {os.path.basename(args.elf)}\n")
    print(f"{len(windows)} windows, {n} samples at {hz} Hz ({n / hz:.1f} s of the program), "
          f"{dropped} dropped; {expected - n} of the {expected} samples the windows report were "
          f"lost in transfer, {damaged} windows incomplete.\n")
    cards = [w[7] for w in windows if w[7]]
    if cards:
        last = cards[-1]
        print("## Card file service, to the last window\n")
        print("| Operation | Requests | Time | Per request | Reply bytes |\n|---|---:|---:|---:|---:|")
        for k, name in enumerate(("STAT", "READ", "LIST")):
            cnt, ms, nbytes = last[3 * k:3 * k + 3]
            per = f"{ms / cnt:.1f} ms" if cnt else "-"
            print(f"| {name} | {cnt} | {ms / 1000:.1f} s | {per} | {nbytes} |")
        print(f"\n{last[9]} retries.\n")
    files, cache = read_files(args.log)
    if files:
        fetched = sum(v[3] for v in files.values())
        print(f"## Files read from the card ({len(files)} paths, {fetched} bytes fetched)\n")
        if cache:
            print(f"The cache held {cache[0]} blocks of 64 KiB; {cache[1]} block hits, "
                  f"{cache[2]} misses; {cache[3]} STATs answered from kept answers.\n")
        print("| Bytes fetched | Misses | Hits | Opens | Path |\n|---:|---:|---:|---:|---|")
        for path, (opens, hits, misses, got) in sorted(files.items(), key=lambda kv: -kv[1][3])[:20]:
            print(f"| {got} | {misses} | {hits} | {opens} | `{path or '/'}` |")
        many = sorted(files.items(), key=lambda kv: -kv[1][0])[:5]
        print("\nMost opened: " + ", ".join(f"`{p}` {v[0]}" for p, v in many) + "\n")
    print("## By category\n")
    print("| Share | Samples | Category |\n|---:|---:|---|")
    for cat, c in by_cat.most_common(25):
        print(f"| {100 * c / n:5.1f}% | {c} | {cat} |")
    print("\n## Top functions\n")
    print("| Share | Samples | Function | From | ra in (top 3) |\n|---:|---:|---|---|---|")
    for f, c in by_func.most_common(args.top):
        top = ", ".join(f"{g} {100 * k / c:.0f}%" for g, k in callers[f].most_common(3))
        name = f if len(f) < 90 else f[:87] + "..."
        print(f"| {100 * c / n:5.1f}% | {c} | `{name}` | {func_lib.get(f, '?')} | {top} |")
    if args.windows:
        print("\n## Windows\n")
        prev_frames, prev_ms = 0, 0
        for w in windows:
            wn, ms, samples, wdrop, _hz, counts, logged, card, _complete = w
            wf = collections.Counter()
            for (pc, _ra), c in counts.items():
                wf[func_of[pc]] += c
            ws = sum(counts.values())
            fps = ""
            if card and card[10] is not None and prev_frames is not None:
                fps = f", {card[10] - prev_frames} frames, {(card[10] - prev_frames) / max((ms - prev_ms) / 1000, 1e-9):.1f} fps"
            print(f"### Window {wn}, to {ms / 1000:.1f} s, {ws} samples{fps}\n")
            prev_frames, prev_ms = (card[10] if card else None), ms
            if logged:
                print("Logged during it: " + " / ".join(logged[-6:])[:600] + "\n")
            for f, c in wf.most_common(5):
                print(f"- {100 * c / max(ws, 1):.1f}% `{f[:100]}`")
            print()
    return 0


if __name__ == "__main__":
    sys.exit(main())
