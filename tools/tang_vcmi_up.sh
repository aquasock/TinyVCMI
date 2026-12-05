#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
#
# Bring TinyVCMI's AE350 image up in 2-wire mode, ready for ae350run:
#
#   tools/tang_vcmi_up.sh [card image]      (default tinyvcmi.bin)
#
# The card's tinyvcmi.bin is the image every 2026-12-04 up-run loaded (last as
# tinyvcmi-bl2d.bin, 4,751,744 bytes); it trained, handed over and screened
# without the vertical lines on 2026-12-05.  It is not the 4,780,726-byte
# build/ae350/n1/s6/ctrl.bin that entry 65 named as the default, nor the
# 4,748,982-byte bl20/s6 image that had overwritten the name and screened thin
# vertical lines -- the fault entry 63 recorded; both are gone from the card,
# along with the old per-cycle vcmi*.elf builds.
#
# 1. tangload the image from /root/cores/console138k.
# 2. Check the DDR3 training and memory test over fpgapipe, at 2 Mbaud:
#    before hand-over the link is the DDR3 diagnostics' UART, which answers
#    at 2 Mbaud on an image whose AE350 UART is built for 5 (PROT-004).  The
#    training is sampled until it reaches its terminal state rather than once,
#    since a single sample a moment after the load read two correct images as
#    untrained (core-log entry 63); the test then gets TRAIN_WATCH seconds so
#    its lane-error check is a real sample and not the first instant of a pass.
# 3. Hand the controller and the UART to the AE350.
# 4. Move the BL616's UART1 to the AE350 UART's rate (5 Mbaud for an image
#    built with UART_DIV2 = 30, fpga/ae350_ddr3/ae350_sys.sv).  The image does
#    not negotiate its rate (PROT-007), so this is fpgabaud -raw, and it has
#    to follow tangload, which leaves UART1 at 2 Mbaud.
#
# Logs go to build/runs/up-<time>/.  Set TANG_PORT to override the console,
# TANG_BAUD to 2000000 for a 2 Mbaud image.
set -euo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
image=${1:-tinyvcmi.bin}
port=${TANG_PORT:-/dev/serial/by-id/usb-TinyTang_TinyTang_CDC_0.1.3-if00}
baud=${TANG_BAUD:-5000000}
train_watch=${TRAIN_WATCH:-10}
logs=$root/build/runs/up-$(date +%Y%m%dT%H%M%S)
mkdir -p "$logs"
console() { timeout 120 python3 "$root/tools/tang_console.py" --port "$port" run "$@"; }

console "tangload /root/cores/console138k/$image" > "$logs/tangload.log" 2>&1
grep -aq 'core loaded' "$logs/tangload.log" ||
	{ echo "tangload failed: $logs/tangload.log" >&2; exit 1; }
console "fpgabaud -raw 2000000" > "$logs/baud-2m.log" 2>&1

timeout 120 python3 "$root/tools/ddr3_write_probe.py" --port "$port" ctrl \
	--wait-train 60 --watch "$train_watch" > "$logs/ctrl.log" 2>&1 ||
	{ echo "training check failed: $logs/ctrl.log" >&2; exit 1; }
grep -aq 'training: done, error 0, lanes locked 1111' "$logs/ctrl.log" ||
	{ echo "DDR3 did not train: $logs/ctrl.log" >&2; exit 1; }
grep -a 'lane errors' "$logs/ctrl.log" | tail -1 | grep -q '\[0, 0, 0, 0\]' ||
	{ echo "memory test errors: $logs/ctrl.log" >&2; exit 1; }

timeout 180 python3 "$root/tools/ddr3_write_probe.py" --port "$port" handover \
	--soak 30 --listen 1 > "$logs/handover.log" 2>&1
grep -aq 'handed over' "$logs/handover.log" ||
	{ echo "hand-over failed: $logs/handover.log" >&2; exit 1; }

console "fpgabaud -raw $baud" > "$logs/baud.log" 2>&1
grep -aq "now at $baud" "$logs/baud.log" ||
	{ echo "fpgabaud failed: $logs/baud.log" >&2; exit 1; }

grep -a 'training:' "$logs/ctrl.log"
echo "up: $image trained, handed over, UART1 at $baud; logs in $logs"
