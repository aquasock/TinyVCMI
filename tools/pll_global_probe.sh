#!/usr/bin/env bash
# Which GW5AST-138C PLL sites can put CLKOUT0 on the global clock network in
# this open flow (TOOL-075).
#
#   tools/pll_global_probe.sh [SITE...]          # default: every PLL site
#   COMPANION=PLL_R[0] tools/pll_global_probe.sh PLL_R[3]
#
# Each design is one PLL at SITE, 50 MHz x15 / 10 = 75 MHz on CLKOUT0 (the
# CPU PLL's bus clock settings from tools/ddr3_write.py), clocking 600
# registers so the router has to reach the clock plane.  With COMPANION set,
# a second PLL of the same settings at that site clocks its own 600
# registers, to test whether the two contend for the plane.  It runs the
# same Yosys, nextpnr-himbaechel and chipdb as tools/ae350_ddr3_sweep.sh and
# reads nextpnr's own verdict for the net: "routed using global resources
# only", or "Failed to route ... using dedicated routing", which means the
# net went to general routing.  Output goes to build/pll_global_probe.
# Nothing here touches the board.
set -uo pipefail
root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
# shellcheck source=tools/openflow_env.sh
source "$root/tools/openflow_env.sh" || exit 2

sites=("$@")
[[ ${#sites[@]} -gt 0 ]] || sites=(
    "PLL_L[0]" "PLL_L[1]" "PLL_L[2]" "PLL_L[3]"
    "PLL_R[0]" "PLL_R[1]" "PLL_R[2]" "PLL_R[3]"
    "PLL_B[0]" "PLL_B[1]" "PLL_B[2]" "PLL_B[3]")
companion=${COMPANION:-}
outroot=$root/build/pll_global_probe
cells="$oss_suite/share/yosys/gowin/cells_xtra_gw5a.v"

pll() {  # name, output net
    cat <<EOF
    PLL #(
        .FCLKIN("50"), .IDIV_SEL(1), .FBDIV_SEL(1), .MDIV_SEL(15), .ODIV0_SEL(10),
        .CLKOUT0_EN("TRUE")
    ) $1 (
        .CLKIN(clk), .CLKFB(1'b0), .RESET(1'b0), .PLLPWD(1'b0),
        .RESET_I(1'b0), .RESET_O(1'b0),
        .FBDSEL(6'b0), .IDSEL(6'b0), .MDSEL(7'b0), .MDSEL_FRAC(3'b0),
        .ODSEL0(7'b0), .ODSEL0_FRAC(3'b0), .ODSEL1(7'b0), .ODSEL2(7'b0),
        .ODSEL3(7'b0), .ODSEL4(7'b0), .ODSEL5(7'b0), .ODSEL6(7'b0),
        .DT0(4'b0), .DT1(4'b0), .DT2(4'b0), .DT3(4'b0),
        .ICPSEL(6'b0), .LPFRES(3'b0), .LPFCAP(2'b0),
        .PSSEL(3'b0), .PSDIR(1'b0), .PSPULSE(1'b0),
        .ENCLK0(1'b1), .ENCLK1(1'b0), .ENCLK2(1'b0), .ENCLK3(1'b0),
        .ENCLK4(1'b0), .ENCLK5(1'b0), .ENCLK6(1'b0),
        .SSCPOL(1'b0), .SSCON(1'b0), .SSCMDSEL(7'b0), .SSCMDSEL_FRAC(3'b0),
        .LOCK(), .CLKOUT0($2));
    reg [599:0] r_$2 = 600'b0;
    always @(posedge $2) r_$2 <= {r_$2[598:0], ~r_$2[599]};
EOF
}

bad=0
for site in "${sites[@]}"; do
    tag=$(tr -d '[]' <<<"$site")${companion:+_with_$(tr -d '[]' <<<"$companion")}
    d=$outroot/$tag
    rm -rf "$d" && mkdir -p "$d"
    {
        echo "module top (input wire clk, output wire q);"
        echo "    wire probe_clk, other_clk;"
        pll probe_pll probe_clk
        [[ -n $companion ]] && pll other_pll other_clk
        if [[ -n $companion ]]; then
            echo "    assign q = r_probe_clk[0] ^ r_other_clk[0];"
        else
            echo "    assign q = r_probe_clk[0];"
        fi
        echo "endmodule"
    } >"$d/top.v"
    {
        echo 'IO_LOC "clk" V22;'
        echo 'IO_PORT "clk" IO_TYPE=LVCMOS33 PULL_MODE=NONE;'
        echo 'IO_LOC "q" F18;'
        echo 'IO_PORT "q" IO_TYPE=LVCMOS33 PULL_MODE=NONE;'
        echo "INS_LOC \"probe_pll\" $site;"
        [[ -n $companion ]] && echo "INS_LOC \"other_pll\" $companion;"
    } >"$d/top.cst"
    {
        echo 'create_clock -name clk -period 20.000 [get_ports {clk}]'
        echo 'create_clock -name probe_clk -period 13.333 [get_nets {probe_clk}]'
        [[ -n $companion ]] && echo 'create_clock -name other_clk -period 13.333 [get_nets {other_clk}]'
    } >"$d/top.sdc"
    if ! yosys -Q -T -q -l "$d/synth.log" -p "
            read_verilog -lib $cells
            read_verilog $d/top.v
            synth_gowin -family gw5a -top top -json $d/top.json" >/dev/null 2>&1; then
        echo "$site: synthesis refused ($(grep -m1 ERROR "$d/synth.log"))"
        bad=1; continue
    fi
    "$nextpnr_himbaechel" --json "$d/top.json" --write "$d/routed.json" \
        --device "$gowin_device" --freq 50 --seed 1 \
        --vopt "cst=$d/top.cst" --sdc "$d/top.sdc" --timing-allow-fail \
        >"$d/nextpnr.log" 2>&1
    if ! grep -q "Program finished normally" "$d/nextpnr.log"; then
        echo "$site: nextpnr refused ($(grep -m1 ERROR "$d/nextpnr.log"))"
        bad=1; continue
    fi
    verdict() {  # net
        if grep -q "'$1' net was routed using global resources only" "$d/nextpnr.log"; then
            echo global
        elif grep -q "Failed to route net '$1'.*dedicated routing" "$d/nextpnr.log"; then
            echo "general ($(grep -m1 -o "Failed to route net '$1' from [^ ]*" "$d/nextpnr.log" | awk '{print $NF}'))"
        else
            echo "unknown"
        fi
    }
    line="$site: probe_clk $(verdict probe_clk)"
    [[ -n $companion ]] && line+="; with $companion's other_clk $(verdict other_clk)"
    echo "$line"
done
echo "Hardware was not accessed."
exit $bad
