#!/usr/bin/env bash
# Simulate the DDR3 MPR read-back image against Gowin EDA's primitive models
# and fail unless fpga/ddr3_mpr/tb_mpr_count.v and tb_mpr.v pass.  Offline
# only.
#
# Gowin's DQS model is an empty stub, so, as for the PHY bring-up, a copy of
# the library is compiled with it removed and
# fpga/ddr3_phy_bringup/tb_dqs_standin.v in its place.
set -euo pipefail

root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
gowin=${GOWINHOME:-}
[[ -n $gowin ]] || gowin="$(dirname "$root")/Tang-Build/toolchain/gowin-1.9.11.03"
[[ -d $gowin ]] || { echo "Gowin IDE not found at $gowin; set GOWINHOME" >&2; exit 1; }
src="$root/fpga/ddr3_mpr"
out=${TINYVCMI_SIM_DIR:-$root/build/ddr3_mpr/sim}
mkdir -p "$out"

lib="$out/prim_sim_no_dqs.v"
awk '/^module DQS\(/ { skip = 1 } !skip { print } skip && /^endmodule/ { skip = 0 }' \
    "$gowin/IDE/simlib/gw5a/prim_sim.v" >"$lib"
[[ $(grep -c '^module DQS(' "$lib") == 0 ]] || { echo "DQS stub not removed" >&2; exit 1; }

iverilog -g2012 -s tb -o "$out/tb.vvp" \
    "$src/tb_mpr.v" "$root/fpga/ddr3_phy_bringup/tb_dqs_standin.v" \
    "$src/top.v" "$src/mpr_core.v" "$lib" >"$out/iverilog.log" 2>&1 || {
        tail -30 "$out/iverilog.log" >&2
        exit 1
    }
iverilog -g2012 -s tb_count -o "$out/tb_count.vvp" \
    "$src/tb_mpr_count.v" "$src/mpr_core.v" >>"$out/iverilog.log" 2>&1 || {
        tail -30 "$out/iverilog.log" >&2
        exit 1
    }
vvp -n "$out/tb_count.vvp" | tee "$out/sim_count.log"
grep -q "^PASS" "$out/sim_count.log"
vvp -n "$out/tb.vvp" | tee "$out/sim.log"
grep -q "^PASS" "$out/sim.log"
