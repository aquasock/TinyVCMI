#!/usr/bin/env python3
"""Resolve the sampling profiler's histogram dumps to function names.

firmware/rt/profile.c writes one `TVP` line per dump, each a list of
`pc:ra:count` triples in hex.  The addresses are link-time (the program is
linked at 0x40000000), so they are resolved straight against the ELF's
symbol table.

    profile_hotspots.py ELF LOG [--window N] [--top 20]

Reports, per window, the share of samples in each function (by the pc), and
a merged view over the windows asked for, which is what a per-screen cost
looks like.
"""
import argparse
import bisect
import re
import subprocess
import sys
from collections import defaultdict

NM = "/run/media/vash/GIT/Tang-Build/toolchain/xpack-riscv-none-elf-gcc-15.2.0-1/bin/riscv-none-elf-nm"
TRI = re.compile(r"([0-9a-f]{8}):([0-9a-f]{8}):([0-9a-f]{8})")


def symbols(elf):
    out = subprocess.run([NM, "-C", "-S", "--defined-only", elf],
                         capture_output=True, text=True, check=True).stdout
    syms = []
    for line in out.splitlines():
        parts = line.split()
        if len(parts) < 3:
            continue
        try:
            addr = int(parts[0], 16)
            size = int(parts[1], 16) if len(parts) >= 4 else 0
        except ValueError:
            continue
        name = parts[-1]
        syms.append((addr, size, name))
    syms.sort()
    return syms


def resolve(syms, addrs, addr):
    i = bisect.bisect_right(addrs, addr) - 1
    if i < 0:
        return f"0x{addr:08x}"
    a, size, name = syms[i]
    if size and addr >= a + size:
        return f"0x{addr:08x}"
    return name




def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("elf")
    ap.add_argument("log")
    ap.add_argument("--window", type=int, action="append",
                    help="window number to report (repeatable); default all")
    ap.add_argument("--top", type=int, default=15)
    a = ap.parse_args()

    # associate each TVP block with the window of the PROF BEGIN that precedes it
    per_window = defaultdict(lambda: defaultdict(int))
    cur = 0
    for line in open(a.log, errors="replace"):
        m = re.search(r"PROF BEGIN w=(\d+)", line)
        if m:
            cur = int(m.group(1))
        elif line.startswith("TVP "):
            for pc, ra, n in TRI.findall(line):
                per_window[cur][int(pc, 16)] += int(n, 16)

    syms = symbols(a.elf)
    addrs = [s[0] for s in syms]

    todo = a.window if a.window else sorted(per_window)
    for w in todo:
        hist = per_window.get(w)
        if not hist:
            print(f"w={w}: no samples")
            continue
        total = sum(hist.values())
        byf = defaultdict(int)
        for pc, n in hist.items():
            byf[resolve(syms, addrs, pc)] += n
        print(f"w={w}  {total} samples")
        for name, n in sorted(byf.items(), key=lambda kv: -kv[1])[:a.top]:
            print(f"  {100.0 * n / total:5.1f}%  {n:6d}  {name}")
        print()


if __name__ == "__main__":
    sys.exit(main())
