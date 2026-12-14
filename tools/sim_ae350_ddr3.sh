#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# The AE350 system's DDR3 bridge.  First its queue alone:
# fpga/ae350_ddr3/tb_xfifo.v runs xfifo_w and xfifo_r with the reader at
# 100 MHz and at 40 MHz, both stalling, and must pass; then two mutants of
# the queue, with its own checks left out, must fail on the data: room
# promised one entry late, and a read handed out ahead of the write before
# it.  Then fpga/ae350_ddr3/tb_ahb_ddr3.v drives ahb_ram and ahb_ddr3 with
# a pipelined AHB master against a behavioural ddr3_ctl request port, the
# bus clock and PCLK at incommensurate periods, prefetch depths 0 to 3, and
# must pass; then seven mutants of the bridge must fail: a write's mask on
# the doubleword after its own, a written line left valid in its way, a
# written line's pending read let through with the old data, the line
# buffer kept past a write to its line, every SEQ beat taken to be in the
# line of the beat before it, and the queue's two.  Then the video path
# (below), the boot ROM's report and the blitter.  Nothing here touches the
# board.
set -uo pipefail
root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
# shellcheck source=tools/openflow_env.sh
source "$root/tools/openflow_env.sh" >/dev/null
src=$root/fpga/ae350_ddr3
out=$root/build/sim/ae350_ddr3
mkdir -p "$out"
run() {     # name, defines...
    local name=$1; shift
    iverilog -g2012 -Wall -Wno-timescale -o "$out/$name.vvp" "$@" \
        "$src/tb_ahb_ddr3.v" "$src/ahb_ram.sv" "$src/ahb_ddr3.v" >"$out/$name.build.log" 2>&1 ||
        { cat "$out/$name.build.log"; return 2; }
    vvp -n "$out/$name.vvp" >"$out/$name.log" 2>&1
    grep -E "^(PASS|FAIL)" "$out/$name.log" | tail -1
}
xrun() {    # name, defines...
    local name=$1; shift
    iverilog -g2012 -Wall -Wno-timescale -s tb_xfifo -o "$out/xfifo_$name.vvp" "$@" \
        "$src/tb_xfifo.v" "$src/ahb_ddr3.v" >"$out/xfifo_$name.build.log" 2>&1 ||
        { cat "$out/xfifo_$name.build.log"; return 2; }
    vvp -n "$out/xfifo_$name.vvp" >"$out/xfifo_$name.log" 2>&1
    grep -E "^(PASS|FAIL)" "$out/xfifo_$name.log" | tail -1
}
rc=0
for v in "base" "slowread -DXFIFO_SLOW_READ"; do
    set -- $v
    line=$(xrun "$@"); echo "$line"; [[ $line == PASS* ]] || rc=1
    grep -E "^      " "$out/xfifo_$1.log"
done
for m in full:MUT_FULL bypass:MUT_BYPASS; do
    line=$(xrun "${m%%:*}" "-D${m##*:}" -DXFIFO_NOCHECK)
    if [[ $line == FAIL* ]]; then echo "PASS  the queue's ${m%%:*} mutant fails: $line"
    else echo "FAIL  the queue's ${m%%:*} mutant passes: $line"; rc=1; fi
done

line=$(run base); echo "$line"; [[ $line == PASS* ]] || rc=1
grep -E "^      " "$out/base.log"
for m in mask:MUT_MASK noinval:MUT_NOINVAL nopoison:MUT_NOPOISON clkeep:MUT_CLKEEP seqline:MUT_SEQLINE full:MUT_FULL bypass:MUT_BYPASS; do
    line=$(run "${m%%:*}" "-D${m##*:}")
    if [[ $line == FAIL* ]]; then echo "PASS  the ${m%%:*} mutant fails: $line"
    else echo "FAIL  the ${m%%:*} mutant passes: $line"; rc=1; fi
done

# The video path: fpga/ae350_ddr3/tb_video.v runs ddr3_arb, vid_fetch,
# vid_pix and the TMDS encoders at their real clocks against the same kind
# of request port, with CPU traffic beside them, checks every pixel of five
# frames -- three 32-bit pages, the 8-bit mode's 4x source and its 2x source
# -- two page flips, LATE and the TMDS symbols, and must pass; then six
# mutants must fail: the arbiter routing a word by the wrong read's tag, each
# pixel pair swapped, one disparity update's sign wrong, ready back in the
# arbiter's request-register enable (which reloads the register in the cycle it
# retires a request and loses the one just committed, so ddr3_arb's own
# invariant must fail it), and the 8-bit mode asking for source line y / 8 at
# 4x or y / 4 at 2x rather than y / 4 and y / 2.
vrun() {    # name, defines...
    local name=$1; shift
    iverilog -g2012 -Wall -Wno-timescale -s tb_video -o "$out/video_$name.vvp" "$@" \
        "$src/tb_video.v" "$src/ddr3_arb.v" "$src/video_ddr3.v" "$src/dvi_tx.v" \
        "$src/ahb_ddr3.v" \
        >"$out/video_$name.build.log" 2>&1 || { cat "$out/video_$name.build.log"; return 2; }
    vvp -n "$out/video_$name.vvp" >"$out/video_$name.log" 2>&1
    grep -E "^(PASS|FAIL)" "$out/video_$name.log" | tail -1
}
line=$(vrun base); echo "$line"; [[ $line == PASS* ]] || rc=1
grep -E "^      " "$out/video_base.log"
for m in tag:MUT_TAG pair:MUT_PAIR disparity:MUT_DISP load:MUT_LOAD row8:MUT_ROW8 row2:MUT_ROW2; do
    line=$(vrun "${m%%:*}" "-D${m##*:}")
    if [[ $line == FAIL* ]]; then echo "PASS  the ${m%%:*} mutant fails: $line"
    else echo "FAIL  the ${m%%:*} mutant passes: $line"; rc=1; fi
done
# The line buffers' launch, the fault the board showed on 2026-12-01 as
# vertical lines (VIDEO-004, VIDEO-007).  VID_RAM_SKEW clocks the RAMs 1 ns
# after pix_clk, as the pixel clock's skew on general routing does; with the
# inputs launched from falling-edge DFFN the picture must be unchanged, and
# with MUT_POSLAUNCH, the old rising-edge launch, the same skew must break it.
line=$(vrun skew -DVID_RAM_SKEW); echo "$line"; [[ $line == PASS* ]] || rc=1
line=$(vrun poslaunch -DVID_RAM_SKEW -DMUT_POSLAUNCH)
if [[ $line == FAIL* ]]; then echo "PASS  the poslaunch mutant fails under the RAM skew: $line"
else echo "FAIL  the poslaunch mutant passes under the RAM skew: $line"; rc=1; fi
# The boot ROM's NOBOOT / STALL report, fpga/ae350_ddr3/report_char.sv: every
# one of its 111 characters for a boot line and for a STALL line, against the
# report text built independently in the bench, then the eight hex fields on
# values whose digits all differ so a field printed backwards or off by one
# character cannot pass.  Nothing could check this while it lived inside
# ae350_sys.sv, which instantiates the AE350's hard macro and no simulation
# here can elaborate; that is why it is its own module (core-log entry 81).
rrun() {    # name, extra source...
    local name=$1; shift
    iverilog -g2012 -Wall -Wno-timescale -s tb_report_char -o "$out/rep_$name.vvp" "$@" \
        "$src/tb_report_char.v" "$src/report_char.sv" >"$out/rep_$name.build.log" 2>&1 ||
        { cat "$out/rep_$name.build.log"; return 2; }
    vvp -n "$out/rep_$name.vvp" >"$out/rep_$name.log" 2>&1
    grep -E "^(PASS|FAIL)" "$out/rep_$name.log" | tail -1
}
line=$(rrun base); echo "$line"; [[ $line == PASS* ]] || rc=1
# The blitter, fpga/ae350_ddr3/blit_stream.v (core-log entry 90): first alone,
# tb_blit_stream.v, random rectangles of every op at read latencies 4 and 44
# with the port refusing never, one in two, one in three and at random, each
# region compared word for word against a reference worked out from the
# descriptor, R32 rectangles at independent lanes and stride lanes, every
# lane pair, then a 1280x720 page copy and fill; it must pass, and the
# colour key left out, the edge masks left out and the realignment left out
# (misaligned blits sent down the direct path) must each fail.  Then
# tb_blit_arb.v, a page copy through the real ddr3_arb beside scanout and CPU
# traffic, which must pass and reports the rate.
brun() {    # name, bench, extra sources and defines...
    local name=$1 tb=$2; shift 2
    iverilog -g2012 -Wall -Wno-timescale -s "$tb" -o "$out/blit_$name.vvp" "$@" \
        "$src/$tb.v" "$src/blit_stream.v" >"$out/blit_$name.build.log" 2>&1 ||
        { cat "$out/blit_$name.build.log"; return 2; }
    vvp -n "$out/blit_$name.vvp" >"$out/blit_$name.log" 2>&1
    grep -E "^(PASS|FAIL)" "$out/blit_$name.log" | tail -1
}
line=$(brun base tb_blit_stream); echo "$line"; [[ $line == PASS* ]] || rc=1
grep -E "^  (page|r32)" "$out/blit_base.log"
for m in nokey:MUT_NOKEY noedge:MUT_NOEDGE noalign:MUT_NOALIGN; do
    line=$(brun "${m%%:*}" tb_blit_stream "-D${m##*:}")
    if [[ $line == FAIL* ]]; then echo "PASS  the blitter's ${m%%:*} mutant fails: $line"
    else echo "FAIL  the blitter's ${m%%:*} mutant passes: $line"; rc=1; fi
done
line=$(brun arb tb_blit_arb "$src/ddr3_arb.v"); echo "$line"; [[ $line == PASS* ]] || rc=1
grep -E "^  (blitter|arbiter):" "$out/blit_arb.log"
exit $rc
