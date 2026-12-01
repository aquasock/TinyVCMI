#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Copy a previous build's placement into a freshly synthesised netlist.

Taken from TinyExult's tools/reuse_place.py, which introduced it (its core-log
entry 12 and .ai/core-reference.md TOOL-082, this repository's TOOL-082); the
only change is the paths named in this docstring, the logic being unchanged.

nextpnr restores a cell's binding from the NEXTPNR_BEL attribute when it loads
a design (common/kernel/basectx.cc, attributesToArchInfo), and its placers then
treat a bound cell as fixed and never move it.  So a netlist whose cells carry
the bel names of an earlier build starts placement almost entirely solved.

    reuse_place.py SOURCE NEW_CTRL OUT [--cst TOP_CST] [--min-fraction F]

SOURCE is a routed design of an earlier build (s0/ctrl-routed.json and its
siblings), whose cells carry NEXTPNR_BEL.  NEW_CTRL is a ctrl.json just
synthesised by tools/ae350_ddr3_sweep.sh.  OUT is the json to give nextpnr as
--json.  Only cell attributes are copied; nothing of SOURCE's routing is.

Matched by cell name and type.  Yosys's memory cells are renamed by the packer
(DPB becomes DP, SPX9 becomes SP), so a cell on a BSRAM bel is matched on the
bel family instead of on its type.  Cells the .cst places - the PLLs, the DDR3
pads, the AE350 macro, VCC and GND - are left to the .cst, and only bel
families the placer owns are copied, so nothing here can fight a constraint.

A cluster whose packing differs between the two builds is handled at run time:
the patched placer (tools/nextpnr_reuse.patch) binds a cluster's remaining
members beside its bound root, or releases the whole cluster, before it reads
the design.  Without that patch nextpnr throws on a partially bound cluster,
so this script is only usable with it.

Coverage is printed and checked: below --min-fraction of the cells the placer
owns, the difference between the two designs is too large for the earlier
placement to be worth reusing, and the script exits 1 so a sweep stops instead
of measuring a design placed half by a stale placement.
"""
import argparse
import json
import re
import sys

# bel families the placer owns; every other bel type in this image is placed by
# fpga/ae350_ddr3/top.cst (PLL, IOB, DQS, IOLOGIC, BUFG, GSR, PINCFG,
# AE350_SOC, CLKDIV, DDRDLL, VCC, GND).  These six are the whole set this
# repository's routed design carries - build/ae350/h1/s13/ctrl-routed.json has
# 58740 LUT, 37831 DFF, 8500 ALU, 4812 MUX, 196 RAM16SDP and 58 BSRAM cells,
# and nothing else the placer owns.
FABRIC = ("LUT", "DFF", "ALU", "MUX", "RAM16SDP", "BSRAM")


def cst_pinned(path):
    """Every cell name the .cst places."""
    names = set()
    if not path:
        return names
    with open(path) as f:
        for line in f:
            m = re.match(r'(?:INS_LOC|IO_LOC|IO_PORT)\s+"([^"]+)"', line.strip())
            if m:
                names.add(m.group(1))
    return names


def bel_family(bel):
    return bel.split("/", 1)[-1].rstrip("0123456789")


def cells_of(path):
    with open(path) as f:
        return json.load(f)["modules"]["top"]["cells"]


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("source", help="routed json of an earlier build")
    ap.add_argument("ctrl", help="newly synthesised ctrl.json")
    ap.add_argument("out", help="json to give nextpnr")
    ap.add_argument("--cst", help="the .cst, to leave its cells alone")
    ap.add_argument("--min-fraction", type=float, default=0.95,
                    help="refuse below this share of placeable cells (default 0.95)")
    a = ap.parse_args()

    pinned = cst_pinned(a.cst)
    source = cells_of(a.source)
    with open(a.ctrl) as f:
        design = json.load(f)
    new = design["modules"]["top"]["cells"]

    placed = {}
    for name, cell in source.items():
        bel = cell.get("attributes", {}).get("NEXTPNR_BEL")
        if bel:
            placed[name] = (cell["type"], bel)

    candidates = reused = unsupported = mismatched = missing = 0
    taken = set()
    for name, cell in new.items():
        if bel := cell.get("attributes", {}).get("NEXTPNR_BEL"):
            if bel_family(bel) not in FABRIC:      # the .cst places it
                continue
        if name in pinned:
            continue
        candidates += 1
        prev = placed.get(name)
        if prev is None:
            missing += 1
            continue
        ptype, bel = prev
        fam = bel_family(bel)
        if fam not in FABRIC:
            unsupported += 1
            continue
        # a memory cell's type is the packer's, not Yosys's; its bel is not
        if ptype != cell["type"] and fam != "BSRAM":
            mismatched += 1
            continue
        if bel in taken:
            mismatched += 1
            continue
        taken.add(bel)
        cell.setdefault("attributes", {})["NEXTPNR_BEL"] = bel
        cell["attributes"]["BEL_STRENGTH"] = 5          # STRENGTH_USER
        reused += 1

    with open(a.out, "w") as f:
        json.dump(design, f)

    fraction = reused / candidates if candidates else 0.0
    print(f"reuse: {reused} of {candidates} placeable cells ({fraction:.4f}) from {a.source}")
    print(f"       {missing} not in the earlier build, {mismatched} type or bel clash, "
          f"{unsupported} on a bel the placer does not own")
    if fraction < a.min_fraction:
        print(f"refused: {fraction:.4f} is below --min-fraction {a.min_fraction}; the two "
              f"designs differ too much for the earlier placement to be reused", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
