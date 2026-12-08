#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Check a routed AE350 image's clocks and video block RAM against what this
board has been measured to run.  Exits nonzero, naming each failure.

    ae350_clock_check.py ROUTED_JSON

  * The A25's bus clock must reach the AE350's row-0 clock taps through
    global branch GB10: the taps X164Y0/CLK2 (AHB_CLK), X165Y0/CLK0
    (APB_CLK), X174Y0/CLK0 (DDR_CLK) and X179Y0/CLK0 (RTC_CLK) fed from
    GB20 left the A25 silent (TinyNES DEV-016).  Which branch it gets
    depends on the order nextpnr routes clocks in, so it is checked here
    rather than inferred from NPNR_GOWIN_CLK_FIRST.
  * The HDMI pixel clock must reach the spines only through the clock bridge
    sets measured to clock it: SPINE26 alone, or SPINE16 and SPINE25
    together (TinyNES tools/build_ae350_soc.sh, its core-log entries 14 and
    41; SPINE17 and SPINE18 clock nothing, its DEV-017).  Any other set is
    refused rather than guessed at, except with --trial-pixel-bridges, which
    reports it as UNMEASURED instead: an image so built is not acceptable
    until the picture it shows has been confirmed on the board, and the set
    then added to PIX_BRIDGES with its record.  The two spine sets were
    measured with the pixel clock from a CLKDIV; this image's comes from
    hdmi_pll's CLKOUT0, which no global route reaches, so it runs on general
    routing and uses no bridge at all, which was measured on the board in
    core-log entry 18 (TOOL-075).
  * Every block RAM of the video unit (vpix) must have both ports on one
    clock and only 9-bit-multiple widths: block RAM written on one clock and
    read on another, or in another width, read back wrong in TinyNES's video
    unit in this open flow (its core-log entry 14).
"""

import argparse
import json
import os
import re
import sys

TAPS = ("X164Y0/CLK2", "X165Y0/CLK0", "X174Y0/CLK0", "X179Y0/CLK0")
# the empty set: the pixel clock from hdmi_pll's CLKOUT0 at PLL_R[3] on
# general routing, which reaches no bridge (TinyVCMI TOOL-075), measured
# with the whole picture right on the board (core-log entry 18)
PIX_BRIDGES = ({"SPINE26/CBRIDGEOUT_BOTTOM2"},
               {"SPINE16/CBRIDGEOUT_BOTTOM2", "SPINE25/CBRIDGEOUT_BOTTOM2"},
               set())


def pips(net):
    return net["attributes"]["ROUTING"].split(";")[1::3]


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("routed")
    ap.add_argument("--trial-pixel-bridges", action="store_true")
    args = ap.parse_args()
    with open(args.routed) as f:
        top = json.load(f)["modules"]["top"]
    nets, cells = top["netnames"], top["cells"]
    bad = []

    bus = pips(nets["bus_clk"])
    for tap in TAPS:
        fed = sorted(p.split("/")[2] for p in bus if p.startswith(tap + "/"))
        if fed != ["GB10"]:
            bad.append(f"bus_clk tap {tap} fed from {fed or 'nothing'}, not GB10")
    print("bus_clk taps: " + ("GB10 at all four" if not bad else "WRONG"))

    pix = pips(nets["pix_clk"])
    bridges = {p.split("/", 1)[1] for p in pix if "/CBRIDGEOUT" in p}
    print("pix_clk bridges: " + ", ".join(sorted(bridges)))
    if bridges not in PIX_BRIDGES:
        if args.trial_pixel_bridges:
            print("UNMEASURED  pix_clk's bridge set: confirm the picture on the board before accepting")
        else:
            bad.append(f"pix_clk uses unmeasured clock bridges: {sorted(bridges)}")

    rams = {n: c for n, c in cells.items() if n.startswith("vpix.")
            and any(p.startswith("CLKB") for p in c["connections"])}
    two = sorted(n for n, c in rams.items()
                 if c["connections"]["CLKA"] != c["connections"]["CLKB"])
    odd = sorted(n for n, c in rams.items()
                 if any(k.startswith("BIT_WIDTH") and int(v, 2) % 9
                        for k, v in c["parameters"].items()))
    if not rams:
        bad.append("no video block RAM found under vpix")
    if two:
        bad.append(f"video block RAMs on two clocks: {two[:4]}")
    if odd:
        bad.append(f"video block RAMs not in a 9-bit width: {odd[:4]}")
    print(f"video block RAMs: {len(rams)}")

    # Hold violations on the audio chain and the data islands.  TOOL-083 says
    # a hold count predicts nothing, and that is true -- but entry 30 named the
    # shape that costs audio while every pixel still decodes: a hold on the
    # flop pair that generates clk_audio, or on the 4B/10B coding used only
    # during data islands, which is where the audio sample packet and the ACR
    # packet live.  The pixel path uses TMDS coding instead, so the picture
    # stays perfect and the sound disappears with no counter anywhere showing
    # it: the FIFO is still fed and drained correctly (core-log entry 41).
    #
    # f14/s13 vs w30/s13 is the case that proved it: same seed, same RTL
    # except entry 40's wiring, zero holds against a -0.34 ns hold on aud_clk
    # with pix_clk reaching that flop 1.18 ns late, so aud_clk captured the
    # flipped compare on every frame and never rose.
    # packet_assembler builds the data islands themselves, audio sample packet
    # and infoframes alike, so a hold in its state counter corrupts the packets
    # the sink reads even when the sample path is sound.
    AC = ("aud_", "packet_picker.", "packet_assembler.", "terc4_coding",
          "audio_clock_regeneration", "audio_sample_", "clk_audio_old",
          "vpix.even_mem", "vpix.odd_mem")
    log = os.path.join(os.path.dirname(args.routed), "nextpnr.log")
    if os.path.exists(log):
        blocks, cur = [], None
        with open(log, errors="replace") as f:
            for line in f:
                if "Hold/min time violation for clock" in line:
                    cur = [line.strip()]
                    blocks.append(cur)
                elif cur is not None:
                    if line.startswith("Info:") or line.startswith("Warning:"):
                        cur.append(line)
                    elif not line.strip():
                        cur = None
        hits = []
        for blk in blocks:
            # The endpoint is the hold line's own source, and the block's start
            # and end registers are checked too: a -1.18 ns clock skew into
            # aud_clk's flop shows up as a hold on aud_clk.D whose source is
            # aud_toggle_seen, so either name is enough to identify it.
            names = [l.split("Source", 1)[1].strip() for l in blk if "Source" in l]
            names += [l.split("Sink", 1)[1].strip() for l in blk if "Sink" in l]
            if not any(a in n for a in AC for n in names):
                continue
            hold = next((l for l in blk if l.strip().startswith("Info:")
                         and " hold " in l), None)
            slack = hold.split()[2] if hold and len(hold.split()) > 3 else "?"
            end = hold.split("Source", 1)[1].strip() if hold and "Source" in hold else "?"
            hits.append(f"{slack} ns on {end}")
        if hits:
            bad.append("audio-chain hold violations: " + "; ".join(hits[:4]))
        print(f"audio-chain holds: {len(hits)}"
              + ("" if hits else " (none)"))
    else:
        print("audio-chain holds: not checked (no nextpnr.log beside the route)")

    # A port that is wider on one side of a module boundary than the other is
    # silently resized by Yosys with a warning and no error, and every bit
    # above the narrow side is dropped.  That is how entry 40 lost the 8-bit
    # source address's top two bits: exts_video drove 30, ae350_sys declared
    # 28, and the truncation that entry 40 set out to remove came back one
    # module later.  The benches could not see it because they instantiate
    # blit_stream alone.  Gate on the blitter's descriptor ports, where a lost
    # bit is always a bug; other resizes are reported but not failed.  The
    # top.arb.dbg resize is the latency counters' debug bus and is long
    # standing.
    if os.path.exists(log.replace("nextpnr.log", "../synth.log")):
        slog = log.replace("nextpnr.log", "../synth.log")
        with open(slog, errors="replace") as f:
            text = f.read()
        resized = [l.strip() for l in text.splitlines() if "Resizing cell port" in l]
        blit = [l for l in resized if "blit" in l]
        if blit:
            bad.append("blitter ports silently resized: " + "; ".join(blit[:3]))
        print(f"port-width resizes: {len(resized)}"
              + ("" if not resized else f" ({len(blit)} on the blitter)"))

    # Every clock must close its period, which is TOOL-083's first condition.
    # This check read only the routed shape at first and passed seeds whose
    # pclk was 95 MHz against a 100 MHz requirement, which is half the rule.
    PERIOD = {"bus_clk": 75.01, "pclk": 100.0, "pix_clk": 74.25,
              "core.rx.clk": 50.0, "mclk": 400.0}
    if os.path.exists(log):
        with open(log, errors="replace") as f:
            text = f.read()
        for clk, need in PERIOD.items():
            got = [float(m) for m in re.findall(
                r"Max frequency for clock\s+'%s': ([0-9.]+) MHz" % re.escape(clk), text)]
            if not got:
                continue
            best = max(got)          # post-route value is reported last and is the highest
            if best < need:
                bad.append(f"{clk} is {best} MHz against {need} MHz")
        if got:
            print("clocks: "
                  + ", ".join(f"{c} {max([float(x) for x in re.findall(chr(39)+c+chr(39)+r': ([0-9.]+) MHz', text)] or [0])}"
                              for c in PERIOD if re.search(chr(39)+re.escape(c)+chr(39)+r': [0-9.]+ MHz', text)))

    for b in bad:
        print("FAIL  " + b)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
