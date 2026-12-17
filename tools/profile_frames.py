#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Milliseconds a frame by phase, from a profiled run's TVFR lines.

    tools/profile_frames.py LOG [FIRST_WINDOW [LAST_WINDOW]]

Each window prints one line for its light frames (under 60 ms since the last
present) and one for its heavy ones (firmware/rt/include/tv_profile.h).  For
each phase the columns are the render thread working, the render thread
waiting, another thread working meanwhile, and only polling; `idle` is the
share of all time in which nothing useful ran.
"""
import collections
import re
import sys


def main() -> int:
    if len(sys.argv) < 2:
        print(__doc__, file=sys.stderr)
        return 2
    first = int(sys.argv[2]) if len(sys.argv) > 2 else 0
    last = int(sys.argv[3]) if len(sys.argv) > 3 else 1 << 30
    w, hz = -1, 1000
    frames = collections.Counter()
    tiles = collections.defaultdict(lambda: [0, 0, 0, 0])
    ticks = collections.defaultdict(lambda: [0, 0, 0, 0])
    order: list[str] = []
    for line in open(sys.argv[1], errors="replace"):
        if m := re.search(r"PROF BEGIN w=(\d+)", line):
            w = int(m[1])
            if m := re.search(r"hz=(\d+)", line):
                hz = int(m[1])
        m = re.search(r"TVFR ([LH]) n=(\d+) tiles=([\d/]+)", line)
        if not m or not first <= w <= last:
            continue
        c = m[1]
        frames[c] += int(m[2])
        for i, n in enumerate(m[3].split("/")):
            tiles[c][i] += int(n)
        for name, *kinds in re.findall(r" (\w+)=(\d+)/(\d+)/(\d+)/(\d+)", line):
            if name == "tiles":
                continue
            if name not in order:
                order.append(name)
            for k in range(4):
                ticks[c, name][k] += int(kinds[k])
    if not frames:
        print("no TVFR lines in those windows", file=sys.stderr)
        return 1
    total = idle = 0.0
    for c in "LH":
        n = frames[c]
        if not n:
            continue
        ms = 1000.0 / hz / n
        whole = sum(sum(ticks[c, p]) for p in order)
        quiet = sum(ticks[c, p][1] + ticks[c, p][3] for p in order)
        total += whole
        idle += quiet
        print(f"{'light' if c == 'L' else 'heavy'}: {n} frames, {whole * ms:.1f} ms each, "
              f"idle {quiet * ms:.1f}; tiles checked {tiles[c][0] / n:.0f}, "
              f"changed {tiles[c][1] / n:.1f}, kept ones used {tiles[c][2] / n:.1f}, "
              f"wrong {tiles[c][3]}")
        for p in order:
            t = ticks[c, p]
            if sum(t):
                print(f"  {p:8s} {sum(t) * ms:6.1f} ms  " + " ".join(f"{x * ms:6.1f}" for x in t))
    n = sum(frames.values())
    print(f"all: {n * hz / total:.1f} frames a second, idle {100 * idle / total:.0f}% of the time")
    return 0


if __name__ == "__main__":
    sys.exit(main())
