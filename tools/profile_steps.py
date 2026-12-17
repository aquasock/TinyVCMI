#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""How long each step of a hero's walk takes, from a run with PROFILE_TIMELINE=1.

    tools/profile_steps.py LOG...

A step is the client's handling of one TryMoveHero pack (the TVSP spans of
firmware/rt/include/tv_profile.h); steps under two seconds apart are one walk.
For each walk: its length, the time from each step's start to the next, the
time the network thread itself worked in each step, the frames over 60 ms and
the sounds started.  Then the mean of the spans that can hold a step up.
"""
import re
import sys


def main() -> int:
    if len(sys.argv) < 2:
        print(__doc__, file=sys.stderr)
        return 2
    for log in sys.argv[1:]:
        spans, heavy = [], []
        for line in open(log, errors="replace"):
            if m := re.search(r"TVSP (\S+) at=(\d+) n=(\d+) own=(\d+) t=(\d+)", line):
                spans.append((int(m[2]), m[1], int(m[3]), int(m[4])))
            if m := re.search(r"TVHF at=(\d+) n=(\d+)", line):
                heavy.append((int(m[1]), int(m[2])))
        walks = []
        for s in sorted(s for s in spans if s[1].endswith("TryMoveHero")):
            if walks and s[0] - walks[-1][-1][0] < 2000:
                walks[-1].append(s)
            else:
                walks.append([s])
        print(f"== {log}")
        if not walks:
            print("  no steps: was it built with PROFILE_TIMELINE=1?")
            continue
        for w in walks:
            a, b = w[0][0], w[-1][0] + w[-1][2]
            print(f"  at {a / 1000:.1f}s: {len(w)} steps in {b - a} ms, {(b - a) / len(w):.0f} each; "
                  f"start to start {[y[0] - x[0] for x, y in zip(w, w[1:])]}; "
                  f"own work {[s[3] for s in w]}; "
                  f"frames over 60 ms {[n for t, n in heavy if a < t <= b + 50]}; "
                  f"sounds {[s[2] for s in spans if s[1] == 'sound' and a - 400 < s[0] < b]}")
        first = walks[0][0][0] - 400
        for name in ("move.start", "onHeroChanged", "sound", "sprite"):
            v = [s[2] for s in spans if s[1] == name and s[0] > first]
            if v:
                print(f"  {name}: {len(v)} of 2 ms or more, mean {sum(v) / len(v):.0f}, longest {max(v)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
