#!/usr/bin/env bash
# Simulation of the controller's fabric, fpga/ddr3_ctrl/ctrl_glue.v --
# ddr3_ctl, dfi_phy and the memory test -- against fpga/ddr3_ctrl/tb_ctrl.v's
# model of the trained PHY and the array and its DDR3 timing checks, then the
# same with the model's read offset one PCLK later and its write alignment
# one PCLK later, each of which must fail.  Offline only.  It runs on
# Verilator from tools/openflow_env.sh, which LiteDRAM's generated core once
# needed (Icarus 14 looped on Migen's combinational blocks) and which runs
# this bench in a fraction of a second.
set -euo pipefail

root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
src="$root/fpga/ddr3_ctrl"
out=${TINYVCMI_CTRL_SIM_DIR:-$root/build/ddr3_ctrl/sim}
mkdir -p "$out"

# shellcheck source=tools/openflow_env.sh
source "$root/tools/openflow_env.sh"

run() {     # name, defines...
    local name=$1
    shift
    rm -rf "$out/$name"
    verilator --binary --timing -Wno-fatal -Wno-UNOPTFLAT -Wno-WIDTH -Wno-TIMESCALEMOD \
        --top-module tb_ctrl -Mdir "$out/$name" -j 8 "$@" \
        "$src/tb_ctrl.v" "$src/ctrl_glue.v" "$src/dfi_phy.v" "$src/ddr3_derot.v" \
        "$src/ddr3_bist.v" "$src/ddr3_ctl.v" >"$out/$name.build.log" 2>&1 || {
            grep -m 20 '%Error' "$out/$name.build.log" >&2
            return 1
        }
    "$out/$name/Vtb_ctrl" >"$out/$name.log" 2>&1
}

run trained
grep -v '^      t=' "$out/trained.log" | grep -v '^- '
grep -q "^PASS" "$out/trained.log"

# the AE350 image's glue: after the test, command 0x3C 0x50 hands the
# controller to the CPU's port, which writes, masks and reads back its own
run cpu +define+TB_CPU
grep -E '^PASS|^FAIL|CPU port' "$out/cpu.log"
grep -q "^PASS" "$out/cpu.log"

# the AE350 image's ddr3_arb and video fetcher beside the CPU's port: the
# fetcher reads 40 lines the CPU wrote while the CPU's traffic runs
run video +define+TB_CPU +define+TB_VIDEO "$root/fpga/ae350_ddr3/ddr3_arb.v" \
    "$root/fpga/ae350_ddr3/video_ddr3.v" "$root/fpga/ae350_ddr3/ahb_ddr3.v"
grep -E '^PASS|^FAIL|CPU port|video beside' "$out/video.log"
grep -q "^PASS" "$out/video.log"

# the hand-over in the middle of a read pass, with the test's reads still in
# ddr3_ctl (TinyExult's DDR3-006, this repository's entry 31): ctrl_glue must
# drain them before the switch, and the old immediate switch (MUT_HAND) must
# fail, its stray words reaching ddr3_arb
run hand +define+TB_CPU +define+TB_VIDEO +define+TB_HAND_READ \
    "$root/fpga/ae350_ddr3/ddr3_arb.v" "$root/fpga/ae350_ddr3/video_ddr3.v" \
    "$root/fpga/ae350_ddr3/ahb_ddr3.v"
grep -E '^PASS|^FAIL|handing over|CPU port|video beside' "$out/hand.log"
grep -q "^PASS" "$out/hand.log"
# (ddr3_arb's own check stops the simulation, so its exit status is not 0)
run hand_mut +define+TB_CPU +define+TB_VIDEO +define+TB_HAND_READ +define+MUT_HAND \
    "$root/fpga/ae350_ddr3/ddr3_arb.v" "$root/fpga/ae350_ddr3/video_ddr3.v" \
    "$root/fpga/ae350_ddr3/ahb_ddr3.v" || true
if grep -q "^PASS" "$out/hand_mut.log"; then
    echo "FAIL  the hand-over mutant passed: the bench cannot see entry 31"
    exit 1
fi
echo "PASS  the hand-over mutant fails: $(grep -m1 -E '^FAIL|ddr3_arb|%Error' "$out/hand_mut.log")"

# the blitter's page copy through ddr3_arb into the real controller (TB_BLIT):
# the whole page and VCMI's 800x600 window, with the pages 4 MiB apart as
# SDL_tinyvcmivideo.c lays them out and then one bank further apart, every
# copied word checked; it reports each copy's time and the ACTIVATEs per
# request, which say whether source and destination fight over a bank's row
run blit +define+TB_CPU +define+TB_VIDEO +define+TB_BLIT +define+MODEL_ROWS_LOG2=8 \
    "$root/fpga/ae350_ddr3/ddr3_arb.v" "$root/fpga/ae350_ddr3/video_ddr3.v" \
    "$root/fpga/ae350_ddr3/ahb_ddr3.v" "$root/fpga/ae350_ddr3/blit_stream.v"
grep -E '^PASS|^FAIL|(page|window) [0-9]' "$out/blit.log"
grep -q "^PASS" "$out/blit.log"

# the test's diagnostics against a word written wrong and a word read wrong
run faults +define+MODEL_FAULTS
grep -E '^PASS|^FAIL' "$out/faults.log"
grep -q "^PASS" "$out/faults.log"

# The controller with tRAS short must fail too.  The other shortenings are not
# among these, because nothing here can show them.  ddr3_ctl decides a command
# a PCLK before it goes out and decides nothing while one is pending, so any
# two commands are at least two PCLK (8 memory clocks) apart: more than tRCD
# and tRP (6), whatever T_RCD and T_RP say.  tRC is exceeded by tRAS and tRP.
# READ to WRITE and WRITE to READ: the test turns between them only between
# passes, its last command long out, even with T_WTR = 1.
# The last three are the write mask: a device that ignores DM, and DM a beat
# late or on the next lane, each of which leaves masked bytes that differ in
# all eight bits from what the test expects.
for m in "late_read +define+MODEL_RDO=8" "late_write +define+MODEL_D=2" \
         "short_ras +define+CTL_T_RAS=2" "nodm +define+MODEL_NODM" \
         "dm_beat +define+MODEL_DMBEAT" "dm_lane +define+MODEL_DMLANE"; do
    set -- $m
    run "$1" "$2"
    if grep -q "^PASS" "$out/$1.log"; then
        echo "FAIL  the $1 mutant passed: the test cannot see it"
        exit 1
    fi
    echo "PASS  the $1 mutant fails: $(grep -m1 '^FAIL' "$out/$1.log")"
done
