#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
#
# Simulate the audio unit's sample-rate selector (fpga/ae350_ddr3/tb_i2s_rate.sv,
# core-log entry 30): that RATE reads back, that the unit's own 48,828.125 Hz
# is an exact 1536 bus clocks per frame, that 44,100 Hz averages the right
# number of bus clocks per frame out of the phase accumulator, and that the
# HDMI rate line follows the register.
#
# The bus clock is not real time; the test counts bus clocks per frame, which
# is what fixes the rate once the clock is 75 MHz.
#
#   tools/sim_i2s_rate.sh
set -uo pipefail
root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
out=${1:-$root/build/sim/i2s_rate}
mkdir -p "$out" || exit 1

iverilog -g2012 -o "$out/tb_i2s_rate.vvp" \
    "$root/fpga/ae350_ddr3/tb_i2s_rate.sv" \
    "$root/fpga/ae350_ddr3/i2s_out.sv" || exit 1

vvp "$out/tb_i2s_rate.vvp" | tee "$out/tb_i2s_rate.log"
grep -q "^RESULT: PASS" "$out/tb_i2s_rate.log"
