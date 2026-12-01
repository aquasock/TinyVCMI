#!/usr/bin/env python3
"""Characterise the board's picture from a run of captured frames.

Reads frames dumped by ffmpeg from /dev/video0 and reports, for each pair of
consecutive frames, how much changed and *where*: a contiguous band of rows
means the raster showed an update part drawn, which is the flicker; whole
frames changing together means something else.  Also reports the capture
card's own failure mode, an all-one-colour frame, so a dead capture is not
read as a still picture.

    ffmpeg -f v4l2 -input_format mjpeg -video_size 1280x720 \
           -i /dev/video0 -frames:v 300 -y /tmp/cap/f%04d.png
    profile_flicker.py /tmp/cap
"""
import sys
from pathlib import Path

import numpy as np
from PIL import Image

THRESH = 8          # per-pixel change that counts as a different pixel
ROW_FRAC = 0.02     # share of a row's pixels that must change for the row to count


def load(path):
    a = np.asarray(Image.open(path).convert("RGB"), dtype=np.int16)
    # the capture card is 8-bit-ish; collapse to luma-ish for a stable measure
    return a


def flat(frame, tol=6):
    """The capture card's 'No Video' screen: one colour everywhere."""
    return bool(frame.std() < tol)


def main(directory):
    files = sorted(Path(directory).glob("*.png"))
    if len(files) < 2:
        print(f"need at least two frames in {directory}, found {len(files)}")
        return 1

    prev = load(files[0])
    flat_frames = 1 if flat(prev) else 0
    rows_changed = []
    diffs = []

    for path in files[1:]:
        cur = load(path)
        if flat(cur):
            flat_frames += 1
            prev = cur
            continue
        d = np.abs(cur - prev).max(axis=2)
        changed = d > THRESH
        row_counts = changed.sum(axis=1)
        rows = row_counts > (cur.shape[1] * ROW_FRAC)
        diffs.append(float(changed.mean()))
        idx = np.flatnonzero(rows)
        if len(idx):
            span = idx[-1] - idx[0] + 1
            # a contiguous band is what a part-drawn update looks like
            rows_changed.append((int(len(idx)), int(span), int(idx[0]), int(idx[-1])))
        else:
            rows_changed.append((0, 0, -1, -1))
        prev = cur

    n = len(diffs)
    if not n:
        print("no usable frame pairs")
        return 1

    moved = [i for i, x in enumerate(diffs) if x > 0.0002]
    banded = [r for r in rows_changed if r[0] > 0 and r[0] >= 0.6 * r[1]]
    print(f"frames captured      {len(files)}")
    print(f"capture-card blanks  {flat_frames}")
    print(f"pairs compared       {n}")
    print(f"pairs that changed   {len(moved)}  ({100.0 * len(moved) / n:.1f}%)")
    print(f"mean changed share   {100.0 * sum(diffs) / n:.4f}% of the frame")
    print(f"peak changed share   {100.0 * max(diffs):.2f}%")
    print()
    print(f"pairs whose changed rows form one band (a part-drawn update): "
          f"{len(banded)} of {len(moved)} that changed")
    if banded:
        h = max(r[1] for r in banded)
        print(f"  tallest such band    {h} rows of {prev.shape[0]} "
              f"({100.0 * h / prev.shape[0]:.1f}%)")
        for r in banded[:8]:
            print(f"  rows {r[2]}..{r[3]}  ({r[0]} rows marked, span {r[1]})")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1] if len(sys.argv) > 1 else "/tmp/cap"))
